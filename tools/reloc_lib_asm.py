#!/usr/bin/env python3
"""Make a reconstructed raw library ASM relocatable for its unit data.

The original Turbo Pascal 5.0 library objects carried relocations to their
unit data.  Those relocations marked the data as used, so the linker allocated
the BSS block.  Our reconstructed ``lib/*.ASM`` files are raw byte dumps with
absolute DS offsets and no relocations, so TP 5.0's dead-data elimination
skips the BSS.

This tool rewrites the ``db`` stream:

* every 16-bit little-endian value in ``[base, end]`` becomes
  ``dw <symbol>+<value-base>`` (a relocatable reference),
* the object declares ``extrn <symbol>:BYTE``.

When the linker places ``<symbol>`` at ``base`` the emitted bytes are identical
to the original, but the reference now counts as a use.

Usage:
    python3 tools/reloc_lib_asm.py INPUT.ASM OUTPUT.ASM \
        --symbol BDATA --base 0x213D --end 0x3B52
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

DB = re.compile(r"^\s*db\s+(.*)$", re.IGNORECASE)
LABEL = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*):\s*$")


def parse(lines):
    """Return (bytes, {offset: label}, other_lines)."""
    values: list[int] = []
    labels: dict[int, str] = {}
    passthrough: list[str] = []
    for line in lines:
        stripped = line.strip()
        if not stripped:
            continue
        m = LABEL.match(stripped)
        if m:
            labels[len(values)] = m.group(1)
            continue
        m = DB.match(line)
        if m:
            for token in m.group(1).split(","):
                token = token.strip().rstrip("hH")
                if token:
                    values.append(int(token, 16))
            continue
        passthrough.append(line.rstrip())
    return values, labels, passthrough


def hx(byte: int) -> str:
    return f"0{byte:02X}h"


def emit_db(out: list[str], buf: list[int], width: int = 16) -> None:
    for start in range(0, len(buf), width):
        out.append("        db " + ",".join(hx(b) for b in buf[start:start + width]))


def rewrite(src: Path, dst: Path, symbol: str, base: int, end: int) -> int:
    lines = src.read_text().splitlines()

    body_start = body_end = None
    for idx, line in enumerate(lines):
        if DB.match(line) or LABEL.match(line.strip()):
            if body_start is None:
                body_start = idx
            body_end = idx
    if body_start is None:
        raise SystemExit(f"{src}: no db/label body found")

    header = lines[:body_start]
    footer = lines[body_end + 1 :]
    values, labels, _ = parse(lines[body_start : body_end + 1])

    hits: dict[int, int] = {}
    i = 0
    while i + 1 < len(values):
        value = values[i] | (values[i + 1] << 8)
        if base <= value <= end:
            hits[i] = value
            i += 2
        else:
            i += 1

    # Ensure the data symbol is declared external.
    if not any(re.match(rf"\s*extrn\s+{re.escape(symbol)}\b", line, re.I) for line in header):
        header = [f"        extrn   {symbol}:BYTE"] + header

    out = list(header)
    i = 0
    pending: list[int] = []
    for pos in sorted(labels):
        while i < pos:
            if i in hits:
                if pending:
                    emit_db(out, pending)
                    pending = []
                value = hits[i]
                out.append(f"        dw {symbol}+{value - base:04X}h")
                i += 2
            else:
                pending.append(values[i])
                i += 1
        if pending:
            emit_db(out, pending)
            pending = []
        out.append(labels[pos] + ":")
    while i < len(values):
        if i in hits:
            if pending:
                emit_db(out, pending)
                pending = []
            value = hits[i]
            out.append(f"        dw {symbol}+{value - base:04X}h")
            i += 2
        else:
            pending.append(values[i])
            i += 1
    if pending:
        emit_db(out, pending)
    out += footer
    dst.write_text("\n".join(out) + "\n")
    return len(hits)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--symbol", required=True)
    ap.add_argument("--base", required=True, type=lambda s: int(s, 0))
    ap.add_argument("--end", required=True, type=lambda s: int(s, 0))
    args = ap.parse_args()
    count = rewrite(args.input, args.output, args.symbol, args.base, args.end)
    print(f"{args.input} -> {args.output}: {count} relocatable data operands")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
