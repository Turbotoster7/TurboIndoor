// the async weather download structure, created by: Turbotoster on 12/04/2026
#pragma once
#include "esp_err.h"


/**
 * This class may not be used yet. It is intended to provide weather data for
 * the display app, including information such as the UV index from the
 * OpenWeather API.
 */

class WeatherConnector{
    private:
        const char* TAG = "[API]";


    public:
        esp_err_t init();
};