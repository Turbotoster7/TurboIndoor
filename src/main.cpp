#include <Arduino.h>
#include "./console/console.hpp"
#include "./network/wifi.hpp"

void setup() {
    Serial.begin(115200);
    Serial.println("Uruchamianie programu na ESP32...");
    initConsole();

}

void loop() {

}