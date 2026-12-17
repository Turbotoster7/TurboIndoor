#include "mqtt.hpp"
#include "broker.hpp"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include <string>
#include <string.h>
#include "esp_system.h"

MqttHandler mqtt;

esp_err_t MqttHandler::init()
{
    ESP_RETURN_ON_FALSE(brokerURL[0] != '\0', ESP_ERR_INVALID_STATE, TAG, "brokerURL is empty, fill it in broker.hpp");

    if (client != nullptr) { ESP_RETURN_ON_ERROR(esp_mqtt_client_destroy(client), TAG, "destroy failed"); }
    config.broker.address.uri = brokerURL;
    config.broker.address.port = port; // used only when brokerURL has no port
    config.credentials.username = brokerUser;
    config.credentials.authentication.password = brokerPass;

    client = esp_mqtt_client_init(&config);
    ESP_RETURN_ON_FALSE(client, ESP_ERR_NO_MEM, TAG, "mqtt init failed");
    ESP_RETURN_ON_ERROR(
        esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, &MqttHandler::onEvent, this),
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


// mqtt methods
std::string MqttHandler::handleData(esp_mqtt_event_handle_t event)
{
    std::string fromTopic(event->topic, event->topic_len);
    std::string payload(event->data, event->data_len);
    ESP_LOGI(TAG, "mqtt command from: %s, payload: %s", fromTopic.c_str(), payload.c_str());
    // handleCommand(topic, payload);
    return payload;
}

void MqttHandler::resetRx(){
    rxLen = 0;
    currentTopic[0] = '\0';
    rxDroping = false;
}

// void MqttHandler::messageComplete(){
//     ESP_LOGI(TAG, "completed %s %u %B , free heap %u B, starts: %.*s",
//     currentTopic, unsigned(rxLen),     
    
    
//     )
// }




esp_err_t MqttHandler::mqttPublish(const std::string& data, int qos, bool retain)
{
    ESP_RETURN_ON_FALSE(connected, ESP_ERR_INVALID_STATE, TAG, "Not connected to broker");
    ESP_RETURN_ON_FALSE(!data.empty(), ESP_ERR_INVALID_ARG, TAG, "empty message");
    int msgId = esp_mqtt_client_publish(client, pubtopic, data.c_str(), data.size(),  qos, retain ? 1 : 0);
    ESP_RETURN_ON_FALSE(msgId >= 0, ESP_FAIL, TAG, "Publish to %s failed", pubtopic);
    return ESP_OK;
}

esp_err_t MqttHandler::tryReconnect()
{
    ESP_RETURN_ON_FALSE(client, ESP_ERR_INVALID_STATE, TAG, "Client not initialized");
    return esp_mqtt_client_reconnect(client);
}


void MqttHandler::onEvent(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    auto *self = static_cast<MqttHandler *>(arg);
    auto event = static_cast<esp_mqtt_event_handle_t>(data);

    switch (static_cast<esp_mqtt_event_id_t>(id)) {
        case MQTT_EVENT_CONNECTED:
        {
            self->connected = true;
            ESP_LOGI(TAG, "connected to broker");
            if (topic[0] != '\0') esp_mqtt_client_subscribe(self->client, topic, 1);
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
            ESP_LOGE(TAG, "mqtt error");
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
            ESP_LOGI(TAG, "opublikowano na topic %s", pubtopic);
            break;
        }
        case MQTT_EVENT_DATA:
        {
            self->handleData(event); // for now only logs what came in
            break;
        }

        default:
            break;




    }

}