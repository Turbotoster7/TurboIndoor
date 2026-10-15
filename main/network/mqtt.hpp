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
        esp_mqtt_client_handle_t client = nullptr;
        // void onEvent(void *arg, esp_event_base_t base, int32_t id, void *data);

    public:
        esp_err_t init();
        esp_err_t start();
        bool isConnected();
        std::string handleData(const esp_mqtt_event_handle_t& event);
        esp_err_t mqttPublish(const std::string& data, int qos, bool retain);
        void onEvent(void *arg, esp_event_base_t base, int32_t id, void *data);
};

extern MqttHandler mqtt;