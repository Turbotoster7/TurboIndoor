#pragma once
#include <Preferences.h>
#include <string>

class MemoryDriver
{
    private:
        Preferences preferences;
        const char* wifipref = "wifiCFG";

    public:
        void saveWifi(const std::string& ssid, const std::string& password);
        std::string getWifiSSID();
        std::string getWifiPassword();
};

extern MemoryDriver memory;