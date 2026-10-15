#include "mqtt.hpp"
#include "broker.hpp"
#include "esp_check.h"
#include "esp_err.h"
#include "mqtt_client.h"


void MqttHandler::init()
{
    if (client != nullptr) { ESP_RETURN_ON_ERROR(esp_mqtt_client_stop(client), TAG, "stop failed"); }
    config.broker.address.uri = brokerURL;
    config.credentials.username = brokerUser;
    config.credentials.authentication.password = brokerPass;

    client = esp_mqtt_client_init(&config);
    ESP_RETURN_ON_FALSE(config, ESP_ERR_NO_MEM, TAG, "mqtt init failed");
    ESP_RETURN_ON_ERROR(
        esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, &MqttDriver::onEvent, this),
        TAG, "Registering MQTT event handler failed");
    return ESP_OK;
}

esp_err_t MqttHandler::start()
{
    ESP_RETURN_ON_FALSE(client, ESP_ERR_INVALID_STATE, TAG, "Client not initialized, call init() first");
    ESP_RETURN_ON_ERROR(esp_mqtt_client_start(client), TAG, "esp_mqtt_client_start failed");
    return ESP_OK;
}

// bool MqttHandler::isConnected() { return connected;}







// void MqttHandler::onEvent(void *arg, esp_event_base_t base, int32_t id, void *data)
// {
//     auto *self = static_cast<MqttHandler *>(arg);
//     auto *event = static_cast<esp_mqtt_event_handle_t>(data);

//     switch (static_cast<esp_mqtt_event_id_t>(id)) {
//         case MQTT_EVENT_CONNECTED:
//         {
//             ELS_LOGI(TAG, "connected to broker");
//         }

//     }

// }