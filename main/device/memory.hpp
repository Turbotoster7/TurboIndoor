#pragma once
#include <string>
#include "esp_err.h"
#include <mutex>
#include <cstdio>
#include <functional>
#include <string_view>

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
        std::mutex saveMutex;       // one writer of layoutTmp at a time: portal or MQTT
        std::mutex layoutMutex;     // layoutFile must not be replaced while it is being read
        // its because i want the back compatibilty
        std::string readString(const char* key, const char* space = wifipref);
        int32_t     readInt(const char* key, const char* space = loactionData);

    public:
        esp_err_t init();
        // save methods
        bool saveWifi(const std::string& ssid, const std::string& password);
        bool saveLoaction(const std::pair<float, float>& locationData);
        uint32_t maxMem();
        // bool saveLayout(const char* layout); 

        // The layout goes through the RAM in small pieces. read() fills the buffer and returns the number
        // of bytes, 0 or less = error. A wrong layout does not replace the old file.
        bool saveLayoutFS(size_t total, const std::function<int(char*, size_t)>& read);
        bool saveLayoutFS(std::string_view layout);
        // Calls use() with the open file, false when there is no file or use() returned false
        bool readLayoutFS(const std::function<bool(FILE*)>& use);

        std::string getWifiSSID();
        std::string getWifiPassword();       
        std::pair<float, float> getLocationData();
        // std::string getLayout();

        
};

extern MemoryDriver memory;
