#pragma once
#include <cstdint>
#include <optional>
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
};



bool parseSeparator(const cJSON* json, SeparatorData& box);
bool parseSystemData(const cJSON* json, DisplayConf& conf);
bool parseText(const cJSON*, TextData& box);
bool parseImage(const cJSON*, IconData& box);