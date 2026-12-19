#!/usr/bin/env python3
"""Per-function comparison of a v2.0 module against its v2.1 counterpart.

Both annotated disassemblies are split into functions (the `; FUNC` markers)
and paired by ordinal position.  For each pair the normalised instruction
sequences are compared, so shifts caused by string/data size changes do not
disturb the alignment of the following functions.

Normalisation masks absolute data addresses and far-call targets, and the
v2.0-only stack-check pairs are dropped.

Usage: func_diff.py MODULE [--full]
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODULES = {
    "OREGON":   (0x00000, 0x00000),
    "UTRAVEL":  (0x00320, 0x00330),
    "URIVER":   (0x04420, 0x042D0),
    "UHUNT":    (0x06060, 0x05ED0),
    "UARRIVAL": (0x07CE0, 0x07B60),
    "UMGMT":    (0x0C000, 0x0BEA0),
    "ULEARN":   (0x0C6B0, 0x0C540),
    "USAVE":    (0x0CDB0, 0x0CC40),
    "USETUP":   (0x0D080, 0x0CFA0),
    "UOPTIONS": (0x0F340, 0x0F300),
    "UUI":      (0x10490, 0x10420),
    "UIMAGE":   (0x14C60, 0x14D00),
}
LINE = re.compile(r"^0x([0-9a-f]+):([0-9a-f]+) ([0-9a-f]+)\s+(\S+)\s*(.*)$")


def parse(path, base):
    rows = []
    for line in open(path, encoding="latin1"):
        m = LINE.match(line)
        if not m or int(m.group(1), 16) != base:
            continue
        rows.append((int(m.group(2), 16), m.group(4), m.group(5).split(";")[0].strip(),
                     "; FUNC" in line))
    # drop stack checks
    out = []
    i = 0
    while i < len(rows):
        if (i + 1 < len(rows) and (rows[i][1] == "mov" and rows[i][2].startswith("ax, ")) or (rows[i][1] == "xor" and rows[i][2].startswith("ax, ax"))
                and rows[i + 1][1] == "lcall" and rows[i + 1][2].rstrip().endswith("0x244")):
            i += 2
            continue
        out.append(rows[i])
        i += 1
    return out


def norm(mn, ops):
    ops = re.sub(r"\b0x[0-9a-f]{2,}\b", "I", ops)
    if mn in ("lcall", "ljmp"):
        return mn + " far"
    return f"{mn} {ops}"


def split_funcs(rows):
    funcs = []
    cur = None
    for ip, mn, ops, isf in rows:
        if isf:
            cur = [ip, []]
            funcs.append(cur)
        if cur is not None:
            cur[1].append(norm(mn, ops))
    return funcs


def main():
    name = sys.argv[1]
    full = "--full" in sys.argv
    b0, b1 = MODULES[name]
    a = split_funcs(parse(ROOT / "re" / "oregon_annotated.asm", b0))
    b = split_funcs(parse(ROOT / "re" / "oregon_v21_annotated.asm", b1))
    print(f"# {name}: {len(a)} v2.0 funcs vs {len(b)} v2.1 funcs")
    same = 0
    for i in range(min(len(a), len(b))):
        if a[i][1] == b[i][1]:
            same += 1
            continue
        print(f"\n## func#{i} v2.0@{a[i][0]:04x} ({len(a[i][1])} insns) "
              f"v2.1@{b[i][0]:04x} ({len(b[i][1])} insns)")
        if full:
            for k in range(max(len(a[i][1]), len(b[i][1]))):
                x = a[i][1][k] if k < len(a[i][1]) else "-"
                y = b[i][1][k] if k < len(b[i][1]) else "-"
                if x != y:
                    print(f"   {k:4d}  - {x}\n         + {y}")
    print(f"\n# identical functions: {same}/{min(len(a), len(b))}")


if __name__ == "__main__":
    main()
