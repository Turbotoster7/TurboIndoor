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
#include "esp_netif_sntp.h"

static constexpr uint8_t kPanelsx = 1;
static constexpr uint8_t kPanelsy = 1;

extern "C" void app_main(void)
{
    ESP_LOGI("APP", "version %s", esp_app_get_description()->version);
    ESP_ERROR_CHECK(memory.init());
    ESP_ERROR_CHECK(wifi.init());

    // The Wi-Fi driver logs every state change, which breaks the console prompt
    esp_log_level_set("wifi", ESP_LOG_WARN);

    initConsole();

    std::string ssid = memory.getWifiSSID();
    std::string password = memory.getWifiPassword();
    wifi.connect(ssid, password);
    // before the rest: a pending update needs the free RAM
    ESP_ERROR_CHECK_WITHOUT_ABORT(ota.init());
    esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_netif_sntp_init(&sntp));
    display.init(50, kPanelsx, kPanelsy);
    screen.init();      // waits for the layout: a big picture needs ~34 KB, so it goes before the TLS connection
    ESP_ERROR_CHECK_WITHOUT_ABORT(portal.init());
    if (mqtt.init() == ESP_OK)
    {
        mqtt.start();
    }
    ESP_ERROR_CHECK_WITHOUT_ABORT(weather.init());
}
