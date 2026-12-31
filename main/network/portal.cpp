#include "portal.hpp"
#include "esp_check.h"
#include "esp_log.h"
#include "cJSON.h"
#include "device/memory.hpp"
#include "display/screen.hpp"
#include "mdns.h"

extern const char index_html_start[] asm("_binary_index_html_gz_start");
extern const char index_html_end[]   asm("_binary_index_html_gz_end");
namespace {
    static const char* authModeToString(wifi_auth_mode_t mode)
{   
    switch (mode)
    {
        case WIFI_AUTH_OPEN:          return "OPEN";
        case WIFI_AUTH_WEP:           return "WEP";
        case WIFI_AUTH_WPA_PSK:       return "WPA";
        case WIFI_AUTH_WPA2_PSK:      return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK:  return "WPA/WPA2";
        case WIFI_AUTH_ENTERPRISE:    return "WPA2-Enterprise";
        case WIFI_AUTH_WPA3_PSK:      return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
        default:                      return "Other";
    }
}
}


Portal portal(wifi);

std::string Portal::getMemoryLayout()
{
    return memory.getLayoutFS();
}

uint32_t Portal::getMaxMemLimit()
{
    return memory.maxMem();
}

void Portal::notifyScreen(){
    screen.layoutChanged();
}

bool Portal::saveLayout(const char* body)
{
    return memory.saveLayoutFS(body);
}
bool Portal::saveLocation(const std::pair<float, float>& locationData)
{
    return memory.saveLoaction(locationData);
}

esp_err_t Portal::init()
{
    esp_timer_create_args_t args = {};
    args.callback = &Portal::onTimer;
    args.arg = this;
    args.name = "ap_timeout";
    ESP_RETURN_ON_ERROR(esp_timer_create(&args, &apTimer), TAG, "timer create failed");
    if (!start_webserver()) {ESP_LOGE(TAG, "Failed to start webserver");}
    if (mdns_init() == ESP_OK)
    {
        mdns_hostname_set("turboindoor");                              
        mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
    }
    else ESP_LOGE(TAG, "mDNS start failed");
    return openAP();
}

esp_err_t Portal::openAP()
{
    ESP_RETURN_ON_ERROR(wifiDriver.startAP(), TAG, "AP start failed");
    if (dns == nullptr)
    {
        dns_server_config_t cfg{};
        cfg.num_of_entries = 1;
        cfg.item[0].name = "*";
        cfg.item[0].if_key = "WIFI_AP_DEF";
        dns = start_dns_server(&cfg);
        if (dns == nullptr) ESP_LOGE(TAG, "DNS start failed");
    }
    esp_timer_stop(apTimer); 
    return esp_timer_start_once(apTimer, apTimeoutUs);
}

esp_err_t Portal::notFound_handler(httpd_req_t* req, httpd_err_code_t err)
{
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
    return httpd_resp_sendstr(req, "Opening portal");
}

bool Portal::saveNetwork(const std::string& ssid, const std::string& password)
{
    return memory.saveWifi(ssid, password);
}

httpd_uri_t Portal::getMain() {
    httpd_uri_t uri_cfg = {}; 
    uri_cfg.uri      = "/";
    uri_cfg.method   = HTTP_GET;
    uri_cfg.handler  = &Portal::getMain_handler;
    uri_cfg.user_ctx = this;
    return uri_cfg;
}

httpd_uri_t Portal::getWifiStatus()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/wifi/status";
    uri_cfg.method      = HTTP_GET;
    uri_cfg.handler     = &Portal::getWifiStatus_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::getLayout()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/layout";
    uri_cfg.method      = HTTP_GET;
    uri_cfg.handler     = &Portal::getLayout_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::getWifiScan()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/wifi/scan";
    uri_cfg.method      = HTTP_GET;
    uri_cfg.handler     = &Portal::getWifiScan_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::postLayout()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/layout";
    uri_cfg.method      = HTTP_POST;
    uri_cfg.handler     = &Portal::postLayout_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::postLocation()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/location";
    uri_cfg.method      = HTTP_POST;
    uri_cfg.handler     = &Portal::postLocation_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

httpd_uri_t Portal::postWiFisett()
{
    httpd_uri_t uri_cfg = {};
    uri_cfg.uri         = "/api/wifi";
    uri_cfg.method      = HTTP_POST;
    uri_cfg.handler     = &Portal::postWiFisett_handler;
    uri_cfg.user_ctx    = this;
    return uri_cfg;
}

