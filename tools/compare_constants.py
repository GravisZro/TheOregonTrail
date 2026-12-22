#!/usr/bin/env python3
"""Compare named Pascal and C++ string constants.

`compare_literals.py` compares literals by position/routine.  This tool
compares the *named* constants (e.g. ``DallesText``, ``BankerDescription``)
directly, which is the most precise way to find a mis-copied string.

Usage:
    python3 tools/compare_constants.py            # all v2.0 units
    python3 tools/compare_constants.py --all      # also print matching names
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEYWORDS = {
    "if", "while", "case", "until", "for", "then", "else", "and", "or", "not",
    "with", "repeat", "begin", "end", "do", "of", "to", "downto", "function",
    "procedure",
}


def pascal_value(expr: str) -> bytes:
    out = bytearray()
    i = 0
    while i < len(expr):
        c = expr[i]
        if c == "'":
            i += 1
            while i < len(expr):
                if expr[i] == "'":
                    if i + 1 < len(expr) and expr[i + 1] == "'":
                        out.append(ord("'"))
                        i += 2
                        continue
                    i += 1
                    break
                out.append(ord(expr[i]) & 0xFF)
                i += 1
            continue
        if c == "#":
            m = re.match(r"#(\d+)", expr[i:])
            if m:
                out.append(int(m.group(1)) & 0xFF)
                i += m.end()
                continue
        i += 1
    return bytes(out)


def cpp_value(expr: str) -> bytes:
    out = bytearray()
    i = 0
    while i < len(expr):
        if expr[i] != '"':
            i += 1
            continue
        i += 1
        while i < len(expr):
            c = expr[i]
            if c == "\\" and i + 1 < len(expr):
                e = expr[i + 1]
                simple = {"n": 10, "r": 13, "t": 9, "0": 0, "a": 7, "b": 8,
                          "f": 12, "v": 11, "\\": 92, "'": 39, '"': 34, "?": 63}
                if e in simple:
                    out.append(simple[e])
                    i += 2
                    continue
                if e == "x":
                    j = i + 2
                    v = 0
                    while j < len(expr) and expr[j] in "0123456789abcdefABCDEF":
                        v = v * 16 + int(expr[j], 16)
                        j += 1
                    out.append(v & 0xFF)
                    i = j
                    continue
                if e in "01234567":
                    j = i + 1
                    v = 0
                    n = 0
                    while j < len(expr) and expr[j] in "01234567" and n < 3:
                        v = v * 8 + int(expr[j], 8)
                        j += 1
                        n += 1
                    out.append(v & 0xFF)
                    i = j
                    continue
                out.append(ord(e) & 0xFF)
                i += 2
                continue
            if c == '"':
                i += 1
                break
            out.append(ord(c) & 0xFF)
            i += 1
    return bytes(out)


def pascal_constants():
    out = {}
    for p in sorted((ROOT / "pascal" / "v2.0").glob("*.PAS")):
        text = p.read_text(encoding="latin1")
        for m in re.finditer(r"^\s*([A-Za-z_]\w*)\s*=\s*(.*?);", text, re.M | re.S):
            name, expr = m.group(1), m.group(2)
            if name.lower() in KEYWORDS:
                continue
            if "'" not in expr and "#" not in expr:
                continue
            # Only accept expressions made of string pieces joined by +.
            stripped = re.sub(r"'(?:[^']|'')*'|#\d+|\+|\s", "", expr)
            if stripped:
                continue
            val = pascal_value(expr)
            if val:
                out.setdefault(name, []).append((p.name, val))
    return out


def cpp_constants():
    out = {}
    files = sorted(list((ROOT / "src" / "pascal").glob("*.h")) +
                   list((ROOT / "src" / "pascal").glob("*.cpp")))
    for p in files:
        text = p.read_text(encoding="latin1")
        for m in re.finditer(
            r"^\s*(?:inline\s+)?(?:static\s+)?(?:constexpr\s+)?(?:const\s+)?"
            r"(?:char\s*\*\s*const|const\s+char\s*\*|std::string|string)\s+"
            r"([A-Za-z_]\w*)\s*=\s*(.*?);",
            text,
            re.M | re.S,
        ):
            name, expr = m.group(1), m.group(2)
            if '"' not in expr:
                continue
            val = cpp_value(expr)
            if val:
                out.setdefault(name, []).append((p.name, val))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--all", action="store_true", help="also print matching constants")
    args = ap.parse_args()

    pas = pascal_constants()
    cpp = cpp_constants()
    print(f"Pascal constants: {len(pas)}, C++ constants: {len(cpp)}")

    diffs = 0
    for name in sorted(set(pas) & set(cpp)):
        pv = pas[name][0][1]
        cv = cpp[name][0][1]
        if pv == cv:
            if args.all:
                print(f"  OK   {name}")
            continue
        diffs += 1
        n = min(len(pv), len(cv))
        pos = next((i for i in range(n) if pv[i] != cv[i]), n)
        print(f"\n{name}:")
        print(f"  Pascal {pas[name][0][0]}: {pv!r}")
        print(f"  C++    {cpp[name][0][0]}: {cv!r}")
        print(f"  first difference at byte {pos}")

    missing = sorted(set(pas) - set(cpp))
    if missing:
        print(f"\nPascal constants with no C++ counterpart: {', '.join(missing)}")

    print(f"\n{diffs} differing constant(s)")
    return 0 if diffs == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
