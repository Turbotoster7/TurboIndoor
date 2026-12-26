#pragma once
#include "esp_err.h"
#include "hub75.h"
#include <new>
#include <cstdint>
#include <span>
#include "bitmaps/font.hpp"
#include <utility>

    struct Color
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };

    struct Diode
    {
        uint16_t x;
        uint16_t y;
        Color color;
    };

class Display
{
    private:
        uint8_t panels_x;
        uint8_t panels_y;
        uint16_t width;
        uint16_t height;
        uint8_t buffer = CONFIG_HUB75_BIT_DEPTH;
        uint8_t brightness;
        Hub75Driver* matrix = nullptr;
        Hub75Config config{};
        const char* diodeTag = "[Matrix]";

        esp_err_t matrixExisting();
        void createConfig();
        esp_err_t initMatrix(uint8_t brightness);
        void reserveBuffer();
        esp_err_t parseDiode(const Diode& diode);
        void drawGlyph(uint16_t x, uint8_t y, const fonts::Font& font, uint16_t index, Color color);
        std::span<const uint16_t> glyphRows(const fonts::Font& font, uint16_t index);

    public:
        esp_err_t init(uint8_t brightness, uint8_t panels_x, uint8_t panels_y);
        bool      set_brightness(uint8_t level);
        esp_err_t checkBuffer();
        esp_err_t fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, Color color);
        esp_err_t clearScreen(Color color = {0, 0, 0}); 
        esp_err_t drawPixel(uint8_t x, uint8_t y, Color color);
        esp_err_t drawText(uint8_t x, uint8_t y, uint8_t boxSizeX, uint8_t boxSizeY, const char* text, const fonts::Font& font, Color color);
        std::pair<uint16_t, uint16_t> textSize(const char* text, const fonts::Font& font);
        // drawPixels(x, y, w, h, rgb)
        void show();
        

};

extern Display display;
