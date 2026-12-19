#!/usr/bin/env python3
"""Compare a linked v2.1 build against the v2.1 image as instruction *sets*.

Each instruction is normalised so that link-dependent values do not matter:

  * absolute data addresses (memory operand with no base register) are masked,
  * immediates >= 0x100 are masked,
  * far call/jump segment and offset are masked,
  * stack-frame displacements (`[bp±n]`) and small immediates are kept,
    because they describe the code itself.

The normalised instructions of the compiled module and of the image module are
then compared as multisets, which answers "same set of instructions, modulo
addresses?" without being disturbed by code ordering.

Usage: instruction_set_diff.py EXE MAP [MODULE...]
"""
import re
import sys
import collections
from pathlib import Path
import capstone

ROOT = Path(__file__).resolve().parent.parent
V21 = (ROOT / "re" / "oregon_v21_unpacked.bin").read_bytes()

TARGET = {
    "OREGONTRAIL": (0x00000, 0x330), "UTRAVEL": (0x00330, 0x3FA0),
    "URIVER": (0x042D0, 0x1C00), "UHUNT": (0x05ED0, 0x1C90),
    "UARRIVAL": (0x07B60, 0x4340), "UMGMT": (0x0BEA0, 0x06A0),
    "ULEARN": (0x0C540, 0x0700), "USAVE": (0x0CC40, 0x0360),
    "USETUP": (0x0CFA0, 0x2360), "UOPTIONS": (0x0F300, 0x1120),
    "UUI": (0x10420, 0x48E0), "UIMAGE": (0x14D00, 0x04C0),
}
LINE = re.compile(r"^\s*([0-9A-F]+)H\s+[0-9A-F]+H\s+([0-9A-F]+)H\s+(\S+)\s+CODE")


def map_sizes(path):
    out = {}
    for line in open(path):
        m = LINE.match(line)
        if m:
            out[m.group(3)] = (int(m.group(1), 16), int(m.group(2), 16))
    return out


def norm(code):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    md.detail = True
    out = collections.Counter()
    off = 0
    while off < len(code):
        ins = next(md.disasm(code[off:off + 16], off), None)
        if not ins:
            off += 1
            continue
        if ins.mnemonic in ("lcall", "ljmp"):
            out[ins.mnemonic + " far"] += 1
            off += ins.size
            continue
        parts = []
        for op in ins.operands:
            if op.type == 3:                      # immediate
                parts.append("I" if op.imm >= 0x100 else hex(op.imm))
            elif op.type == 1:                    # register
                parts.append("R")
            elif op.type == 2:                    # memory
                base = ins.reg_name(op.mem.base) if op.mem.base else ""
                if base in ("bp", "ebp", "sp", "esp"):
                    parts.append(f"[{base}{op.mem.disp:+#x}]")
                else:
                    parts.append("[abs]")
            else:
                parts.append("?")
        out[f"{ins.mnemonic} {','.join(parts)}"] += 1
        off += ins.size
    return out


def main():
    exe, mapf = sys.argv[1], sys.argv[2]
    wanted = sys.argv[3:] or list(TARGET)
    sizes = map_sizes(mapf)
    img = Path(exe).read_bytes()
    hdr = int.from_bytes(img[8:10], "little") * 16
    img = img[hdr:]

    print(f"{'module':11s} {'compiled':>8s} {'image':>7s} {'common':>7s} {'coverage':>8s}")
    for name in wanted:
        if name not in sizes or name not in TARGET:
            continue
        st, sz = sizes[name]
        b21, sz21 = TARGET[name]
        a = norm(img[st:st + sz])
        b = norm(V21[b21:b21 + sz21])
        common = sum((a & b).values())
        cov = common / max(sum(b.values()), 1)
        print(f"{name:11s} {sum(a.values()):8d} {sum(b.values()):7d} {common:7d} {cov * 100:7.1f}%")
    return 0


if __name__ == "__main__":
    sys.exit(main())
