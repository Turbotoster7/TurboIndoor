#include "layout.hpp"
#include "device/memory.hpp"
#include <cstdio>
#include <memory>
#include <utility>
#include "cJSON.h"
#include "display/blocks/blocks.hpp"
#include "display/display.hpp"
#include "layout_parser.hpp"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr const char* parserTag = "[parser]";
static constexpr const char* littlefsTag = "[littlefs]";

namespace 
{
    // unused
    // static int b64toInt(char c)
    // {
    //     if (c >= 'A' && c <= 'Z') return c - 'A';
    //     if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    //     if (c >= '0' && c <= '9') return c - '0' + 52;
    //     if (c == '+') return 62;
    //     if (c == '/') return 63;
    //     return -1;
    // }

}
// old - unused
// esp_err_t layout::parseIcon(std::string_view icon, Layout& out)
// {
//     ESP_RETURN_ON_FALSE(!icon.empty(), ESP_ERR_INVALID_ARG, parserTag, "Icon is empty");
//     out.icon.clear();
//     out.icon.reserve(icon.size() * 3 / 4);
//     uint32_t buffer = 0;
//     int bitsCollected = 0;
//     for (auto s : icon)
//     {
//         if (s == '=' || s == ' ' || s == '\n' || s == '\r') continue;
//         int val = b64toInt(s);
//         ESP_RETURN_ON_FALSE((val >= 0), ESP_ERR_INVALID_ARG, parserTag, "damaged icon");
//         buffer = (buffer << 6) | val;
//         bitsCollected += 6;
//         if (bitsCollected >= 8)
//         {
//             bitsCollected -= 8;
//             out.icon.push_back(static_cast<uint8_t>(buffer >> bitsCollected));
//         }
//     }
//     return ESP_OK;
// }

// esp_err_t layout::parse(const std::string& json, Layout& out)
// {
//     std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(cJSON_Parse(json.c_str()), &cJSON_Delete);
//     ESP_RETURN_ON_FALSE(root, ESP_ERR_INVALID_ARG, parserTag, "invalid JSON");
//     Layout result;
//     const cJSON* name = cJSON_GetObjectItemCaseSensitive(root.get(), "name");
//     if (cJSON_IsString(name)) result.name = name->valuestring;
//     const cJSON* width = cJSON_GetObjectItemCaseSensitive(root.get(), "width");
//     ESP_RETURN_ON_FALSE(cJSON_IsNumber(width) && width->valueint > 0 && width->valueint <= UINT16_MAX,
//                   ESP_ERR_INVALID_ARG, parserTag, "missing or invalid \"width\"");
//     result.width = width->valueint;
//     const cJSON* height = cJSON_GetObjectItemCaseSensitive(root.get(), "height");
//     ESP_RETURN_ON_FALSE(cJSON_IsNumber(height) && height->valueint > 0 && height->valueint <= UINT16_MAX,
//                         ESP_ERR_INVALID_ARG, parserTag, "missing or invalid \"height\"");
//     result.height = height->valueint;
//     const cJSON* icon = cJSON_GetObjectItemCaseSensitive(root.get(), "icon");
//     ESP_RETURN_ON_FALSE(cJSON_IsString(icon), ESP_ERR_INVALID_ARG, parserTag, "missing \"icon\"");
//     ESP_RETURN_ON_ERROR(parseIcon(icon->valuestring, result), parserTag, "decoding icon failed");
//     const size_t expected = size_t(result.width) * result.height * kBytesPerPixel;
//     ESP_RETURN_ON_FALSE(result.icon.size() == expected, ESP_ERR_INVALID_SIZE, parserTag,
//                         "icon has %u bytes, %dx%d RGB888 needs %u",
//                         unsigned(result.icon.size()), result.width, result.height, unsigned(expected));
//     out = std::move(result);
//     return ESP_OK;
// }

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

static bool loadLayout(FILE* file, Layout& out)
{
    using layout::TAG;
    std::string text;
    if (!readLayoutText(file, text)) {ESP_LOGE(TAG, "Cant read the layout, or not enough RAM"); return false;}
    const auto layoutJson = cJSON_Parse(text.c_str());
    std::string().swap(text);   // gives the RAM back
    if (layoutJson == nullptr) {ESP_LOGE(TAG, "No Layout turned"); return false;}
    const auto blocks = cJSON_GetObjectItemCaseSensitive(layoutJson, "blocks");
    if (blocks == nullptr || !cJSON_IsArray(blocks)) {ESP_LOGE(TAG, "There are no blocks !"); cJSON_Delete(layoutJson); return false;}
    out = Layout{};             // the old picture goes first: the new one needs up to 12 KB in one piece
    const auto sysJson = cJSON_GetObjectItemCaseSensitive(layoutJson, "system");
    DisplayConf conf{};
    if (parseSystemData(sysJson, conf))
    {
        // I know that div here / 64 is pointless but maybe in the future i will change matrixes and it would be easier for 
        // me to understand that
        display.set_brightness(conf.brightnes);
        // now the blocks
        out.height = conf.height;
        out.width  = conf.width;
        out.name = conf.version;
    }
    else {ESP_LOGE(TAG, "Error creating sys conf");}
    const cJSON* block = nullptr;
    cJSON_ArrayForEach(block, blocks) {
        auto box = createBox(block, file);
        if (box == nullptr) {
            ESP_LOGE(TAG, "One box is damaged, check!");
            continue;
        }
        out.blocks.push_back(std::move(box));
    }
    cJSON_Delete(layoutJson);
    ESP_LOGI(TAG, "loaded %u blocks, stack left: %u B, free heap: %u B", unsigned(out.blocks.size()),
             unsigned(uxTaskGetStackHighWaterMark(nullptr)), unsigned(esp_get_free_heap_size()));
    return true;
}

bool layout::parseLayout(Layout& out)
{
    return memory.readLayoutFS([&out](FILE* file) { return loadLayout(file, out); });
}
