#!/usr/bin/env python3
"""
LEGACY (2026-12-22): the v2.0 tree now uses a single `uinit.pas` unit
with semantic names, so there is no `UGlobals.G_XXXX` alias set to segment.

Infer a candidate v2.0 unit-block segmentation.

The reconstructed v2.0 layout is one contiguous UGLOBALS block.  The original
source declared these stores in several units, so this tool searches for the
smallest sequence of contiguous blocks such that every store in a block lists
the block's owner among its `absolute UGlobals.G_XXXX` aliases.

This is a hypothesis generator, not proof: the DP minimises the number of
blocks plus the number of stores assigned to a non-preferred owner.  The result is written to
re/v20_unit_blocks.tsv for comparison with the v2.1 block order and with any
future symbol-table evidence.

Usage:
  python3 tools/segment_v20_blocks.py
"""

from __future__ import annotations

import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
V20 = ROOT / "pascal" / "v2.0"
TABLE = ROOT / "re" / "v20_unit_vars.tsv"
OUT = ROOT / "re" / "v20_unit_blocks.tsv"

PRIORITY = [
    "UUI", "UHUNT", "UARRIVAL", "UIMAGE", "UTRAVEL", "USETUP",
    "URIVER", "UOPTIONS", "USAVE", "UMGMT", "ULEARN", "OREGON",
]
RANGE_START = 0x1400
RANGE_END = 0x189E


def parse_aliases():
    aliases = defaultdict(set)
    for p in sorted(V20.glob("*.pas")):
        if p.name.lower() == "uglobals.pas":
            continue
        unit = p.stem.upper()
        for line in p.read_text(encoding="latin1").splitlines():
            m = re.search(
                r"^\s*[A-Za-z_]\w*\s*:\s*.+?\s+absolute\s+UGlobals\.(G_[0-9A-Fa-f]+)\s*;",
                line, re.I,
            )
            if m:
                aliases[m.group(1).upper()].add(unit)
    return aliases


def parse_table():
    rows = []
    for line in TABLE.read_text().splitlines()[1:]:
        p = line.split("\t")
        store, off_s, size_s = p[0], p[1], p[2]
        rows.append((int(off_s, 16), int(size_s, 16), store))
    rows.sort()
    return rows


def owner_key(owner):
    try:
        return PRIORITY.index(owner)
    except ValueError:
        return len(PRIORITY)


def main():
    aliases = parse_aliases()
    rows = parse_table()
    stores = [(off, size, store, aliases.get(store, set()))
              for off, size, store in rows if store.startswith("G_")]

    n = len(stores)
    INF = 10 ** 9
    dp = [INF] * (n + 1)
    prev = [-1] * (n + 1)
    choice = [None] * (n + 1)
    dp[0] = 0
    for i in range(n):
        if dp[i] >= INF:
            continue
        cand = set(stores[i][3])
        for j in range(i, n):
            cand &= stores[j][3]
            if not cand:
                break
            owner = sorted(cand, key=owner_key)[0]
            # Penalise assigning a store to an owner that is not its
            # preferred v2.0 alias; this avoids implausible giant blocks.
            penalty = 0
            for k in range(i, j + 1):
                pref = sorted(stores[k][3], key=owner_key)[0]
                if owner != pref:
                    penalty += 1
            cost = dp[i] + 1 + penalty
            if cost < dp[j + 1]:
                dp[j + 1] = cost
                prev[j + 1] = i
                choice[j + 1] = owner

    blocks = []
    k = n
    while k > 0:
        i = prev[k]
        blocks.append((i, k - 1, choice[k]))
        k = i
    blocks.reverse()

    out = []
    for bi, (i, j, owner) in enumerate(blocks):
        start = stores[i][0]
        end = stores[blocks[bi + 1][0]][0] if bi + 1 < len(blocks) else RANGE_END
        names = [s[2] for s in stores[i:j + 1]]
        out.append((start, end, end - start, owner, names))

    OUT.write_text(
        "start\tend\tsize\towner\tstores\n"
        + "".join(
            f"{start:#06x}\t{end:#06x}\t{size:#05x}\t{owner}\t{','.join(names)}\n"
            for start, end, size, owner, names in out
        )
    )

    print(f"wrote {OUT}")
    print(f"blocks: {len(out)}")
    for start, end, size, owner, names in out:
        print(f"  {start:#06x}-{end:#06x} {size:#05x} {owner:8s} "
              f"{names[0]}..{names[-1]} ({len(names)})")
    print("note: inferred minimum-block segmentation, not proof")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
