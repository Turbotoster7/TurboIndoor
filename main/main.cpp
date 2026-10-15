#include <string>
#include "esp_err.h"
#include "esp_log.h"
#include "./console/console.hpp"
#include "./network/wifi.hpp"
#include "./network/mqtt.hpp"
#include "./device/memory.hpp"

extern "C" void app_main(void)
{
    ESP_ERROR_CHECK(memory.init());
    ESP_ERROR_CHECK(wifi.init());

    // The Wi-Fi driver logs every state change, which breaks the console prompt
    esp_log_level_set("wifi", ESP_LOG_WARN);

    initConsole();

    std::string ssid = memory.getWifiSSID();
    std::string password = memory.getWifiPassword();
    wifi.connect(ssid, password);
    if (mqtt.init() == ESP_OK)
    {
        mqtt.start();
    }
}
