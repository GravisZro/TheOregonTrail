#!/usr/bin/env python3
"""Per-instruction comparison of a rebuilt v2.1 EXE against the v2.1 image.

This is the instruction-level detail view; use `verify_module_bytes.py` for
the authoritative per-module byte-identity verdict (it also covers the unit
initialisation code that the recursive annotation does not mark).

Only offsets that the recursive annotated disassembly recognises as
instructions are compared.  For each instruction the rebuilt and original
bytes are compared after masking link/data-layout dependent operand bytes:

  * far call/jump targets (the segment word depends on the final link),
  * immediates >= 0x100 (Turbo Pascal DS-relative global addresses),
  * memory displacements >= 0x100 (global/array addresses).

Opcodes, instruction lengths, registers, stack displacements and small
constants must match exactly.

Usage: true_code_diff.py EXE MAP [MODULE...]
"""
import sys
from pathlib import Path

import capstone

from verify_module_bytes import (
    DEFAULT_ANN, TARGET, annotations, load_exe, map_offsets, mask_insn,
)

ROOT = Path(__file__).resolve().parent.parent
V21 = (ROOT / "re" / "oregon_v21_unpacked.bin").read_bytes()
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
MD.detail = True


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    exe, mapf = sys.argv[1], sys.argv[2]
    wanted = sys.argv[3:] or list(TARGET)
    sizes = map_offsets(mapf)
    img = load_exe(exe)
    anns = annotations(DEFAULT_ANN)

    print(f"{'module':11s} {'insns':>6s} {'exact':>6s} {'diff':>5s}")
    total = total_exact = 0
    for name in wanted:
        if name not in sizes or name not in TARGET:
            continue
        st, sz = sizes[name]
        base = TARGET[name]
        exact = diff = 0
        examples = []
        for ip, raw in sorted(anns.get(base, {}).items()):
            if ip + len(raw) > sz:
                continue
            a = img[st + ip:st + ip + len(raw)]
            b = V21[base + ip:base + ip + len(raw)]
            ai = next(MD.disasm(a, ip), None)
            bi = next(MD.disasm(b, ip), None)
            if ai is None or bi is None or ai.size != bi.size:
                diff += 1
                if len(examples) < 3:
                    examples.append((ip, a.hex(), b.hex()))
                continue
            ma, mb = bytearray(a), bytearray(b)
            for k in mask_insn(a):
                ma[k] = 0
            for k in mask_insn(b):
                mb[k] = 0
            if ma == mb:
                exact += 1
            else:
                diff += 1
                if len(examples) < 3:
                    examples.append((ip, a.hex(), b.hex()))
        n = exact + diff
        total += n
        total_exact += exact
        print(f"{name:11s} {n:6d} {exact:6d} {diff:5d}")
        for ip, a, b in examples:
            print(f"    {ip:04x}: rebuilt {a}  image {b}")
    print(f"{'TOTAL':11s} {total:6d} {total_exact:6d} {total - total_exact:5d}"
          f"  ({total_exact / max(total, 1) * 100:.2f}% exact)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
