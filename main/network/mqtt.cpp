#include "mqtt.hpp"
#include "broker.hpp"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include <string>
#include <string.h>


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

bool MqttHandler::isConnected() { return connected;}

std::string MqttHandler::handleData(const esp_mqtt_event_handle_t& event)
{
    ESP_RETURN_VOID_ON_FALSE(event->event_id == MQTT_EVENT_DATA, TAG, "wrong handler format");
    esp_err_t MqttHandler::handleData(esp_mqtt_event_handle_t event);

    std::string topic(event->topic, event->topic_len);
    std::string payload(event->data, event->data_len);
    ESP_LOGI(TAG, "mqtt command from: %s, payload: %s", topic.c_str(), payload.c_str());
    // handleCommand(topic, payload);
    return payload;
}

esp_err_t MqttHandler::mqttPublish(const std::string& data, int qos, bool retain)
{
    ESP_RETURN_ON_FALSE(connected, ESP_ERR_INVALID_STATE, TAG, "Not connected to broker");
    ESP_RETURN_ON_FALSE(data != nullptr, , TAG, "empty message");
    int msgid = esp_mqtt_client_publish(client, topic, data, data.size(),  qos, retain ? 1 : 0);
    ESP_RETURN_ON_FALSE(msgId >= 0, ESP_FAIL, TAG, "Publish to %s failed", topic);
    return ESP_OK;
}


void MqttHandler::onEvent(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    auto *self = static_cast<MqttHandler *>(arg);
    auto *event = static_cast<esp_mqtt_event_handle_t>(data);

    switch (static_cast<esp_mqtt_event_id_t>(id)) {
        case MQTT_EVENT_CONNECTED:
        {
            self->connected = true;
            ELS_LOGI(TAG, "connected to broker");
            esp_mqtt_client_subscribe(self->client, topic, 1);
            // you can add here your own topics
            break;
        }
        case MQTT_EVENT_SUBSCRIBED:
        {
            ESP_LOGI(TAG, "Subscription was succesful");
            break;
        }
        case MQTT_EVENT_ERROR:
        {
            ESP_LOGI(TAG, "mqtt error");
            break;
        }
        case MQTT_EVENT_DISCONNECTED:
        {
            self->connected = false;
            ESP_LOGI(TAG, "mqtt disconnected");
            break;
        }
        case MQTT_EVENT_PUBLISHED:
        {
            ESP_LOGI(TAG, "opublikowano na topic %s", topic);
            break;
        }
        case MQTT_EVENT_DATA:
        {
            // self->handleData(event);
            break;
        }

        default:
            break;




    }

}