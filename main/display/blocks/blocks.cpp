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
