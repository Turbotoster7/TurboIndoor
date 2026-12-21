#!/usr/bin/env python3
"""Generate the bitmap font headers in main/display/bitmaps/ from BDF and TTF sources.

Usage:
    python tools/gen_fonts.py <source dir> [<output dir>]

The source dir must contain these files (they are not kept in the repo):
    4x6.bdf, 5x7.bdf, 6x12.bdf   X11 misc-fixed, public domain
                                 https://www.cl.cam.ac.uk/~mgk25/download/ucs-fonts.tar.gz
    rainyhearts.ttf              "Rainy Hearts" by Camellina, 16 px pixel font, "100% Free"
                                 https://www.dafont.com/rainyhearts.font

Every font gets the same character set: printable ASCII (32..126) plus the degree sign,
superscript 2 and 3, micro and the Polish letters. Each glyph is stored as a full cell:
`height` rows of uint16_t, bit 15 = leftmost column, so every glyph of a font has the same
height and shares one baseline. Needs Pillow for the TTF font.
"""
import re
import sys
from pathlib import Path

EXTRA = "°²³µÓóĄąĆćĘęŁłŃńŚśŹźŻż"
CODEPOINTS = list(range(32, 127)) + sorted(ord(c) for c in EXTRA)
HEARTS = [0x2661, 0x2665]   # ♡ ♥, only in Rainy Hearts

RAINY_NOTE = ("Rainy Hearts draws Ą Ć Ę Ł Ń Ś Ź Ż (and lowercase), °, ², ³ and µ as hearts; "
              "those are rebuilt here, and two hearts are kept as ♡ U+2661 and ♥ U+2665")

# name in C++, source file, kind, (TTF only) pixel size, description for the header
FONTS = [
    ("font4x6", "4x6.bdf", "bdf", None, "X11 misc-fixed 4x6, public domain"),
    ("font5x7", "5x7.bdf", "bdf", None, "X11 misc-fixed 5x7, public domain"),
    ("font6x12", "6x12.bdf", "bdf", None, "X11 misc-fixed 6x12, public domain"),
    ("fontRainyHearts", "rainyhearts.ttf", "ttf", 16,
     "Rainy Hearts by Camellina (dafont.com/rainyhearts.font), 100% Free, \"feel free to use\".\n// "
     + RAINY_NOTE + "."),
]


# A glyph is (advance, {(col, y)}), where y counts rows UP from the baseline:
# y = 0 is the row sitting on the baseline, y = -1 the first row below it.

def load_bdf(path):
    text = path.read_text(encoding="latin-1")
    glyphs = {}
    for block in re.findall(r"STARTCHAR.*?ENDCHAR", text, re.S):
        cp = int(re.search(r"ENCODING (-?\d+)", block).group(1))
        if cp not in CODEPOINTS:
            continue
        advance = int(re.search(r"DWIDTH (\d+)", block).group(1))
        w, h, xoff, yoff = map(int, re.search(r"BBX (-?\d+) (-?\d+) (-?\d+) (-?\d+)", block).group(1, 2, 3, 4))
        lines = block.split("BITMAP", 1)[1].split()[:h]
        pixels = set()
        for i, hexrow in enumerate(lines):
            bits = int(hexrow, 16)
            nbits = len(hexrow) * 4
            for c in range(w):
                if bits & (1 << (nbits - 1 - c)):
                    pixels.add((xoff + c, yoff + h - 1 - i))
        glyphs[cp] = (advance, pixels)
    return glyphs


