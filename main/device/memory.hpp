#pragma once
#include <string>
#include "esp_err.h"

class MemoryDriver
{
    private:
        // Same namespace and keys as Arduino Preferences used, so saved credentials stay readable
        static constexpr const char* wifipref = "wifiCFG";

        std::string readString(const char* key);

    public:
        esp_err_t init();
        void saveWifi(const std::string& ssid, const std::string& password);
        std::string getWifiSSID();
        std::string getWifiPassword();       
};

extern MemoryDriver memory;
