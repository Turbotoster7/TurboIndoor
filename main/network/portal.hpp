#pragma once
#include "esp_err.h"
#include "esp_timer.h"
#include "wifi.hpp"

class Portal
{
    public:
        explicit Portal(WifiDriver& driver) : wifiDriver(driver) {}
        esp_err_t init();       // raz, przy starcie
        esp_err_t openAP();     // włącz sieć, można wołać wiele razy

    private:
        static constexpr const char* TAG = "[PORTAL]";
        static constexpr uint64_t apTimeoutUs{500 * 1000000ULL};   // 500 s
        static constexpr uint64_t recheckUs{30 * 1000000ULL};      // 30 s

        static void onTimer(void* arg);
        void tryShutdown();

        WifiDriver& wifiDriver;
        esp_timer_handle_t apTimer = nullptr;
};

extern Portal portal;
