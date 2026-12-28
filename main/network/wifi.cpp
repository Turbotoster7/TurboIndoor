#include "wifi.hpp"
#include <cstring>
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_wifi_types_generic.h"


WifiDriver wifi;

esp_err_t WifiDriver::init()
{
    events = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(events, ESP_ERR_NO_MEM, TAG, "Creating event group failed");

    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "esp_netif_init failed");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "Creating event loop failed");
    esp_netif_create_default_wifi_sta();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&config), TAG, "esp_wifi_init failed");

    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &WifiDriver::onEvent, this, nullptr),
                        TAG, "Registering Wi-Fi event handler failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &WifiDriver::onEvent, this, nullptr),
                        TAG, "Registering IP event handler failed");
    ESP_RETURN_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_SCAN_DONE,
                                        &WifiDriver::onEvent, this, nullptr),
                        TAG, "Registering wifi scan method failed");
    // Credentials are stored by MemoryDriver, the driver must not keep its own copy in flash
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "esp_wifi_set_storage failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "esp_wifi_set_mode failed");
    const esp_timer_create_args_t timer_args = {
    .callback = &onRetry,
        .arg = this,                     
        .dispatch_method = ESP_TIMER_TASK,  
        .name = "retryTimer",
        .skip_unhandled_events = false
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&timer_args, &retryTimer), TAG, "retry timer create failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "esp_wifi_start failed");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "set ps failed");
    return esp_timer_start_periodic(retryTimer, retryUs);
}

void WifiDriver::onRetry(void* arg)
{
    auto* self = static_cast<WifiDriver*>(arg);
    if (self->connecting || self->testConnection()) return;            
    if (self->ssid.empty()) return;                                   
    if (xEventGroupGetBits(self->events) & SCAN_RUNNING_BIT) return;   
    if (self->apClients() > 0) return;     
    wifi_ap_record_t ap{};
    // joined, still waiting for an IP: do not break it
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) return;  
    esp_wifi_connect();
}

void WifiDriver::handleScanDone(const wifi_event_sta_scan_done_t* info)
{
    if (info->status != 0)
    {
        ESP_LOGW(TAG, "Scan failed");
        esp_wifi_clear_ap_list();
        xEventGroupClearBits(events, SCAN_RUNNING_BIT);
        xEventGroupSetBits(events, SCAN_FAIL_BIT);
        return;
    }

    uint16_t count = 0;
    esp_wifi_scan_get_ap_num(&count);
    if (count > kMaxScanResult) count = kMaxScanResult;
    scanResults.resize(count);
    if (count > 0)
    {
        esp_wifi_scan_get_ap_records(&count, scanResults.data()); // zwalnia też całą listę w sterowniku
    }
    scanResults.resize(count);

    xEventGroupClearBits(events, SCAN_RUNNING_BIT);
    xEventGroupSetBits(events, SCAN_DONE_BIT);
}


void WifiDriver::onEvent(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    auto* self = static_cast<WifiDriver*>(arg);
    
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP)
    {
        self->retries = 0;
        self->autoReconnect = true;
        wifi_ap_record_t ap{};
        if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) ESP_LOGI(self->TAG, "got IP, rssi %d, channel %u", ap.rssi, unsigned(ap.primary));
        xEventGroupSetBits(self->events, CONNECTED_BIT);
        return;
    }
    if (base == WIFI_EVENT && id == WIFI_EVENT_SCAN_DONE)
    {
        self->handleScanDone(static_cast<wifi_event_sta_scan_done_t *>(data));
        return;
    }

    // WIFI_EVENT_STA_DISCONNECTED
    xEventGroupClearBits(self->events, CONNECTED_BIT);

    auto* event = static_cast<wifi_event_sta_disconnected_t*>(data);
    ESP_LOGW(self->TAG, "disconnected, reason %d, rssi %d", event->reason, event->rssi);
    if (event->reason == WIFI_REASON_ASSOC_LEAVE)
    {
        return; // caused by our own esp_wifi_disconnect()
    }

    if (self->connecting)
    {
        if (++self->retries > MAX_RETRIES)
        {
            xEventGroupSetBits(self->events, FAIL_BIT);
            return;
        }
        esp_wifi_connect();
    }
    else if (self->autoReconnect)
    {
        esp_wifi_connect();
    }
}

