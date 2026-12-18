#!/usr/bin/env python3
"""Rewrite Turbo C 2.01 far-function frames into the original UFONT wrapper.

This is intentionally a small, strict line-based transformer.  For each
"NAME proc far" ... "NAME endp" block it removes Turbo C's frame instructions
and inserts the canonical original prologue/epilogue using the manifest (or
the compiler's sub sp / ret cleanup values).  Function bodies are untouched.
"""

import argparse
import json
import re
import sys
from pathlib import Path

PROC = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+proc\s+far\s*$", re.I)
ENDP = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+endp\s*$", re.I)
SUBSP = re.compile(r"^\s*sub\s+sp\s*,\s*(0x[0-9a-f]+|\d+)\s*$", re.I)
RET = re.compile(r"^\s*retf?\s*(?:,\s*)?(0x[0-9a-f]+|\d+)?\s*$", re.I)
PUBLIC = re.compile(r"^\s*public\s+([A-Za-z_@][A-Za-z0-9_@]*)\s*$", re.I)


def num(text, default=0):
    if not text:
        return default
    return int(text, 0)


def norm(line):
    return re.sub(r"\s+", " ", line.strip()).lower()


def strip_frame(lines, meta):
    """Return (body_lines, parsed_stack, parsed_cleanup)."""
    stack = meta.get("stack")
    cleanup = meta.get("cleanup")
    code = [(i, l.rstrip()) for i, l in enumerate(lines)
            if l.strip() and not l.lstrip().startswith(";")]

    # Compiler prologue: push bp / mov bp,sp / sub sp,N, then any SI/DI saves
    # and optional DS setup sequence.  Never strip a standalone body push ds.
    p = 0
    if p < len(code) and norm(code[p][1]) == "push bp":
        p += 1
        if p < len(code) and norm(code[p][1]) == "mov bp,sp":
            p += 1
    if p < len(code):
        m = SUBSP.match(code[p][1])
        if m:
            if stack is None:
                stack = num(m.group(1))
            p += 1
    while p < len(code) and norm(code[p][1]) in ("push si", "push di"):
        p += 1

    # Optional TC DS setup: push ax / mov ax,DGROUP / mov ds,ax / pop ax
    q = p
    if (q + 2 < len(code) and norm(code[q][1]) == "push ax"
            and norm(code[q + 1][1]) == "mov ax,dgroup"
            and norm(code[q + 2][1]) == "mov ds,ax"):
        q += 3
        if q < len(code) and norm(code[q][1]) == "pop ax":
            q += 1
        p = q

    # Compiler epilogue: ret [N], optional frame/register restores.
    e = len(code)
    if e == p:
        raise ValueError("empty function")
    m = RET.match(code[e - 1][1])
    if not m:
        raise ValueError(f"last instruction is not ret: {code[e - 1][1]!r}")
    if cleanup is None:
        cleanup = num(m.group(1), 0)
    e -= 1
    while e > p and norm(code[e - 1][1]) in (
        "pop bp", "mov sp,bp", "pop di", "pop si", "pop ds"
    ):
        e -= 1

    body = [line for _, line in code[p:e]]
    return body, stack, cleanup


def normalize(lines, manifest=None, ds_symbol="U", externs=()):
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
        if end >= len(lines) or ENDP.match(lines[end]).group(1).lower() != name.lower():
            raise ValueError(f"unterminated proc {name}")
        fmeta = meta.get(name.lower(), {})
        raw = bool(fmeta.get("raw"))
        body, stack, cleanup = strip_frame(lines[i + 1:end], fmeta)
        out.append(lines[i].rstrip())
        if not raw:
            out += [
                "\tpush\tbp",
                "\tmov\tbp, sp",
            ]
            if stack is not None:
                out.append(f"\tsub\tsp, {stack}")
            out += [
                "\tpush\tds",
                "\tpush\tes",
                "\tpush\tsi",
                "\tpush\tdi",
                f"\tmov\tax, seg {ds_symbol}",
                "\tmov\tds, ax",
            ]
        for line in body:
            out.append(re.sub(rf"\bDGROUP:{re.escape(ds_symbol)}\b", ds_symbol, line))
        if not raw:
            out += [
                "\tpop\tdi",
                "\tpop\tsi",
                "\tpop\tes",
                "\tpop\tds",
                "\tmov\tsp, bp",
                "\tpop\tbp",
                f"\tretf\t{cleanup}" if cleanup else "\tretf",
            ]
        out.append(lines[end].rstrip())
        i = end + 1

    # Drop internal helper public declarations when the manifest lists exports.
    public = {k for k, v in meta.items() if isinstance(v, dict) and v.get("public")}
    if public:
        out = [l for l in out if not (PUBLIC.match(l) and PUBLIC.match(l).group(1).lower() not in public)]

    if externs:
        out = [f"\textrn\t{x}" for x in externs] + out
    return out


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("input", type=Path)
    p.add_argument("-o", "--output", type=Path, required=True)
    p.add_argument("--ds-symbol", default="U")
    p.add_argument("--manifest", type=Path)
    p.add_argument("--extern", action="append", default=[])
    a = p.parse_args(argv)
    manifest = json.loads(a.manifest.read_text()) if a.manifest else None
    try:
        out = normalize(a.input.read_text(encoding="latin1").splitlines(), manifest, a.ds_symbol, a.extern)
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    a.output.write_bytes(("\r\n".join(out) + "\r\n").encode("ascii"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