def load_ttf(path, size):
    from PIL import Image, ImageDraw, ImageFont

    font = ImageFont.truetype(str(path), size)
    glyphs = {}
    ox, base = 16, 32
    for cp in CODEPOINTS:
        ch = chr(cp)
        advance = font.getlength(ch)
        if advance != int(advance):
            sys.exit(f"{path.name}: advance of U+{cp:04X} is {advance}, not a whole pixel")
        crisp = None
        for mode in ("1", "L"):
            img = Image.new("L", (64, 64), 0)
            draw = ImageDraw.Draw(img)
            draw.fontmode = mode
            draw.text((ox, base), ch, font=font, fill=255, anchor="ls")
            px = img.load()
            values = {px[x, y] for x in range(64) for y in range(64)}
            on = {(x - ox, base - 1 - y) for x in range(64) for y in range(64) if px[x, y] > 127}
            if mode == "1":
                crisp = on
            elif not values <= {0, 255} or on != crisp:
                # anti-aliased pixels mean the outline is off the pixel grid at this size
                sys.exit(f"{path.name}: U+{cp:04X} does not sit on the pixel grid at {size} px")
        glyphs[cp] = (int(advance), crisp)
    return glyphs


def art(rows, x0, ytop):
    """Pixels of a small ASCII-art picture: rows top to bottom, '#' lit, top row at y = ytop."""
    return {(x0 + x, ytop - i) for i, row in enumerate(rows) for x, c in enumerate(row) if c == "#"}


def fix_rainy_hearts(glyphs):
    """Rebuild the glyphs Rainy Hearts draws as hearts, in the font's own style."""
    def px(ch):
        return glyphs[ord(ch)][1]

    def center(ch):
        xs = [x for x, _ in px(ch)]
        return (min(xs) + max(xs)) // 2

    def stem(ch):
        return min(x for x, _ in px(ch))

    def accent(accented, base):
        # the accent is what Ó has and O has not, relative to the letter's centre
        marks = px(accented) - px(base)
        if len(marks) != 2:
            sys.exit(f"Rainy Hearts: expected a 2-pixel accent on {accented}, got {sorted(marks)}")
        c = center(base)
        return {(x - c, y) for x, y in marks}

    def put(target, base, extra):
        adv, pixels = glyphs[ord(base)]
        glyphs[ord(target)] = (adv, pixels | extra)

    def over(base, offsets):
        c = center(base)
        return {(c + dx, y) for dx, y in offsets}

    def ogonek(base):
        # a hook under the right end of the letter's bottom row: down-left, then back right
        r = max(x for x, y in px(base) if y == 0)
        return {(r - 1, -1), (r - 1, -2), (r, -3)}

    hearts = {0x2661: glyphs[0xB0], 0x2665: glyphs[0x141]}   # outline and filled heart, as drawn

    acute_upper = accent("Ó", "O")
    acute_lower = accent("ó", "o")
    dot_upper = {min(acute_upper, key=lambda p: p[1])}        # the lower pixel of the acute
    dot_lower = {min(acute_lower, key=lambda p: p[1])}

    for target, base in zip("ĆŃŚŹ", "CNSZ"):
        put(target, base, over(base, acute_upper))
    for target, base in zip("ćńśź", "cnsz"):
        put(target, base, over(base, acute_lower))
    put("Ż", "Z", over("Z", dot_upper))
    put("ż", "z", over("z", dot_lower))
    for target, base in zip("ĄąĘę", "AaEe"):
        put(target, base, ogonek(base))
    s = stem("L")
    put("Ł", "L", {(s - 1, 3), (s + 1, 5)})                   # slash through the stem
    s = stem("l")
    put("ł", "l", {(s - 1, 4), (s + 1, 6)})
    s = stem("u")
    put("µ", "u", {(s, 0), (s, -1), (s, -2)})                 # u with the left stem going down

    cap_top = max(y for _, y in px("O"))
    glyphs[0xB0] = (6, art([".##.",
                            "#..#",
                            "#..#",
                            ".##."], 1, cap_top))
    glyphs[0xB2] = (5, art([".#.",
                            "#.#",
                            "..#",
                            ".#.",
                            "###"], 1, cap_top))
    glyphs[0xB3] = (5, art(["###",
                            "..#",
                            ".#.",
                            "..#",
                            "##."], 1, cap_top))
    glyphs.update(hearts)


def char_label(cp):
    if cp == 32:
        return "' ' space"
    return f"'{chr(cp)}'"


