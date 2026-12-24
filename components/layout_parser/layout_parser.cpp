#include "layout_parser.hpp"
#include "cJSON.h"
#include <cstdio>
#include <span>
#include <string_view>
#include <utility>
#include <cstring>

static bool readUint8(const cJSON* item, uint8_t& out, int min = 0){
    if (!cJSON_IsNumber(item) || item->valueint < min || item->valueint > UINT8_MAX) { return false; }
    out = static_cast<uint8_t>(item->valueint);
    return true;
}

static bool readUint16(const cJSON* item, uint16_t& out, int min = 0){
    if (!cJSON_IsNumber(item) || item->valueint < min || item->valueint > UINT16_MAX) { return false; }
    out = static_cast<uint16_t>(item->valueint);
    return true;
}

static bool readUint32(const cJSON* item, uint32_t& out, int min = 0){
    if (!cJSON_IsNumber(item) || item->valuedouble < min || item->valuedouble > UINT32_MAX) { return false; }
    out = static_cast<uint32_t>(item->valuedouble);
    return true;
}

static bool readInt32(const cJSON* item, int32_t& out){
    if (!cJSON_IsNumber(item) || item->valuedouble > INT32_MAX || item->valuedouble < INT32_MIN)  { return false; }
    out = static_cast<int32_t>(item->valuedouble);
    return true;
}

static bool readFloat(const cJSON* item, float& out){
    if(!cJSON_IsNumber(item)) return false;
    out = static_cast<float> (item->valuedouble);
    return true;
}

// its being used since the text box enter, because of rush development
static bool readText(const cJSON* item, std::span<char> out){
    if (!cJSON_IsString(item) || item->valuestring == nullptr || item->valuestring[0] == '\0') { return false; }
    const auto length = std::snprintf(out.data(), out.size(), "%s", item->valuestring);
    return length >= 0 && static_cast<size_t>(length) < out.size();
}


static bool readColor(const cJSON* item, std::array<uint8_t, 3>& out){
    if (!cJSON_IsArray(item) || cJSON_GetArraySize(item) != 3) { return false; }
    for (int i = 0; i < 3; i++){
        if (!readUint8(cJSON_GetArrayItem(item, i), out[i])) { return false; }
    }
    return true;
}

static int b64toInt(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static bool decodeBase64(std::string_view text, std::vector<std::array<uint8_t, 3>>& pixels)
{
    size_t n = 0;
    uint32_t buffer = 0;
    int bitsCollected = 0;
    for (auto s : text)
    {
        if (s == '=' || s == ' ' || s == '\n' || s == '\r') continue;
        int val = b64toInt(s);
        if (val < 0) return false;
        buffer = (buffer << 6) | val;
        bitsCollected += 6;
        if (bitsCollected >= 8)
        {
            bitsCollected -= 8;
            if (n >= pixels.size() * 3) return false;
            pixels[n / 3][n % 3] = static_cast<uint8_t>(buffer >> bitsCollected);
            n++;
        }
    }
    return n == pixels.size() * 3;
}

bool parseSystemData(const cJSON* json, DisplayConf& conf){
    DisplayConf temp{};
    if (!cJSON_IsObject(json)) {return false;}
    const auto syst = cJSON_GetObjectItemCaseSensitive(json, "version");
    if(!cJSON_IsString(syst) || syst->valuestring == nullptr) {return false;}
    const auto length = std::snprintf(temp.version, sizeof(temp.version), "%s", syst->valuestring);
    if (length < 0 || length >= static_cast<int>(sizeof(temp.version))) { return false; }
    if (!readUint16(cJSON_GetObjectItemCaseSensitive(json, "xRes"), temp.width, 1)) {return false;}
    if (!readUint16(cJSON_GetObjectItemCaseSensitive(json, "yRes"), temp.height, 1)) {return false;}
    conf = temp;
    return true;
}

static bool readBox(const cJSON* json, BoxData& out){
    if (!cJSON_IsObject(json)) { return false; }

    const auto id = cJSON_GetObjectItemCaseSensitive(json, "id");
    if (!cJSON_IsString(id) || id->valuestring == nullptr || id->valuestring[0] == '\0') { return false; }
    const auto length = std::snprintf(out.id, sizeof(out.id), "%s", id->valuestring);
    if (length < 0 || length >= static_cast<int>(sizeof(out.id))) { return false; }

    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "x"), out.x)) { return false; }
    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "y"), out.y)) { return false; }
    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "width"), out.width, 1)) { return false; }
    return readUint8(cJSON_GetObjectItemCaseSensitive(json, "height"), out.height, 1);
}

