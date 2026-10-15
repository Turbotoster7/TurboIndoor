#include "mqtt_client.h"
#include <atomic>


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
        // void onEvent(void *arg, esp_event_base_t base, int32_t id, void *data);
};

extern MqttHandler mqtt;