std::string WifiDriver::getSSID() const
{
    return ssid;
}

std::string WifiDriver::getPassword() const
{
    return password;
}

bool WifiDriver::testConnection() const
{
    return events && (xEventGroupGetBits(events) & CONNECTED_BIT);
}

esp_err_t WifiDriver::startAP()
{
    wifi_config_t configAP{};
    std::strncpy(reinterpret_cast<char*>(configAP.ap.ssid), ssidAP, sizeof(configAP.ap.ssid));
    configAP.ap.ssid_len = static_cast<uint8_t>(std::strlen(ssidAP));
    std::strncpy(reinterpret_cast<char*>(configAP.ap.password), passAP, sizeof(configAP.ap.password));
    configAP.ap.channel = 1;
    configAP.ap.max_connection = 2;
    configAP.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_APSTA), TAG, "set mode failed");
    return esp_wifi_set_config(WIFI_IF_AP, &configAP);
}

esp_err_t WifiDriver::stopAP()
{
    ESP_LOGI(TAG, "Stopping AP...");
    return esp_wifi_set_mode(WIFI_MODE_STA);
}

bool WifiDriver::connect(const std::string& new_ssid, const std::string& new_password)
{
    if (new_ssid.empty()) return false;

    wifi_config_t config = {};
    if (new_ssid.size() > sizeof(config.sta.ssid) || new_password.size() > sizeof(config.sta.password))
    {
        ESP_LOGE(TAG, "SSID (max 32) or password (max 64) is too long");
        return false;
    }
    std::memcpy(config.sta.ssid, new_ssid.data(), new_ssid.size());
    std::memcpy(config.sta.password, new_password.data(), new_password.size());
    config.sta.threshold.authmode = new_password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;

    ssid = new_ssid;
    password = new_password;

    connecting = true;
    retries = 0;
    xEventGroupClearBits(events, CONNECTED_BIT | FAIL_BIT);

    esp_wifi_disconnect();
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
    if (err == ESP_OK)
    {
        err = esp_wifi_connect();
    }

    bool connected = false;
    if (err == ESP_OK)
    {
        EventBits_t bits = xEventGroupWaitBits(events, CONNECTED_BIT | FAIL_BIT, pdFALSE, pdFALSE, CONNECT_TIMEOUT);
        connected = bits & CONNECTED_BIT;
    }
    else
    {
        ESP_LOGE(TAG, "Starting connection failed: %s", esp_err_to_name(err));
    }

    connecting = false;
    autoReconnect = connected;
    if (!connected)
    {
        esp_wifi_disconnect(); // stop an attempt that is still running after the timeout
    }
    return connected;
}

int WifiDriver::apClients()
{
    wifi_sta_list_t list{};
    if (esp_wifi_ap_get_sta_list(&list) != ESP_OK) return 0;
    return  list.num;
} 


esp_err_t WifiDriver::scanNetworks()
{
    ESP_RETURN_ON_FALSE(!(xEventGroupGetBits(events) & SCAN_RUNNING_BIT), ESP_ERR_INVALID_STATE, TAG, "scan already running");
    xEventGroupClearBits(events, SCAN_DONE_BIT | SCAN_FAIL_BIT );
    xEventGroupSetBits(events, SCAN_RUNNING_BIT);
    esp_err_t state = esp_wifi_scan_start(nullptr, false);
    if (state != ESP_OK)
    {
        xEventGroupClearBits(events, SCAN_RUNNING_BIT);
        ESP_LOGE(TAG, "esp_wifi_scan_start failed %s", esp_err_to_name(state));
        return state;
    }
    return ESP_OK;
}

bool WifiDriver::isScanDone() const
{
    return xEventGroupGetBits(events) & SCAN_DONE_BIT;
}

esp_err_t WifiDriver::waitForScan(TickType_t timeout)
{
    EventBits_t bits = xEventGroupWaitBits(events, SCAN_DONE_BIT | SCAN_FAIL_BIT, pdFALSE, pdFALSE, timeout);
    if (bits & SCAN_DONE_BIT) return ESP_OK;
    if (bits & SCAN_FAIL_BIT) return ESP_FAIL;
    return ESP_ERR_TIMEOUT;
}

const std::vector<wifi_ap_record_t>& WifiDriver::getScanResults() const { return scanResults; }
