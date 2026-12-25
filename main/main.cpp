#include <string>
#include "esp_err.h"
#include "esp_log.h"
#include "./console/console.hpp"
#include "./network/wifi.hpp"
#include "./network/mqtt.hpp"
#include "./device/memory.hpp"
#include "./display/display.hpp"
#include "./display/parseLayout/layout.hpp"

#if __has_include("turbo_helper.h")
#include "turbo_helper.h"
#define TURBOINDOOR_HAS_HELPER 1
#endif

static constexpr uint8_t kPanelsx = 1;
static constexpr uint8_t kPanelsy = 1;

extern "C" void app_main(void)
{
#if TURBOINDOOR_HAS_HELPER
    // Telemetry lines for TurboESP32Helper on the console. Not fatal: the frame works without it.
    ESP_ERROR_CHECK_WITHOUT_ABORT(turbo_helper_start());
#endif
    ESP_ERROR_CHECK(memory.init());
    ESP_ERROR_CHECK(wifi.init());

    // The Wi-Fi driver logs every state change, which breaks the console prompt
    esp_log_level_set("wifi", ESP_LOG_WARN);

    initConsole();

    std::string ssid = memory.getWifiSSID();
    std::string password = memory.getWifiPassword();
    // Before wifi.connect(): MQTT starts by itself when Wi-Fi gets an IP address
    ESP_ERROR_CHECK_WITHOUT_ABORT(mqtt.init());
    display.init(100, kPanelsx, kPanelsy);

    // panel test, remove later
    const Color colors[] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
    for (const Color& color : colors)
    {
        display.clearScreen(color);
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    display.clearScreen();

    wifi.connect(ssid, password);

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(30 * 1000));
        wifi.reconnect();
    }
    
}
