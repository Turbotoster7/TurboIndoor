#include <string>
#include "esp_err.h"
#include "esp_log.h"
#include "./console/console.hpp"
#include "./network/wifi.hpp"
#include "./network/mqtt.hpp"
#include "./network/weather.hpp"
#include "./network/portal.hpp"
#include "./device/memory.hpp"
#include "./display/display.hpp"
#include "./display/parseLayout/layout.hpp"
#include "./display/screen.hpp"
#include "esp_app_desc.h"
#include "./network/ota.hpp"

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
    ESP_LOGI("APP", "version %s", esp_app_get_description()->version);
    ESP_ERROR_CHECK(memory.init());
    ESP_ERROR_CHECK(wifi.init());

    // The Wi-Fi driver logs every state change, which breaks the console prompt
    esp_log_level_set("wifi", ESP_LOG_WARN);

    initConsole();

    std::string ssid = memory.getWifiSSID();
    std::string password = memory.getWifiPassword();
    wifi.connect(ssid, password);
    ESP_ERROR_CHECK_WITHOUT_ABORT(portal.init());
    if (mqtt.init() == ESP_OK)
    {
        mqtt.start();
    }
    display.init(50, kPanelsx, kPanelsy);     // 50 %: the panel runs from a 5 V 3 A supply
    screen.init();
    ESP_ERROR_CHECK_WITHOUT_ABORT(weather.init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(ota.init());
}
