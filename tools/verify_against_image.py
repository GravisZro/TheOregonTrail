#!/usr/bin/env python3
"""Verify the v2.1 Pascal reconstruction against the v2.1 image, module by module.

It extracts each compiled unit's code segment from a linked `OREGON.EXE`
using its `OREGON.MAP`, then disassembles it next to the same module in
`re/oregon_v21_unpacked.bin` and reports the aligned instruction differences.

Only code-shape differences are reported: absolute data addresses, far-call
segment words and call targets are masked, because the reconstructed build is
linked at different addresses than the original.

Usage:
  verify_against_image.py EXE MAP MODULE [limit]
"""
import re
import sys
import difflib
from pathlib import Path
import capstone

ROOT = Path(__file__).resolve().parent.parent
V21 = (ROOT / "re" / "oregon_v21_unpacked.bin").read_bytes()

TARGET_BASE = {
    "OREGONTRAIL": 0x00000, "UTRAVEL": 0x00330, "URIVER": 0x042D0,
    "UHUNT": 0x05ED0, "UARRIVAL": 0x07B60, "UMGMT": 0x0BEA0,
    "ULEARN": 0x0C540, "USAVE": 0x0CC40, "USETUP": 0x0CFA0,
    "UOPTIONS": 0x0F300, "UUI": 0x10420, "UIMAGE": 0x14D00,
}

LINE = re.compile(r"^\s*([0-9A-F]+)H\s+([0-9A-F]+)H\s+([0-9A-F]+)H\s+(\S+)\s+CODE")


def map_sizes(path):
    out = {}
    for line in open(path):
        m = LINE.match(line)
        if m:
            out[m.group(4)] = (int(m.group(1), 16), int(m.group(3), 16))
    return out


def exe_image(path):
    data = Path(path).read_bytes()
    hdr = int.from_bytes(data[8:10], "little") * 16
    return data[hdr:]


def dis(data, size):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    md.detail = True
    out = []
    off = 0
    while off < size:
        ins = next(md.disasm(data[off:off + 16], off), None)
        if not ins:
            off += 1
            continue
        ops = []
        for op in ins.operands:
            if op.type == 3:
                ops.append("I" if op.imm >= 0x100 else hex(op.imm))
            elif op.type == 1:
                ops.append("R")
            elif op.type == 2:
                shape = "M"
                if op.mem.base:
                    shape += "b"
                if op.mem.index:
                    shape += "i"
                if op.mem.disp:
                    shape += "A" if abs(op.mem.disp) >= 0x100 else hex(op.mem.disp)
                ops.append(shape)
            else:
                ops.append("?")
        txt = f"{ins.mnemonic} {','.join(ops)}"
        if ins.mnemonic in ("lcall", "ljmp"):
            txt = ins.mnemonic + " far"
        out.append((off, txt, ins.mnemonic, ins.op_str))
        off += ins.size
    return out


def main():
    exe, mapf, module = sys.argv[1], sys.argv[2], sys.argv[3]
    limit = int(sys.argv[4]) if len(sys.argv) > 4 else 20
    sizes = map_sizes(mapf)
    if module not in sizes:
        print(f"{module} not in map")
        return 2
    start, size = sizes[module]
    img = exe_image(exe)
    mine = dis(img[start:start + size], size)
    theirs = dis(V21[TARGET_BASE[module]:], size + 0x30)
    a = [x[1] for x in mine]
    b = [x[1] for x in theirs]
    sm = difflib.SequenceMatcher(a=a, b=b, autojunk=False)
    same = sum(1 for x, y in zip(a, b) if x == y)
    print(f"# {module}: compiled {len(mine)} insns, image {len(theirs)} insns, "
          f"identical-in-order {same}")
    blocks = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        print(f"\n== {tag} compiled[{i1}:{i2}] image[{j1}:{j2}]")
        for k in range(i1, min(i2, i1 + limit)):
            off, _, m, o = mine[k]
            print(f"  - {off:04x}: {m} {o}")
        for k in range(j1, min(j2, j1 + limit)):
            off, _, m, o = theirs[k]
            print(f"  + {off:04x}: {m} {o}")
        blocks += 1
        if blocks >= 15:
            print("... (more)")
            break
    return 0


if __name__ == "__main__":
    sys.exit(main())
