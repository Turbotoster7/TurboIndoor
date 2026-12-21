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
    wifi.connect(ssid, password);
    if (mqtt.init() == ESP_OK)
    {
        mqtt.start();
    }
    display.init(100, kPanelsx, kPanelsy);
    

    // Hub75Config config{};
    // config.panel_width = 64;
    // config.panel_height = 64;
    // config.shift_driver = Hub75ShiftDriver::FM6126A;
    // config.min_refresh_rate = 10;
    // config.pins.r1 = 0;  config.pins.g1 = 18; config.pins.b1 = 2;
    // config.pins.r2 = 14; config.pins.g2 = 12; config.pins.b2 = 13;
    // config.pins.a = 23;  config.pins.b = 19;  config.pins.c = 5;
    // config.pins.d = 17;  config.pins.e = 32;
    // config.pins.lat = 4; config.pins.oe = 15; config.pins.clk = 16;

    // static Hub75Driver matrix(config);   // static, żeby nie zniknął po wyjściu z app_main
    // matrix.begin();
    // matrix.set_brightness(30);
    // matrix.set_pixel(0, 0, 255, 0, 0);        // lewy górny: czerwony
    // matrix.set_pixel(63, 0, 0, 255, 0);       // prawy górny: zielony
    // matrix.set_pixel(0, 63, 0, 0, 255);       // lewy dolny: niebieski
    // matrix.set_pixel(63, 63, 255, 255, 255);  // prawy dolny: biały

}
