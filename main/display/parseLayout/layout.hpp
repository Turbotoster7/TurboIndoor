#pragma once
#include <string>
#include <string_view>
#include <cstdint>
#include <vector>
#include "esp_check.h"
#include "esp_err.h"

struct Layout
{
    std::string name{};
    uint16_t width{};
    uint16_t height{};
    std::vector<uint8_t> icon{};
};

namespace layout
{
    // Icon pixels are packed RGB888: R, G, B, R, G, B, ... row by row
    inline constexpr size_t kBytesPerPixel = 3;
    esp_err_t parseIcon(std::string_view icon, Layout& out);
    esp_err_t parse(const std::string& json, Layout& out);
    //esp_err_t deparse(std::string& outFile, const Layout& out);
    esp_err_t loadFromFile(const char* path, std::string& json);
    //esp_err_t saveToFile(const char* path, const Layout& out, std::string& outFile);
}

/// im afkfor 15mins 10:20 