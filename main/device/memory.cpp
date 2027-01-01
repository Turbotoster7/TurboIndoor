#include "memory.hpp"
#include <string>
#include "esp_log.h"
#include "esp_check.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <algorithm>
#include <cstring>
#include "esp_littlefs.h"
#include "layout_parser.hpp"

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
    esp_vfs_littlefs_conf_t conf = {
            .base_path = layoutPath,
            .partition_label = layoutData,
            .format_if_mount_failed = true,
    };
    auto lfserr = esp_vfs_littlefs_register(&conf);
    if (lfserr != ESP_OK)
        {
                if (lfserr == ESP_FAIL) ESP_LOGE(TAG, "Failed to mount or format filesystem");
                else if (lfserr == ESP_ERR_NOT_FOUND)  ESP_LOGE(TAG, "Failed to find LittleFS partition");
                else ESP_LOGE(TAG, "Failed to initialize LittleFS (%s)", esp_err_to_name(lfserr));
        }
    else {
        size_t total {0}, used {0};
        lfserr = esp_littlefs_info(conf.partition_label, &total, &used);
        if (lfserr != ESP_OK)  ESP_LOGE(TAG, "Failed to get LittleFS partition information (%s)", esp_err_to_name(lfserr));
        else ESP_LOGI(TAG, "Partition size: total: %u, used: %u", total, used);
    }
    return err;
}

bool MemoryDriver::saveLayoutFS(size_t total, const std::function<int(char*, size_t)>& read)
{
    if (total == 0 || total > maxLayout) return false;
    std::lock_guard save(saveMutex);
    FILE* f = fopen(layoutTmp, "wb");
    if (f == nullptr) { ESP_LOGE(TAG, "couldnt save the data"); return false;}
    bool ok {true};
    char part[512];
    for (size_t got = 0; ok && got < total;)
    {
        const int n = read(part, std::min(sizeof(part), total - got));
        ok = n > 0 && fwrite(part, 1, n, f) == static_cast<size_t>(n);
        if (ok) got += n;
    }
    if (fclose(f) != 0) ok = false;
    if (!ok) { ESP_LOGE(TAG, "STH WENT WRONG"); return false; }

    f = fopen(layoutTmp, "rb");
    ok = f != nullptr && isLayout(f);
    if (f != nullptr) fclose(f);
    if (!ok) { ESP_LOGE(TAG, "This is not a layout, or not enough RAM. The old one stays"); return false; }

    std::lock_guard file(layoutMutex);
    if (rename(layoutTmp, layoutFile) != 0) { ESP_LOGE(TAG, "Failed to replace the layout"); return false; }
    ESP_LOGI(TAG, "Saved file!");
    return true;
}

bool MemoryDriver::saveLayoutFS(std::string_view layout)
{
    return saveLayoutFS(layout.size(), [&layout](char* out, size_t size)
    {
        const size_t n = layout.copy(out, size);
        layout.remove_prefix(n);
        return static_cast<int>(n);
    });
}

bool MemoryDriver::readLayoutFS(const std::function<bool(FILE*)>& use)
{
    std::lock_guard file(layoutMutex);
    FILE* f = fopen(layoutFile, "rb");
    if (f == nullptr)
    {
        ESP_LOGW(TAG, "No layout file yet");
        return false;
    }
    const bool ok = use(f);
    fclose(f);
    return ok;
}

bool MemoryDriver::saveWifi(const std::string& ssid, const std::string& password)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(wifipref, NVS_READWRITE, &handle);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
        return false;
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
    return err == ESP_OK;
}

bool MemoryDriver::saveLoaction(const std::pair<float, float>& data)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(loactionData, NVS_READWRITE, &handle);
    if (err != ESP_OK){
        ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
        return false;
    }
    int32_t lat = static_cast<int32_t>(data.first * 10000000.0f);
    int32_t lon = static_cast<int32_t>(data.second * 10000000.0f);

    if (nvs_set_i32(handle, "lat", lat) != ESP_OK ||
        nvs_set_i32(handle, "lon", lon) != ESP_OK ||
        nvs_commit(handle) != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to save location");
        nvs_close(handle);
        return false;
    }

    nvs_close(handle);
    return true;
}

// bool MemoryDriver::saveLayout(const char* layout)
// {
//     nvs_handle hanlde;
//     esp_err_t err = nvs_open(layoutData, NVS_READWRITE, &hanlde);
//     if (err != ESP_OK) {ESP_LOGE(TAG, "NVS open failed %s", esp_err_to_name(err)); return false;}
//     if (( nvs_set_str(hanlde, "layout", layout) != ESP_OK || nvs_commit(hanlde) != ESP_OK))
//     {
//         nvs_close(hanlde);
//         ESP_LOGE(TAG, "Faile to save data");
//         return false;
//     }    
//     nvs_close(hanlde);
//     ESP_LOGI(TAG, "Saved layout to the memory");
//     return true;
// }

// std::string MemoryDriver::getLayout()
// {
//     return readString(layoutData, layoutData);
// }

std::pair<float, float> MemoryDriver::getLocationData()
{
    int32_t latINT = readInt("lat");
    int32_t lonINT = readInt("lon");

    return std::make_pair(latINT / 10000000.0f, lonINT / 10000000.0f);
}

uint32_t MemoryDriver::maxMem()
{
    return maxLayout;
}


std::string MemoryDriver::getWifiSSID()
{
    return readString("ssid");
}

std::string MemoryDriver::getWifiPassword()
{
    return readString("password");
}

std::string MemoryDriver::readString(const char* key, const char* space)
{
    nvs_handle_t handle;
    // Fails with ESP_ERR_NVS_NOT_FOUND until something was saved
    if (nvs_open(space, NVS_READONLY, &handle) != ESP_OK)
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

int32_t MemoryDriver::readInt(const char* key, const char* space){
    nvs_handle handle;
    if (nvs_open(space, NVS_READONLY, &handle) != ESP_OK) return 0;
    int32_t data {};
    if (nvs_get_i32(handle, key, &data) != ESP_OK) {
        nvs_close(handle);
        return 0;
    }
    nvs_close(handle);
    return data; 
}
