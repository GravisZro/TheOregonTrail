#!/usr/bin/env python3
"""
LEGACY (2026-12-22): the v2.0 tree now uses `UINIT.PAS` instead of
`UGLOBALS.PAS`, so this generator no longer runs against the current source.
The produced `re/v20_unit_vars.tsv` remains the verified layout table.

Reconstruct the v2.0 shared-data layout from the surviving evidence.

Inputs:
  pascal/v2.0/UGLOBALS.PAS      canonical v2.0 store order and sizes
  pascal/v2.0/*.PAS             absolute aliases (names/types/units)
  re/v21_unit_vars.tsv          v2.1 owner/name/type/offset table
  re/v21_global_map.tsv         v2.0 offset -> v2.1 offset mapping

Output:
  re/v20_unit_vars.tsv          reconstructed v2.0 layout

Confidence/source column:
  v21-offset   matched through re/v21_global_map.tsv
  v21-name     matched by alias name when no offset mapping exists
  alias        only the v2.0 absolute aliases were available
  padding      explicit UGLOBALS pad store
  unknown      no alias or v2.1 match

Usage:
  python3 tools/reconstruct_v20_layout.py
"""

from __future__ import annotations

import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
V20 = ROOT / "pascal" / "v2.0"
V21_TSV = ROOT / "re" / "v21_unit_vars.tsv"
MAP_TSV = ROOT / "re" / "v21_global_map.tsv"
OUT = ROOT / "re" / "v20_unit_vars.tsv"

# Primary unit preference for stores without a v2.1 offset/name match.
PRIORITY = [
    "UUI", "UHUNT", "UARRIVAL", "UIMAGE", "UTRAVEL", "USETUP",
    "URIVER", "UOPTIONS", "USAVE", "UMGMT", "ULEARN", "OREGON",
]

STORE_RE = re.compile(
    r"^\s*([A-Za-z_]\w*)\s*:\s*array\[0\.\.(\d+)\]\s+of\s+Byte\s*;", re.I
)
ALIAS_RE = re.compile(
    r"^\s*([A-Za-z_]\w*)\s*:\s*(.+?)\s+absolute\s+UGlobals\.(G_[0-9A-Fa-f]+)\s*;",
    re.I,
)


def parse_v20_stores():
    """Return [(offset, size, name)] with G_*_hi merged into the base row."""
    rows = []
    by_name = {}
    for line in (V20 / "UGLOBALS.PAS").read_text(encoding="latin1").splitlines():
        m = STORE_RE.match(line)
        if not m:
            continue
        name, high = m.group(1), int(m.group(2))
        size = high + 1
        base = re.sub(r"_hi$", "", name, flags=re.I)
        if name.lower().endswith("_hi"):
            if base in by_name:
                by_name[base]["size"] += size
            else:
                # Defensive: keep an orphan continuation as its own row.
                rows.append({"name": name, "offset": None, "size": size})
            continue
        off_m = re.search(r"([0-9A-Fa-f]{3,4})$", name)
        offset = int(off_m.group(1), 16) if off_m else None
        row = {"name": name, "offset": offset, "size": size}
        rows.append(row)
        by_name[name] = row
    return rows


def parse_aliases():
    aliases = defaultdict(list)
    for p in sorted(V20.glob("*.PAS")):
        if p.name.lower() == "uglobals.pas":
            continue
        unit = p.stem.upper()
        for line in p.read_text(encoding="latin1").splitlines():
            m = ALIAS_RE.match(line)
            if not m:
                continue
            name, typ, g = m.group(1), m.group(2).strip(), m.group(3).upper()
            aliases[g].append({"unit": unit, "name": name, "type": typ})
    return aliases


def parse_v21_rows():
    rows = {}
    for line in V21_TSV.read_text(encoding="latin1").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) < 5:
            continue
        off_s, size_s, owner, name, typ = parts[:5]
        try:
            off = int(off_s, 16)
            size = int(size_s, 16)
        except ValueError:
            continue
        if size == 0:
            # Marker rows such as the v2.1 ImageHandle anchor are still useful
            # for name matching, but not for offset matching.
            rows.setdefault(off, {"off": off, "size": 0, "owner": owner,
                                  "name": name, "type": typ})
            continue
        rows[off] = {"off": off, "size": size, "owner": owner,
                     "name": name, "type": typ}
    return rows


def parse_offset_map():
    mapping = {}
    for line in MAP_TSV.read_text(encoding="latin1").splitlines():
        line = line.strip()
        if not line or line.startswith("v20"):
            continue
        parts = line.split("\t")
        if len(parts) < 2:
            continue
        try:
            mapping[int(parts[0], 16)] = int(parts[1], 16)
        except ValueError:
            continue
    return mapping


def pick_alias(g, aliases):
    by_unit = defaultdict(list)
    for a in aliases.get(g, []):
        by_unit[a["unit"]].append(a)
    if g == "G_1520":
        for a in aliases.get(g, []):
            if a["name"] == "QuitRequested":
                return a
    for unit in PRIORITY:
        if unit in by_unit:
            return by_unit[unit][0]
    if by_unit:
        return by_unit[sorted(by_unit)[0]][0]
    return None


