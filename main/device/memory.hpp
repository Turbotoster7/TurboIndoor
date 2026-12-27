#pragma once
#include <string>
#include "esp_err.h"
#include <mutex>

class MemoryDriver
{
    private:

        // Same namespace and keys as Arduino Preferences used, so saved credentials stay readable
        static constexpr const char* wifipref = "wifiCFG";
        static constexpr const char* loactionData = "locationCFG";
        static constexpr const char* layoutData = "layout";
        static constexpr const char* layoutPath = "/layout";
        static constexpr const char* layoutFile = "/layout/layout.json";
        static constexpr const char* layoutTmp  = "/layout/layout.tmp";
        static constexpr uint32_t maxLayout = 16 * 1024;
        // its because i want the back compatibilty
        std::string readString(const char* key, const char* space = wifipref);
        int32_t     readInt(const char* key, const char* space = loactionData);

    public:
        esp_err_t init();
        // save methods
        void saveWifi(const std::string& ssid, const std::string& password);
        bool saveLoaction(const std::pair<float, float>& locationData);
        uint32_t maxMem();
        // bool saveLayout(const char* layout); 

        bool saveLayoutFS(const char* layout);
        std::string getLayoutFS();

        std::string getWifiSSID();
        std::string getWifiPassword();       
        std::pair<float, float> getLocationData();
        // std::string getLayout();

        
};

extern MemoryDriver memory;
