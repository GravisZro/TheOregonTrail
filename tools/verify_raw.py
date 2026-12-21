#!/usr/bin/env python3
"""Unmasked comparison of a rebuilt v2.1 EXE against the reference image.

Unlike verify_module_bytes.py this does not mask far-call targets or
DS-relative operands.  It strips the MZ header, applies the relocation table
for load segment 0x1010 (the same base extract_lzexe.py uses) and reports
every differing byte, grouped by module using the map's code segments.

Usage:
    python3 tools/verify_raw.py OREGON.EXE OREGON.MAP [--image BIN]
"""

from __future__ import annotations

import argparse
import re
import struct
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_IMAGE = ROOT / "re" / "oregon_v21_unpacked.bin"
LOAD_SEG = 0x1010
LINE = re.compile(r"^\s*([0-9A-F]+)H\s+[0-9A-F]+H\s+([0-9A-F]+)H\s+(\S+)\s+CODE")


def load_exe(path: Path) -> bytes:
    data = path.read_bytes()
    header = struct.unpack_from("<H", data, 8)[0] * 16
    return data[header:]


def relocate(exe: Path) -> bytearray:
    data = exe.read_bytes()
    header = struct.unpack_from("<H", data, 8)[0] * 16
    image = bytearray(data[header:])
    count = struct.unpack_from("<H", data, 6)[0]
    table = struct.unpack_from("<H", data, 0x18)[0]
    for i in range(count):
        off, seg = struct.unpack_from("<HH", data, table + 4 * i)
        pos = seg * 16 + off
        value = struct.unpack_from("<H", image, pos)[0]
        struct.pack_into("<H", image, pos, (value + LOAD_SEG) & 0xFFFF)
    return image


def modules(map_path: Path) -> list[tuple[int, str]]:
    out = []
    for line in map_path.read_text(errors="replace").splitlines():
        m = LINE.match(line)
        if m:
            out.append((int(m.group(1), 16), m.group(3)))
    return sorted(out)


def owner(modules_list, offset: int) -> str:
    name = "?"
    for base, mod in modules_list:
        if base <= offset:
            name = mod
        else:
            break
    return name


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("exe", type=Path)
    ap.add_argument("map", type=Path)
    ap.add_argument("--image", type=Path, default=DEFAULT_IMAGE)
    args = ap.parse_args()

    image = relocate(args.exe)
    ref = args.image.read_bytes()
    mods = modules(args.map)
    diffs = [i for i in range(min(len(image), len(ref))) if image[i] != ref[i]]

    print(f"flat size {len(image):#x}, reference {len(ref):#x}")
    print(f"differing bytes: {len(diffs)}")
    counts = Counter(owner(mods, i) for i in diffs)
    for name, count in counts.most_common():
        print(f"  {name:12s} {count}")

    runs = []
    if diffs:
        start = prev = diffs[0]
        for i in diffs[1:]:
            if i == prev + 1:
                prev = i
            else:
                runs.append((start, prev))
                start = prev = i
        runs.append((start, prev))
    for a, b in runs:
        print(
            f"  {a:#07x}..{b:#07x} {owner(mods, a):12s} "
            f"ours={image[a:b+1].hex()} ref={ref[a:b+1].hex()}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
