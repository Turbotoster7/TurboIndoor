#pragma once
#include <cstdint>
#include <optional>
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

struct WeatherBoxData :BoxData
{
    char font[64]{};
    char label[32]{};
    char data[16]{};
    char unit[8]{};
    std::array<uint8_t, 3> colorLabel{};
    std::array<uint8_t, 3> colorData{};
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

// pogoda 
struct WeatherData {
    // czas: unix, UTC
    uint32_t dt{};           // czas pomiaru
    uint32_t sunrise{};
    uint32_t sunset{};
    int32_t  timezoneOffset{}; // sekundy do dodania do UTC (bywa ujemne)
    // przy units=metric
    float    temp{};         // °C
    float    feelsLike{};    // °C
    float    dewPoint{};     // °C
    float    uvi{};
    float    windSpeed{};    // m/s
    float    windGust{};     // m/s, 0 gdy brak w odpowiedzi
    float    rain1h{};       // mm/h, 0 gdy brak w odpowiedzi
    float    snow1h{};       // mm/h, 0 gdy brak w odpowiedzi
    uint16_t pressure{};     // hPa
    uint16_t visibility{};   // m, max 10000
    uint16_t windDeg{};      // 0-360
    uint16_t conditionId{};  // np. 800 = bezchmurnie
    uint8_t  humidity{};     // %
    uint8_t  clouds{};       // %
    char     icon[4]{};      // np. "10d"
    char     description[48]{};
};



bool parseSeparator(const cJSON* json, SeparatorData& box);
bool parseSystemData(const cJSON* json, DisplayConf& conf);
bool parseText(const cJSON*, TextData& box);
bool parseImage(const cJSON*, IconData& box);
bool parseWeather(const cJSON* json, WeatherData& data);
