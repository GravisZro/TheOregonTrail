#!/usr/bin/env python3
"""Extract immutable gameplay tables (landmarks, date names, animal table) from
the unpacked original image into src/lib/game_data.h."""
import os, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data = open(os.path.join(ROOT, "re", "oregon_unpacked.bin"), "rb").read()
DS = 0x22310
blob = data[DS:DS + 0x1520]
marks = []
for i in range(18):
    start = 0x896 + i * 0x25
    rec = blob[start:start + 0x25]
    L = rec[0]
    name = rec[1:1 + L].decode("latin1")
    f = blob[0x8b2 + i * 0x25:0x8b2 + i * 0x25 + 9]
    marks.append((name, list(f)))

def cs(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

with open(os.path.join(ROOT, "src", "lib", "game_data.h"), "w") as out:
    out.write("#pragma once\n#include <cstdint>\n#include <cstddef>\n\n")
    out.write("// Extracted from re/oregon_unpacked.bin, DS:0x896 (landmark records, stride 0x25).\n")
    out.write("struct LandmarkDef {\n")
    out.write("    const char* name;\n")
    out.write("    uint8_t field0;      // DS:0x8b2 (20 for early landmarks, 12 afterwards)\n")
    out.write("    uint8_t next;        // DS:0x8b3 default next landmark index\n")
    out.write("    uint8_t alt_next;    // DS:0x8b4 alternate branch index (0 = none)\n")
    out.write("    uint8_t distance;    // DS:0x8b5 miles to next landmark\n")
    out.write("    uint8_t alt_distance;// DS:0x8b6 miles for alternate branch\n")
    out.write("    uint16_t map_x;      // DS:0x8b7\n")
    out.write("    uint16_t map_y;      // DS:0x8b9\n")
    out.write("};\n")
    out.write("static const LandmarkDef kLandmarks[18] = {\n")
    for name, f in marks:
        out.write("    {%s, %d, %d, %d, %d, %d, %d, %d},\n" % (
            cs(name), f[0], f[1], f2 := f[2], f[3], f[4],
            f[5] | (f[6] << 8), f[7] | (f[8] << 8)))
    out.write("};\n\n")
    out.write("static const char* const kMonthNames[12] = {\n")
    months = []
    off = 0x6cc
    for i in range(12):
        L = blob[off]; months.append(blob[off+1:off+1+L].decode()); off += 11
    out.write("    " + ", ".join(cs(m) for m in months) + "\n};\n\n")
    out.write("// DS:0x354 animal speed / direction table used by hunting (8 signed pairs).\n")
    out.write("struct AnimalVelocity { int16_t a; int16_t b; };\n")
    out.write("static const AnimalVelocity kAnimalVelocities[4] = {\n")
    for i in range(4):
        a, b = struct.unpack_from("<hh", blob, 0x354 + i * 4)
        out.write(f"    {{{a}, {b}}},\n")
    out.write("};\n")
print("wrote src/lib/game_data.h")
