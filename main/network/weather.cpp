#include "weather.hpp"
#include "esp_err.h"
#include "wifi.hpp"
#include "esp_check.h"

// WeatherConnector::WeatherConnector(WifiDriver& driver)
//     : wifiDriver(driver) {
// }

// void WeatherConnector::taskWrapper(void* pvParameters) {
//     auto* instance = static_cast<WeatherConnector*>(pvParameters);
//     instance->getWeather();
// }

// void WeatherConnector::getWeather(){}

// esp_err_t WeatherConnector::init(){
//     ESP_RETURN_ON_FALSE(wifi.testConnection(), ESP_ERR_INVALID_RESPONSE, TAG,"wifi not connected!");
//     xTaskCreatePinnedToCore(taskWrapper, "getWeather", 10240, this, 5, &taskHanlder, 1);
//     return ESP_OK;
// }


// should be used when collecting everything
