#include "wifi.hpp"
#include <WiFi.h>
#include "./device/memory.hpp"

const std::string WifiDriver::getSSID()
{
    return ssid;
}

const std::string WifiDriver::getPassword()
{
    return password;
}

const bool WifiDriver::testConnection()
{
    return WiFi.isConnected();
}

void WifiDriver::connect(const std::string& new_ssid, const std::string& new_password)
{
    if (new_ssid.empty() || new_password.empty()) return;
        if (new_ssid == ssid && new_password == password) return;

    ssid = new_ssid;
    password = new_password;
    memory.saveWifi(new_ssid, new_password);
    WiFi.mode(WIFI_STA);

    WiFi.begin(ssid.c_str(), password.c_str());
    WiFi.setAutoReconnect(true);
}