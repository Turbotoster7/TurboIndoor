#include "console.hpp"
#include "../network/wifi.hpp"


using namespace ESP32Console;

Console console;

static void cmdConnectWifi(const char* ssid, const char* password)
{
    wifi.connect(ssid, password);
}

void initConsole()
{
    console.setPrompt("Console> ");
    console.begin(115200);
    console.registerSystemCommands();
    // this is how i should add commands
    // console.registerCommand(ConsoleCommand("led", &led, "Turn the LED on or off"));
}