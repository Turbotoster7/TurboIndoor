#pragma once

#include <atomic>
#include <string>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_wifi_types_generic.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <vector>

class WifiDriver
{
    private:
        const char* TAG = "wifi_driver";
        static constexpr EventBits_t CONNECTED_BIT = BIT0;
        static constexpr EventBits_t FAIL_BIT = BIT1;
        static constexpr int MAX_RETRIES = 5;
        static constexpr TickType_t CONNECT_TIMEOUT = pdMS_TO_TICKS(10000);
        // wifi scan
        std::vector<wifi_ap_record_t> scanResults;
        static constexpr int kMaxScanResult = 25;
        static constexpr EventBits_t SCAN_RUNNING_BIT = BIT2;
        static constexpr EventBits_t SCAN_DONE_BIT = BIT3;
        static constexpr EventBits_t SCAN_FAIL_BIT = BIT4;
        static constexpr uint32_t    scanReconnect = 256000;// in seconds 
        uint64_t startMills {};
        uint64_t currentMills {};

        std::string ssid = "";
        std::string password = "";

        EventGroupHandle_t events = nullptr;
        std::atomic<bool> connecting{false};
        std::atomic<bool> autoReconnect{false};
        std::atomic<int> retries{0};

        static void onEvent(void* arg, esp_event_base_t base, int32_t id, void* data);
        void handleScanDone(const wifi_event_sta_scan_done_t* info);

    public:
        esp_err_t init();

        // void serchConnected();
        std::string getSSID() const;
        std::string getPassword() const;
        bool testConnection() const;

        bool connect(const std::string& new_ssid, const std::string& new_password);
        bool reconnect();
        // scan networks
        esp_err_t scanNetworks();
        bool isScanDone() const;
        esp_err_t waitForScan(TickType_t timeout);
        const std::vector<wifi_ap_record_t> &getScanResults() const;

};

extern WifiDriver wifi;
