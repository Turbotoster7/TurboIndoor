// the async weather download structure, created by: Turbotoster on 12/04/2026
#pragma once
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wifi.hpp"
#include "layout_parser.hpp"
#include <utility>
#include <esp_http_client.h>

/**
 * This class may not be used yet. It is intended to provide weather data for
 * the display app, including information such as the UV index from the
 * OpenWeather API.
 */
class WeatherConnector{
    public:
        explicit WeatherConnector(WifiDriver& driver);
        esp_err_t init();       // starts the task

    private:
        // --- settings ---
        const char* TAG = "[API]";
        static constexpr const char* apiurl = "";
        static constexpr uint32_t fetchIntervalMS {5*60*1000};

        // --- task ---
        static void taskWrapper(void* pvParameters);    // FreeRTOS starts here, calls getWeather()
        void getWeather();                              // the task's loop, never returns

        // --- weather logic ---
        std::pair<float, float> getLocationData();

        // --- data ---
        WifiDriver& wifiDriver;
        // Unused for now, but it may be useful later.
        TaskHandle_t taskHanlder = nullptr;
};
