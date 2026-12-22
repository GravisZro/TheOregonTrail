#!/usr/bin/env python3
"""Verify the reconstructed v2.0 layout against a TP5 OREGON.MAP.

Usage:
  python3 tools/verify_v20_layout.py [OREGON.MAP]

The map is the one produced by `TPC oregon.pas /GP`; it lists public symbols
as `SEG:OFFSET NAME`.  Only the UGLOBALS stores (`G_1400..G_189E`) are
checked; UPCX's lower `G_0000..G_0EBA` constants are ignored.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "re" / "v20_unit_vars.tsv"
DEFAULT_MAP = ROOT / "OREGON.MAP"


def load_table():
    rows = {}
    all_rows = []
    for line in TABLE.read_text().splitlines()[1:]:
        parts = line.split("\t")
        if len(parts) < 4:
            continue
        store, off_s, size_s, owner = parts[:4]
        off = int(off_s, 16)
        size = int(size_s, 16)
        all_rows.append((off, size, store))
        if store.startswith("G_"):
            rows[store] = (off, size, owner, parts[4])
    return rows, all_rows


def load_map(path):
    rows = {}
    for line in path.read_text(encoding="latin1").splitlines():
        m = re.match(r"\s*[0-9A-Fa-f]{4}:([0-9A-Fa-f]{4})\s+(G_[0-9A-Fa-f]{4})\s*$", line)
        if not m:
            continue
        off = int(m.group(1), 16)
        if off >= 0x1400:
            rows[m.group(2).upper()] = off
    return rows


def main():
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_MAP
    if not path.exists():
        print(f"map not found: {path}")
        return 2

    table, all_rows = load_table()
    m = load_map(path)
    bad = []
    missing = []
    for store, (off, size, owner, name) in sorted(table.items()):
        if store not in m:
            missing.append(store)
        elif m[store] != off:
            bad.append((store, off, m[store]))
    extra = sorted(set(m) - set(table))

    print(f"table: {len(table)} G_ stores")
    print(f"map:   {len(m)} G_ stores at or above 0x1400")
    print(f"offset mismatches: {len(bad)}")
    for store, want, got in bad:
        print(f"  {store}: table {want:#06x}, map {got:#06x}")
    print(f"missing from map: {len(missing)}")
    for store in missing:
        print(f"  {store}")
    print(f"extra in map: {len(extra)}")
    for store in extra:
        print(f"  {store}")

    # The UGLOBALS range must be contiguous.
    spans = sorted(all_rows)
    gaps = []
    prev = 0x1400
    for off, size, store in spans:
        if off != prev:
            gaps.append((prev, off, store))
        prev = off + size
    print(f"range: {spans[0][0]:#06x}..{prev:#06x}")
    print(f"gaps/overlaps: {len(gaps)}")
    for prev_off, off, store in gaps:
        print(f"  {prev_off:#06x} -> {off:#06x} before {store}")

    ok = not bad and not missing and not extra and not gaps
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
