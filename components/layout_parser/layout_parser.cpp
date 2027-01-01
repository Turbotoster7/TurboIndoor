#include "layout_parser.hpp"
#include "cJSON.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string_view>
#include <utility>
#include <cstring>
#include <span>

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

// unused maybe for now
// static bool readUint32(const cJSON* item, uint32_t& out, int min = 0){
//     if (!cJSON_IsNumber(item) || item->valuedouble < min || item->valuedouble > UINT32_MAX) { return false; }
//     out = static_cast<uint32_t>(item->valuedouble);
//     return true;
// }

// static bool readInt32(const cJSON* item, int32_t& out){
//     if (!cJSON_IsNumber(item) || item->valuedouble > INT32_MAX || item->valuedouble < INT32_MIN)  { return false; }
//     out = static_cast<int32_t>(item->valuedouble);
//     return true;
// }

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

// Takes the text in pieces, so it can come straight from a file
class Base64Decoder
{
    public:
        explicit Base64Decoder(std::vector<std::array<uint8_t, 3>>& pixels) : pixels(pixels) {}

        bool feed(std::string_view text)
        {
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
            return true;
        }
        bool complete() const { return n == pixels.size() * 3; }

    private:
        std::vector<std::array<uint8_t, 3>>& pixels;
        size_t n = 0;
        uint32_t buffer = 0;
        int bitsCollected = 0;
};

static bool readPixels(FILE* file, long offset, size_t length, Base64Decoder& decoder)
{
    if (offset < 0 || std::fseek(file, offset, SEEK_SET) != 0) return false;
    char part[256];
    while (length > 0)
    {
        const size_t n = std::fread(part, 1, std::min(sizeof(part), length), file);
        if (n == 0 || !decoder.feed({part, n})) return false;
        length -= n;
    }
    return true;
}

bool enoughRam(size_t bytes)
{
    void* volatile probe = std::malloc(bytes);      // volatile: or the compiler drops the check
    std::free(probe);
    return probe != nullptr;
}

// Goes through the JSON letter by letter and swaps the text of "pixels" for [offset,length]
class PixelCutter
{
    public:
        explicit PixelCutter(std::string* out) : out(out) {}    // nullptr = only count the size

        void feed(char c)
        {
            const size_t here = position++;
            const bool escaped = escape;
            escape = c == '\\' && !escaped && state != State::plain;
            switch (state)
            {
                case State::plain:
                    if (c == '"')
                    {
                        state = afterPixels && colon ? State::picture : State::text;
                        start = here + 1;
                        afterPixels = colon = false;
                        if (state == State::picture) return;
                    }
                    else if (c == ':') colon = true;
                    else if (c != ' ' && c != '\n' && c != '\r' && c != '\t') afterPixels = colon = false;
                    break;
                case State::text:
                    if (c == '"' && !escaped)
                    {
                        state = State::plain;
                        afterPixels = matching == key.size() && here - start == key.size();
                        matching = 0;
                    }
                    else if (matching < key.size() && here - start == matching && c == key[matching]) matching++;
                    break;
                case State::picture:
                    if (c == '"' && !escaped)
                    {
                        char place[32];
                        const int n = std::snprintf(place, sizeof(place), "[%u,%u]", unsigned(start), unsigned(here - start));
                        put({place, size_t(n)});
                        state = State::plain;
                    }
                    return;
            }
            put({&c, 1});
        }
        size_t size() const { return written; }

    private:
        enum class State { plain, text, picture };
        static constexpr std::string_view key = "pixels";

        void put(std::string_view text)
        {
            written += text.size();
            if (out != nullptr) out->append(text);
        }

        std::string* out;
        State state = State::plain;
        size_t position = 0, start = 0, matching = 0, written = 0;
        bool escape = false, afterPixels = false, colon = false;
};

static size_t cutPixels(FILE* file, std::string* out)
{
    if (std::fseek(file, 0, SEEK_SET) != 0) return 0;
    PixelCutter cutter(out);
    char part[256];
    size_t n;
    while ((n = std::fread(part, 1, sizeof(part), file)) > 0)
        for (size_t i = 0; i < n; i++) cutter.feed(part[i]);
    return std::ferror(file) ? 0 : cutter.size();
}