esp_err_t Portal::postWiFisett_handler(httpd_req_t* req)
{
    auto* instacje = static_cast<Portal*>(req->user_ctx);
    if(instacje == nullptr) return ESP_FAIL;
    constexpr size_t kMaxBodyLen = 256;
    if (req->content_len == 0 || req->content_len > kMaxBodyLen)
    {
        ESP_LOGE(TAG, "Wrong data len");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad size");
        return ESP_FAIL;
    }
    const size_t total_len = req->content_len;
    size_t got {0};
    std::string body(req->content_len, '\0');
    int timeouts = 0;
    constexpr int kMaxTimeouts = 3;
    // This could be a function however i want to learn it and remember
    // so i want to rewrite it a little :>
    while (got < total_len)
    {
        const int n = httpd_req_recv(req, &body[got], total_len - got);
        if (n > 0) {
            got += static_cast<size_t>(n);
            timeouts = 0;
        }
        else if(n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= kMaxTimeouts)
        {
            continue;
        }
        else {
            ESP_LOGE(TAG, "ERR receiving data");
            return ESP_FAIL;
        }
    }
    cJSON* json = cJSON_Parse(body.c_str());
    const auto ssid = cJSON_GetObjectItemCaseSensitive(json, "ssid");
    const auto password = cJSON_GetObjectItemCaseSensitive(json, "password");
    if (!cJSON_IsString(ssid) || !cJSON_IsString(password)){
        ESP_LOGE(TAG, "Thats not a correct net data!");
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong data");
    }
    const std::string ssids = ssid->valuestring;
    const std::string passs = password->valuestring;
    cJSON_Delete(json);
    if (ssids.empty() || ssids.size() > 32 || passs.size() > 64) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong data");}
    if (!instacje->saveNetwork(ssids, passs))
    {
        ESP_LOGE(TAG, "Error saving data");
        return httpd_resp_send_500(req);
    }
    // new ssid = restart
    httpd_resp_sendstr(req, "ok");
    vTaskDelay(pdMS_TO_TICKS(1000));
    esp_restart();
    return ESP_OK;
}


esp_err_t Portal::postLocation_handler(httpd_req_t* req)
{
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) return ESP_FAIL;

    constexpr size_t kMaxBodyLen = 128;
    const size_t total_len = req->content_len;
    if (total_len == 0 || total_len > kMaxBodyLen) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong size");
        return ESP_FAIL;
    }
    std::string body(total_len, '\0');
    size_t got = 0;
    int timeouts = 0;
    constexpr int kMaxTimeouts = 3;

    while (got < total_len) {
        const int n = httpd_req_recv(req, &body[got], total_len - got);
        if (n > 0) {
            got += static_cast<size_t>(n);
            timeouts = 0;
        } else if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts <= kMaxTimeouts) {
            continue;
        } else {
            ESP_LOGE(TAG, "ERR receiving data");
            return ESP_FAIL;
        }
    }
    cJSON* json = cJSON_Parse(body.c_str());
    const cJSON* lat = cJSON_GetObjectItemCaseSensitive(json, "lat");
    const cJSON* lon = cJSON_GetObjectItemCaseSensitive(json, "lon");

    if (!cJSON_IsNumber(lat) || !cJSON_IsNumber(lon)) {
        ESP_LOGE(TAG, "Empty or damaged!");
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong data");
    }
    const float latf = static_cast<float>(lat->valuedouble);
    const float lonf = static_cast<float>(lon->valuedouble);
    cJSON_Delete(json);
    if (latf < -90 || latf > 90 || lonf < -180 || lonf > 180){
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong data");
    }
    if (!instance->saveLocation({latf, lonf})) {
        ESP_LOGE(TAG, "Failed to save location data!");
        return httpd_resp_send_500(req);
    }
    return httpd_resp_sendstr(req, "ok");
}

esp_err_t Portal::postLayout_handler(httpd_req_t* req)
{
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) return ESP_FAIL;
    auto total_len = req->content_len;
    size_t got {0};
    if (total_len == 0 || total_len > instance->getMaxMemLimit()){
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "wrong size");
        return ESP_FAIL;
    }
    std::string body(req->content_len, '\0');
    while (got < body.size())
    {
        int n = httpd_req_recv(req, body.data() + got, body.size() - got);
        if (n <= 0) {ESP_LOGE(TAG, "ERR reciving data"); return ESP_FAIL;}
        got += n;
    }
    cJSON* json = cJSON_Parse(body.c_str());
    bool ok = cJSON_IsArray(cJSON_GetObjectItemCaseSensitive(json, "blocks"));
    cJSON_Delete(json);
    if (!ok)
    {
        ESP_LOGE(TAG, "This is not a layout! or empty!");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "not a layout");
        return ESP_FAIL;
    }
    if (!instance->saveLayout(body.c_str())) return httpd_resp_send_500(req);
    std::string().swap(body);   // body = std::string() would keep the buffer; free it before the screen reads the file
    instance->notifyScreen();
    return httpd_resp_sendstr(req, "ok");
}


