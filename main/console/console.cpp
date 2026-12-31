#include "console.hpp"
#include "../network/wifi.hpp"
#include "../device/memory.hpp"
#include <cstdio>
#include <string>
#include "esp_err.h"
#include "esp_wifi.h"
#include "linenoise/linenoise.h"
#include "../network/mqtt.hpp"
#include "../network/broker.hpp"
#include "../network/ota.hpp"
#include <map>
#include <mutex>


static std::map<std::string, CommandFunc> s_remoteCommands;
// One command at a time: the console and MQTT tasks share the static argtables
static std::mutex s_commandMutex;

static int runFromConsole(void* context, int argc, char** argv)
{
    CommandFunc func = *static_cast<CommandFunc*>(context);
    std::string reply;
    std::lock_guard<std::mutex> lock(s_commandMutex);
    int ret = func(argc, argv, reply);
    if (!reply.empty()) printf("%s\n", reply.c_str());
    return ret;
}

int runRemoteCommand(const std::string& line, std::string& reply){
    auto lineStrip = line;
    char* argv[8] = {};
    auto argc = esp_console_split_argv(lineStrip.data(), argv, sizeof(argv) / sizeof(argv[0]));
    if (argc == 0) return 1;
    auto it = s_remoteCommands.find(argv[0]);
    if(it == s_remoteCommands.end()) {
        reply = "Incorrect command";
        return 1;
    }
    std::lock_guard<std::mutex> lock(s_commandMutex);
    return it->second(argc, argv, reply);
}


static int cmdConnectWifi(int argc, char** argv, std::string& reply)
{
    if (argc < 2 || argc > 3)
    {
        reply = "Usage: /wifi-connect <ssid> [password]\n";
        printf("[commands] %s \n", reply.c_str());
        return 1;
    }

    const char* ssid = argv[1];
    const char* password = argc == 3 ? argv[2] : "";

    printf("Connecting to %s...\n", ssid);
    if (!wifi.connect(ssid, password))
    {
        reply = "Connection failed\n";
        return 1;
    }

    memory.saveWifi(ssid, password);
    reply = "Connected, credentials saved\n";
    ;
    return 0;
}

static int cmdWifiStatus(int argc, char** argv, std::string& reply)
{
    printf("Status Wi-Fi: ");

    if (wifi.testConnection()) {
        reply = "CONNECTED \n";
        ;

    } else {
        reply = "DISCONNECTED \n";

    }

    auto ssid = wifi.getSSID();
    reply += "SSID:" + ssid;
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

static int cmdSearchNetworks(int argc, char** argv, std::string& reply)
{
    printf("Scanning...\n");

    esp_err_t err = wifi.scanNetworks();
    if (err == ESP_OK)
    {
        err = wifi.waitForScan(pdMS_TO_TICKS(10000));
    }
    if (err == ESP_ERR_WIFI_STATE)
    {
        // remote command never here
        reply = "Wi-Fi is busy connecting, try again in a moment\n";
        return 1;
    }
    if (err != ESP_OK)
    {
        reply = "Scan failed: " + std::string(esp_err_to_name(err));

        return 1;
    }

    const auto& networks = wifi.getScanResults();
    if (networks.empty())
    {
        reply = "No networks found\n";
        return 0;
    }
    appendf(reply, "%-32s  %5s  %3s  %s\n", "SSID", "RSSI", "CH", "AUTH");
    for (const auto& ap : networks)
    {
        appendf(reply, "%-32s  %5d  %3u  %s\n", reinterpret_cast<const char*>(ap.ssid), ap.rssi, ap.primary, authModeToString(ap.authmode));
    }
    return 0;
}

static int cmdMqttStatus(int argc, char** argv, std::string& reply)
{
    if (mqtt.isConnected()){  reply = "MQTT connected: " + std::string(brokerURL) +
                            " on topic: " + std::string(pubtopic) + " subs: " + topic;
                        }


    else { reply = "MQTT not connected";}
    return 0;
}

static int cmdMqttReconnect(int argc, char** argv, std::string& reply)
{
    esp_err_t err = mqtt.tryReconnect();
    if (err == ESP_OK)
    {

        reply = "Reconnect requested, watch the log for 'connected to broker";
        return 0;
    }
    if (err == ESP_FAIL)
    {
        reply = "Client is not waiting for reconnect (already connected or not started)\n";
        return 1;
    }
    reply = "Reconnect failed: " + std::string(esp_err_to_name(err));
    return 1;
}

static int cmdUpdate(int argc, char** argv, std::string& reply)
{
    if (!ota.checkNow())
    {
        reply = "Updates are off, see the [UPDATE] error in the log";
        return 1;
    }
    reply = "Checking for a new version";
    return 0;
}

void registerCommand(const char* name, CommandFunc func, const char* help, const char* hint, void* argtable)
{
    CommandFunc& stored = s_remoteCommands[name];
    stored = func;

    esp_console_cmd_t cmd = {};
    cmd.command = name;
    cmd.help = help;
    cmd.hint = hint;
    cmd.func_w_context = &runFromConsole;
    cmd.context = &stored;
    cmd.argtable = argtable;
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd));
}

void initConsole()
{
    esp_console_repl_t* repl = nullptr;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "Console>";
    repl_config.task_core_id = 0;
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
    registerCommand("/update", &cmdUpdate, "Checks for a new firmware now and installs it");

    linenoiseSetDumbMode(1);
    ESP_ERROR_CHECK(esp_console_start_repl(repl));
}
