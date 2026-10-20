#include "display.hpp"
#include <cstdint>
#include "esp_check.h"
#include "esp_err.h"
#include "esp_heap_caps.h"

namespace helpers
{
    bool checkbrightness(uint8_t brightness)
    {
        if(brightness > 100) return false;
        return true;
    }
    bool checkbuffer(uint8_t buffer)
    {
        if (buffer < 2 || buffer > 12)return false;
        return true;
    }
    bool checkpanels(uint8_t panels_x, uint8_t panels_y)
    {
        if (panels_x * panels_y > 6) return false;
        if (panels_x && panels_y == 0) return false;
        return true;
    }
}

void Display::createConfig()
{
    config.panel_width = 64;
    config.panel_height = 64;
    config.layout_cols = panels_x;
    config.layout_rows = panels_y;
    config.shift_driver = Hub75ShiftDriver::FM6126A;
    config.brightness = brightness * 255 / 100;
    return;
}

esp_err_t Display::initMatrix(uint8_t brightness)
{
    ESP_RETURN_ON_FALSE(matrix->begin(), ESP_ERR_INVALID_RESPONSE, diodeTag, "Failed to inint matrix");
    matrix->set_brightness(brightness);
    return ESP_OK;
}

esp_err_t Display::init(uint8_t brightness, uint8_t panels_x, uint8_t panels_y)
{
    ESP_RETURN_ON_FALSE(helpers::checkbrightness(brightness), ESP_ERR_INVALID_ARG, diodeTag,
                        "brightness %d out of range 0-100", brightness);
    ESP_RETURN_ON_FALSE(helpers::checkpanels(panels_x, panels_y), ESP_ERR_INVALID_ARG, diodeTag,
                        "invalid panel layout %dx%d", panels_x, panels_y);

    this->brightness = brightness;
    this->panels_x = panels_x;
    this->panels_y = panels_y;
    this->width = panels_x * 64;
    this->height = panels_y * 64;

    createConfig();
    matrix = new Hub75Driver(config);
    initMatrix(brightness);
    return ESP_OK;
}

esp_err_t Display::parseDiode(Diode diode)
{
    ESP_RETURN_ON_FALSE(diode.x >  width || diode.y > height, ESP_ERR_INVALID_ARG, diodeTag, "Wrong x or y point");
    matrix->set_pixel(diode.x, diode.y, diode.color.r, diode.color.g, diode.color.b);
    return ESP_OK;
}


bool Display::set_brightness(uint8_t level)
{
    if (helpers::checkbrightness(level))
    {
        brightness = level;
        return true;
    }
    return false;
}

esp_err_t Display::checkBuffer()
{
    auto frameBuffer = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    ESP_RETURN_ON_FALSE(frameBuffer, ESP_ERR_NO_MEM, diodediodeTag, "No DMA memory for that buffer");
    return ESP_OK;
}