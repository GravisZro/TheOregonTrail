#!/usr/bin/env python3
"""Minimal Turbo C 2.01 assembly cleanup for the UFONT C module.

UFONT.C emits its own ordered wrapper bytes inside each normal C function.
Turbo C supplies push bp / mov bp,sp ... pop bp / ret N, and may add SI/DI
saves because its inline-assembly scanner sees those register names in the
bodies.  This script removes only those compiler-added saves and strips the
compiler frame from explicitly marked raw callback blocks.  Everything else
is copied through.
"""

import argparse
import json
import re
import sys
from pathlib import Path

PROC = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+proc\s+far\s*$", re.I)
ENDP = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+endp\s*$", re.I)
PUBLIC = re.compile(r"^\s*public\s+([A-Za-z_@][A-Za-z0-9_@]*)\s*$", re.I)
LABEL = re.compile(r"^@[A-Za-z0-9_]+:$")
RET = re.compile(r"^ret(?:\s+\d+)?$")


def norm(line):
    return re.sub(r"\s+", " ", line.strip()).lower()


def clean_block(name, block, meta):
    raw = bool(meta.get("raw"))
    lines = [l.rstrip() for l in block
             if l.strip() and not l.lstrip().startswith(";")]

    if raw:
        # Drop compiler-generated prologue and trailing compiler epilogue,
        # preserving the original body (which contains its own retf).
        p = 0
        while p < len(lines) and norm(lines[p]) in (
            "push bp", "mov bp,sp", "push si", "push di",
        ):
            p += 1
        e = len(lines)
        if e > p and RET.match(norm(lines[e - 1])):
            e -= 1
        while e > p and (
            LABEL.match(lines[e - 1].strip())
            or norm(lines[e - 1]) in ("pop bp", "mov sp,bp", "pop di", "pop si")
        ):
            e -= 1
        return lines[p:e]

    # Normal function: the manual wrapper marker is the db sub sp instruction.
    try:
        first = next(i for i, l in enumerate(lines)
                     if "sub sp" in l or norm(l).startswith("db 083h, 0ech")
                     or norm(l).startswith("db 081h, 0ech"))
    except StopIteration:
        raise ValueError(f"{name}: missing manual sub sp marker")
    last = max(i for i, l in enumerate(lines) if norm(l).startswith("db 08bh, 0e5h"))

    out = []
    for i, line in enumerate(lines):
        if i < first and norm(line) in ("push si", "push di"):
            continue
        if i > last and norm(line) in ("pop di", "pop si"):
            continue
        out.append(line)
    return out


def normalize(lines, manifest=None, externs=()):
    meta = {k.lower(): v for k, v in (manifest or {}).items()}
    out = []
    i = 0
    while i < len(lines):
        m = PROC.match(lines[i])
        if not m:
            if not (lines[i].lstrip().startswith(";") and "?debug" in lines[i]):
                out.append(lines[i].rstrip())
            i += 1
            continue
        name = m.group(1)
        end = i + 1
        while end < len(lines) and not ENDP.match(lines[end]):
            end += 1
        if end >= len(lines):
            raise ValueError(f"unterminated proc {name}")
        out.append(lines[i].rstrip())
        out.extend(clean_block(name, lines[i + 1:end], meta.get(name.lower(), {})))
        out.append(lines[end].rstrip())
        i = end + 1

    public = {k for k, v in meta.items() if isinstance(v, dict) and v.get("public")}
    if public:
        out = [l for l in out
               if not (PUBLIC.match(l)
                       and PUBLIC.match(l).group(1).lower() not in public)]
    if externs:
        out = [f"\textrn\t{x}" for x in externs] + out
    return out


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("input", type=Path)
    p.add_argument("-o", "--output", type=Path, required=True)
    p.add_argument("--manifest", type=Path)
    p.add_argument("--extern", action="append", default=[])
    a = p.parse_args(argv)
    manifest = json.loads(a.manifest.read_text()) if a.manifest else None
    try:
        out = normalize(a.input.read_text(encoding="latin1").splitlines(), manifest, a.extern)
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    a.output.write_bytes(("\r\n".join(out) + "\r\n").encode("ascii"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
