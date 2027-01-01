#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <span>
#include <string>
#include <array>
#include "cJSON.h"
#include <vector>

struct BoxData
{
    char id[32]{};
    uint8_t x{};
    uint8_t y{};
    uint8_t width{};
    uint8_t height{};
};

struct SeparatorData : BoxData
{
    std::array<uint8_t, 3> color{};
};

struct TextData : BoxData
{
    std::array<uint8_t, 3> color{};
    char font[64]{};
    char text[128]{};
};

struct IconData : BoxData
{
    std::vector<std::array<uint8_t, 3>> pixels;
};

struct DisplayConf
{
    char version[16]{};
    uint16_t width{};
    uint16_t height{}; 
    uint8_t  brightnes{};
};
// pogoda 
struct WeatherData 
{
    const char* key;      // API name
    const char* unit;    
    uint8_t decimals;     
    const char* status{"current"};    // section of the reply: "current" or "daily"
    uint8_t id{0};
    float value{};
    bool valid{false};    // false = no data, show "--"
};

struct WeatherBoxData : BoxData
{
    uint8_t measureid{};
    char label[32]{};
    char font[64]{};
    char measureFont[64]{};
    std::array<uint8_t, 3> color{};
    std::array<uint8_t, 3> measureColor{};
};

struct ClockData : BoxData
{
    std::array<uint8_t, 3> color{};
    char font[64]{};
};

struct WeatherIconData : BoxData
{
    uint8_t measureid{};
};

// false = malloc would fail. Ask before std::string or std::vector: they restart the board when RAM runs out
bool enoughRam(size_t bytes);

// Reads a layout file, but every "pixels":"<base64>" becomes "pixels":[offset,length]. A big picture
// stays in the file and never sits in RAM as text. false = read error or not enough RAM
bool readLayoutText(FILE* file, std::string& out);
bool isLayout(FILE* file);      // correct JSON with "blocks"?

bool parseSeparator(const cJSON* json, SeparatorData& box);
bool parseSystemData(const cJSON* json, DisplayConf& conf);
bool parseText(const cJSON*, TextData& box);
// "pixels" is base64 text, or [offset, length] of that text in file (see readLayoutText)
bool parseImage(const cJSON*, IconData& box, FILE* file = nullptr);
bool parseWeather(const char* text, std::span<WeatherData> data, std::optional<int>* utcOffset = nullptr);
bool parseWeatherBox(const cJSON* json, WeatherBoxData& box);
bool parseWeatherIconBox(const cJSON* json, WeatherIconData& box);
bool parseClock(const cJSON* json, ClockData& box);
