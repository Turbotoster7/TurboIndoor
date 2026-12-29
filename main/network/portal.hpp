#pragma once
#include "esp_err.h"
#include "esp_timer.h"
#include "wifi.hpp"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "dns_server.h"

class Portal
{
    public:
        explicit Portal(WifiDriver& driver) : wifiDriver(driver) {}
        esp_err_t init();       // raz, przy starcie
        esp_err_t openAP();     // włącz sieć, można wołać wiele razy
        

    private:
        static constexpr const char* TAG = "[PORTAL]";
        static constexpr uint64_t apTimeoutUs{200 * 1000000ULL};   // 500 s
        static constexpr uint64_t recheckUs{30 * 1000000ULL};      // 30 s
        dns_server_handle_t dns = nullptr;

        static esp_err_t notFound_handler(httpd_req_t* req, httpd_err_code_t err);
        static void onTimer(void* arg);
        void tryShutdown();
        std::string getMemoryLayout();
        uint32_t getMaxMemLimit();
        void notifyScreen();
        bool saveLayout(const char* body);
        bool saveLocation(const std::pair<float, float>& locationData);
        bool saveNetwork(const std::string& ssid, const std::string& password);

        httpd_handle_t webserver = NULL;
        httpd_uri_t getMain();
        httpd_uri_t getWifiStatus();
        httpd_uri_t getLayout();
        httpd_uri_t getWifiScan();
        
        httpd_uri_t postLayout();
        httpd_uri_t postLocation();
        httpd_uri_t postWiFisett();


        static esp_err_t postWiFisett_handler(httpd_req_t* req);
        static esp_err_t postLocation_handler(httpd_req_t* req);
        static esp_err_t postLayout_handler(httpd_req_t* req);
        static esp_err_t getMain_handler(httpd_req_t* req);
        static esp_err_t getWifiStatus_handler(httpd_req_t* req);
        static esp_err_t getLayout_handler(httpd_req_t* req);
        static esp_err_t getWifiScan_handler(httpd_req_t* req);

        WifiDriver& wifiDriver;
        esp_timer_handle_t apTimer = nullptr;
        bool start_webserver();


};

extern Portal portal;
