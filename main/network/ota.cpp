#include "ota.hpp"
#include "ota_login.hpp"
#include "esp_err.h"
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_app_desc.h"
#include "esp_http_client.h"
#include <cstring>
#include "esp_https_ota.h"
#include "esp_system.h"

OtaUpdate::OtaUpdate(WifiDriver& wifi) : wifiDriver(wifi) {};
OtaUpdate ota(wifi);

bool OtaUpdate::checkUpdate()
{
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {ESP_LOGE(TAG, "Failed to create a http client"); return false;}
    auto err = esp_http_client_open(client, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open a http client");
        esp_http_client_cleanup(client);
        return false;
    }
    int cLen = esp_http_client_fetch_headers(client);
    int code = esp_http_client_get_status_code(client);
    bool updatePending = false;
    char versionBuffer[32];
    if (code == 200 && cLen > 0)
    {
        auto len = esp_http_client_read(client, versionBuffer, sizeof(versionBuffer) - 1);
        if (len > 0)
        {
            versionBuffer[len] = '\0';
            versionBuffer[strcspn(versionBuffer, "\r\n ")] = 0;
            std::string myVersion = esp_app_get_description()->version;
            if (versionBuffer[0] != '\0' && std::strcmp(versionBuffer, myVersion.c_str()) != 0)
            {
                ESP_LOGI(TAG, "updooooot pending");
                updatePending = true;
            }
            else ESP_LOGI(TAG, "version %s is up to date", myVersion.c_str());
        }
    }
    else ESP_LOGW(TAG, "version.txt: HTTP %d", code);
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    return updatePending;
}

void OtaUpdate::install()
{
    esp_http_client_config_t http = config; 
    http.url = FIRMWARE_URL;
    http.timeout_ms = 15000;
    http.keep_alive_enable = true;

    esp_https_ota_config_t otaConfig = {};
    otaConfig.http_config = &http;

    ESP_LOGI(TAG, "downloading...");
    esp_err_t err = esp_https_ota(&otaConfig);  
    if (err == ESP_OK) esp_restart();
    ESP_LOGE(TAG, "update failed: %s", esp_err_to_name(err));
}

void OtaUpdate::update()
{
    while (true)
    {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitPeriod));    // checkNow() ends the wait earlier
        if (wifiDriver.testConnection() && checkUpdate()) install();
    }
}

bool OtaUpdate::checkNow()
{
    if (taskHanlder == nullptr) return false;
    xTaskNotifyGive(taskHanlder);
    return true;
}

esp_err_t OtaUpdate::init()
{   
    ESP_RETURN_ON_FALSE(otaPass[0] != '\0', ESP_ERR_INVALID_STATE, TAG, "otaPass is empty, fill it in ota_login.hpp");
    config = {};
    config.url = VERSION_URL;
    config.timeout_ms = 5000;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    // install() copies this config, so the firmware download logs in too
    config.username = otaUser;
    config.password = otaPass;
    config.auth_type = HTTP_AUTH_TYPE_BASIC;

    auto base = xTaskCreatePinnedToCore(TaskWrapper, "AutoUpdate", 8192, this, 5, &taskHanlder, 1);
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    return ESP_OK;
}

void OtaUpdate::TaskWrapper(void* pvParameters)
{
    auto* instance = static_cast<OtaUpdate*>(pvParameters);
    instance->update();
}