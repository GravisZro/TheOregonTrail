#!/usr/bin/env python3
"""Audit literal differences between a Pascal unit and its C++ translation.

`compare_literals.py` reports every literal difference.  Many are harmless
(string concatenation split across `+`, Pascal 1-based vs C++ 0-based array
indices, integer `case` labels, and C++ helper code).  This tool filters those
and prints only differences that can change behaviour/output.

Usage:
    python3 tools/audit_literals.py                 # all v2.0 pairs
    python3 tools/audit_literals.py UHUNT UARRIVAL  # selected units
    python3 tools/audit_literals.py --all           # include helper routines
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_literals as cl

ROOT = Path(__file__).resolve().parent.parent

HELPER_LINE = re.compile(
    r"(?:SDL_|std::|assets\.|sound\.|ImageSize|GetImage|PutImage|"
    r"SetFillPattern|GraphResult|InitGraph|DetectGraph|InstallUserDriver|Upcx|"
    r"UFont|ParamCount|ParamStr|FatalDiskError|TargetActiveArr|GetImageRegion|"
    r"PutImageRegion|PieSlice|FillPoly|MapSDLKey|ReadKeyRaw|KeyPressedRaw)"
)


def is_index(value: int, raw: str) -> bool:
    pats = [
        rf"\[\s*{value}\s*\]",
        rf"\[\s*0x{value:X}\s*\]",
        rf"\[\s*\${value:X}\s*\]",
    ]
    return any(re.search(p, raw, re.I) for p in pats)


def is_case(value: int, raw: str) -> bool:
    # Pascal case labels are bare constants/ranges followed by a colon.
    if re.match(r"^\s*[-+\d$A-Fa-fx., ]+\s*:", raw):
        return True
    pats = [
        rf"\bcase\s+{value}\s*:",
        rf"\bcase\s+0x{value:X}\s*:",
        rf"\bcase\s+\${value:X}\s*:",
    ]
    return any(re.search(p, raw, re.I) for p in pats)


def is_helper(raw: str) -> bool:
    return HELPER_LINE.search(raw) is not None


def string_signature(items):
    out = bytearray()
    for _, kind, value, _, _ in items:
        if kind == "str":
            out.extend(value)
    return bytes(out)


def numeric_items(items):
    out = []
    for routine, kind, value, raw, lineno in items:
        if kind not in ("int", "real"):
            continue
        if kind == "int" and (is_index(value, raw) or is_case(value, raw)):
            continue
        if is_helper(raw):
            continue
        out.append((routine, kind, value, raw, lineno))
    return out


def audit_pair(name, pas_path, cpp_paths, show_all=False):
    pas = cl.extract(pas_path)
    cpp = cl.extract_paths(cpp_paths)
    pas_by = defaultdict(list)
    cpp_by = defaultdict(list)
    for item in pas:
        pas_by[item[0]].append(item)
    for item in cpp:
        cpp_by[item[0]].append(item)

    print(f"\n### {name}")
    ps = string_signature(pas)
    cs = string_signature(cpp)
    if ps != cs:
        # First differing byte.
        n = min(len(ps), len(cs))
        pos = next((i for i in range(n) if ps[i] != cs[i]), n)
        print(f"  FILE STRING SIGNATURE differs at byte {pos}: "
              f"pas={ps[max(0,pos-20):pos+40]!r} cpp={cs[max(0,pos-20):pos+40]!r}")
    else:
        print("  file string signature: match")

    routines = sorted(set(pas_by) & set(cpp_by) if not show_all else set(pas_by) | set(cpp_by))
    issues = 0
    for routine in routines:
        p_items = pas_by.get(routine, [])
        c_items = cpp_by.get(routine, [])
        p_nums = Counter((k, v) for _, k, v, _, _ in numeric_items(p_items))
        c_nums = Counter((k, v) for _, k, v, _, _ in numeric_items(c_items))
        missing = p_nums - c_nums
        extra = c_nums - p_nums
        p_sig = string_signature(p_items)
        c_sig = string_signature(c_items)
        str_diff = p_sig != c_sig
        if not missing and not extra and not str_diff:
            continue
        issues += 1
        print(f"  == {routine}")
        if str_diff:
            # Show only string pieces that are not explained by concatenation.
            p_str = [v for _, k, v, _, _ in p_items if k == "str"]
            c_str = [v for _, k, v, _, _ in c_items if k == "str"]
            if p_sig == b"".join(p_str) and c_sig == b"".join(c_str):
                print(f"     strings differ in split only (pas {len(p_str)} pieces, cpp {len(c_str)} pieces)")
            else:
                # Locate the first differing string piece by concatenation.
                pcat = b"".join(p_str)
                ccat = b"".join(c_str)
                n = min(len(pcat), len(ccat))
                pos = next((i for i in range(n) if pcat[i] != ccat[i]), n)
                print(f"     string content differs at byte {pos}: "
                      f"pas={pcat[max(0,pos-30):pos+60]!r} cpp={ccat[max(0,pos-30):pos+60]!r}")
                for _, k, v, raw, lineno in p_items:
                    if k == "str" and v and v in pcat:
                        pass
        for (kind, value), count in sorted(missing.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
            print(f"     - {count:3d}x {kind} {value!r} (Pascal only)")
            for routine2, k2, v2, raw, lineno in p_items:
                if (k2, v2) == (kind, value):
                    print(f"         Pascal {lineno}: {raw}")
                    break
        for (kind, value), count in sorted(extra.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
            print(f"     + {count:3d}x {kind} {value!r} (C++ only)")
            for routine2, k2, v2, raw, lineno in c_items:
                if (k2, v2) == (kind, value):
                    print(f"         C++ {lineno}: {raw}")
                    break
    return issues


PAIRS = cl.PAIRS


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("units", nargs="*", help="unit names, e.g. UHUNT UARRIVAL")
    ap.add_argument("--all", action="store_true", help="include helper routines present in one file")
    args = ap.parse_args()

    names = args.units or list(PAIRS)
    total = 0
    for name in names:
        key = name.lower()
        if not key.endswith(".pas"):
            key += ".pas"
        if key not in PAIRS:
            # allow unit names without the .pas suffix
            matches = [k for k in PAIRS if k.startswith(name.lower().rstrip(".pas"))]
            if not matches:
                print(f"unknown unit {name}")
                continue
            key = matches[0]
        cpp_name = PAIRS[key]
        pas = ROOT / "pascal" / "v2.0" / key
        cpp = ROOT / "src" / "pascal" / cpp_name
        hdr = cpp.with_suffix(".h")
        cpp_paths = ([hdr] if hdr.exists() else []) + ([cpp] if cpp.exists() else [])
        if not pas.exists() or not cpp_paths:
            print(f"missing files for {key}")
            continue
        total += audit_pair(key, pas, cpp_paths, args.all)
    print(f"\n{total} routine(s) with unexplained differences")
    return 0 if total == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
