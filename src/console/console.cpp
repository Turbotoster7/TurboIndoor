#include "console.hpp"
#include "../network/wifi.hpp"
#include "../device/memory.hpp"
#include "ESP32Console/Console.h"
#include <cstdio>


using namespace ESP32Console;

Console console;

static int cmdConnectWifi(int argc, char** argv)
{
    if (argc < 2 || argc > 3)
    {
        printf("Usage: wifi <ssid> [password]\n");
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

static void cmdWifiStatus(int argc, char** argv)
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
}

// static void cmdSearchNetworks(int argc, const char** argv)
// {

// }

void initConsole()
{
    console.setPrompt("Console> ");
    console.begin(115200);
    console.registerSystemCommands();
    console.registerNetworkCommands();
    console.registerCommand(ConsoleCommand("/wifi-connect", &cmdConnectWifi, "Connect to WiFi network and save credentials", "<ssid> [password]"));
    // console.registerCommand(ConsoleCommand("/wifi-status", &cmdWifiStatus, "Checks the wifi status"));
}
