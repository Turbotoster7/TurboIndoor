#include "mqtt.hpp"
#include "broker.hpp"
#include "wifi.hpp"
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_err.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include <string>
#include <string.h>
#include "esp_system.h"
#include "display/screen.hpp"
#include "device/memory.hpp"
#include "console/console.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "layout_parser.hpp"

MqttHandler mqtt(wifi);

// The queue copies raw bytes, so a plain char array and not std::string
struct RemoteCmd { char line[128]; };
static QueueHandle_t s_cmdQueue = nullptr;

// Runs the commands from turboindoor/cmd, so a slow one (/ping, /wifi-scan) does not block the MQTT task
static void commandTask(void*)
{
    RemoteCmd cmd;
    while (true)
    {
        if (xQueueReceive(s_cmdQueue, &cmd, portMAX_DELAY) != pdTRUE) continue;
        std::string reply;
        runRemoteCommand(cmd.line, reply);
        if (!reply.empty()) mqtt.mqttPublish(reply, 1, false);
    }
}

esp_err_t MqttHandler::init()
{
    ESP_RETURN_ON_FALSE(brokerURL[0] != '\0', ESP_ERR_INVALID_STATE, TAG, "brokerURL is empty, fill it in broker.hpp");

    if (client != nullptr) { ESP_RETURN_ON_ERROR(esp_mqtt_client_destroy(client), TAG, "destroy failed"); }
    config.broker.address.uri = brokerURL;
    config.broker.address.port = port; // used only when brokerURL has no port
    config.broker.verification.crt_bundle_attach = esp_crt_bundle_attach; // for mqtts://: checks the broker's certificate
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
    if (s_cmdQueue == nullptr) // only once, also when start() is called again
    {
        s_cmdQueue = xQueueCreate(4, sizeof(RemoteCmd));
        ESP_RETURN_ON_FALSE(s_cmdQueue, ESP_ERR_NO_MEM, TAG, "command queue not created");
        if (xTaskCreatePinnedToCore(&commandTask, "remote_cmd", 6144, nullptr, 3, nullptr, 0) != pdPASS)
        {
            vQueueDelete(s_cmdQueue);
            s_cmdQueue = nullptr;
            ESP_LOGE(TAG, "command task not created");
            return ESP_ERR_NO_MEM;
        }
    }
    ESP_RETURN_ON_ERROR(esp_mqtt_client_start(client), TAG, "esp_mqtt_client_start failed");
    return ESP_OK;
}

bool MqttHandler::isConnected() { return connected;}


// mqtt methods

// A message bigger than the client buffer (1 KB) arrives as several MQTT_EVENT_DATA events.
// This glues them back together in rxBuffer; messageComplete() runs once the whole message is in.
void MqttHandler::handleData(esp_mqtt_event_handle_t event)
{
    const size_t offset = event->current_data_offset;
    const size_t len    = event->data_len;
    const size_t total  = event->total_data_len;

    // STEP 0 (diagnostics): shows how a message is split; remove it or change it to ESP_LOGD later
    ESP_LOGI(TAG, "chunk: topic_len=%d offset=%d len=%d total=%d",
             event->topic_len, event->current_data_offset, event->data_len, event->total_data_len);

    // 1. offset 0 = new message (only this chunk carries the topic)
    if (offset == 0)
    {
        resetRx();
        // %.*s copies a topic without \0, snprintf truncates it to the array and always adds \0
        snprintf(currentTopic, sizeof(currentTopic), "%.*s", event->topic_len, event->topic);
        if (event->retain && std::string_view(currentTopic) == "turboindoor/cmd")
        {
            ESP_LOGW(TAG, "retained command, dropping");
            rxDropping = true;
            return;
        }
        if (total == 0 || total > kMaxMessageSize)
        {
            ESP_LOGW(TAG, "%s: message %u B > buffer %u B, dropping",
                     currentTopic, unsigned(total), unsigned(kMaxMessageSize));
            rxDropping = true;
            return;
        }
        if (!enoughRam(total + 1))      // resize() would restart the board
        {
            ESP_LOGE(TAG, "%s: not enough RAM for %u B, dropping", currentTopic, unsigned(total));
            rxDropping = true;
            return;
        }
        rxBuffer.resize(total);
    }

    // 2. the rest of a rejected message
    if (rxDropping) return;

    // 3. a chunk must start where the previous one ended,
    //    and memcpy must never write past rxBuffer, even if the broker sends nonsense
    if (offset != rxLen || rxLen + len > rxBuffer.size())
    {
        ESP_LOGW(TAG, "bad chunk (offset %u, len %u, have %u), dropping",
                 unsigned(offset), unsigned(len), unsigned(rxLen));
        resetRx();
        rxDropping = true;
        return;
    }

    // 4. append
    memcpy(rxBuffer.data() + rxLen, event->data, len);
    rxLen += len;

    // 5. complete?
    if (rxLen == total)
    {
        messageComplete();
        resetRx();
    }
}

void MqttHandler::resetRx(){
    rxLen = 0;              // the buffer itself needs no clearing: rxLen says what is valid in it
    currentTopic[0] = '\0';
    rxDropping = false;
    std::string().swap(rxBuffer);   // gives the RAM back
}

void MqttHandler::messageComplete(){
    // rxBuffer has no \0: print it with %.*s and a length, never with %s
    ESP_LOGI(TAG, "complete: %s, %u B, free heap %u B, starts: %.*s",
             currentTopic, unsigned(rxLen), unsigned(esp_get_free_heap_size()),
             int(rxLen < 40 ? rxLen : 40), rxBuffer.c_str());
    // STEP 2: notify the display task here
    if (std::string_view(currentTopic) == "turboindoor/layout")
    {   
        if (memory.saveLayoutFS(rxBuffer))
        {
            std::string().swap(rxBuffer);  // oddaj RAM, zanim ekran zacznie czytać plik
            screen.layoutChanged();
        }
    }
    if (std::string_view(currentTopic) == "turboindoor/cmd")
    {
        RemoteCmd cmd;
        if (rxBuffer.size() >= sizeof(cmd.line))
        {
            ESP_LOGW(TAG, "command too long, dropping");
            return;
        }
        snprintf(cmd.line, sizeof(cmd.line), "%s", rxBuffer.c_str());
        // 0 = do not wait: this is the MQTT task
        if (xQueueSend(s_cmdQueue, &cmd, 0) != pdTRUE) ESP_LOGW(TAG, "command queue full, dropping");
    }
}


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
        case MQTT_EVENT_BEFORE_CONNECT:
        {
            while (!self->wifiDriver.testConnection()) vTaskDelay(pdMS_TO_TICKS(1000));
            break;
        }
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
            self->handleData(event); // one call per chunk; see handleData
            break;
        }

        default:
            break;




    }

}