bool parseSeparator(const cJSON* json, SeparatorData& box){
    SeparatorData temp{};
    if (!readBox(json, temp)) return false;
    if (!readColor(cJSON_GetObjectItemCaseSensitive(json, "color"), temp.color)) { return false; }
    box = temp;
    return true;
}

bool parseText(const cJSON* json, TextData& box){
    TextData temp{};
    if(!readBox(json, temp)) return false;
    if (!readColor(cJSON_GetObjectItemCaseSensitive(json, "color"), temp.color)) return false;
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "text"), temp.text)) { return false; }
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "font"), temp.font)) { return false; }
    box = temp;
    return true;

}

bool parseImage(const cJSON* json, IconData& box){
    IconData temp;
    if(!readBox(json, temp)) return false;
    const cJSON* pixels = cJSON_GetObjectItemCaseSensitive(json, "pixels");
    if (!cJSON_IsString(pixels)) return false;
    if (std::strlen(pixels->valuestring) < temp.width * temp.height * 4u) return false;
    temp.pixels.resize(temp.width * temp.height);
    if (!decodeBase64(pixels->valuestring, temp.pixels)) return false;

    box = std::move(temp);
    return true;

};

// OpenWeather One Call 4.0, /onecall/current with units=metric
bool parseWeather(const cJSON* json, WeatherData& data)
{
    const cJSON* now = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(json, "data"), 0);
    if (!cJSON_IsObject(now)) return false;   // e.g. {"cod":401,...}
    const auto field = [now](const char* name) { return cJSON_GetObjectItemCaseSensitive(now, name); };

    WeatherData temp{};
    // no weather without these
    if (!readFloat(field("temp"), temp.temp)) return false;
    if (!readUint16(field("pressure"), temp.pressure)) return false;
    if (!readUint8(field("humidity"), temp.humidity)) return false;

    // the rest may be missing in the reply, then it stays 0 or empty
    readFloat(field("uvi"), temp.uvi);
    readFloat(field("feels_like"), temp.feelsLike);
    readFloat(field("dew_point"), temp.dewPoint);
    readFloat(field("wind_speed"), temp.windSpeed);
    readFloat(field("wind_gust"), temp.windGust);
    readUint16(field("wind_deg"), temp.windDeg);
    readUint16(field("visibility"), temp.visibility);
    readUint8(field("clouds"), temp.clouds);
    readFloat(cJSON_GetObjectItemCaseSensitive(field("rain"), "1h"), temp.rain1h);
    readFloat(cJSON_GetObjectItemCaseSensitive(field("snow"), "1h"), temp.snow1h);

    readUint32(field("dt"), temp.dt);
    readUint32(field("sunrise"), temp.sunrise);
    readUint32(field("sunset"), temp.sunset);
    readInt32(cJSON_GetObjectItemCaseSensitive(json, "timezone_offset"), temp.timezoneOffset);

    const cJSON* condition = cJSON_GetArrayItem(field("weather"), 0);
    readUint16(cJSON_GetObjectItemCaseSensitive(condition, "id"), temp.conditionId);
    readText(cJSON_GetObjectItemCaseSensitive(condition, "icon"), temp.icon);
    readText(cJSON_GetObjectItemCaseSensitive(condition, "description"), temp.description);

    data = temp;
    return true;
}
