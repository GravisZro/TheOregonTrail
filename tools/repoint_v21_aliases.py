#!/usr/bin/env python3
"""
LEGACY (2026-12-22): the v2.1 tree now uses `UINIT.PAS` with semantic
names (`UInit.SoundFlag`, etc.); this re-pointer targets the old
`UGlobals.G_XXXX` form.

Re-point `UGlobals.G_XXXX` aliases in the v2.1 units to the v2.1 layout.

Uses the same piecewise data-segment shift as tools/generate_v21_globals.py:

    < 0x0C50        : +0x000
    0x0C50..0x0F12  : -0x090
    >= 0x0F13       : +0x172

Usage: repoint_v21_aliases.py [--check]
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UNIT_DIR = ROOT / "pascal" / "v2.1"
LOW_BLOCKS = [(0x0000, 0x0000), (0x0C50, -0x0090), (0x0F13, 0x0172)]
MAP = ROOT / "re" / "v21_global_map.tsv"


def derive_blocks():
    pairs = []
    for line in MAP.read_text().splitlines():
        f = line.split("\t")
        if len(f) < 2 or f[0].startswith("v20"):
            continue
        pairs.append((int(f[0], 16), int(f[1], 16)))
    blocks = list(LOW_BLOCKS)
    prev = None
    for a, b in sorted(pairs):
        d = b - a
        if d != prev:
            if a >= 0x1400:
                blocks.append((a, d))
            prev = d
    return blocks


BLOCKS = derive_blocks()
PATTERN = re.compile(r"UGlobals\.G_([0-9A-F]{4})")


def delta(off):
    for start, d in reversed(BLOCKS):
        if off >= start:
            return d
    return 0


def main():
    check = "--check" in sys.argv
    changed = 0
    for path in sorted(UNIT_DIR.glob("*.PAS")):
        if path.name == "UGLOBALS.PAS":
            continue
        text = path.read_text()
        new = PATTERN.sub(lambda m: f"UGlobals.G_{int(m.group(1), 16) + delta(int(m.group(1), 16)):04X}", text)
        if new != text:
            changed += 1
            if check:
                print(f"would update {path.name}")
            else:
                path.write_text(new)
                print(f"updated {path.name}")
    if not changed:
        print("nothing to do")
    return 0


if __name__ == "__main__":
    sys.exit(main())
