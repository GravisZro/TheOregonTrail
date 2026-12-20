#!/usr/bin/env python3
"""Check whether DATA blocks tile their target offsets by size ("if it fits, it sits").

Reads TSV: name <TAB> target_hex <TAB> size
Sorts by target and reports each block's gap to the next target:
  fit   : size == gap           (block sits exactly)
  gap   : size <  gap  (extra padding needed)
  over  : size >  gap  (overlaps next block)
"""
import sys
from pathlib import Path

def main():
    path = Path(sys.argv[1] if len(sys.argv) > 1 else
                "re/v21_data_pending.tsv")
    rows = []
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        name, tgt, size = line.split("\t")
        rows.append((int(tgt, 16), name, int(size)))
    rows.sort()
    print(f"{'name':24s} {'target':>7s} {'size':>5s} {'gap':>5s}  status")
    ok = True
    for i, (tgt, name, size) in enumerate(rows):
        if i + 1 < len(rows):
            nxt = rows[i + 1][0]
        else:
            nxt = tgt + size
        gap = nxt - tgt
        if size == gap:
            st = "fit"
        elif size < gap:
            st = f"gap +{gap - size:#x}"
            ok = False
        else:
            st = f"over {-gap:#x}"
            ok = False
        print(f"{name:24s} {tgt:#7x} {size:5d} {gap:5d}  {st}")
    print("\nALL FIT" if ok else "\nNOT A PERFECT TILING")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
