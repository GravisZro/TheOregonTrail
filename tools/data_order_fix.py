#!/usr/bin/env python3
"""Suggest declaration swaps to fix DATA-segment ordering (v2.1).

Algorithm (per build round):

  1. Each tracked declaration has a unique byte *signature* and a *target*
     DATA offset (where that signature occurs in the original image).
  2. Scan the freshly built EXE's DATA segment for each signature to get its
     *current* offset.
  3. For every declaration whose current != target:
       - if another tracked declaration is currently sitting exactly at the
         target offset, emit a SWAP of their declaration positions;
       - otherwise mark it SKIP for this round (it may become swappable after
         other declarations move).
  4. Apply the swaps in the source declaration order and rebuild.

Signatures are given as a TSV:  name <TAB> hex-bytes

The DATA base/default sizes are read from the linker MAP.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMAGE = ROOT / "re" / "oregon_v21_unpacked.bin"
DS_BASE = 0x23480
DS_SIZE = 0x1580

LINE = re.compile(r"^\s*([0-9A-F]+)H\s+[0-9A-F]+H\s+([0-9A-F]+)H\s+(\S+)\s+DATA")


def data_base(map_path):
    for line in open(map_path):
        m = LINE.match(line)
        if m and m.group(3) == "DATA":
            return int(m.group(1), 16)
    raise SystemExit("no DATA segment in map")


def load_signatures(path):
    out = []
    for line in open(path):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        name, sig = line.split("\t")
        out.append((name, bytes.fromhex(sig)))
    return out


def find(data, sig, start=0):
    i = data.find(sig, start)
    return i


def main():
    if len(sys.argv) < 3:
        raise SystemExit("usage: data_order_fix.py EXE MAP [SIGS.tsv]")
    exe = Path(sys.argv[1]).read_bytes()
    hdr = int.from_bytes(exe[8:10], "little") * 16
    load = exe[hdr:]
    base = data_base(sys.argv[2])
    sigs = load_signatures(sys.argv[3] if len(sys.argv) > 3
                           else ROOT / "re" / "v21_data_signatures.tsv")

    image = IMAGE.read_bytes()
    target = {}
    for name, sig in sigs:
        off = find(image, sig, DS_BASE)
        if off < 0:
            print(f"WARN target not found: {name}")
            continue
        target[name] = off - DS_BASE

    current = {}
    for name, sig in sigs:
        off = find(load, sig, base)
        if off < 0:
            print(f"WARN current not found: {name}")
            continue
        current[name] = off - base

    at = {v: k for k, v in current.items()}
    swaps, rest = [], []
    for name, tgt in target.items():
        if current.get(name) == tgt:
            continue
        other = at.get(tgt)
        if other is not None and other != name:
            swaps.append((name, tgt, other))
        else:
            # delta = target - current; most negative (currently too late)
            # sorts first, i.e. move the most-too-late declaration earliest.
            rest.append((tgt - current.get(name, 0), name, tgt,
                         current.get(name, -1)))

    print(f"{'name':28s} {'current':>7s} {'target':>7s} {'delta':>8s}")
    for name in target:
        cur = current.get(name, -1)
        d = cur - target[name] if cur >= 0 else None
        mark = "OK" if cur == target[name] else "  "
        print(f"{name:28s} {cur:#7x} {target[name]:#7x} "
              f"{d if d is None else f'{d:+#x}':>8s} {mark}")
    print()
    if swaps:
        print("SWAP (a declaration currently occupies the target):")
        for a, tgt, b in swaps:
            print(f"  {a} (target {tgt:#x}) <-> {b} (currently at {tgt:#x})")
    if rest:
        rest.sort(key=lambda x: x[0])
        print("PLACEMENT ORDER (delta = target - current, most negative first):")
        print("  place these declarations in this order (most too-late first);")
        print("  declarations already OK stay put and anchor the sequence")
        for d, name, tgt, cur in rest:
            print(f"  {name:24s} cur {cur:#7x} target {tgt:#7x} delta {d:+#x}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
