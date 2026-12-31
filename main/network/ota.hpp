#pragma once
#include "esp_err.h"
#include "wifi.hpp"
#include "esp_http_client.h"

/**
 * This class represents the OTA auto update.
 */

class OtaUpdate{
    private:
        static constexpr const char* TAG = "UPDATE";
        static constexpr const char* VERSION_URL = "https://turboconect.pl/turboindoor/version.txt";
        static constexpr const char* FIRMWARE_URL = "https://turboconect.pl/turboindoor/TurboFreak.bin";
        static constexpr uint32_t    waitPeriod = 30 * 60 * 1000;   // 30 min
        

        static void TaskWrapper(void* pvParameters);
        bool checkUpdate();
        void update();
        void install();
        WifiDriver& wifiDriver;
        esp_http_client_config_t config;
        TaskHandle_t taskHanlder = nullptr;

    public:
        OtaUpdate(WifiDriver& wifi);
        esp_err_t init();       // starts the task
        bool checkNow();        // wakes the task, does not wait for the result
};
extern OtaUpdate ota;