#include "blocks.hpp"
#include <cstdio>
#include "network/weather.hpp"
#include <algorithm>
#include "esp_log.h"
#include "display/bitmaps/weatherIcons.hpp"
// fonts 
#include <cstring>
#include <memory>
#include <string_view>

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
IconBox::IconBox(IconData&& data) : Box(data), pixels(std::move(data.pixels)) {}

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

WheatherBox::WheatherBox(const WeatherBoxData& box) : Box(box), color{box.color[0], box.color[1], box.color[2]}, measureColor{box.measureColor[0], box.measureColor[1], box.measureColor[2]}
{
    this->fontText = textHelper::findfont(box.font);
    snprintf(this->label, sizeof(this->label), "%s", box.label);
    this->fontMeausre = textHelper::findfont(box.measureFont);
    this->measureid = box.measureid;
}

void WheatherBox::draw(Display& display) const
{
    // 1. texts: "--" stays when there is no such measurement or no data yet
    char value[16] = "--";
    const char* unit = "";
    const auto m = weather.getData(measureid);
    if (m && m->valid)
    {
        snprintf(value, sizeof(value), "%.*f", m->decimals, m->value);
        unit = m->unit;
    }
    char measure[24];
    snprintf(measure, sizeof(measure), "%s%s", value, unit);

    // 2. sizes of the texts
    const auto [labelW, labelH] = display.textSize(label, fontText);
    const auto [measureW, measureH] = display.textSize(measure, fontMeausre);
    const auto [valueW, valueH] = display.textSize(value, fontMeausre);
    const auto [unitW, unitH] = display.textSize(unit, fontMeausre);

    // 3. sizes of the layouts: next to each other = add widths, one under another = add heights
    constexpr int gap = 2;
    const int space = display.textSize(" ", fontMeausre).first;   // grows with the font of the value
    const int oneW = labelW + space + measureW;
    // next to each other the letters stand on one line (the baseline), so the smaller font starts lower
    const int baseline = std::max(fontText.ascent, fontMeausre.ascent);
    const int labelDown = baseline - fontText.ascent;
    const int measureDown = baseline - fontMeausre.ascent;
    const int oneH = std::max(labelDown + labelH, measureDown + measureH);
    const int twoW = std::max(labelW, measureW);
    const int twoH = labelH + gap + measureH;
    const int threeW = std::max({labelW, valueW, unitW});
    const int threeH = labelH + gap + valueH + (unitH > 0 ? gap + unitH : 0);

    // 4. draw the first layout that fits
    const int x = getX();
    const int y = getY();
    const auto fits = [&](int w, int h) { return w <= getWidth() && h <= getHeight(); };

    if (fits(twoW, twoH))           // label / value + unit
    {
        display.drawText(x, y, labelW, labelH, label, fontText, color);
        display.drawText(x, y + labelH + gap, measureW, measureH, measure, fontMeausre, measureColor);
        return;
    }
    if (fits(threeW, threeH))       // label / value / unit
    {
        const int valueY = y + labelH + gap;
        display.drawText(x, y, labelW, labelH, label, fontText, color);
        display.drawText(x, valueY, valueW, valueH, value, fontMeausre, measureColor);
        display.drawText(x, valueY + valueH + gap, unitW, unitH, unit, fontMeausre, measureColor);
        return;
    }
    if (fits(oneW, oneH))           // label value + unit
    {
        display.drawText(x, y + labelDown, labelW, labelH, label, fontText, color);
        display.drawText(x + labelW + space, y + measureDown, measureW, measureH, measure, fontMeausre, measureColor);
        return;
    }
    ESP_LOGW("[WeatherBox]", "%s: does not fit in %ux%u", getId(), unsigned(getWidth()), unsigned(getHeight()));
}

WheatherIcon::WheatherIcon(const WeatherIconData& box) : Box(box) {
    this->measureid = box.measureid;
}

static const weatherIcons::Icon* pickIcon(int code, bool day)
{
    switch (code)
    {
        case 0:                                    // czyste niebo
            return day ? &weatherIcons::sun : &weatherIcons::moon;
        case 1:
        case 2:                                    // trochę chmur
            return day ? &weatherIcons::partlyDay : &weatherIcons::partlyNight;
        case 3:                                    // pochmurno
            return &weatherIcons::cloud;
        case 45:
        case 48:                                   // mgła
            return &weatherIcons::fog;
        case 51 ... 57:                            // mżawka
            return &weatherIcons::drizzle;
        case 61 ... 67:                            // deszcz
        case 80 ... 82:                            // przelotny deszcz
            return &weatherIcons::rain;
        case 71 ... 77:                            // śnieg
        case 85:
        case 86:                                   // przelotny śnieg
            return &weatherIcons::snow;
        case 95 ... 99:                            // burza
            return &weatherIcons::storm;
        default:                                   
            return &weatherIcons::noData;
    }
}

void WheatherIcon::draw(Display& display) const
{
    const weatherIcons::Icon* icon = &weatherIcons::noData;
    const auto m = weather.getData(measureid);
    if (m && m->valid)
    {
        const bool day = measureid == 4 || weather.getData(3)->value != 0;
        icon = pickIcon(static_cast<int>(m->value), day);
    }
    for (int row = 0; row < weatherIcons::size; row++)
    {
        for (int col = 0; col < weatherIcons::size; col++)
        {
            const char letter = icon->rows[row][col];
            if (letter == '.') continue;                    
            const auto c = weatherIcons::color(letter);     
            display.drawPixel(getX() + col, getY() + row, Color{c[0], c[1], c[2]});
        }
    }
    
}


ClockBox::ClockBox(const ClockData& data)
    : Box(data), font(textHelper::findfont(data.font)), color{data.color[0], data.color[1], data.color[2]} {}

void ClockBox::draw(Display& display) const
{
    display.drawText(getX(), getY(), getWidth(), getHeight(), weather.fetchTime().c_str(), font, color);
}

std::unique_ptr<Box> createBox(const cJSON* json, FILE* file)      // json = jeden element z "Boxes"
{
    const cJSON* item = cJSON_GetObjectItemCaseSensitive(json, "type");
    if (!cJSON_IsString(item)) return nullptr;
    const std::string_view type = item->valuestring;

    if (type == "text")
    {
        TextData data;
        if (!parseText(json, data)) return nullptr;    // złe dane
        return std::make_unique<TextBox>(data);        // gotowy blok
    }
    if (type == "separator")
    {
        SeparatorData data;
        if (!parseSeparator(json, data)) return nullptr;
        return std::make_unique<SeparatorBox>(data);
    }
    if (type == "icon")
    {
        IconData data;
        if (!parseImage(json, data, file))
        {
            ESP_LOGE("blocks", "icon skipped: bad data or not enough RAM");
            return nullptr;
        }
        return std::make_unique<IconBox>(std::move(data));
    }
    if (type == "weather")
    {
        WeatherBoxData data;
        if (!parseWeatherBox(json, data)) return nullptr;
        return std::make_unique<WheatherBox>(data);
    }
    if (type == "weatherIcon")
    {
        WeatherIconData data;
        if (!parseWeatherIconBox(json, data)) return nullptr;
        return std::make_unique<WheatherIcon>(data);
    }
    if (type == "clock")
    {
        ClockData data;
        if (!parseClock(json, data)) return nullptr;
        return std::make_unique<ClockBox>(data);
    }

    return nullptr;                                    // nieznany typ
}