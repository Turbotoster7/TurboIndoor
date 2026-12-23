#include "blocks.hpp"
#include <cstdio>

SeparatorBox::SeparatorBox(const SeparatorData& data)
    : Box(data.id, data.x, data.y, data.width, data.height, Color{data.color[0], data.color[1], data.color[2]}) {}

void SeparatorBox::draw(Display& display) const{
    uint16_t x = getX();
    uint16_t y = getY();
    uint16_t width = getWidth();
    uint16_t height = getHeight();
    Color color = getColor();
    display.fillRect(x, y, width, height, color);
}