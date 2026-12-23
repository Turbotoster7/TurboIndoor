// The simulator's app_main: starts the display exactly like main.cpp, then draws what you
// type in the helper's simulator console - a playground for the Display class.
//
// Commands (one per line):
//   text <x> <y> <words...>     drawText in a box from (x, y) to the right and bottom edge
//   font 4x6 | 5x7 | 6x12 | hearts
//   color <r> <g> <b>           colour for the next text, rect and pixel
//   rect <x> <y> <w> <h>        fillRect
//   pixel <x> <y>               drawPixel
//   clear [<r> <g> <b>]         clearScreen
//   brightness <0-100>          set_brightness
//   layout <json>               layout::parse, then draw its icon at (0, 0)
//   demo                        the start screen again
//
// Everything goes through your own Display code, so its checks and log messages show up
// in the log, as they would on the board.
#include <cstdio>
#include <cstring>
#include <string>

#include "esp_log.h"
#include "turbo_sim.h"
#include "display/blocks/blocks.hpp"

#include "display/bitmaps/font4x6.hpp"
#include "display/bitmaps/font5x7.hpp"
#include "display/bitmaps/font6x12.hpp"
#include "display/bitmaps/fontRainyHearts.hpp"
#include "display/display.hpp"
#include "display/parseLayout/layout.hpp"

namespace {

constexpr const char* kTag = "sim";

const fonts::Font* currentFont = &fonts::font5x7;
Color currentColor{103, 210, 226};
void drawSeparatorFromJson()
{
    const char* text = R"({"id":"line1","x":4,"y":25,"width":56,"height":1,"color":[255,0,0]})";

    cJSON* json = cJSON_Parse(text);
    SeparatorData data;
    const bool ok = parseSeparator(json, data);
    cJSON_Delete(json);          // data ma już swoją kopię

    if (!ok) {
        ESP_LOGE(kTag, "separator rejected");
        return;
    }
    SeparatorBox(data).draw(display);
}


void drawDemo()
{
    display.clearScreen();
    display.drawText(4, 4, 60, 10, "TURBO", fonts::font5x7, {103, 210, 226});
    display.drawText(4, 14, 60, 10, "INDOOR", fonts::font5x7, {232, 163, 61});
    drawSeparatorFromJson();
    display.drawText(4, 30, 60, 16, "\xE2\x99\xA5", fonts::fontRainyHearts, {255, 90, 130});   // ♥
    display.drawText(4, 48, 60, 8, "zażółć", fonts::font4x6, {166, 179, 203});
}

void drawLayout(const char* json)
{
    Layout layout;
    if (layout::parse(json, layout) != ESP_OK) {
        return;   // parse() logged why
    }
    ESP_LOGI(kTag, "layout \"%s\" %ux%u", layout.name.c_str(), layout.width, layout.height);
    for (uint16_t y = 0; y < layout.height; ++y) {
        for (uint16_t x = 0; x < layout.width; ++x) {
            const size_t i = (static_cast<size_t>(y) * layout.width + x) * layout::kBytesPerPixel;
            display.drawPixel(static_cast<uint8_t>(x), static_cast<uint8_t>(y),
                              {layout.icon[i], layout.icon[i + 1], layout.icon[i + 2]});
        }
    }
}

void onLine(const char* line, void*)
{
    unsigned x, y, w, h, r, g, b, level;
    int consumed = 0;
    if (std::sscanf(line, "text %u %u %n", &x, &y, &consumed) == 2 && consumed > 0) {
        const uint8_t left = static_cast<uint8_t>(x), top = static_cast<uint8_t>(y);
        display.drawText(left, top, static_cast<uint8_t>(64 - left), static_cast<uint8_t>(64 - top),
                         line + consumed, *currentFont, currentColor);
    } else if (std::strncmp(line, "font ", 5) == 0) {
        const char* name = line + 5;
        if (std::strcmp(name, "4x6") == 0) currentFont = &fonts::font4x6;
        else if (std::strcmp(name, "5x7") == 0) currentFont = &fonts::font5x7;
        else if (std::strcmp(name, "6x12") == 0) currentFont = &fonts::font6x12;
        else if (std::strcmp(name, "hearts") == 0) currentFont = &fonts::fontRainyHearts;
        else ESP_LOGW(kTag, "fonts: 4x6, 5x7, 6x12, hearts");
        ESP_LOGI(kTag, "font %s", currentFont->name);
    } else if (std::sscanf(line, "color %u %u %u", &r, &g, &b) == 3) {
        currentColor = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)};
    } else if (std::sscanf(line, "rect %u %u %u %u", &x, &y, &w, &h) == 4) {
        display.fillRect(static_cast<uint8_t>(x), static_cast<uint8_t>(y), static_cast<uint8_t>(w),
                         static_cast<uint8_t>(h), currentColor);
    } else if (std::sscanf(line, "pixel %u %u", &x, &y) == 2) {
        display.drawPixel(static_cast<uint8_t>(x), static_cast<uint8_t>(y), currentColor);
    } else if (std::sscanf(line, "clear %u %u %u", &r, &g, &b) == 3) {
        display.clearScreen({static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)});
    } else if (std::strcmp(line, "clear") == 0) {
        display.clearScreen();
    } else if (std::sscanf(line, "brightness %u", &level) == 1) {
        if (!display.set_brightness(static_cast<uint8_t>(level))) {
            ESP_LOGW(kTag, "brightness must be 0-100");
        }
    } else if (std::strncmp(line, "layout ", 7) == 0) {
        drawLayout(line + 7);
    } else if (std::strcmp(line, "demo") == 0) {
        drawDemo();
    } else if (*line != '\0') {
        ESP_LOGW(kTag, "unknown: %s (text, font, color, rect, pixel, clear, brightness, layout, demo)", line);
    }
}

} // namespace

extern "C" void app_main(void)
{
    // As in main.cpp: Wi-Fi, MQTT and the console are left out in the simulator.
    ESP_ERROR_CHECK(display.init(100, 1, 1));
    drawDemo();
    turbo_sim_on_input(onLine, nullptr);
    ESP_LOGI(kTag, "type commands below: text 2 2 Hello, color 255 0 0, rect 0 60 64 4, clear ...");
}
