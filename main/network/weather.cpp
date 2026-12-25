#include "weather.hpp"
#include "esp_err.h"
#include "wifi.hpp"
#include "esp_check.h"
#include "device/memory.hpp"

WeatherConnector::WeatherConnector(WifiDriver& driver)
    : wifiDriver(driver) {
}

std::pair<float, float> WeatherConnector::getLocationData()
{
    // just the brige for location from endpoint
    return memory.getLocationData();
}



// creating task


void WeatherConnector::getWeather()
{
    while (true)              // task nie może się skończyć
    {
        ESP_LOGI(TAG, "tick");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }


}
void WeatherConnector::taskWrapper(void* pvParameters) {
    auto* instance = static_cast<WeatherConnector*>(pvParameters);
    instance->getWeather();
}

esp_err_t WeatherConnector::init()
{
    BaseType_t base = xTaskCreatePinnedToCore(taskWrapper, "getWeather", 10240, this, 5, &taskHanlder, 1 );
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    return ESP_OK;
}