esp_err_t Portal::getWifiScan_handler(httpd_req_t* req)
{
//     [
//   {"ssid":"Dom","rssi":-48,"secure":true},
//   {"ssid":"Kawiarnia","rssi":-83,"secure":false}
//     ]
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) return ESP_FAIL;
    if (instance->wifiDriver.scanNetworks() != ESP_OK ||
        instance->wifiDriver.waitForScan(pdMS_TO_TICKS(10000)) != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to fetch results");
            return httpd_resp_send_500(req);
        }
    const auto& data = instance->wifiDriver.getScanResults();
    cJSON* list = cJSON_CreateArray();
    for (const auto& network : data)
    {
        cJSON* item = cJSON_CreateObject();
        // "SSID", "RSSI", "CH", "AUTH" ap.primary, authModeToString(ap.authmode)
        cJSON_AddStringToObject(item, "ssid", reinterpret_cast<const char*>(network.ssid));
        cJSON_AddNumberToObject(item, "rssi", network.rssi);
        cJSON_AddNumberToObject(item, "ch", network.primary);
        cJSON_AddStringToObject(item, "auth", authModeToString(network.authmode));
        cJSON_AddBoolToObject(item, "secure", network.authmode != WIFI_AUTH_OPEN);
        cJSON_AddItemToArray(list, item);
    }
    char* text = cJSON_PrintUnformatted(list);
    cJSON_Delete(list);
    if (text == nullptr) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t res = httpd_resp_send(req, text, HTTPD_RESP_USE_STRLEN);
    cJSON_free(text);
    return res;
}

esp_err_t Portal::getLayout_handler(httpd_req_t* req)
{
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) return ESP_FAIL;
    auto str = instance->getMemoryLayout();
    if (str.empty()) return httpd_resp_send_404(req);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, str.c_str(), HTTPD_RESP_USE_STRLEN);
}


esp_err_t Portal::getWifiStatus_handler(httpd_req_t* req)
{
    auto* instace = static_cast<Portal*>(req->user_ctx);
    if (instace == nullptr) return ESP_FAIL;
    cJSON* json = cJSON_CreateObject();
    cJSON_AddBoolToObject(json, "connected", instace->wifiDriver.testConnection());
    auto ssid = instace->wifiDriver.getSSID();
    const char* toJson = ssid.c_str();
    cJSON_AddStringToObject(json, "ssid", toJson);
    char *json_str = cJSON_PrintUnformatted(json);
    if (json_str == nullptr)
    {
        cJSON_Delete(json);
        return httpd_resp_send_500(req);
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t res = httpd_resp_send(req, json_str, HTTPD_RESP_USE_STRLEN);
    cJSON_free(json_str);
    cJSON_Delete(json);
    return res;
}


esp_err_t Portal::getMain_handler(httpd_req_t* req) {
    auto* instance = static_cast<Portal*>(req->user_ctx);
    if (instance == nullptr) {
        return ESP_FAIL;
    }
    const size_t html_Size = (index_html_end - index_html_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    return httpd_resp_send(req, index_html_start, html_Size);
}

bool Portal::start_webserver() {
    if (webserver != nullptr) {
        // Serwer is already working
        return false;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.core_id = 0;
    config.stack_size = 6144;
    config.max_open_sockets = 4;
    config.lru_purge_enable = true;
    
    if (httpd_start(&webserver, &config) != ESP_OK) {
        return false;
    }
    httpd_uri_t sites[] = { getMain(), getWifiStatus(), getLayout(), getWifiScan(), postLayout(), 
                            postLocation(), postWiFisett() };

    for (auto& site : sites)
    {
        if (httpd_register_uri_handler(webserver, &site) != ESP_OK) {
            httpd_stop(webserver);
            webserver = nullptr;
            return false;
        }
    }
    httpd_register_err_handler(webserver, HTTPD_404_NOT_FOUND, &Portal::notFound_handler);
    return true;
}

void Portal::onTimer(void* arg)
{
    static_cast<Portal*>(arg)->tryShutdown();
}

void Portal::tryShutdown()
{
    if (wifiDriver.apClients() > 0 || !wifiDriver.testConnection())
    {
        esp_timer_start_once(apTimer, recheckUs);         // jeszcze potrzebny, sprawdź za 30 s
        return;
    }
    wifiDriver.stopAP();
}