#include "layout_parser.hpp"
#include "cJSON.h"
#include <cstdio>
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