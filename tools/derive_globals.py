#!/usr/bin/env python3
"""Derive the v2.0 -> v2.1 data-segment global offset mapping.

For every function pair that is instruction-identical modulo absolute
operands, the k-th data-segment operand in the v2.0 function corresponds to the
k-th one in the v2.1 function.  Votes are collected across all module pairs and
unambiguous mappings are reported.

Usage: derive_globals.py [--tsv PATH]
"""
import re
import sys
import collections
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODULES = [
    (0x00320, 0x00330), (0x04420, 0x042D0), (0x06060, 0x05ED0),
    (0x07CE0, 0x07B60), (0x0C000, 0x0BEA0), (0x0C6B0, 0x0C540),
    (0x0CDB0, 0x0CC40), (0x0D080, 0x0CFA0), (0x0F340, 0x0F300),
    (0x10490, 0x10420), (0x14C60, 0x14D00),
]
LINE = re.compile(r"^0x([0-9a-f]+):([0-9a-f]+) ([0-9a-f]+)\s+(\S+)\s*(.*)$")
DS_LO, DS_HI = 0x1400, 0x1A00


def parse(path, base):
    funcs = []
    cur = None
    for line in open(path, encoding="latin1"):
        m = LINE.match(line)
        if not m or int(m.group(1), 16) != base:
            continue
        if "; FUNC" in line:
            cur = []
            funcs.append(cur)
        if cur is None:
            continue
        mn = m.group(4)
        ops = m.group(5).split(";")[0].strip()
        cur.append((mn, ops))
    return funcs


def strip_checks(seq):
    out = []
    i = 0
    while i < len(seq):
        mn, ops = seq[i]
        if (i + 1 < len(seq) and ((mn == "mov" and ops.startswith("ax, "))
                                  or (mn == "xor" and ops.startswith("ax, ax")))
                and seq[i + 1][0] == "lcall" and seq[i + 1][1].rstrip().endswith("0x244")):
            i += 2
            continue
        out.append(seq[i])
        i += 1
    return out


def shape(mn, ops):
    return mn + " " + re.sub(r"0x[0-9a-f]+", "#", ops)


def ds_operands(seq):
    out = []
    for mn, ops in seq:
        for a in re.findall(r"\[(0x[0-9a-f]{3,4})\]", ops):
            v = int(a, 16)
            if DS_LO <= v < DS_HI:
                out.append(v)
    return out


def main():
    votes = collections.defaultdict(collections.Counter)
    pairs = 0
    for b0, b1 in MODULES:
        a = [strip_checks(f) for f in parse(ROOT / "re" / "oregon_annotated.asm", b0)]
        b = [strip_checks(f) for f in parse(ROOT / "re" / "oregon_v21_annotated.asm", b1)]
        for fa, fb in zip(a, b):
            if [shape(m, o) for m, o in fa] != [shape(m, o) for m, o in fb]:
                continue
            pairs += 1
            ga, gb = ds_operands(fa), ds_operands(fb)
            if len(ga) != len(gb):
                continue
            for x, y in zip(ga, gb):
                votes[x][y] += 1
    rows = []
    for x in sorted(votes):
        (y, n), *rest = votes[x].most_common()
        if rest and rest[0][1] == n:
            continue
        rows.append((x, y, n))
    print(f"# matched function pairs: {pairs}")
    print(f"# unambiguous globals: {len(rows)}")
    for x, y, n in rows:
        print(f"{x:#06x} -> {y:#06x}  (+{y - x:#05x})  votes {n}")
    if "--tsv" in sys.argv:
        out = Path(sys.argv[sys.argv.index("--tsv") + 1])
        out.write_text("v20\tv21\tvotes\n" + "".join(
            f"{x:#06x}\t{y:#06x}\t{n}\n" for x, y, n in rows))
        print(f"wrote {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
