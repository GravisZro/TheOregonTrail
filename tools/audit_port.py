#!/usr/bin/env python3
"""Audit the Pascal -> C++ port of the non-library game units.

Checks per unit:
  * every Pascal procedure/function name has a C++ function/lambda
  * empty or placeholder C++ function bodies
  * local static stubs that shadow another unit's public routine
  * public C++ header declarations without a definition

Usage:
    python3 tools/audit_port.py
    python3 tools/audit_port.py UHUNT UTRAVEL
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src" / "pascal"
PAS = ROOT / "pascal" / "v2.0"

UNITS = {
    "OREGON": "oregon",
    "UTRAVEL": "utravel",
    "URIVER": "uriver",
    "UHUNT": "uhunt",
    "UARRIVAL": "uarrival",
    "UMGMT": "umgmt",
    "ULEARN": "ulearn",
    "USAVE": "usave",
    "USETUP": "usetup",
    "UOPTIONS": "uoptions",
    "UUI": "uui",
    "UIMAGE": "uimage",
    "USOUND": "usound",
}

PAS_ROUTINE = re.compile(r"^\s*(procedure|function)\s+([A-Za-z_]\w*)", re.I)
CPP_FUNC = re.compile(
    r"^\s*(?:static\s+)?(?:inline\s+)?(?:constexpr\s+)?"
    r"(?:virtual\s+)?[A-Za-z_][\w:<>,\*& ]*\s+([A-Za-z_]\w*)\s*\([^;]*\)\s*$"
)
CPP_LAMBDA = re.compile(r"^\s*auto\s+([A-Za-z_]\w*)\s*=\s*\[")
CPP_HEADER_DECL = re.compile(
    r"^\s*(?:inline\s+)?(?:static\s+)?(?:constexpr\s+)?"
    r"(?:virtual\s+)?[A-Za-z_][\w:<>,\*& ]*\s+([A-Za-z_]\w*)\s*\([^;{]*\)\s*;"
)
CPP_KEYWORDS = {
    "if", "for", "while", "switch", "return", "sizeof", "static_cast",
    "reinterpret_cast", "const_cast", "dynamic_cast", "catch", "else", "do",
    "case", "new", "delete", "throw", "alignof", "decltype",
}

# Library substitutes and Pascal type names are expected C++-only names.
HELPERS = {
    "Random", "Randomize", "Val", "Lo", "Assign", "Close", "Rewrite", "Write",
    "Line", "ImageSize", "GetMem", "FreeMem", "GetImage", "PutImage",
    "InitGraph", "GraphResult", "CloseGraph", "OpenArchive", "SetFillPattern",
    "Initialize", "LoadMapScreen", "FillPoly", "FillPolyShape", "PieSliceShape",
    "SetFontColors", "PosChar", "ValInt", "RandomReal", "MapSDLKey",
    "ReadKeyRaw", "KeyPressedRaw", "ImageFromName", "LoadImage",
    "LoadAndShowImage", "DrawImage", "GetImageRegion", "PutImageRegion",
    "RevealLogo", "FindImage", "DetectGraph", "Halt", "ParamCount", "ParamStr",
    "FatalDiskError", "InstallUserDriver", "UpcxInitialize", "UpcxOpenArchive",
    "UpcxLoadImage", "UpcxDecodeImage", "UpcxPutImage", "UpcxFreeImage",
    "UpcxGetImageInfo", "UpcxLoadPalette", "UpcxApplyPalette", "UFontInitialize",
    "TextColor", "SoundCommand",
}
TYPES = {
    "Integer", "Word", "Byte", "Boolean", "Real", "Char", "string", "Pointer",
    "LongInt", "ShortInt", "TClipRect", "TFrameRect", "TRegionChoice",
    "TSpawnRec", "TLandmark", "TSceneEntry", "TRiverInfo", "TScoreRecord",
    "TScoreTable", "TSaveRecord", "TSaveArray", "TTombstone",
    "TResourceRecord", "TJoyCalRecord", "TTempTable", "TPosition", "TTarget",
    "TVelocity", "TPoint", "TStr6", "TStr8", "TStr10", "TStr12", "TStr18",
    "TStr27", "TPCXHeader", "TSearchRec",
}


def pascal_routines(path: Path):
    names = []
    interface = []
    in_impl = False
    for ln in path.read_text(encoding="latin1").splitlines():
        if re.match(r"^\s*implementation\b", ln, re.I):
            in_impl = True
        m = PAS_ROUTINE.match(ln)
        if m:
            name = m.group(2)
            names.append(name)
            if not in_impl:
                interface.append(name)
    return names, interface


def cpp_functions(path: Path):
    """Return (definitions, lambdas, declarations)."""
    text = path.read_text(encoding="latin1").splitlines()
    funcs = []
    lambdas = []
    decls = []
    for i, ln in enumerate(text):
        stripped = ln.strip()
        if not stripped or stripped.startswith("//"):
            continue
        m = CPP_LAMBDA.match(ln)
        if m:
            lambdas.append(m.group(1))
            continue
        m = CPP_HEADER_DECL.match(ln)
        if m and m.group(1) not in CPP_KEYWORDS:
            decls.append(m.group(1))
            continue
        m = CPP_FUNC.match(ln)
        if m and m.group(1) not in CPP_KEYWORDS:
            funcs.append((m.group(1), i + 1, ln))
    return funcs, lambdas, decls


def body_is_stub(lines, start_index):
    """Inspect a function body starting at the signature line index."""
    depth = 0
    body = []
    started = False
    for ln in lines[start_index:]:
        for ch in ln:
            if ch == "{":
                depth += 1
                started = True
            elif ch == "}":
                depth -= 1
        if started:
            body.append(ln)
        if started and depth == 0:
            break
    text = "\n".join(body)
    text = re.sub(r"\{|\}", "", text)
    text = re.sub(r"//.*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"\(void\)\s*\w+\s*;", "", text)
    text = re.sub(r"\breturn\s*(?:0|1|true|false)?\s*;", "", text)
    text = re.sub(r"\bbreak\s*;", "", text)
    text = text.strip()
    return text == ""


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("units", nargs="*")
    args = ap.parse_args()
    selected = [u.upper().replace(".PAS", "") for u in args.units] or list(UNITS)

    # Gather every unit's public C++ names for shadow checks.
    public = defaultdict(set)
    per_unit = {}
    for pas_name, cpp_name in UNITS.items():
        hdr = SRC / f"{cpp_name}.h"
        cpp = SRC / f"{cpp_name}.cpp"
        funcs, lambdas, decls = cpp_functions(cpp) if cpp.exists() else ([], [], [])
        if not cpp.exists():
            continue
        hdr_decls = []
        if hdr.exists():
            _, _, hdr_decls = cpp_functions(hdr)
        per_unit[pas_name] = (cpp_name, funcs, lambdas, decls, hdr_decls)
        public[pas_name] = set(d[0] for d in funcs) | set(lambdas) | set(hdr_decls)

    total_issues = 0
    for pas_name in selected:
        if pas_name not in UNITS:
            print(f"unknown unit {pas_name}")
            continue
        if pas_name not in per_unit:
            print(f"\n### {pas_name}.pas -> (no separate C++ file; handled by the bridge)")
            continue
        cpp_name, funcs, lambdas, decls, hdr_decls = per_unit[pas_name]
        pas_file = PAS / f"{pas_name.lower()}.pas"
        if not pas_file.exists():
            continue
        pas_names, pas_interface = pascal_routines(pas_file)
        cpp_names = set(n for n, _, _ in funcs) | set(lambdas) | set(hdr_decls)

        missing = sorted(set(pas_names) - cpp_names)
        extra = sorted((cpp_names - set(pas_names)) - HELPERS - TYPES)
        print(f"\n### {pas_name}.pas -> {cpp_name}.cpp")
        print(f"  Pascal routines {len(set(pas_names))}, C++ names {len(cpp_names)}")
        if missing:
            total_issues += len(missing)
            print("  MISSING in C++:")
            for n in missing:
                print(f"    - {n}")
        if extra:
            print("  C++-only (non-helper):")
            for n in extra:
                print(f"    + {n}")

        # Stub-like bodies.
        lines = (SRC / f"{cpp_name}.cpp").read_text(encoding="latin1").splitlines()
        stubs = []
        for name, lineno, sig in funcs:
            if name in HELPERS:
                continue
            if body_is_stub(lines, lineno - 1):
                stubs.append((name, lineno))
        if stubs:
            total_issues += len(stubs)
            print("  STUB/EMPTY bodies:")
            for name, lineno in stubs:
                print(f"    ! {name} (line {lineno})")

        # Local static functions shadowing another unit's public name.
        other = set()
        for u, names in public.items():
            if u != pas_name:
                other |= names
        shadows = [(n, l) for n, l, sig in funcs
                   if "static " in sig and n in other and n not in HELPERS and n not in TYPES]
        if shadows:
            total_issues += len(shadows)
            print("  LOCAL STATIC SHADOWS:")
            for n, l in shadows:
                print(f"    ! {n} (line {l})")

        # Public header declarations with no definition (excluding inline defs).
        missing_defs = sorted(set(hdr_decls) - set(n for n, _, _ in funcs) - HELPERS - TYPES)
        if missing_defs:
            total_issues += len(missing_defs)
            print("  HEADER DECLS WITHOUT DEFINITION:")
            for n in missing_defs:
                print(f"    ! {n}")

    print(f"\n{total_issues} issue(s)")
    return 0 if total_issues == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
