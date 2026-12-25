#pragma once
#include <array>
#include <cstdio>
#include <vector>
#include "display/display.hpp"
#include "layout_parser.hpp"
#include "display/bitmaps/fonts.hpp"
#include "network/weather.hpp"

class Box {
public:
    virtual ~Box() = default;
    virtual void draw(Display& display) const = 0;

protected:
// Easy methods would stay here because i dont wanna make blocks.cpp long as hell
    explicit Box(const BoxData& data)
        : x(data.x), y(data.y), width(data.width), height(data.height)
    {
        snprintf(id, sizeof(id), "%s", data.id);
    }
    // getters with no setters - you cannot change block!
    const char* getId() const { return id; }
    uint8_t getX() const { return x; }
    uint8_t getY() const { return y; }
    uint16_t getWidth() const { return width; }
    uint16_t getHeight() const { return height; }

private:
    char     id[32]{};
    uint16_t x{};
    uint16_t y{};
    uint16_t width{};
    uint16_t height{};
};

// Now the kids
class SeparatorBox : public Box
{
    public:
        explicit SeparatorBox(const SeparatorData& data);
        void draw(Display& display) const override;

    private:
        Color color;
};

class TextBox : public Box
{
    public:
        explicit TextBox(const TextData& box);
        void draw(Display& display) const override;
        // only for future tests
        const char* getText() const {return text;}
        const fonts::Font getFont() const {return font;}

    private:
        char text [128]{};
        fonts::Font font{};
        Color color;
};

class IconBox : public Box
{
    public:
        explicit IconBox(const IconData& data);
        void draw(Display& display) const override;

    private:
        std::vector<std::array<uint8_t, 3>> pixels;   // R, G, B, row by row
};

// The same as text but must be shown as different
class WeatherBox : public Box
{
    public:
        explicit WeatherBox(const WeatherBoxData& data);
        void draw(Display& disply) const override;

    private:
        char label[10]{};
        char unit[8]{};
        char data[16]{};
        fonts::Font font{};
        Color colorLabel;
        Color colorData;
};