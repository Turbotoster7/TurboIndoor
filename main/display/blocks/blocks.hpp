#pragma once
#include <array>
#include <cstdio>
#include <memory>
#include <vector>
#include "display/display.hpp"
#include "layout_parser.hpp"
#include "display/bitmaps/fonts.hpp"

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
        explicit IconBox(IconData&& data);
        void draw(Display& display) const override;

    private:
        std::vector<std::array<uint8_t, 3>> pixels;   // R, G, B, row by row
};

class WheatherBox : public Box
{
    public:
        explicit WheatherBox(const WeatherBoxData& data);
        void draw(Display& display) const override;

    private:
        fonts::Font fontText;
        fonts::Font fontMeausre;
        char label[32]{};
        Color color;
        Color measureColor;
        uint8_t measureid{};
};

class WheatherIcon : public Box
{
    public:
        explicit WheatherIcon(const WeatherIconData& data);
        void draw(Display& display) const override;

    private: 
        uint8_t measureid{200};
};

class ClockBox : public Box
{
    public:
        explicit ClockBox(const ClockData& data);
        void draw(Display& display) const override;

    private:
        fonts::Font font;
        Color color;
};

// file = the layout file when json comes from readLayoutText()
std::unique_ptr<Box> createBox(const cJSON* json, FILE* file = nullptr);