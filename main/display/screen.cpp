#include "screen.hpp"

Screen screen(display);

void Screen::loop()
{
    layout::parseLayout(layout);
    TickType_t last = xTaskGetTickCount();
    while (true)
    {
        if (ulTaskNotifyTake(pdTRUE, 0) > 0) layout::parseLayout(layout);
        display.clearScreen();
        for(const auto& block : layout.blocks)
        {
            block->draw(display);
        }
        display.show();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(frameMs));
    }
}

void Screen::layoutChanged()
{
    ESP_LOGI(TAG, "stack left: %u B", unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    if(taskHandler == nullptr) {ESP_LOGE(TAG, "Failed to notify - no task handler"); return;}
    xTaskNotifyGive(taskHandler);
}


void Screen::taskWrapper(void* pvParameters)
{
    auto* instance = static_cast<Screen*>(pvParameters);
    instance->loop();
}

esp_err_t Screen::init()
{
    BaseType_t base = xTaskCreatePinnedToCore(taskWrapper, "DisplayData", 10240, this, 2, &taskHandler, 1);
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    return ESP_OK;
}