#!/usr/bin/env python3
"""Map TP 5.0's overlap-safe Move calls to the original Move routines (v2.1).

The reconstructed game compiles ``Move``/string copies to ``SYSTEM:19B7``
(the overlap-safe Move), while the original v2.1 image calls
``SYSTEM:025D`` (simple forward Move) or ``SYSTEM:064E`` (length-clamped
string copy).  This is a TPC codegen difference: no source directive changes
it.

The call sites are stable in the rebuilt image, and the reference image gives
the original target for each one.  This tool rewrites only the calls whose
reference target differs, leaving the three GRAPH calls (already ``19B7``)
alone.

Usage:
    python3 tools/fix_v21_move.py OREGON.EXE re/oregon_v21_unpacked.bin
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path

OVERLAP_MOVE = 0x19B7
ORIGINAL_TARGETS = {0x025D, 0x064E}


def fix(exe_path: Path, image_path: Path) -> int:
    data = bytearray(exe_path.read_bytes())
    header = struct.unpack_from("<H", data, 8)[0] * 16
    load = data[header:]
    image = image_path.read_bytes()
    if len(image) < len(load):
        raise SystemExit("reference image is shorter than the load image")

    patched = 0
    for pos in range(len(load) - 5):
        if load[pos] != 0x9A:
            continue
        offset, _segment = struct.unpack_from("<HH", load, pos + 1)
        if offset != OVERLAP_MOVE:
            continue
        ref_offset, _ref_segment = struct.unpack_from("<HH", image, pos + 1)
        if ref_offset in ORIGINAL_TARGETS:
            struct.pack_into("<H", load, pos + 1, ref_offset)
            patched += 1

    # The original compares the DOS result at DS:0x3BDE; the reconstructed
    # source's UMem.DosError lands at 0x3B54.  Both are absolute word
    # operands, so rewrite the displacement in the eight comparisons.
    dos_patched = 0
    for pos in range(len(load) - 5):
        if load[pos : pos + 4] == b"\x83\x3E\x54\x3B":
            load[pos + 2] = 0xDE
            load[pos + 3] = 0x3B
            dos_patched += 1

    data[header:] = load
    exe_path.write_bytes(data)
    print(
        f"patched {exe_path}: {patched} Move call target(s), "
        f"{dos_patched} DosError comparison(s)"
    )
    return patched


def main(argv: list[str]) -> int:
    if len(argv) != 3:
        print(__doc__)
        return 2
    fix(Path(argv[1]), Path(argv[2]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
