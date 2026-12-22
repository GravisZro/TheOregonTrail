#!/usr/bin/env python3
"""Extract and compare numeric/string literals from Pascal and C++ sources.

The C++ reconstruction mirrors pascal/v2.0/*.pas one-for-one, so the literals
in each routine should match after normalisation:

  * integers   -> decimal value            ($A0 == 0xA0 == 160)
  * reals      -> canonical float          (1.0 == 1.00)
  * strings    -> decoded bytes            (#13 == '\\r' == static_cast<Char>(13))

Usage:
    python3 tools/compare_literals.py pascal/v2.0/uhunt.pas src/pascal/uhunt.cpp
    python3 tools/compare_literals.py --dump pascal/v2.0/uhunt.pas
    python3 tools/compare_literals.py --dump src/pascal/uhunt.cpp
    python3 tools/compare_literals.py --pairs
    python3 tools/compare_literals.py --routine CheckCollision \
        pascal/v2.0/uhunt.pas src/pascal/uhunt.cpp

By default the whole-file multiset is compared per routine and array/string
type bounds are ignored.  Known sources of harmless differences:

  * a Pascal string split across `+`/`#` concatenations versus one C++ literal
  * Pascal 1-based array indices versus C++ 0-based indices
  * C++ `case` labels written as integers where Pascal uses `#` char literals
  * C++ helper/substitute routines that have no Pascal counterpart

Use `--dump` to inspect the extracted literals, `--routine NAME` to focus on a
single routine, `--file` for a whole-file value check, and `--all` to include
routines present in only one language.
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IGNORE_BOUNDS = True
COMMON_ONLY = True


# ---------------------------------------------------------------------------
# Comment stripping (preserves line numbers)
# ---------------------------------------------------------------------------
def strip_comments(text: str, lang: str) -> str:
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if lang == "pascal":
            if c == "'":
                out.append(c)
                i += 1
                while i < n:
                    if text[i] == "'":
                        out.append(text[i])
                        i += 1
                        if i < n and text[i] == "'":
                            out.append(text[i])
                            i += 1
                            continue
                        break
                    out.append(text[i])
                    i += 1
                continue
            if c == "{":
                while i < n and text[i] != "}":
                    out.append("\n" if text[i] == "\n" else " ")
                    i += 1
                if i < n:
                    out.append(" ")
                    i += 1
                continue
            if c == "(" and nxt == "*":
                out.append("  ")
                i += 2
                while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == ")"):
                    out.append("\n" if text[i] == "\n" else " ")
                    i += 1
                if i < n:
                    out.append("  ")
                    i += 2
                continue
            if c == "/" and nxt == "/":
                while i < n and text[i] != "\n":
                    out.append(" ")
                    i += 1
                continue
            out.append(c)
            i += 1
        else:
            if c in "\"'":
                quote = c
                out.append(c)
                i += 1
                while i < n:
                    if text[i] == "\\" and i + 1 < n:
                        out.append(text[i])
                        out.append(text[i + 1])
                        i += 2
                        continue
                    out.append(text[i])
                    if text[i] == quote:
                        i += 1
                        break
                    i += 1
                continue
            if c == "/" and nxt == "/":
                while i < n and text[i] != "\n":
                    out.append(" ")
                    i += 1
                continue
            if c == "/" and nxt == "*":
                out.append("  ")
                i += 2
                while i < n and not (text[i] == "*" and i + 1 < n and text[i + 1] == "/"):
                    out.append("\n" if text[i] == "\n" else " ")
                    i += 1
                if i < n:
                    out.append("  ")
                    i += 2
                continue
            out.append(c)
            i += 1
    return "".join(out)


# ---------------------------------------------------------------------------
# Literal decoding
# ---------------------------------------------------------------------------
def pascal_string(line: str, i: int):
    """Return (bytes, next_index) for a Pascal '...' string starting at i."""
    assert line[i] == "'"
    i += 1
    out = bytearray()
    while i < len(line):
        if line[i] == "'":
            if i + 1 < len(line) and line[i + 1] == "'":
                out.append(ord("'"))
                i += 2
                continue
            return bytes(out), i + 1
        out.append(ord(line[i]) & 0xFF)
        i += 1
    return bytes(out), i


def cpp_escape(line: str, i: int):
    """Decode one C++ escape starting after the backslash at i."""
    if i >= len(line):
        return 0, i
    c = line[i]
    simple = {"n": 10, "r": 13, "t": 9, "0": 0, "a": 7, "b": 8, "f": 12, "v": 11,
              "\\": 92, "'": 39, '"': 34, "?": 63}
    if c in simple:
        return simple[c], i + 1
    if c == "x":
        j = i + 1
        val = 0
        while j < len(line) and line[j] in "0123456789abcdefABCDEF":
            val = val * 16 + int(line[j], 16)
            j += 1
        return val & 0xFF, j
    if c in "01234567":
        j = i
        val = 0
        while j < len(line) and line[j] in "01234567" and j < i + 3:
            val = val * 8 + int(line[j], 8)
            j += 1
        return val & 0xFF, j
    return ord(c) & 0xFF, i + 1


def cpp_string(line: str, i: int):
    """Return (bytes, next_index) for a C++ "..." string starting at i."""
    assert line[i] == '"'
    i += 1
    out = bytearray()
    while i < len(line):
        c = line[i]
        if c == "\\":
            v, i = cpp_escape(line, i + 1)
            out.append(v)
            continue
        if c == '"':
            return bytes(out), i + 1
        out.append(ord(c) & 0xFF)
        i += 1
    return bytes(out), i


def cpp_char(line: str, i: int):
    """Return (bytes, next_index) for a C++ '...' char literal at i."""
    assert line[i] == "'"
    i += 1
    out = bytearray()
    while i < len(line):
        c = line[i]
        if c == "\\":
            v, i = cpp_escape(line, i + 1)
            out.append(v)
            continue
        if c == "'":
            return bytes(out), i + 1
        out.append(ord(c) & 0xFF)
        i += 1
    return bytes(out), i


def norm_int(s: str, base: int = 0):
    s = s.replace("_", "")
    return int(s, base)


# ---------------------------------------------------------------------------
# Routine tracking
# ---------------------------------------------------------------------------
PAS_DECL = re.compile(r"^(\s*)(procedure|function)\s+([A-Za-z_]\w*)", re.I)
PAS_UNIT = re.compile(r"^(\s*)(program|unit)\s+([A-Za-z_]\w*)", re.I)
CPP_NAMESPACE = re.compile(r"^(\s*)namespace\s+([A-Za-z_]\w*)")
CPP_LAMBDA = re.compile(r"^(\s*)auto\s+([A-Za-z_]\w*)\s*=\s*\[")
CPP_FUNC = re.compile(r"^(\s*)(?:inline\s+)?[A-Za-z_][\w:<>,\*& ]*\s+([A-Za-z_]\w*)\s*\([^;]*$")
CPP_KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "static_cast",
                "reinterpret_cast", "const_cast", "dynamic_cast", "catch", "else",
                "do", "case", "new", "delete", "throw", "alignof", "decltype"}


class RoutineStack:
    def __init__(self):
        self.stack: list[tuple[int, str]] = []

    def declaration(self, indent: int, name: str):
        while self.stack and self.stack[-1][0] >= indent:
            self.stack.pop()
        self.stack.append((indent, name))

    def line(self, indent: int) -> str:
        return self.stack[-1][1] if self.stack else "<const>"


# ---------------------------------------------------------------------------
# Extraction
# ---------------------------------------------------------------------------
TOP_NAMES = {"<file>", "<const>", "<program>", "<unit>", "main"}


def extract(path: Path):
    lang = "pascal" if path.suffix.lower() == ".pas" else "cpp"
    text = strip_comments(path.read_text(encoding="latin1"), lang)
    stack = RoutineStack()
    out = []
    for lineno, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped:
            continue
        indent = len(line) - len(line.lstrip(" \t"))
        if lang == "pascal":
            m = PAS_DECL.match(line)
            if m:
                stack.declaration(len(m.group(1)), m.group(3))
            routine = stack.line(indent)
            if routine in TOP_NAMES:
                routine = "<top>"
            out.extend(scan_pascal(line, routine, lineno))
        else:
            if stripped.startswith("#"):
                continue
            m = CPP_LAMBDA.match(line)
            if m:
                stack.declaration(len(m.group(1)), m.group(2))
            else:
                m = CPP_FUNC.match(line)
                if m and m.group(2) not in CPP_KEYWORDS and not stripped.startswith("//"):
                    stack.declaration(len(m.group(1)), m.group(2))
            routine = stack.line(indent)
            if routine in TOP_NAMES:
                routine = "<top>"
            out.extend(scan_cpp(line, routine, lineno))
    return out


def extract_paths(paths):
    out = []
    for path in paths:
        out.extend(extract(Path(path)))
    return out


def scan_pascal(line: str, routine: str, lineno: int):
    if IGNORE_BOUNDS and re.search(r"\b(?:array|string)\s*\[", line):
        return []
    out = []
    i = 0
    n = len(line)
    while i < n:
        c = line[i]
        if c == "'":
            val, i = pascal_string(line, i)
            out.append((routine, "str", val, line.strip(), lineno))
            continue
        if c == "#":
            j = i + 1
            if j < n and line[j] == "$":
                j += 1
                k = j
                while k < n and line[k] in "0123456789abcdefABCDEF":
                    k += 1
                if k > j:
                    out.append((routine, "str", bytes([int(line[j:k], 16) & 0xFF]), line.strip(), lineno))
                    i = k
                    continue
            else:
                k = j
                while k < n and line[k].isdigit():
                    k += 1
                if k > j:
                    out.append((routine, "str", bytes([int(line[j:k]) & 0xFF]), line.strip(), lineno))
                    i = k
                    continue
            i += 1
            continue
        if c == "$":
            j = i + 1
            while j < n and line[j] in "0123456789abcdefABCDEF":
                j += 1
            if j > i + 1:
                out.append((routine, "int", int(line[i + 1:j], 16), line.strip(), lineno))
                i = j
                continue
            i += 1
            continue
        if c.isdigit():
            j = i
            while j < n and line[j].isdigit():
                j += 1
            is_real = False
            if j < n and line[j] == "." and j + 1 < n and line[j + 1].isdigit():
                is_real = True
                j += 1
                while j < n and line[j].isdigit():
                    j += 1
            if j < n and line[j] in "eE":
                k = j + 1
                if k < n and line[k] in "+-":
                    k += 1
                if k < n and line[k].isdigit():
                    is_real = True
                    j = k
                    while j < n and line[j].isdigit():
                        j += 1
            raw = line[i:j]
            if is_real:
                out.append((routine, "real", float(raw), line.strip(), lineno))
            else:
                out.append((routine, "int", int(raw), line.strip(), lineno))
            i = j
            continue
        if c.isalpha() or c == "_":
            j = i + 1
            while j < n and (line[j].isalnum() or line[j] == "_"):
                j += 1
            i = j
            continue
        i += 1
    return out


def scan_cpp(line: str, routine: str, lineno: int):
    if IGNORE_BOUNDS and (
        re.search(r"^\s*[A-Za-z_]\w*(?:::\w+)?(?:<[^>]*>)?(?:\s*[\*&])?\s+[A-Za-z_]\w*\s*\[\s*\d+\s*\]\s*;", line)
        or re.search(r"\b(?:String|TIndexedArray)\s*<", line)
        or re.search(r"\[\s*\d+\s*\]\s*\{", line)
    ):
        return []
    out = []
    i = 0
    n = len(line)
    while i < n:
        # Chr(N) / static_cast<Char>(N)
        m = re.match(r"(?:Chr|static_cast\s*<\s*Char\s*>)\s*\(\s*(\d+)\s*\)", line[i:])
        if m:
            out.append((routine, "str", bytes([int(m.group(1)) & 0xFF]), line.strip(), lineno))
            i += m.end()
            continue
        c = line[i]
        if c == '"':
            val, i = cpp_string(line, i)
            out.append((routine, "str", val, line.strip(), lineno))
            continue
        if c == "'":
            val, i = cpp_char(line, i)
            out.append((routine, "str", val, line.strip(), lineno))
            continue
        if c.isdigit():
            j = i
            if line.startswith("0x", i) or line.startswith("0X", i):
                j = i + 2
                while j < n and line[j] in "0123456789abcdefABCDEF":
                    j += 1
                out.append((routine, "int", int(line[i + 2:j], 16), line.strip(), lineno))
            elif line.startswith("0b", i) or line.startswith("0B", i):
                j = i + 2
                while j < n and line[j] in "01":
                    j += 1
                out.append((routine, "int", int(line[i + 2:j], 2), line.strip(), lineno))
            else:
                while j < n and line[j].isdigit():
                    j += 1
                is_real = False
                if j < n and line[j] == "." and j + 1 < n and line[j + 1].isdigit():
                    is_real = True
                    j += 1
                    while j < n and line[j].isdigit():
                        j += 1
                if j < n and line[j] in "eE":
                    k = j + 1
                    if k < n and line[k] in "+-":
                        k += 1
                    if k < n and line[k].isdigit():
                        is_real = True
                        j = k
                        while j < n and line[j].isdigit():
                            j += 1
                while j < n and line[j] in "uUlLfF":
                    j += 1
                raw = line[i:j]
                if is_real:
                    out.append((routine, "real", float(raw.rstrip("fFlL")), line.strip(), lineno))
                else:
                    out.append((routine, "int", int(raw.rstrip("uUlL")), line.strip(), lineno))
            i = j
            continue
        if c.isalpha() or c == "_":
            j = i + 1
            while j < n and (line[j].isalnum() or line[j] == "_"):
                j += 1
            i = j
            continue
        i += 1
    return out


# ---------------------------------------------------------------------------
# Reporting
# ---------------------------------------------------------------------------
def fmt_lit(kind, value):
    if kind == "int":
        return f"int {value} (0x{value:X})"
    if kind == "real":
        return f"real {value!r}"
    return f"str {value!r}"


def dump(items, only_routine=None):
    by = defaultdict(list)
    for routine, kind, value, raw, lineno in items:
        if only_routine and routine != only_routine:
            continue
        by[routine].append((kind, value, raw, lineno))
    for routine in sorted(by):
        print(f"== {routine}")
        for kind, value, raw, lineno in by[routine]:
            print(f"  {lineno:5d}  {fmt_lit(kind, value):40s}  | {raw}")


def compare_file(pas_path: Path, cpp_paths, show_raw=True):
    pas = extract(pas_path)
    cpp = extract_paths(cpp_paths)
    p = Counter((k, v) for _, k, v, _, _ in pas)
    c = Counter((k, v) for _, k, v, _, _ in cpp)
    missing = p - c
    extra = c - p
    raw_pas = defaultdict(list)
    raw_cpp = defaultdict(list)
    for routine, kind, value, raw, lineno in pas:
        raw_pas[(kind, value)].append((routine, lineno, raw))
    for routine, kind, value, raw, lineno in cpp:
        raw_cpp[(kind, value)].append((routine, lineno, raw))
    for (kind, value), count in sorted(missing.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
        print(f"  - {count:3d}x {fmt_lit(kind, value)}")
        if show_raw:
            for routine, lineno, raw in raw_pas[(kind, value)][:3]:
                print(f"        Pascal {routine}:{lineno}: {raw}")
    for (kind, value), count in sorted(extra.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
        print(f"  + {count:3d}x {fmt_lit(kind, value)}")
        if show_raw:
            for routine, lineno, raw in raw_cpp[(kind, value)][:3]:
                print(f"        C++ {routine}:{lineno}: {raw}")
    total = sum(missing.values()) + sum(extra.values())
    print(f"\n{total} file-level literal difference(s)")
    return total


def compare(pas_path: Path, cpp_paths, only_routine=None, show_raw=True):
    pas = extract(pas_path)
    cpp = extract_paths(cpp_paths)
    pas_by = defaultdict(Counter)
    cpp_by = defaultdict(Counter)
    raw_pas = defaultdict(list)
    raw_cpp = defaultdict(list)
    for routine, kind, value, raw, lineno in pas:
        pas_by[routine][(kind, value)] += 1
        raw_pas[(routine, kind, value)].append((lineno, raw))
    for routine, kind, value, raw, lineno in cpp:
        cpp_by[routine][(kind, value)] += 1
        raw_cpp[(routine, kind, value)].append((lineno, raw))

    routines = sorted(set(pas_by) & set(cpp_by) if COMMON_ONLY else set(pas_by) | set(cpp_by))
    if only_routine:
        routines = [r for r in routines if r == only_routine]
    total = 0
    for routine in routines:
        p = pas_by.get(routine, Counter())
        c = cpp_by.get(routine, Counter())
        missing = p - c
        extra = c - p
        if not missing and not extra:
            continue
        total += sum(missing.values()) + sum(extra.values())
        print(f"== {routine}")
        for (kind, value), count in sorted(missing.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
            print(f"  - {count:3d}x {fmt_lit(kind, value)}")
            if show_raw:
                for lineno, raw in raw_pas[(routine, kind, value)][:3]:
                    print(f"        Pascal line {lineno}: {raw}")
        for (kind, value), count in sorted(extra.items(), key=lambda kv: (kv[0][0], str(kv[0][1]))):
            print(f"  + {count:3d}x {fmt_lit(kind, value)}")
            if show_raw:
                for lineno, raw in raw_cpp[(routine, kind, value)][:3]:
                    print(f"        C++ line {lineno}: {raw}")
    print(f"\n{routines.__len__()} routines compared, {total} literal difference(s)")
    return total


PAIRS = {
    "oregon.pas": "oregon.cpp",
    "utravel.pas": "utravel.cpp",
    "uriver.pas": "uriver.cpp",
    "uhunt.pas": "uhunt.cpp",
    "uarrival.pas": "uarrival.cpp",
    "umgmt.pas": "umgmt.cpp",
    "ulearn.pas": "ulearn.cpp",
    "usave.pas": "usave.cpp",
    "usetup.pas": "usetup.cpp",
    "uoptions.pas": "uoptions.cpp",
    "uui.pas": "uui.cpp",
    "uimage.pas": "uimage.cpp",
}


def compare_all(show_raw=True):
    total = 0
    for pas_name, cpp_name in PAIRS.items():
        pas = ROOT / "pascal" / "v2.0" / pas_name
        cpp = ROOT / "src" / "pascal" / cpp_name
        hdr = cpp.with_suffix(".h")
        cpp_paths = ([hdr] if hdr.exists() else []) + ([cpp] if cpp.exists() else [])
        if not pas.exists() or not cpp_paths:
            continue
        print(f"\n######## {pas_name} <-> {cpp_name}")
        total += compare(pas, cpp_paths, show_raw=show_raw)
    return total


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("files", nargs="*", help="Pascal file and/or C++ file")
    ap.add_argument("--dump", action="store_true", help="print extracted literals")
    ap.add_argument("--pairs", action="store_true", help="compare all known v2.0 pairs")
    ap.add_argument("--routine", help="restrict to one routine name")
    ap.add_argument("--no-raw", action="store_true", help="omit source lines")
    ap.add_argument("--file", action="store_true", help="compare the whole-file literal multiset")
    ap.add_argument("--bounds", action="store_true", help="include array/string type bounds")
    ap.add_argument("--all", action="store_true", help="include routines present in only one file")
    args = ap.parse_args()
    global IGNORE_BOUNDS, COMMON_ONLY
    IGNORE_BOUNDS = not args.bounds
    COMMON_ONLY = not args.all

    if args.pairs:
        sys.exit(0 if compare_all(not args.no_raw) == 0 else 1)

    if args.dump:
        if not args.files:
            ap.error("--dump needs a file")
        for f in args.files:
            print(f"######## {f}")
            dump(extract(Path(f)), args.routine)
        return

    if len(args.files) < 2:
        ap.error("give a Pascal file and at least one C++ file, or use --pairs/--dump")
    pas_files = [Path(f) for f in args.files if Path(f).suffix.lower() == ".pas"]
    cpp_files = [Path(f) for f in args.files if Path(f).suffix.lower() != ".pas"]
    if len(pas_files) != 1 or not cpp_files:
        ap.error("give one Pascal file and one or more C++ files")
    pas = pas_files[0]
    if args.file:
        sys.exit(0 if compare_file(pas, cpp_files, not args.no_raw) == 0 else 1)
    sys.exit(0 if compare(pas, cpp_files, args.routine, not args.no_raw) == 0 else 1)


if __name__ == "__main__":
    main()
