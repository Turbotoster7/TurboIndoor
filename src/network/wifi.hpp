#pragma once

#include <string>

class WifiDriver
{
    private:
        std::string ssid = "";
        std::string password = "";


    public:
        // void serchConnected();
        std::string getSSID() const;
        std::string getPassword() const;
        bool testConnection() const;

        bool connect(const std::string& new_ssid, const std::string& new_password);
        // soon std::vector<std::string> wifiScan();

};

extern WifiDriver wifi;
