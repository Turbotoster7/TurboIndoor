#include "portal.hpp"
#include "esp_check.h"
#include "esp_log.h"

Portal portal(wifi);

esp_err_t Portal::init()
{
    esp_timer_create_args_t args = {};
    args.callback = &Portal::onTimer;
    args.arg = this;
    args.name = "ap_timeout";
    ESP_RETURN_ON_ERROR(esp_timer_create(&args, &apTimer), TAG, "timer create failed");
    return openAP();
}

esp_err_t Portal::openAP()
{
    ESP_RETURN_ON_ERROR(wifiDriver.startAP(), TAG, "AP start failed");
    esp_timer_stop(apTimer);                              // gdy już tykał, licz od nowa
    return esp_timer_start_once(apTimer, apTimeoutUs);
}

void Portal::onTimer(void* arg)
{
    static_cast<Portal*>(arg)->tryShutdown();
}

void Portal::tryShutdown()
{
    if (wifiDriver.apClients() > 0 || !wifiDriver.testConnection())
    {
        esp_timer_start_once(apTimer, recheckUs);         // jeszcze potrzebny, sprawdź za 30 s
        return;
    }
    wifiDriver.stopAP();
}