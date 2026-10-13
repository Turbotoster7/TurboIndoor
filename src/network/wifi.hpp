#pragma once

#include <string>

class WifiDriver
{
    private:
        std::string ssid = "";
        std::string password = "";


    public:
        // void serchConnected();
        const std::string getSSID();
        const std::string  getPassword();
        const bool testConnection();

        void connect(const std::string& new_ssid, const std::string& new_password);

};

extern WifiDriver wifi;