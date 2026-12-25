#include "blocks.hpp"
#include <cstdio>
// fonts 
#include <cstring>

namespace textHelper{
    static constexpr std::array allFonts{
        fonts::font4x6,
        fonts::font5x7,
        fonts::font6x12,
        fonts::fontRainyHearts,
    };

    static const fonts::Font findfont(const char* name){
        for (auto font : allFonts){
            if (std::strcmp(font.name, name) == 0) return font;
        }
        // default font / unknown
        return fonts::font5x7;
    }
}

// separator
SeparatorBox::SeparatorBox(const SeparatorData& data)
    : Box(data), color{data.color[0], data.color[1], data.color[2]} {}

void SeparatorBox::draw(Display& display) const{
    uint16_t x = getX();
    uint16_t y = getY();
    uint16_t width = getWidth();
    uint16_t height = getHeight();
    display.fillRect(x, y, width, height, color);
}


// textBox
TextBox::TextBox(const TextData& data) : Box(data), color{data.color[0], data.color[1], data.color[2]} {
    this->font = textHelper::findfont(data.font);
    snprintf(this->text, sizeof(this->text), "%s", data.text);
}

void TextBox::draw(Display& display) const 
{   
    uint16_t x = getX();
    uint16_t y = getY();
    uint16_t width = getWidth();
    uint16_t height = getHeight();
    display.drawText(x, y, width, height, text, font, color);
}


// iconBox
IconBox::IconBox(const IconData& data) : Box(data), pixels(data.pixels) {}

void IconBox::draw(Display& display) const
{
    uint16_t x = getX();
    uint16_t y = getY();
    uint16_t width = getWidth();
    uint16_t height = getHeight();
    if (pixels.size() != static_cast<size_t>(width) * height) return;   // data not from parseImage
    for (uint16_t row = 0; row < height; row++)
    {
        for (uint16_t col = 0; col < width; col++)
        {
            const auto& pixel = pixels[row * width + col];
            display.drawPixel(x + col, y + row, Color{pixel[0], pixel[1], pixel[2]});
        }
    }
}

WeatherBox::WeatherBox(const WeatherBoxData& data) : Box(data), colorLabel{data.colorLabel[0], data.colorLabel[1], data.colorLabel[2]},  colorData{data.colorData[0], data.colorData[1], data.colorData[2]} {
    snprintf(this->label, sizeof(this->label), data.label);
    snprintf(this->unit, sizeof(this->unit), data.unit);
    snprintf(this->data, sizeof(this->data), data.data);
    this->font = textHelper::findfont(data.font);
};

void WeatherBox::draw(Display& display) const 
{
    // TODO
    // draw the box on the top with label 
    // and on the bottom the value
    // OR NEXT TO THE 
    auto boxHeight = getHeight();
    auto boxWidth  = getWidth();
    if (boxHeight < 2*font.height + 2){
        // to znaczy ze ma byc obok
        auto labelSize = strlen(label);
        auto dataSize = strlen(data);
        auto unitSize = strlen(data);
    }
    return;
}