#!/usr/bin/env python3
"""
Генерує src/helpers/ui/EinkCyrillicFonts.h для GxEPDDisplay (-D EINK_CYRILLIC_FONT).

Шрифти рендеряться з GNU FreeFont (FreeSans / FreeSansBold) тим самим способом,
що й Adafruit fontconvert (141 DPI, монохромний хінтинг FreeType), тому латиниця
виглядає піксель у піксель як FreeSans9pt7b / FreeSansBold12pt7b / FreeSans18pt7b,
а до неї додано кирилицю та типографські символи.

Залежності: Pillow (з FreeType), fontTools.
  Debian/Ubuntu: apt install fonts-freefont-ttf
Запуск з кореня репозиторію:
  python3 tools/gen_eink_cyrillic_font.py [каталог_з_FreeSans.ttf]
"""
import os
import sys

from fontTools.ttLib import TTFont
from PIL import Image, ImageFont

FONT_DIR = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/truetype/freefont"
OUT = os.path.join(os.path.dirname(__file__), "..", "src", "helpers", "ui", "EinkCyrillicFonts.h")
DPI = 141  # як у Adafruit fontconvert

# Набір символів
CODEPOINTS = (
    list(range(0x20, 0x7F))            # ASCII
    + list(range(0xA0, 0x100))         # Latin-1: ° « » · © № тощо
    + list(range(0x400, 0x530))        # уся кирилиця + Cyrillic Supplement (Ґ ґ Є є І і Ї ї ...)
    + [0x2BC,                          # ʼ український апостроф
       0x2013, 0x2014,                 # – —
       0x2018, 0x2019, 0x201A,         # ‘ ’ ‚
       0x201C, 0x201D, 0x201E,         # “ ” „
       0x2022, 0x2026, 0x2032,         # • … ′
       0x2116,                         # №
       0x20AC, 0x20B4,                 # € ₴
       0x25A1]                         # □ — замінник для символів, яких немає у шрифті
)

# (ім'я C, файл, кегль pt, файл-замінник для відсутніх гліфів, yAdvance з оригінального шрифту Adafruit)
FONTS = [
    ("EinkCyrSans9",      "FreeSans.ttf",     9,  None,           22),
    ("EinkCyrSansBold12", "FreeSansBold.ttf", 12, "FreeSans.ttf", 29),
    ("EinkCyrSans18",     "FreeSans.ttf",     18, None,           42),
]


def render(font, cp, embolden=False):
    ch = chr(cp)
    adv = int(round(font.getlength(ch, mode="1")))
    mask, (ox, oy) = font.getmask2(ch, mode="1", anchor="ls")
    img = Image.new("L", mask.size)
    img.im = mask
    if embolden and mask.size[0] > 0:
        wide = Image.new("L", (mask.size[0] + 1, mask.size[1]))
        wide.paste(img, (0, 0))
        shifted = Image.new("L", wide.size)
        shifted.paste(img, (1, 0))
        # побітове АБО двох копій (зсув на 1 піксель праворуч = штучний жирний)
        px_w, px_s = wide.load(), shifted.load()
        out = Image.new("L", wide.size)
        po = out.load()
        for y in range(wide.size[1]):
            for x in range(wide.size[0]):
                po[x, y] = 255 if (px_w[x, y] or px_s[x, y]) else 0
        img = out
        adv += 1
    bb = img.getbbox()
    if bb is None:  # пробіл і подібні
        return dict(w=0, h=0, xo=0, yo=0, adv=adv, bits=[])
    x0, y0, x1, y1 = bb
    px = img.load()
    bits = [1 if px[x, y] else 0 for y in range(y0, y1) for x in range(x0, x1)]
    # Adafruit fontconvert: yOffset = 1 - bitmap_top, тобто на 1 нижче, ніж дає Pillow
    return dict(w=x1 - x0, h=y1 - y0, xo=ox + x0, yo=oy + y0 + 1, adv=adv, bits=bits)


def pack(bits):
    out, acc, n = [], 0, 0
    for b in bits:
        acc = (acc << 1) | b
        n += 1
        if n == 8:
            out.append(acc)
            acc, n = 0, 0
    if n:
        out.append(acc << (8 - n))
    return out