bool readLayoutText(FILE* file, std::string& out)
{
    const size_t size = cutPixels(file, nullptr);   // first only count, so the text is allocated once
    if (size == 0 || !enoughRam(size + 1)) return false;
    out.clear();
    out.reserve(size);
    return cutPixels(file, &out) == size;
}

bool isLayout(FILE* file)
{
    std::string text;
    if (!readLayoutText(file, text)) return false;
    cJSON* json = cJSON_Parse(text.c_str());
    const bool ok = cJSON_IsArray(cJSON_GetObjectItemCaseSensitive(json, "blocks"));
    cJSON_Delete(json);
    return ok;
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
    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "Brightnes"), temp.brightnes, 1)) {return false;}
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

bool parseImage(const cJSON* json, IconData& box, FILE* file){
    IconData temp;
    if(!readBox(json, temp)) return false;
    const cJSON* pixels = cJSON_GetObjectItemCaseSensitive(json, "pixels");
    const bool inFile = file != nullptr && cJSON_IsArray(pixels) && cJSON_GetArraySize(pixels) == 2;
    if (!inFile && !cJSON_IsString(pixels)) return false;
    const int length = inFile ? cJSON_GetArrayItem(pixels, 1)->valueint : static_cast<int>(std::strlen(pixels->valuestring));
    if (length < temp.width * temp.height * 4) return false;
    if (!enoughRam(temp.width * temp.height * sizeof(temp.pixels[0]))) return false;
    temp.pixels.resize(temp.width * temp.height);
    Base64Decoder decoder(temp.pixels);
    const bool ok = inFile ? readPixels(file, cJSON_GetArrayItem(pixels, 0)->valueint, length, decoder)
                           : decoder.feed(pixels->valuestring);
    if (!ok || !decoder.complete()) return false;

    box = std::move(temp);
    return true;

};


static void readSection(const cJSON* json, const char* section, std::span<WeatherData> data)
{
    const cJSON* object = cJSON_GetObjectItemCaseSensitive(json, section);
    for (auto& m : data)
    {
        if (std::string_view(m.status) != section) continue;
        const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, m.key);
        if (cJSON_IsArray(item)) item = cJSON_GetArrayItem(item, 0);    // daily: one value per day, [0] = today
        m.valid = readFloat(item, m.value);
    }
}

// Open-Meteo /v1/forecast. Without "current" it is not a weather reply: returns false, data stays as it was
bool parseWeather(const char* text, std::span<WeatherData> data, std::optional<int>* utcOffset)
{
    cJSON* json = cJSON_Parse(text);
    const bool ok = cJSON_IsObject(cJSON_GetObjectItemCaseSensitive(json, "current"));
    if (ok)
    {
        readSection(json, "current", data);
        readSection(json, "daily", data);
        const cJSON* offset = cJSON_GetObjectItemCaseSensitive(json, "utc_offset_seconds");
        if (utcOffset != nullptr && cJSON_IsNumber(offset)) *utcOffset = offset->valueint;
    }
    cJSON_Delete(json);
    return ok;
}

bool parseWeatherBox(const cJSON* json, WeatherBoxData& box)
{
    WeatherBoxData temp{};
    if(!readBox(json, temp)) return false;
    if (!readColor(cJSON_GetObjectItemCaseSensitive(json, "color"), temp.color)) return false;
    if (!readColor(cJSON_GetObjectItemCaseSensitive(json, "measureColor"), temp.measureColor)) return false;
    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "key"), temp.measureid)) { return false; }
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "label"), temp.label)) { return false; }
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "font"), temp.font)) { return false; }
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "measureFont"), temp.measureFont)) { return false; }
    box = temp;
    return true;
}

bool parseClock(const cJSON* json, ClockData& box)
{
    ClockData temp{};
    if (!readBox(json, temp)) return false;
    if (!readColor(cJSON_GetObjectItemCaseSensitive(json, "color"), temp.color)) return false;
    if (!readText(cJSON_GetObjectItemCaseSensitive(json, "font"), temp.font)) return false;
    box = temp;
    return true;
}

bool parseWeatherIconBox(const cJSON* json, WeatherIconData& box)
{
    WeatherIconData temp{};
    if(!readBox(json, temp)) return false;
    if (!readUint8(cJSON_GetObjectItemCaseSensitive(json, "key"), temp.measureid)) { return false; }
    if (temp.measureid != 2 && temp.measureid != 4) return false; 
    box = temp;
    return true;
}
