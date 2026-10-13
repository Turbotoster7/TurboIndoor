#include "wifi.hpp"
#include <WiFi.h>

WifiDriver wifi;

std::string WifiDriver::getSSID() const
{
    return ssid;
}

std::string WifiDriver::getPassword() const
{
    return password;
}

bool WifiDriver::testConnection() const
{
    return WiFi.isConnected();
}

bool WifiDriver::connect(const std::string& new_ssid, const std::string& new_password)
{
    if (new_ssid.empty()) return false;

    ssid = new_ssid;
    password = new_password;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), password.c_str());

    return WiFi.waitForConnectResult(10000) == WL_CONNECTED;
}
