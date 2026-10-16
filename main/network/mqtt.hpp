#pragma once
#include "esp_err.h"
#include "mqtt_client.h"
#include <atomic>
#include <string>


class MqttHandler
{
    private:
        std::atomic<bool> connected{false};

        esp_mqtt_client_config_t config{};
        static constexpr const char *TAG = "[MQTT]";
        static void onEvent(void *arg, esp_event_base_t base, int32_t id, void *data);
        std::string handleData(esp_mqtt_event_handle_t event);
        esp_mqtt_client_handle_t client = nullptr;

    public:
        esp_err_t init();
        esp_err_t start();
        bool isConnected();
        esp_err_t mqttPublish(const std::string& data, int qos, bool retain);
        esp_err_t tryReconnect();
};

extern MqttHandler mqtt;
