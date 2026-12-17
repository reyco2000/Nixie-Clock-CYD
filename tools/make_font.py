"""Convert a TTF to the smooth-font format TFT_eSPI reads, as a C header.

python3 tools/make_font.py Montserrat-Medium.ttf 40 DATE_FONT src/datefont.h
"""
import struct
import sys

from PIL import ImageFont

path, size, name, out = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
font = ImageFont.truetype(path, size)
ascent = -font.getbbox("d", anchor="ls")[1]
descent = font.getbbox("p", anchor="ls")[3]

metrics, bitmaps = b"", b""
chars = [chr(c) for c in range(33, 127)]
for ch in chars:
    mask, (dx, dy) = font.getmask2(ch, mode="L", anchor="ls")
    w, h = mask.size
    metrics += struct.pack(">7i", ord(ch), h, w, round(font.getlength(ch)), -dy, dx, 0)
    bitmaps += bytes(mask)

data = struct.pack(">6i", len(chars), 11, size, 0, ascent, descent) + metrics + bitmaps
rows = ["  " + ",".join(str(b) for b in data[i : i + 24]) for i in range(0, len(data), 24)]
with open(out, "w") as f:
    f.write("#pragma once\n#include <pgmspace.h>\n\n")
    f.write(f"// Montserrat Medium (SIL Open Font License), {size} px. Made by tools/make_font.py.\n")
    f.write(f"const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + "};\n")
print(len(data), "bytes")
