// the async weather download structure, created by: Turbotoster on 12/04/2026
#pragma once
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wifi.hpp"

/**
 * This class may not be used yet. It is intended to provide weather data for
 * the display app, including information such as the UV index from the
 * OpenWeather API.
 */
class WeatherConnector{
    private:
        const char* TAG = "[API]";
        static constexpr const char* apiurl = "";
        static constexpr uint32_t fetchIntervalMS {5*60*1000};
        WifiDriver& wifiDriver;

        explicit WeatherConnector(WifiDriver& driver);
        // Unused for now, but it may be useful later.
        TaskHandle_t taskHanlder = nullptr;

        void getWeather();
        static void taskWrapper(void* pvParameters);

    public:
        esp_err_t init();
};