def build(name, fname, pt, fallback, y_adv):
    path = os.path.join(FONT_DIR, fname)
    size = pt * DPI / 72
    font = ImageFont.truetype(path, size, layout_engine=ImageFont.Layout.BASIC)
    cmap = TTFont(path).getBestCmap()
    fb_font = fb_cmap = None
    if fallback:
        fb_path = os.path.join(FONT_DIR, fallback)
        fb_font = ImageFont.truetype(fb_path, size, layout_engine=ImageFont.Layout.BASIC)
        fb_cmap = TTFont(fb_path).getBestCmap()

    glyphs, bitmap, synth, missing = [], [], [], []
    for cp in sorted(set(CODEPOINTS)):
        if cp in cmap:
            g = render(font, cp)
        elif fb_cmap and cp in fb_cmap:
            g = render(fb_font, cp, embolden=True)
            synth.append(cp)
        else:
            missing.append(cp)
            continue
        data = pack(g["bits"])
        g["off"] = len(bitmap)
        g["cp"] = cp
        bitmap += data
        glyphs.append(g)

    assert len(bitmap) < 65536, "bitmap offset не влазить в uint16_t"
    lines = [f"// {name}: {fname} {pt}pt @ {DPI} DPI, {len(glyphs)} гліфів, {len(bitmap)} байт растру"]
    if synth:
        lines.append("// потовщені зі звичайного шрифту: " + " ".join(f"U+{c:04X}" for c in synth))
    if missing:
        lines.append("// немає у шрифті: " + " ".join(f"U+{c:04X}" for c in missing))
    lines.append(f"static const uint8_t {name}Bitmaps[] PROGMEM = {{")
    for i in range(0, len(bitmap), 16):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in bitmap[i:i + 16]) + ",")
    lines.append("};")
    lines.append(f"static const EinkCyrGlyph {name}Glyphs[] PROGMEM = {{")
    for g in glyphs:
        ch = chr(g["cp"])
        label = ch if ch.isprintable() and ch not in "\\" else "?"
        lines.append(f"  {{0x{g['cp']:04X}, {g['off']}, {g['w']}, {g['h']}, {g['adv']}, {g['xo']}, {g['yo']}}}, // {label}")
    lines.append("};")
    lines.append(f"static const EinkCyrFont {name} = {{ {name}Bitmaps, {name}Glyphs, {len(glyphs)}, {y_adv} }};")
    return "\n".join(lines), len(glyphs), len(bitmap)


def main():
    parts = [
        "// Згенеровано tools/gen_eink_cyrillic_font.py — не редагувати вручну.",
        "// Шрифти: GNU FreeFont (FreeSans, FreeSansBold), GPLv3 with font exception.",
        "#pragma once",
        "",
        "#include <stdint.h>",
        "#ifdef ARDUINO",
        "  #include <Arduino.h>",
        "#endif",
        "#ifndef PROGMEM",
        "  #define PROGMEM",
        "#endif",
        "",
        "struct EinkCyrGlyph {",
        "  uint16_t cp;        // кодова точка Unicode (масив відсортований за нею)",
        "  uint16_t offset;    // зсув у растрі",
        "  uint8_t  w, h;      // розмір растру",
        "  uint8_t  xAdvance;  // крок курсора",
        "  int8_t   xOffset;   // від курсора до лівого краю растру",
        "  int8_t   yOffset;   // від базової лінії до верхнього краю растру",
        "};",
        "",
        "struct EinkCyrFont {",
        "  const uint8_t* bitmap;       // біти рядок за рядком, старший біт першим (як у Adafruit GFXfont)",
        "  const EinkCyrGlyph* glyphs;",
        "  uint16_t count;",
        "  uint8_t yAdvance;            // висота рядка",
        "};",
        "",
    ]
    for f in FONTS:
        text, n, size = build(*f)
        parts.append(text)
        parts.append("")
        print(f"{f[0]}: {n} гліфів, {size} байт растру")
    with open(OUT, "w", encoding="utf-8") as fh:
        fh.write("\n".join(parts))
    print("записано", os.path.normpath(OUT))


if __name__ == "__main__":
    main()
