#pragma once
#include "display/display.hpp"
#include "layout_parser.hpp"

class Box {
public:
    virtual ~Box() = default;
    virtual void draw(Display& display) const = 0;

protected:
// Easy methods would stay here because i dont wanna make blocks.cpp long as hell
    Box(const char* id, uint8_t x, uint8_t y, uint8_t width, uint8_t height, Color color) : 
                    x(x), y(y), width(width), height(height), color(color) {
                        snprintf(this->id, sizeof(this->id), "%s", id);
                    }
    // getters with no setters - you cannot change block!
    const char* getId() const { return id; }
    uint8_t getX() const { return x; }
    uint8_t getY() const { return y; }
    uint16_t getWidth() const { return width; }
    uint16_t getHeight() const { return height; }
    Color    getColor() const {return color; }

private:
    char     id[32]{};
    uint16_t x{};
    uint16_t y{};
    uint16_t width{};
    uint16_t height{};
    Color color{0, 0, 0};
};

// Now the kids
class SeparatorBox : public Box
{
    public:
        explicit SeparatorBox(const SeparatorData& data);
        void draw(Display& display) const override;
};