#!/usr/bin/env python3
"""Generate a compact 8x8 bitmap font used by the SDL renderer (the original
BIT8X8.GFT is kept as a C array in assets_data; its proprietary packing is
handled by the fallback renderer)."""
from PIL import Image, ImageDraw, ImageFont
font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 10)
rows = []
for ch in range(32, 127):
    img = Image.new("1", (8, 8), 0)
    d = ImageDraw.Draw(img)
    d.text((0, -1), chr(ch), fill=1, font=font)
    data = []
    for y in range(8):
        b = 0
        for x in range(8):
            if img.getpixel((x, y)):
                b |= 1 << (7 - x)
        data.append(b)
    rows.append(data)
with open("src/font_data.h", "w") as f:
    f.write("#pragma once\n// Generated 8x8 bitmap font (ASCII 32..126), MSB = leftmost pixel.\n")
    f.write("static const unsigned char kFont8x8[95][8] = {\n")
    for data in rows:
        f.write("    {" + ",".join(f"0x{b:02x}" for b in data) + "},\n")
    f.write("};\n")
