#pragma once
#include <cstdint>

namespace fonts {

// One character of a font.
struct Glyph
{
    uint16_t codepoint;   // Unicode number of the character: 'A' = 0x41, '°' = 0xB0, 'ą' = 0x105
    uint8_t  width;       // how far to move x after drawing it (the gap before the next letter included)
};

// A bitmap font: every glyph is a cell of `height` rows, all glyphs share one baseline.
//
// Glyph i (glyphs[i]) has its rows at rows[i * height] ... rows[i * height + height - 1], top row first.
// In a row, bit 15 is the leftmost column: column c is lit when (row & (0x8000 >> c)) != 0.
// Lit pixels are always in columns 0 .. width - 1, so a loop over the glyph's width sees all of them.
//
// glyphs[] is sorted by codepoint: printable ASCII 32..126 first, so for those the index is
// codepoint - 32; after them come the extras (°, ², ³, µ and the Polish letters).
struct Font
{
    const char*     name;
    uint8_t         height;       // rows per glyph, the same for every glyph of the font
    uint8_t         ascent;       // rows above the baseline: the baseline is the bottom edge of row ascent - 1
    uint16_t        glyphCount;
    const Glyph*    glyphs;
    const uint16_t* rows;
};

}  // namespace fonts
