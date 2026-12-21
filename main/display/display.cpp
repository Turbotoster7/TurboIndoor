#include "display.hpp"
#include <cstdint>
#include "esp_check.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "sdkconfig.h"
#include "display/bitmaps/font.hpp"
#include <string_view>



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
    uint32_t nextCodepoint(const char*& s) {
        uint8_t c = static_cast<uint8_t>(*s++);
        if (c < 0x80) return c;
        if ((c & 0xE0) == 0xC0 && *s != '\0' && (static_cast<uint8_t>(*s) & 0xC0) == 0x80) {
            uint8_t c2 = static_cast<uint8_t>(*s++);
            return ((c & 0x1Fu) << 6) | (c2 & 0x3Fu);
        }
        while (*s != '\0' && (static_cast<uint8_t>(*s) & 0xC0) == 0x80) {
            ++s;
        }
        return '?';
    }

    int findGlyphIndex(const fonts::Font& font, uint16_t codepoint) {
    for (int i = 0; i < font.glyphCount; ++i) {
        if (font.glyphs[i].codepoint == codepoint) {
            return i;
        }
    }
    return -1;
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
// TEKTS


std::span<const uint16_t> Display::glyphRows(const fonts::Font& font, uint16_t index) {
    if (!font.rows || font.height == 0 || index >= font.glyphCount) {
        return {};
    }

    const std::size_t totalRows = static_cast<std::size_t>(font.glyphCount) * font.height;
    const std::span<const uint16_t> allRows{font.rows, totalRows};
    const std::size_t offset = static_cast<std::size_t>(index) * font.height;

    return allRows.subspan(offset, font.height);
}

esp_err_t Display::drawPixel(uint8_t x, uint8_t y, Color color){
    auto code = matrixExisting();
    if (code != ESP_OK) return code;
    matrix->set_pixel(x, y, color.r, color.g, color.b);
    return ESP_OK;
}

esp_err_t Display::drawText(uint8_t x, uint8_t y, uint8_t boxSizeX, uint8_t boxSizeY,  const char* text, const fonts::Font& font, Color color){
    auto code = matrixExisting();
    if (code != ESP_OK) return code;
    return ESP_OK;
}

// returns matrix {length, height} that would be used to find if the box is within bounds
// tylko czyste słowa bez znakuy nowej lini ani nic.
std::pair<uint16_t, uint16_t> Display::textSize(const char* text, const fonts::Font& font) {
    if (!text || *text == '\0' || !font.glyphs || font.height == 0) {
        return {0, 0};
    }
    uint16_t length {0};
    uint16_t height {0};

    while (*text != '\0') {
        const uint16_t cp = helpers::nextCodepoint(text);
        int idx = helpers::findGlyphIndex(font, cp);
        if (idx < 0) {idx = helpers::findGlyphIndex(font, '?');}
        if (idx < 0) continue;
        length = static_cast<uint16_t>(length + font.glyphs[idx].width);
        height = font.height;
    }
    return {length, height};
}

void Display::drawGlyph(uint16_t x, uint8_t y,
                        const fonts::Font& font,
                        uint16_t index,
                        Color color) {
    const auto rows = glyphRows(font, index);
    const uint8_t wd = font.glyphs[index].width;

    uint8_t row = 0;
    for (uint16_t bits : rows) {
        const uint8_t py = static_cast<uint8_t>(y + row++);
        if (bits == 0) continue;

        for (uint8_t col = 0; col < wd; ++col) {
            if ((bits & (0x8000u >> col)) == 0) continue;
            drawPixel(static_cast<uint16_t>(x + col), py, color);
        }
    }
}