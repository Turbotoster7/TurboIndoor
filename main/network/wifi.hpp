#pragma once

#include <atomic>
#include <string>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_wifi_types_generic.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <vector>
#include "esp_timer.h"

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


        std::string ssid = "";
        std::string password = "";
        static constexpr const char* ssidAP = "TurboIndoor";
        // shouldnt be here but its my fun project so yeah have a nice day :>
        static constexpr const char* passAP = "BardzoKochamBasie123";

        EventGroupHandle_t events = nullptr;
        std::atomic<bool> connecting{false};
        std::atomic<bool> autoReconnect{false};
        std::atomic<int> retries{0};

        static void onEvent(void* arg, esp_event_base_t base, int32_t id, void* data);
        void handleScanDone(const wifi_event_sta_scan_done_t* info);
        
        static constexpr uint64_t retryUs{30 * 1000000ULL}; 
        esp_timer_handle_t retryTimer = nullptr;
        static void onRetry(void* arg);

    public:
        esp_err_t init();

        // void serchConnected();
        std::string getSSID() const;
        std::string getPassword() const;
        esp_err_t startAP();
        esp_err_t stopAP();
        int apClients();
        bool testConnection() const;

        bool connect(const std::string& new_ssid, const std::string& new_password);

        // scan networks
        esp_err_t scanNetworks();
        bool isScanDone() const;
        esp_err_t waitForScan(TickType_t timeout);
        const std::vector<wifi_ap_record_t> &getScanResults() const;

};

extern WifiDriver wifi;
