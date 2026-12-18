#include "display.hpp"
#include <cstdint>
#include "esp_check.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "sdkconfig.h"

Display display;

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
    uint8_t percentToRaw(uint8_t percent)
    {
        return percent * 255 / 100;
    }
}

esp_err_t Display::matrixExisting(){
    ESP_RETURN_ON_FALSE(matrix != nullptr, ESP_ERR_INVALID_ARG, diodeTag, "Nullptr matrix");
    return ESP_OK;
}


void Display::createConfig()
{
    config.panel_width = 64;
    config.panel_height = 64;
    config.layout_cols = panels_x;
    config.layout_rows = panels_y;
    config.shift_driver = Hub75ShiftDriver::FM6126A;
    config.brightness = helpers::percentToRaw(brightness);

    // Data pins (upper half)
    config.pins.r1 = CONFIG_HUB75_PIN_R1;
    config.pins.g1 = CONFIG_HUB75_PIN_G1;
    config.pins.b1 = CONFIG_HUB75_PIN_B1;
    // Data pins (lower half)
    config.pins.r2 = CONFIG_HUB75_PIN_R2;
    config.pins.g2 = CONFIG_HUB75_PIN_G2;
    config.pins.b2 = CONFIG_HUB75_PIN_B2;
    // Address lines (E is needed for 64-row panels)
    config.pins.a = CONFIG_HUB75_PIN_A;
    config.pins.b = CONFIG_HUB75_PIN_B;
    config.pins.c = CONFIG_HUB75_PIN_C;
    config.pins.d = CONFIG_HUB75_PIN_D;
    config.pins.e = CONFIG_HUB75_PIN_E;
    // Control signals
    config.pins.lat = CONFIG_HUB75_PIN_LAT;
    config.pins.oe  = CONFIG_HUB75_PIN_OE;
    config.pins.clk = CONFIG_HUB75_PIN_CLK;
    ESP_LOGI(diodeTag, "config OK");
    return;
}

esp_err_t Display::initMatrix(uint8_t brightness)
{
    ESP_RETURN_ON_FALSE(matrix->begin(), ESP_ERR_INVALID_RESPONSE, diodeTag, "Failed to inint matrix");
    ESP_LOGI(diodeTag, "matrix init ok");
    return ESP_OK;
}

bool Display::set_brightness(uint8_t level)
{
    if (!helpers::checkbrightness(level) || matrix == nullptr) return false;
    brightness = level;
    matrix->set_brightness(helpers::percentToRaw(level));
    return true;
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
    ESP_RETURN_ON_ERROR(initMatrix(brightness), diodeTag, "failed init matrix");
    ESP_LOGI(diodeTag, "Init succes");
    return ESP_OK;
}

esp_err_t Display::parseDiode(const Diode& diode)
{
    ESP_RETURN_ON_FALSE(diode.x < width && diode.y < height,
                        ESP_ERR_INVALID_ARG, diodeTag,
                        "Wrong point (%d, %d)", diode.x, diode.y);
    matrix->set_pixel(diode.x, diode.y, diode.color.r, diode.color.g, diode.color.b);
    return ESP_OK;
}

esp_err_t Display::checkBuffer()
{
    auto frameBuffer = (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    ESP_RETURN_ON_FALSE(frameBuffer, ESP_ERR_NO_MEM, diodeTag, "No DMA memory for that buffer");
    return ESP_OK;
}

esp_err_t Display::fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, Color color){
    auto code = matrixExisting();
    if (code != ESP_OK) return code;
    bool condition = !(x + w > width) && !(y + h > height);
    ESP_RETURN_ON_FALSE(condition, ESP_ERR_INVALID_ARG, diodeTag, "Out of bounds");
    matrix->fill(x, y, w, h, color.r, color.g, color.b);
    return ESP_OK;
}

esp_err_t Display::clearScreen(Color color){
    auto code = matrixExisting();
    if (code != ESP_OK) return code;

    if (color.r == 0 && color.g == 0 && color.b == 0) {
        matrix->clear();
    } else {
        matrix->fill(0, 0, width, height, color.r, color.g, color.b);
    }
    return ESP_OK;
}