def emit(name, desc, glyphs, codepoints):
    missing = [cp for cp in codepoints if cp not in glyphs]
    if missing:
        sys.exit(f"{name}: missing " + ", ".join(f"U+{cp:04X}" for cp in missing))
    glyphs = {cp: glyphs[cp] for cp in codepoints}

    # Keep every lit pixel inside columns 0..width-1, so drawing code needs no per-glyph offset.
    # A glyph whose tail reaches left of its origin (Rainy Hearts 'j' and ';') moves right and
    # grows by the same amount; one that sticks out on the right just grows.
    for cp, (adv, px) in list(glyphs.items()):
        if px:
            shift = max(0, -min(x for x, _ in px))
            px = {(x + shift, y) for x, y in px}
            adv = max(adv + shift, max(x for x, _ in px) + 1)
            glyphs[cp] = (adv, px)
        if adv > 16:
            sys.exit(f"{name}: U+{cp:04X} is {adv} px wide, a uint16_t row holds 16")
    width_max = max(adv for adv, _ in glyphs.values())

    all_px = [p for _, px in glyphs.values() for p in px]
    top = max(y for _, y in all_px)       # highest row above the baseline
    bottom = min(y for _, y in all_px)    # lowest row below the baseline
    ascent = top + 1                      # rows from the top of the cell down to the baseline
    height = top - bottom + 1

    out = []
    out.append("// GENERATED FILE: do not edit by hand. Regenerate with tools/gen_fonts.py.")
    out.append(f"// Source: {desc}")
    out.append(f"// Cell: {height} rows, ascent {ascent} (rows above the baseline), widest glyph {width_max} px.")
    out.append("// Each glyph is `height` rows of uint16_t; bit 15 is the leftmost column.")
    out.append("#pragma once")
    out.append('#include "font.hpp"')
    out.append("")
    out.append("namespace fonts {")
    out.append("")
    out.append(f"inline constexpr Glyph {name}Glyphs[] = {{")
    for cp in codepoints:
        adv, _ = glyphs[cp]
        out.append(f"    {{0x{cp:04X}, {adv:2d}}},   // {char_label(cp)}")
    out.append("};")
    out.append("")
    out.append(f"inline constexpr uint16_t {name}Rows[] = {{")
    for i, cp in enumerate(codepoints):
        adv, px = glyphs[cp]
        out.append(f"    // [{i}] U+{cp:04X} {char_label(cp)}, width {adv}")
        for y in range(top, bottom - 1, -1):
            bits = 0
            pic = ""
            for x in range(adv):
                on = (x, y) in px
                pic += "#" if on else "."
                if on:
                    bits |= 0x8000 >> x
            out.append(f"    0x{bits:04X},   // {pic}")
    out.append("};")
    out.append("")
    out.append(f"inline constexpr Font {name} {{")
    out.append(f'    "{name}",')
    out.append(f"    {height},   // height")
    out.append(f"    {ascent},   // ascent")
    out.append(f"    {len(codepoints)},   // glyphCount")
    out.append(f"    {name}Glyphs,")
    out.append(f"    {name}Rows,")
    out.append("};")
    out.append("")
    out.append("}  // namespace fonts")
    out.append("")
    return "\n".join(out), height, ascent, width_max


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    src = Path(sys.argv[1])
    dst = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parent.parent / "main/display/bitmaps"
    for name, file, kind, size, desc in FONTS:
        path = src / file
        codepoints = CODEPOINTS
        if kind == "bdf":
            glyphs = load_bdf(path)
        else:
            glyphs = load_ttf(path, size)
            fix_rainy_hearts(glyphs)
            codepoints = CODEPOINTS + HEARTS
        text, height, ascent, width_max = emit(name, desc, glyphs, codepoints)
        (dst / f"{name}.hpp").write_text(text, encoding="utf-8", newline="\n")
        print(f"{name}.hpp: {len(codepoints)} glyphs, height {height}, ascent {ascent}, widest {width_max}")


if __name__ == "__main__":
    main()
