#pragma once
#include <string>
#include <string_view>
#include <cstdint>
#include <vector>
#include "esp_check.h"
#include "esp_err.h"
#include "display/blocks/blocks.hpp"

struct Layout
{
    std::string name{};
    uint16_t width{};
    uint16_t height{};
    std::vector<std::unique_ptr<Box>> blocks{};
};

namespace layout
{
    static constexpr const char* TAG = "LAYOUT";
    // Icon pixels are packed RGB888: R, G, B, R, G, B, ... row by row
    inline constexpr size_t kBytesPerPixel = 3;
    // old - unused
    // esp_err_t parseIcon(std::string_view icon, Layout& out);
    // esp_err_t parse(const std::string& json, Layout& out);
    //esp_err_t deparse(std::string& outFile, const Layout& out);
    esp_err_t loadFromFile(const char* path, std::string& json);
    //esp_err_t saveToFile(const char* path, const Layout& out, std::string& outFile);
    bool parseLayout(Layout& out);
}

/// im afkfor 15mins 10:20 