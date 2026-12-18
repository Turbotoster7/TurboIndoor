#pragma once
#include "display/display.hpp"
#include "esp_err.h"
#include "cJSON.h"

class Box {
public:
    virtual ~Box() = default;
    virtual void draw(Display& display) const = 0;
    virtual esp_err_t fromJson(const cJSON* json) = 0;

protected:
    int x{};
    int y{};
    int width{};
    int height{};
    Color color{0, 0, 0};
};

class SeparatorBox : public Box {
public:
    esp_err_t fromJson(const cJSON* json) override;
    void draw(Display& display) const override;
};