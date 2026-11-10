#include "layout.hpp"
#include <fstream>
#include <sstream>
#include "cJSON.h"

static constexpr char* parserTag = "[parser]";
static constexpr char* littlefsTag = "[littlefs]";

namespace 
{
    static int b64toInt(char c)
    {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    }

}


esp_err_t layout::parseIcon(const std::string& icon, Layout& out)
{
    ESP_RETURN_ON_FALSE(!icon.empty(), ESP_ERR_INVALID_ARG, parserTag, "Icon is empty");
    out.icon.clear();
    out.icon.reserve((icon.size() * 3) / 8);
    uint32_t buffer = 0;
    int bitsCollected = 0;
    for (auto s : icon)
    {
        if (s == '=' || s == ' ' || s == '\n' || s == '\r') continue;
        int val = b64toInt(s);
        ESP_RETURN_ON_FALSE((val >= 0), ESP_ERR_INVALID_ARG, parserTag, "damaged icon");
        buffer = (buffer << 6) | val;
        bitsCollected += 6;
        if (bitsCollected >= 16)
        {
            bitsCollected -= 16;
            out.icon.push_back(static_cast<uint16_t>(buffer >> bitsCollected));
        }
    }
    ESP_LOGI(parserTag, "icon is correct");
    return ESP_OK;
    // the icon is fine
}

esp_err_t layout::parse(const std::string& json, Layout& out)
{
    cJSON *root = cJSON_Parse(json.c_str());
    ESP_RETURN_ON_FALSE(root != NULL, ESP_ERR_INVALID_ARG, parserTag, "empty data");
    cJSON *name = cJSON_GetObjectItemCaseSensitive(root, "name");
    if (cJSON_IsString(name)) out.name = name->valuestring;
    cJSON *width = cJSON_GetObjectItemCaseSensitive(root, "width");
    if (cJSON_IsString(width)) out.name = name->valueint;
    cJSON *heigh = cJSON_GetObjectItemCaseSensitive(root, "heigh");
    if (cJSON_IsString(heigh)) out.heigh = heigh->valueint;
    cJSON *icon = cJSON_GetObjectItemCaseSensitive(root, "icon");
    if (cJSON_IsString(icon))
    {
        if (parseIcon(icon->valuestring, out) != ESP_OK
        || out.icon.size() != size_t(out.width) * out.heigh)
        {
            cJSON_Delete(root);
            return ESP_ERR_INVALID_SIZE;
        }
    }
    cJSON_Delete(root);
    return ESP_OK;
}

esp_err_t layout::loadFromFile(const char* path, std::string& json)
{
    FILE* file = fopen(path, "rb");
    ESP_RETURN_ON_FALSE(file != nullptr, ESP_ERR_NOT_FOUND, littlefsTag, "no such file: %s", path);

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fileSize <= 0)
    {
        fclose(file);
        ESP_LOGE(littlefsTag, "empty file: %s", path);
        return ESP_ERR_INVALID_SIZE;
    }

    json.resize(fileSize);
    size_t readBytes = fread(&json[0], 1, fileSize, file);
    fclose(file);

    ESP_RETURN_ON_FALSE(readBytes == static_cast<size_t>(fileSize), ESP_ERR_INVALID_SIZE, littlefsTag, "error loading file");
    return ESP_OK;
}
