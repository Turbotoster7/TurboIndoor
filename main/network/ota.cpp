#include "ota.hpp"
#include "esp_err.h"
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"

OtaUpdate::OtaUpdate(WifiDriver& wifi) : wifiDriver(wifi) {};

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
    if (code == 200 && cLen > 0)
    {
        auto len = esp_http_client_read(client, versionBuffer, sizeof(versionBuffer) - 1);
        if (len > 0)
        {
            versionBuffer[len] = '\0';
            versionBuffer[strcspn(versionBuffer, "\r\n ")] = 0;
            // TODO dodac zapisywanie wersji do NVS, tutaj odczyt i sprawdzenie nowej wersji zamkniecie polaczenia 
            // i w sumie to tyle. Wrocic potem do petli
        }
    }
    return true;
}

void OtaUpdate::update()
{
    if(wifi.testConnection()) {
        // the wifi is connected so we can try
        if(checkUpdate())
        {

        }
        else {}
    }


    vTaskDelay(pdMS_TO_TICKS(waitPeriod));
}

esp_err_t OtaUpdate::init()
{   
    config = {};
    config.url = VERSION_URL;
    config.timeout_ms = 5000;
    config.crt_bundle_attach = esp_crt_bundle_attach;

    auto base = xTaskCreatePinnedToCore(TaskWrapper, "AutoUpdate", 500, this, 5, &taskHanlder, 1);
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    return ESP_OK;
}

void OtaUpdate::TaskWrapper(void* pvParameters)
{
    auto* instance = static_cast<OtaUpdate*>(pvParameters);
    instance->update();
}