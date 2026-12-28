// AI - GENERATED ICONS
#pragma once
// Weather icons, 16x16. They live in flash: constexpr, so they take no RAM.
// One letter = one pixel, '.' = nothing is drawn. The colours of the letters are in color().
#include <array>
#include <cstdint>

namespace weatherIcons {

constexpr uint8_t size = 16;

struct Icon
{
    const char* rows[size];     // rows[y][x]
};

// R, G, B of a letter
constexpr std::array<uint8_t, 3> color(char letter)
{
    switch (letter)
    {
        case 'Y': return {255, 200, 0};         // sun, lightning
        case 'O': return {255, 120, 0};         // sun rays
        case 'M': return {255, 235, 150};       // moon
        case 'W': return {235, 240, 245};       // cloud, stars
        case 'G': return {120, 130, 145};       // shadow, dark cloud, fog
        case 'D': return {65, 75, 95};          // shadow of a dark cloud
        case 'B': return {30, 120, 255};        // rain
        case 'C': return {130, 215, 255};       // snow
        default:  return {0, 0, 0};
    }
}

// clear sky, day
inline constexpr Icon sun{{
    ".......OO.......",
    ".......OO.......",
    "..O..........O..",
    "...O........O...",
    "......YYYY......",
    ".....YYYYYY.....",
    "....YYYYYYYY....",
    "OO..YYYYYYYY..OO",
    "OO..YYYYYYYY..OO",
    "....YYYYYYYY....",
    ".....YYYYYY.....",
    "......YYYY......",
    "...O........O...",
    "..O..........O..",
    ".......OO.......",
    ".......OO.......",
}};

// clear sky, night
inline constexpr Icon moon{{
    "................",
    "......MM........",
    "....MMM.........",
    "...MMM......W...",
    "..MMMM.....WWW..",
    ".MMMM.......W...",
    ".MMMM...........",
    ".MMMM...........",
    ".MMMMM..........",
    ".MMMMM........W.",
    ".MMMMMM.........",
    "..MMMMMMM...M...",
    "...MMMMMMMMM....",
    "....MMMMMMM.....",
    "......MMM.......",
    "................",
}};

// some clouds, day
inline constexpr Icon partlyDay{{
    "..........OO....",
    "......O.......O.",
    "................",
    ".........YYYY...",
    "........YYYYYY..",
    ".....O..YYYYYY.O",
    "........YYYYYY.O",
    "........YYYYYY..",
    "....WWW..YYYY...",
    "..WWWWWWW.......",
    ".WWWWWWWWWW.....",
    "WWWWWWWWWWWW....",
    "WWWWWWWWWWWW....",
    "GWWWWWWWWWWG....",
    ".GGGGGGGGGG.....",
    "................",
}};

// some clouds, night
inline constexpr Icon partlyNight{{
    "................",
    ".........M......",
    ".......MM.......",
    "......MMM.......",
    "......MMM.......",
    "......MMM.......",
    "......MMMM......",
    ".......MMMM.....",
    "....WWW..MMMMM..",
    "..WWWWWWW..MM...",
    ".WWWWWWWWWW.....",
    "WWWWWWWWWWWW....",
    "WWWWWWWWWWWW....",
    "GWWWWWWWWWWG....",
    ".GGGGGGGGGG.....",
    "................",
}};

// overcast
inline constexpr Icon cloud{{
    "................",
    "................",
    "................",
    "................",
    "......WWWW......",
    "....WWWWWWWW....",
    "...WWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    "WWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWW",
    "GWWWWWWWWWWWWWWG",
    ".GGGGGGGGGGGGGG.",
    "................",
    "................",
    "................",
    "................",
}};

// fog
inline constexpr Icon fog{{
    "................",
    "......WWWW......",
    "....WWWWWWWW....",
    "...WWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    "WWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWW",
    "................",
    ".GGGGGGGGGGGG...",
    "................",
    "...GGGGGGGGGGGGG",
    "................",
    "GGGGGGGGGGGG....",
    "................",
    "....GGGGGGGGGGG.",
    "................",
}};

// drizzle
inline constexpr Icon drizzle{{
    "......WWWW......",
    "....WWWWWWWW....",
    "...WWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    "WWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWW",
    "GWWWWWWWWWWWWWWG",
    ".GGGGGGGGGGGGGG.",
    "................",
    "................",
    "...B....B....B..",
    "................",
    "................",
    ".....B....B.....",
    "................",
    "................",
}};

// rain
inline constexpr Icon rain{{
    "......GGGG......",
    "....GGGGGGGG....",
    "...GGGGGGGGGGG..",
    ".GGGGGGGGGGGGGG.",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DGGGGGGGGGGGGGGD",
    ".DDDDDDDDDDDDDD.",
    "................",
    "....B....B....B.",
    "...B....B....B..",
    "..B....B....B...",
    ".....B....B.....",
    "....B....B......",
    "...B....B.......",
    "................",
}};

// snow
inline constexpr Icon snow{{
    "......WWWW......",
    "....WWWWWWWW....",
    "...WWWWWWWWWWW..",
    ".WWWWWWWWWWWWWW.",
    "WWWWWWWWWWWWWWWW",
    "WWWWWWWWWWWWWWWW",
    "GWWWWWWWWWWWWWWG",
    ".GGGGGGGGGGGGGG.",
    "................",
    "...C........C...",
    "..CCC......CCC..",
    "...C........C...",
    ".......C........",
    "......CCC.......",
    "..C....C.....C..",
    "................",
}};

// thunderstorm
inline constexpr Icon storm{{
    "......GGGG......",
    "....GGGGGGGG....",
    "...GGGGGGGGGGG..",
    ".GGGGGGGGGGGGGG.",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DGGGGGGGGGGGGGGD",
    ".DDDDDDDDDDDDDD.",
    ".......YYY......",
    ".......YY.......",
    "...B..YY......B.",
    "..B..YYYYY...B..",
    ".B.....YY...B...",
    "......YY........",
    "......Y.........",
    "................",
}};

// no weather yet
inline constexpr Icon noData{{
    "................",
    "................",
    "......DDDD......",
    "....DDDDDDDD....",
    "...DDDWWWDDDDD..",
    ".DDDDWDDDWDDDDD.",
    "DDDDDDDDDWDDDDDD",
    "DDDDDDDWWDDDDDDD",
    "DDDDDDDWDDDDDDDD",
    "DDDDDDDDDDDDDDDD",
    "DDDDDDDWDDDDDDDD",
    ".DDDDDDDDDDDDDD.",
    ".DDDDDDDDDDDDDD.",
    "................",
    "................",
    "................",
}};

}  // namespace weatherIcons
