#include <Arduino.h>
#include <string>
#include "./console/console.hpp"
#include "./network/wifi.hpp"
#include "./device/memory.hpp"

void setup() {
    initConsole();
    std::string ssid = memory.getWifiSSID();
    std::string password = memory.getWifiPassword();
    wifi.connect(ssid, password);

}

void loop() {

}