#!/usr/bin/env python3
"""Compare a v2.0 image module with its v2.1 counterpart using the recursive
annotated disassemblies (code only, data skipped).

Stack-check sequences (the v2.0-only `mem ax,N; lcall <runtime>,0x244` pairs)
are removed before alignment so the real code changes stand out.

Usage: compare_versions.py MODULE [limit]
"""
import re
import sys
import difflib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODULES = {
    "OREGON":   (0x00000, 0x00000),
    "UTRAVEL":  (0x00320, 0x00330),
    "URIVER":   (0x04420, 0x042D0),
    "UHUNT":    (0x06060, 0x05ED0),
    "UARRIVAL": (0x07CE0, 0x07B60),
    "UMGMT":    (0x0C000, 0x0BEA0),
    "ULEARN":   (0x0C6B0, 0x0C540),
    "USAVE":    (0x0CDB0, 0x0CC40),
    "USETUP":   (0x0D080, 0x0CFA0),
    "UOPTIONS": (0x0F340, 0x0F300),
    "UUI":      (0x10490, 0x10420),
    "UIMAGE":   (0x14C60, 0x14D00),
}
LINE = re.compile(r"^0x([0-9a-f]+):([0-9a-f]+) ([0-9a-f]+)\s+(\S+)\s*(.*)$")


def load(path, base):
    out = []
    for line in open(path, encoding="latin1"):
        m = LINE.match(line)
        if not m or int(m.group(1), 16) != base:
            continue
        mnem = m.group(4)
        ops = m.group(5).split(";")[0].strip()
        # normalise operands: mask large immediates and absolute data addresses
        ops = re.sub(r"\b0x[0-9a-f]{3,}\b", "IMM", ops)
        out.append((int(m.group(2), 16), mnem, ops))
    return out


def strip_stack_checks(seq, stack_offset):
    """Remove 'mov ax,N' immediately followed by 'lcall seg,stack_offset'."""
    out = []
    i = 0
    pat = re.compile(r"0x[0-9a-f]+, %s$" % re.escape(stack_offset))
    while i < len(seq):
        if (i + 1 < len(seq) and (seq[i][1] == "mov" and re.match(r"ax, ", seq[i][2])) or (seq[i][1] == "xor" and seq[i][2].startswith("ax, ax"))
                and seq[i + 1][1] == "lcall" and pat.search(seq[i + 1][2])):
            i += 2
            continue
        out.append(seq[i])
        i += 1
    return out


def main():
    name = sys.argv[1]
    limit = int(sys.argv[2]) if len(sys.argv) > 2 else 25
    b0, b1 = MODULES[name]
    a = strip_stack_checks(load(ROOT / "re" / "oregon_annotated.asm", b0), "0x244")
    b = strip_stack_checks(load(ROOT / "re" / "oregon_v21_annotated.asm", b1), "0x244")
    print(f"# {name}: v2.0 {len(a)} insns, v2.1 {len(b)} insns (stack checks removed)")
    ta = [f"{m} {o}" for _, m, o in a]
    tb = [f"{m} {o}" for _, m, o in b]
    sm = difflib.SequenceMatcher(a=ta, b=tb, autojunk=False)
    blocks = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            continue
        print(f"\n== {tag} v20[{i1}:{i2}] v21[{j1}:{j2}]")
        for k in range(i1, min(i2, i1 + limit)):
            ip, m, o = a[k]
            print(f"  - {ip:04x}: {m} {o}")
        for k in range(j1, min(j2, j1 + limit)):
            ip, m, o = b[k]
            print(f"  + {ip:04x}: {m} {o}")
        blocks += 1
        if blocks >= 15:
            print("... (more)")
            break


if __name__ == "__main__":
    main()
