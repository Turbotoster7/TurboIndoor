#include "screen.hpp"

Screen screen(display);

void Screen::loop()
{
    layout::parseLayout(layout);
    if (starter != nullptr) xTaskNotifyGive(starter);       // init() waits for this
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
    starter = xTaskGetCurrentTaskHandle();
    BaseType_t base = xTaskCreatePinnedToCore(taskWrapper, "DisplayData", 4096, this, 5, &taskHandler, 1);
    ESP_RETURN_ON_FALSE(base == pdPASS, ESP_ERR_NO_MEM, TAG, "task not created");
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5000)) == 0)
    {
        starter = nullptr;      // app_main ends soon, do not notify it any more
        ESP_LOGW(TAG, "layout still loading after 5 s");
    }
    return ESP_OK;
}