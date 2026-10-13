#include "memory.hpp"
#include <string>

MemoryDriver memory;

void MemoryDriver::saveWifi(const std::string& ssid, const std::string& password)
{
    preferences.begin(wifipref, false);
    preferences.putString("ssid", ssid.c_str());
    preferences.putString("password", password.c_str());
    preferences.end();
}

std::string MemoryDriver::getWifiSSID()
{
    preferences.begin(wifipref, true);
    String arduino_ssid = preferences.getString("ssid", "");
    preferences.end();
    return std::string(arduino_ssid.c_str());
}

std::string MemoryDriver::getWifiPassword()
{
    preferences.begin(wifipref, true);
    String arduino_pass = preferences.getString("password", "");
    preferences.end();
    return std::string(arduino_pass.c_str());
}