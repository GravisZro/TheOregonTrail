#!/usr/bin/env python3
"""Recompute a TP5 EXE's MZ memory fields from its own header.

TPC.EXE builds the EXE header at load-image offset 0x7FA8.  The relevant
fields are:

    e_ss        = [0x18fc]
    e_sp        = [0x1922]
    image_paras = ceil([0x4910] / 16)
    delta       = ceil([0x1922]/16) + [0x18fc] + [0x4914]
                  - image_paras - [0x18fa]
    e_minalloc  = [0x1924] + delta          (clamped to 0xffff on carry)
    e_maxalloc  = [0x1926] + delta          (clamped to 0xffff on carry)

[0x1924]/[0x1926] are the {$M} heap-min/heap-max values in paragraphs.
For the single-segment TP5 programs checked here [0x4914] == [0x18fa], so
the formula reduces to the observable:

    e_minalloc = heapmin_paras + ceil(e_sp/16) + e_ss
                 - ceil(load_image_size/16)

Usage:
    re/tp5/check_header.py EXE [--heap-min BYTES] [--heap-max BYTES]
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path


def ceil16(value: int) -> int:
    return (value + 15) // 16


def check(path: Path, heap_min: int, heap_max: int) -> int:
    data = path.read_bytes()
    if len(data) < 0x20:
        print(f"{path}: too short to be an EXE", file=sys.stderr)
        return 2
    fields = struct.unpack_from("<14H", data, 0)
    if fields[0] not in (0x5A4D, 0x4D5A):
        print(f"{path}: not an MZ EXE", file=sys.stderr)
        return 2

    header_size = fields[4] * 16
    load_size = len(data) - header_size
    image_paras = ceil16(load_size)
    stack_bytes = fields[8]
    stack_paras = ceil16(stack_bytes)
    e_ss = fields[7]
    heap_min_paras = ceil16(heap_min)
    heap_max_paras = ceil16(heap_max)

    delta = stack_paras + e_ss - image_paras
    expected_min = (heap_min_paras + delta) & 0xFFFF
    expected_max = (heap_max_paras + delta) & 0xFFFF

    print(f"file              {path}")
    print(f"load image        {load_size} bytes = {image_paras} paragraphs")
    print(f"e_ss:e_sp         {e_ss:04X}:{stack_bytes:04X} ({stack_bytes} bytes)")
    print(f"stack             {stack_paras} paragraphs")
    print(f"e_ss - image      {e_ss - image_paras} paragraphs")
    print(f"delta             {delta} paragraphs")
    print(f"heap min/max      {heap_min} / {heap_max} bytes")
    print(f"e_minalloc        file={fields[5]:04X} expected={expected_min:04X}")
    print(f"e_maxalloc        file={fields[6]:04X} expected={expected_max:04X}")

    ok = fields[5] == expected_min and fields[6] == expected_max
    print("result            MATCH" if ok else "result            MISMATCH")
    return 0 if ok else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--heap-min", type=int, default=0, help="{$M} heap min in bytes")
    parser.add_argument("--heap-max", type=int, default=0, help="{$M} heap max in bytes")
    args = parser.parse_args()
    return check(args.exe, args.heap_min, args.heap_max)


if __name__ == "__main__":
    raise SystemExit(main())
