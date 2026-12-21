#!/usr/bin/env python3
"""Move the explicit ULicense.Init call before the main prologue (v2.1).

The original OREGONTRAIL module begins with the compiler-generated unit-init
calls and only then the main prologue:

    0x10A  lcall SYSTEM:0000
    ...
    0x11E  lcall UFONT:0000
    0x123  lcall ULICENSE:09E5
    0x128  push bp; mov bp,sp; sub sp,0x100

TP 5.0 emits an explicit ``ULicense.Init;`` source statement *after* the
prologue, giving

    0x123  push bp; mov bp,sp; sub sp,0x100
    0x12A  lcall ULICENSE:09E5

The two instructions are identical; only their order differs.  This tool
swaps the 7-byte prologue and the 5-byte far call so the module matches the
original.  The call target is unchanged (the explicit call already resolves
to the object INIT at 0x9E5).

Usage:
    python3 tools/fix_v21_init.py path/to/OREGON.EXE
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path

# push bp; mov bp, sp; sub sp, 0x0100
PROLOGUE = bytes.fromhex("55 89 E5 81 EC 00 01")
FAR_CALL = 0x9A


def find_site(load: bytes) -> int:
    """Return the offset of the prologue immediately followed by a far call."""
    start = 0
    while True:
        pos = load.find(PROLOGUE, start)
        if pos < 0:
            raise SystemExit("prologue followed by a far call not found")
        if pos + 12 <= len(load) and load[pos + 7] == FAR_CALL:
            return pos
        start = pos + 1


def patch(path: Path) -> None:
    data = bytearray(path.read_bytes())
    header = struct.unpack_from("<H", data, 8)[0] * 16
    load = data[header:]
    pos = find_site(load)

    prologue = bytes(load[pos : pos + 7])
    call = bytes(load[pos + 7 : pos + 12])
    if call[0] != FAR_CALL:
        raise SystemExit(f"unexpected opcode at {pos + 7:#x}: {call[0]:#x}")

    load[pos : pos + 5] = call
    load[pos + 5 : pos + 12] = prologue
    data[header:] = load

    # The far call's segment word moved from pos+10 to pos+3.  Move the MZ
    # relocation entry with it, otherwise the segment is never relocated.
    reloc_count = struct.unpack_from("<H", data, 6)[0]
    reloc_table = struct.unpack_from("<H", data, 0x18)[0]
    moved = False
    for index in range(reloc_count):
        entry = reloc_table + 4 * index
        off, seg = struct.unpack_from("<HH", data, entry)
        if seg * 16 + off == pos + 10:
            struct.pack_into("<HH", data, entry, pos + 3, 0)
            moved = True
            break

    path.write_bytes(data)

    target = struct.unpack_from("<HH", call, 1)
    print(
        f"patched {path}: swapped 12 bytes at {pos:#x} "
        f"(lcall {target[1]:#06x}:{target[0]:#06x}, "
        f"reloc {'moved' if moved else 'not found'})"
    )


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(__doc__)
        return 2
    patch(Path(argv[1]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
