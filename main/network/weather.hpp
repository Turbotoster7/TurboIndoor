// the async weather download structure, created by: Turbotoster on 12/04/2026
#pragma once
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "wifi.hpp"
#include "layout_parser.hpp"
#include <utility>
#include <esp_http_client.h>
#include "esp_crt_bundle.h"
#include <mutex>
#include <ctime>
 #include <optional>
/**
 * This class may not be used yet. It is intended to provide weather data for
 * the display app, including information such as the UV index from the
 * OpenWeather API.
 */
class WeatherConnector{
    public:
        explicit WeatherConnector(WifiDriver& driver);
        std::optional<WeatherData>  getData(uint8_t id);
        esp_err_t init();       // starts the task
        std::string fetchTime();

    private:
        std::mutex dataMutex;
        // --- settings ---
        const char* TAG = "[API]";
        static constexpr const char* apiurl = "https://api.open-meteo.com/v1/forecast?";
        static constexpr uint32_t fetchIntervalMS {20*60*1000};
        static constexpr uint32_t retryIntervalMS {60*1000};    // after a failed fetch
        static constexpr int timeoutMS {10000};
        static constexpr int txBufferSize {1024};               // the URL is longer than half of the default 512
        static constexpr int rxBufferSize {2048};
        std::string buildURL();

        // data from fetch
        std::array<char, rxBufferSize> lastData{};
        std::array<WeatherData, 16> data{{
            {"temperature_2m",                "C", 0, "current", 0},
            {"relative_humidity_2m",          "%", 0, "current", 1},
            {"weather_code",                  "",  0, "current", 2},
            {"is_day",                        "",  0, "current", 3},
            {"weather_code",                  "",  0, "daily",   4},   // todaus
            {"precipitation_probability_max", "%", 0, "daily",   5},
            {"uv_index_max",                  "",  0, "daily",   6},
            {"apparent_temperature",          "C", 0, "current", 7},
            {"pressure_msl",                  "hPa", 0, "current", 8},
            {"wind_speed_10m",                "m/s", 0, "current", 9},
            {"cloud_cover",                   "%", 0, "current", 10},
            {"precipitation",                 "mm", 1, "current", 11},
            {"temperature_2m_max",            "C", 0, "daily",   12},
            {"temperature_2m_min",            "C", 0, "daily",   13},
            {"precipitation_sum",             "mm", 1, "daily",   14},
            {"snowfall_sum",                  "cm", 1, "daily",   15},
        }};

        // --- task ---
        static void taskWrapper(void* pvParameters);    // FreeRTOS starts here, calls getWeather()
        void getWeather();                              // the task's loop, never returns

        // --- weather logic ---
        std::pair<float, float> getLocationData();
        esp_http_client_config_t createConfig(const char* url);
        bool fetchWeather();
        
        std::optional<int> utcOffset;
                // --- data ---
        WifiDriver& wifiDriver;
        // Unused for now, but it may be useful later.
        TaskHandle_t taskHanlder = nullptr;
};

extern WeatherConnector weather;
