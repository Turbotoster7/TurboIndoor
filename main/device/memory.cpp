#include "memory.hpp"
#include <string>
#include "esp_log.h"
#include "esp_check.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char* TAG = "memory";

MemoryDriver memory;

esp_err_t MemoryDriver::init()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_LOGW(TAG, "NVS partition is full or has a new layout, erasing it");
        err = nvs_flash_erase();
        if (err == ESP_OK)
        {
            err = nvs_flash_init();
        }
    }
    return err;
}

void MemoryDriver::saveWifi(const std::string& ssid, const std::string& password)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(wifipref, NVS_READWRITE, &handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_set_str(handle, "ssid", ssid.c_str());
    if (err == ESP_OK)
    {
        err = nvs_set_str(handle, "password", password.c_str());
    }
    if (err == ESP_OK)
    {
        err = nvs_commit(handle);
    }
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Saving Wi-Fi credentials failed: %s", esp_err_to_name(err));
    }

    nvs_close(handle);
}

std::string MemoryDriver::getWifiSSID()
{
    return readString("ssid");
}

std::string MemoryDriver::getWifiPassword()
{
    return readString("password");
}

std::string MemoryDriver::readString(const char* key)
{
    nvs_handle_t handle;
    // Fails with ESP_ERR_NVS_NOT_FOUND until something was saved
    if (nvs_open(wifipref, NVS_READONLY, &handle) != ESP_OK)
    {
        return "";
    }

    std::string value;
    size_t length = 0;
    if (nvs_get_str(handle, key, nullptr, &length) == ESP_OK && length > 0)
    {
        value.resize(length);
        if (nvs_get_str(handle, key, value.data(), &length) == ESP_OK)
        {
            value.resize(length - 1); // length includes the '\0'
        }
        else
        {
            value.clear();
        }
    }

    nvs_close(handle);
    return value;
}
