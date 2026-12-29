#pragma once
#include "esp_err.h"
#include "wifi.hpp"

/**
 * This class represents the OTA auto update.
 */

class OtaUpdate{
    private:
        static constexpr const char* TAG = "UPDATE";
        static constexpr const char* VERSION_URL = "";
        static constexpr uint32_t    waitPeriod = 30000; 
        bool update {false};
        char versionBuffer[32];
        

        static void TaskWrapper(void* pvParameters);
        bool checkUpdate();
        void update();
        WifiDriver& wifiDriver;
        esp_http_client_config_t config;
        TaskHandle_t taskHanlder = nullptr;

    public:
        OtaUpdate(WifiDriver& wifi);
        esp_err_t init();       // starts the task
};