def main():
    stores = parse_v20_stores()
    aliases = parse_aliases()
    v21 = parse_v21_rows()
    offset_map = parse_offset_map()
    v21_by_name = {}
    for row in v21.values():
        v21_by_name.setdefault(row["name"].lower(), row)

    out_rows = []
    counts = defaultdict(int)
    unresolved = []

    for row in stores:
        name = row["name"]
        g = name.upper()
        if row["offset"] is None:
            counts["unknown"] += 1
            unresolved.append((name, "no offset"))
            out_rows.append([name, name, "?", "?", "?", "?", "BSS", "unknown", "no offset"])
            continue

        off = row["offset"]
        size = row["size"]
        notes = []
        alias = pick_alias(g, aliases)
        alias_list = aliases.get(g, [])

        if name.lower().startswith("pad"):
            counts["padding"] += 1
            out_rows.append([name, f"{off:#06x}", f"{size:#05x}", "PAD", name,
                             f"Byte[{size}]", "BSS", "padding", ""])
            continue

        # Find the v2.1 counterpart, if any, for cross-checking.
        v21match = None
        v21source = ""
        v21_off = offset_map.get(off)
        if v21_off is not None and v21_off in v21 and v21[v21_off]["size"] > 0:
            v21match = v21[v21_off]
            v21source = "v21-offset"
        else:
            for a in alias_list:
                r = v21_by_name.get(a["name"].lower())
                if r is not None:
                    v21match = r
                    v21source = "v21-name"
                    break

        if alias is not None:
            # v2.0 evidence wins for the owner/name/type.  The v2.1 table is
            # a cross-check and fills in notes where it differs.
            owner = alias["unit"]
            cname = alias["name"]
            ctype = alias["type"]
            source = "v20-alias"
            if v21match is not None:
                source += "+" + v21source
                diffs = []
                if v21match["owner"] != owner:
                    diffs.append(f"v21 owner {v21match['owner']}")
                if v21match["name"].lower() != cname.lower():
                    diffs.append(f"v21 name {v21match['name']}")
                if v21match["type"].lower() != ctype.lower():
                    diffs.append(f"v21 type {v21match['type']}")
                if v21match["size"] != size:
                    diffs.append(f"v21 block {v21match['size']:#x}")
                if diffs:
                    notes.append("; ".join(diffs))
            counts[source] += 1
        elif v21match is not None:
            owner = v21match["owner"]
            cname = v21match["name"]
            ctype = v21match["type"]
            source = v21source
            if v21match["size"] != size:
                notes.append(f"size v20={size:#x} v21={v21match['size']:#x}")
            counts[source] += 1
        else:
            counts["unknown"] += 1
            unresolved.append((g, "no alias/v2.1 match"))
            out_rows.append([name, f"{off:#06x}", f"{size:#05x}", "?", "?", f"Byte[{size}]",
                             "BSS", "unknown", "no alias/v2.1 match"])
            continue

        # Flag genuinely ambiguous aliases with different names/types.
        distinct = {(a["name"], a["type"]) for a in alias_list}
        if len(distinct) > 1:
            notes.append("aliases: " + ", ".join(
                f"{a['name']}:{a['type']} ({a['unit']})"
                for a in sorted(alias_list, key=lambda x: (x["unit"], x["name"]))
            ))

        out_rows.append([name, f"{off:#06x}", f"{size:#05x}", owner, cname, ctype,
                         "BSS", source, "; ".join(notes)])

    OUT.write_text(
        "store\toff\tsize\towner\tname\ttype\tinit\tsource\tnotes\n"
        + "".join("\t".join(r).rstrip("\t") + "\n" for r in out_rows),
        encoding="utf-8",
    )

    print(f"wrote {OUT}")
    print("stores:", len(out_rows))
    for key in ("v20-alias+v21-offset", "v20-alias+v21-name", "v20-alias",
                "v21-offset", "v21-name", "padding", "unknown"):
        print(f"  {key:22s} {counts[key]}")

    # The reconstructed rows must cover the UGLOBALS range exactly.
    numeric = []
    for r in out_rows:
        if not r[1].startswith("0x"):
            continue
        numeric.append((int(r[1], 16), int(r[2], 16), r[4]))
    numeric.sort()
    gaps = []
    prev = 0x1400
    for off, size, name in numeric:
        if off != prev:
            gaps.append((prev, off, name))
        prev = off + size
    print(f"range: {numeric[0][0]:#06x}..{prev:#06x}")
    if gaps:
        print("layout gaps/overlaps:")
        for prev_off, off, name in gaps:
            print(f"  {prev_off:#06x} -> {off:#06x} before {name}")
    else:
        print("layout: contiguous, no gaps or overlaps")

    if unresolved:
        print("unresolved:")
        for name, why in unresolved:
            print(f"  {name}: {why}")
    return 0 if not gaps and not unresolved else 1


if __name__ == "__main__":
    raise SystemExit(main())
