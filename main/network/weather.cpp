#include "weather.hpp"
#include "esp_err.h"
#include "wifi.hpp"
#include "mqtt.hpp"
#include "esp_check.h"
#include "esp_log.h"
#include "device/memory.hpp"

WeatherConnector weather(wifi);

WeatherConnector::WeatherConnector(WifiDriver& driver)
    : wifiDriver(driver) {
}

std::pair<float, float> WeatherConnector::getLocationData()
{
    // just the brige for location from endpoint
    return memory.getLocationData();
}

std::string WeatherConnector::buildURL()
{
    auto location = getLocationData();
    std::string url{};
    url.reserve(512);
    url += apiurl; 
    url += "latitude=" + std::to_string(location.first);
    url += "&longitude=" + std::to_string(location.second);
    url += "&current=temperature_2m,apparent_temperature,relative_humidity_2m,"
           "pressure_msl,precipitation,cloud_cover,weather_code,wind_speed_10m,is_day";
    url += "&daily=weather_code,uv_index_max,precipitation_probability_max,"
           "precipitation_sum,snowfall_sum,temperature_2m_max,temperature_2m_min";
    url += "&forecast_days=1&timezone=auto&timeformat=unixtime&wind_speed_unit=ms";
    return url;
}

esp_http_client_config_t WeatherConnector::createConfig(const char* url)
{
    esp_http_client_config_t config = {};
    config.url = url;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.timeout_ms = timeoutMS;
    config.buffer_size_tx = txBufferSize;
    return config;
}

std::string WeatherConnector::fetchTime()
{
    time_t now = time(nullptr);
    std::lock_guard lock(dataMutex);
    if (now < 1700000000 || !utcOffset) return "--:--";   // no SNTP or weather reply yet
    const time_t local = now + *utcOffset;
    tm t{};
    gmtime_r(&local, &t);
    char text[6];
    strftime(text, sizeof(text), "%H:%M", &t);
    return text;
}

bool WeatherConnector::fetchWeather()
{
    auto url = buildURL();
    ESP_LOGI(TAG, "GET %s", url.c_str());
    auto config = createConfig(url.c_str());
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) return false;
    bool ok = false;
    
    if (esp_http_client_open(client, 0) == ESP_OK)                   
    {
        esp_http_client_fetch_headers(client);                       
        const int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP %d", status);
        if (status == 200)
        {
            int len = esp_http_client_read_response(client, lastData.data(), static_cast<int>(lastData.size() - 1));  
            lastData[len > 0 ? len : 0] = '\0';                        
            ok = len > 0;
        }
        esp_http_client_close(client);
    }
    esp_http_client_cleanup(client);
    return ok;
}


// creating task


void WeatherConnector::getWeather()
{
    while (true)              // task nie może się skończyć
    {
        if (!wifiDriver.testConnection())
        {
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        const auto [lat, lon] = getLocationData();
        if (lat == 0.0f && lon == 0.0f)     // 0, 0 = never set
        {
            ESP_LOGW(TAG, "Location not set, use /setLocation lat long");
            vTaskDelay(pdMS_TO_TICKS(30000));
            continue;
        }
        // we are waiting for mqtt to establish connection
        for (int i = 0; i < 30 && !mqtt.isConnected(); ++i) vTaskDelay(pdMS_TO_TICKS(500));

        if (!fetchWeather())
        {
            ESP_LOGW(TAG, "fetch failed");
            vTaskDelay(pdMS_TO_TICKS(retryIntervalMS));
            continue;
        }
        {
            std::lock_guard lock(dataMutex);
            ESP_LOGI(TAG, "stack left: %u B", unsigned(uxTaskGetStackHighWaterMark(nullptr)));
            if (!parseWeather(lastData.data(), data, &utcOffset)) ESP_LOGW(TAG, "bad JSON");
        }
        ESP_LOGI(TAG, "time: %s", fetchTime().c_str());     // outside the lock: fetchTime() takes it too
        for (const auto& m : data)
            ESP_LOGI(TAG, "%s %s: %.1f %s%s", m.status, m.key, m.value, m.unit, m.valid ? "" : " (brak)");
        vTaskDelay(pdMS_TO_TICKS(fetchIntervalMS));
    }
}

void WeatherConnector::taskWrapper(void* pvParameters) {
    auto* instance = static_cast<WeatherConnector*>(pvParameters);
    instance->getWeather();
}

esp_err_t WeatherConnector::init()
{
    // measured: 3.2 KB used with HTTPS; core 0 together with the rest of the network
    BaseType_t base = xTaskCreatePinnedToCore(taskWrapper, "getWeather", 6144, this, 4, &taskHanlder, 0);
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    return ESP_OK;
}

std::optional<WeatherData> WeatherConnector::getData(uint8_t id)
{
    std::lock_guard lock(dataMutex);
    for (const auto& data : data)
    {
        if (data.id == id) return data;
    }
    return std::nullopt;
}

