#include "console.hpp"
#include "../network/wifi.hpp"
#include "../device/memory.hpp"
#include <cstdio>
#include "esp_err.h"
#include "esp_wifi.h"
#include "../network/mqtt.hpp"
#include "../network/broker.hpp"


static int cmdConnectWifi(int argc, char** argv)
{
    if (argc < 2 || argc > 3)
    {
        printf("Usage: /wifi-connect <ssid> [password]\n");
        return 1;
    }

    const char* ssid = argv[1];
    const char* password = argc == 3 ? argv[2] : "";

    printf("Connecting to %s...\n", ssid);
    if (!wifi.connect(ssid, password))
    {
        printf("Connection failed\n");
        return 1;
    }

    memory.saveWifi(ssid, password);
    printf("Connected, credentials saved\n");
    return 0;
}

static int cmdWifiStatus(int argc, char** argv)
{
    printf("Status Wi-Fi: ");

    if (wifi.testConnection()) {
        printf("POŁĄCZONO\n");
    } else {
        printf("ROZŁĄCZONO\n");
    }

    auto ssid = wifi.getSSID();
    auto password = wifi.getPassword();
    printf("Zapisane SSID: %s\n", ssid.c_str());
    printf("Zapisane haslo: %s\n", password.c_str());
    return 0;
}

static const char* authModeToString(wifi_auth_mode_t mode)
{
    switch (mode)
    {
        case WIFI_AUTH_OPEN:          return "OPEN";
        case WIFI_AUTH_WEP:           return "WEP";
        case WIFI_AUTH_WPA_PSK:       return "WPA";
        case WIFI_AUTH_WPA2_PSK:      return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK:  return "WPA/WPA2";
        case WIFI_AUTH_ENTERPRISE:    return "WPA2-Enterprise";
        case WIFI_AUTH_WPA3_PSK:      return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
        default:                      return "Other";
    }
}

static int cmdSearchNetworks(int argc, char** argv)
{
    printf("Scanning...\n");

    esp_err_t err = wifi.scanNetworks();
    if (err == ESP_OK)
    {
        err = wifi.waitForScan(pdMS_TO_TICKS(10000));
    }
    if (err == ESP_ERR_WIFI_STATE)
    {
        printf("Wi-Fi is busy connecting, try again in a moment\n");
        return 1;
    }
    if (err != ESP_OK)
    {
        printf("Scan failed: %s\n", esp_err_to_name(err));
        return 1;
    }

    const auto& networks = wifi.getScanResults();
    if (networks.empty())
    {
        printf("No networks found\n");
        return 0;
    }

    printf("%-32s  %5s  %3s  %s\n", "SSID", "RSSI", "CH", "AUTH");
    for (const auto& ap : networks)
    {
        printf("%-32s  %5d  %3u  %s\n", reinterpret_cast<const char*>(ap.ssid), ap.rssi, ap.primary, authModeToString(ap.authmode));
    }
    return 0;
}

static int cmdMqttStatus(int argc, char** argv)
{
    if (mqtt.isConnected()) printf("MQTT connected: %s, topic %s\n", brokerURL, topic);
    else printf("MQTT not connected\n");
    return 0;
}

static int cmdMqttReconnect(int argc, char** argv)
{
    esp_err_t err = mqtt.tryReconnect();
    if (err == ESP_OK)
    {
        printf("Reconnect requested, watch the log for 'connected to broker'\n");
        return 0;
    }
    if (err == ESP_FAIL)
    {
        printf("Client is not waiting for reconnect (already connected or not started)\n");
        return 1;
    }
    printf("Reconnect failed: %s\n", esp_err_to_name(err));
    return 1;
}


void registerCommand(const char* name, esp_console_cmd_func_t func, const char* help, const char* hint, void* argtable)
{
    esp_console_cmd_t cmd = {};
    cmd.command = name;
    cmd.help = help;
    cmd.hint = hint;
    cmd.func = func;
    cmd.argtable = argtable;
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd));
}

void initConsole()
{
    esp_console_repl_t* repl = nullptr;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "Console>";
    repl_config.task_stack_size = 6144; // commands run in this task (ping, getaddrinfo, Wi-Fi calls)

#if defined(CONFIG_ESP_CONSOLE_UART_DEFAULT) || defined(CONFIG_ESP_CONSOLE_UART_CUSTOM)
    esp_console_dev_uart_config_t hw_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_uart(&hw_config, &repl_config, &repl));
#elif defined(CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG)
    esp_console_dev_usb_serial_jtag_config_t hw_config = ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_serial_jtag(&hw_config, &repl_config, &repl));
#elif defined(CONFIG_ESP_CONSOLE_USB_CDC)
    esp_console_dev_usb_cdc_config_t hw_config = ESP_CONSOLE_DEV_CDC_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_usb_cdc(&hw_config, &repl_config, &repl));
#else
#error "Unsupported console type"
#endif

    // "help" is registered by the REPL itself
    registerSystemCommands();
    registerNetworkCommands();
    // my network
    registerCommand("/wifi-connect", &cmdConnectWifi, "Connect to WiFi network and save credentials", "<ssid> [password]");
    registerCommand("/wifi-status", &cmdWifiStatus, "Checks the wifi status");
    registerCommand("/wifi-scan", &cmdSearchNetworks, "Scans for nearby WiFi networks");
    // mqtt
    registerCommand("/mqtt-status", &cmdMqttStatus, "checks the status of the mqtt connection.");
    registerCommand("/mqtt-reconnect", &cmdMqttReconnect, "Force mqtt to reconnect" );

    ESP_ERROR_CHECK(esp_console_start_repl(repl));
}
