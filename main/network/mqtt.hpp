#pragma once
#include "esp_err.h"
#include "mqtt_client.h"
#include <atomic>
#include <string>


class MqttHandler
{
    private:
        // global for every topic that might be used
        static constexpr size_t kTopicSize {64};
        char currentTopic[kTopicSize];

        // Logger setup
        std::atomic<bool> connected{false};
        esp_mqtt_client_config_t config{};
        static constexpr const char *TAG = "[MQTT]";
        static void onEvent(void *arg, esp_event_base_t base, int32_t id, void *data);

        /** Wi-Fi got an IP address: the first time this starts the client */
        static void onGotIp(void* arg, esp_event_base_t base, int32_t id, void* data);
        bool started = false;
        
        /** making the message from the parts MQTT_EVNT_DATA */
        static constexpr size_t kMaxMessageSize = 20 * 1024;
        char rxBuffer[kMaxMessageSize] = {};
        size_t rxLen {0};
        bool rxDropping = false;     // true = current message rejected, skip the rest of its chunks

        // mqtt methods
        void handleData(esp_mqtt_event_handle_t event);
        void messageComplete();
        void resetRx();

        esp_mqtt_client_handle_t client = nullptr;

    public:
        esp_err_t init();
        esp_err_t start();
        bool isConnected();
        esp_err_t mqttPublish(const std::string& data, int qos, bool retain);
        esp_err_t tryReconnect();
};

extern MqttHandler mqtt;
