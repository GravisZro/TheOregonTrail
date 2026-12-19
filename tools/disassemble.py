#!/usr/bin/env python3
"""Generate NASM (ndisasm) disassembly of an unpacked game image and an
annotated recursive disassembly of all code reachable from the entry point.

Supported targets:

  v20  original v2.0 image (re/oregon_unpacked.bin)          -> re/oregon*.asm
  v21  original v2.1 image (re/oregon_v21_unpacked.bin)      -> re/oregon_v21*.asm

The image is a flat dump of the loaded program (load segment 0x1010), the
same layout used by the Unicorn comparison tests.  Globals are annotated
against the shared data segment (DS) image base of each release.

The v2.0 target adds explicit roots for the UFONT/UPCX callback functions
that are unreachable through direct call/jump flow.  The v2.1 library
modules were rebuilt and their internal layouts differ, so the v2.1
annotated disassembly currently covers the entry-reachable code only.
"""
import os
import re
import subprocess
import sys
import argparse
import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOAD = 0x1010

# Per-release configuration: (image path, DS image base, prefix for outputs).
TARGETS = {
    "v20": {
        "image": os.path.join(ROOT, "re", "oregon_unpacked.bin"),
        "ds_base": 0x22310,
        "prefix": "oregon",
        "funcs": "functions.txt",
        "label": "v2.0",
    },
    "v21": {
        "image": os.path.join(ROOT, "re", "oregon_v21_unpacked.bin"),
        "ds_base": 0x23480,
        "prefix": "oregon_v21",
        "funcs": "oregon_v21_functions.txt",
        "label": "v2.1",
    },
}

# Functions found by the Ghidra audit that are present in the original
# binary/reconstructed Pascal units but are not reachable from the program
# entry through direct call/jump flow.  They are all documented UFONT/UPCX
# entry points (including table-driven/callback routines).  These roots are
# specific to the v2.0 module layout.
EXTRA_FUNC_ROOTS_V20 = [
    # UFONT (0x150c0)
    (0x150c0, 0x0072), (0x150c0, 0x0162), (0x150c0, 0x01e8),
    (0x150c0, 0x0922), (0x150c0, 0x0a26), (0x150c0, 0x0b3f),
    (0x150c0, 0x0be7), (0x150c0, 0x1226), (0x150c0, 0x1471),
    (0x150c0, 0x14bb), (0x150c0, 0x14fe), (0x150c0, 0x1541),
    (0x150c0, 0x1584), (0x150c0, 0x15c7), (0x150c0, 0x2fdb),
    # UPCX (0x182e0)
    (0x182e0, 0x0047), (0x182e0, 0x011a), (0x182e0, 0x0155),
    (0x182e0, 0x0204), (0x182e0, 0x0c6b), (0x182e0, 0x1910),
    (0x182e0, 0x1b10), (0x182e0, 0x1f89), (0x182e0, 0x1fd8),
    (0x182e0, 0x2027), (0x182e0, 0x2392), (0x182e0, 0x24cd),
    (0x182e0, 0x2719), (0x182e0, 0x2843), (0x182e0, 0x28e8),
    (0x182e0, 0x2b1b), (0x182e0, 0x2cfd), (0x182e0, 0x2ee7),
    (0x182e0, 0x2f5c), (0x182e0, 0x3042), (0x182e0, 0x3092),
    (0x182e0, 0x30a6), (0x182e0, 0x30e7), (0x182e0, 0x3101),
    (0x182e0, 0x313c), (0x182e0, 0x314c), (0x182e0, 0x31fe),
    (0x182e0, 0x3265), (0x182e0, 0x3396), (0x182e0, 0x33c7),
    (0x182e0, 0x34fa), (0x182e0, 0x350b), (0x182e0, 0x37ba),
    (0x182e0, 0x3a52), (0x182e0, 0x3b12),
]


def pstr(data, off):
    if 0 <= off < len(data):
        L = data[off]
        if 4 <= L <= 230 and off + 1 + L <= len(data):
            s = data[off + 1:off + 1 + L]
            if sum(32 <= c < 127 for c in s) >= 0.6 * len(s):
                return "".join(chr(c) if 32 <= c < 127 else f"<{c:02x}>" for c in s)
    return None


def disassemble(data, extra_roots, header, out_path):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    md.detail = True
    seen = {}
    funcs = set(extra_roots)
    work = [(0, 0x10a)] + list(extra_roots)
    while work:
        base, ip = work.pop()
        key = (base, ip)
        off = base + ip
        if key in seen or not (0 <= off < len(data)):
            continue
        ins = next(md.disasm(data[off:off + 16], ip), None)
        if not ins:
            continue
        seen[key] = ins
        m = ins.mnemonic
        ops = ins.operands
        sz = ins.size
        if m in ("call", "lcall"):
            if len(ops) == 2 and ops[0].type == 2 and ops[1].type == 2:
                b = (ops[0].imm - LOAD) * 16
                i = ops[1].imm
                if 0 <= b + i < len(data):
                    work.append((b, i))
                    funcs.add((b, i))
            elif len(ops) == 1 and ops[0].type == 2:
                i = ops[0].imm
                if 0 <= base + i < len(data):
                    work.append((base, i))
                    funcs.add((base, i))
        elif m in ("jmp", "ljmp"):
            if len(ops) == 2 and ops[0].type == 2 and ops[1].type == 2:
                b = (ops[0].imm - LOAD) * 16
                i = ops[1].imm
                if 0 <= b + i < len(data):
                    work.append((b, i))
                    funcs.add((b, i))
                continue
            if len(ops) == 1 and ops[0].type == 2 and 0 <= base + ops[0].imm < len(data):
                work.append((base, ops[0].imm))
                continue
        elif m.startswith("j") or m.startswith("loop"):
            if len(ops) == 1 and ops[0].type == 2 and 0 <= base + ops[0].imm < len(data):
                work.append((base, ops[0].imm))
        if not (m.startswith("ret") or m in ("jmp", "ljmp", "int3", "hlt")):
            work.append((base, ip + sz))
    with open(out_path, "w") as f:
        f.write(header)
        for (base, ip), ins in sorted(seen.items()):
            comment = ""
            if (base, ip) in funcs:
                comment += " ; FUNC"
            mm = re.search(r"\b(di|si|bx|ax|cx|dx), (0x[0-9a-f]+|\d+)$", f"{ins.mnemonic} {ins.op_str}")
            if mm and ins.mnemonic == "mov":
                imm = int(mm.group(2), 0)
                if imm >= 0x80:
                    s = pstr(data, base + imm)
                    if s:
                        comment += f" ; CSSTR[{base + imm:#x}]={s[:140]!r}"
            f.write(f"{base:#07x}:{ip:04x} {ins.bytes.hex():<14} {ins.mnemonic} {ins.op_str}{comment}\n")
    return len(seen), len(funcs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", nargs="?", default="v20", choices=sorted(TARGETS),
                        help="which release to disassemble (default: v20)")
    options = parser.parse_args()

    cfg = TARGETS[options.target]
    data = open(cfg["image"], "rb").read()
    prefix = cfg["prefix"]
    ds_base = cfg["ds_base"]

    out_asm = os.path.join(ROOT, "re", f"{prefix}.asm")
    with open(out_asm, "w") as f:
        subprocess.run(["ndisasm", "-b16", "-o0", cfg["image"]], stdout=f, check=True)

    extra_roots = EXTRA_FUNC_ROOTS_V20 if options.target == "v20" else []

    out_path = os.path.join(ROOT, "re", f"{prefix}_annotated.asm")
    header = (
        f"; Annotated recursive disassembly of The Oregon Trail (1990) {cfg['label']}\n"
        f"; Segment bases are image offsets; DS globals are at image offset {ds_base:#x}\n"
    )
    if not extra_roots:
        header += "; Reachable code only (no unreachable UFONT/UPCX callback roots)\n"
    nins, nfuncs = disassemble(data, extra_roots, header, out_path)

    # Function list / string map
    cur = None
    byfunc = {}
    for line in open(out_path):
        m = re.match(r"(0x[0-9a-f]+):([0-9a-f]+)", line)
        if not m:
            continue
        if "; FUNC" in line:
            cur = (int(m.group(1), 16), int(m.group(2), 16))
            byfunc[cur] = []
        if cur and "; CSSTR[" in line:
            byfunc[cur].append(line.split("; CSSTR[")[1].split("=", 1)[1].strip())
    with open(os.path.join(ROOT, "re", cfg["funcs"]), "w") as f:
        for (b, ip), strs in sorted(byfunc.items()):
            f.write(f"{b:#07x}:{ip:04x} " + " | ".join(strs[:8]) + "\n")
    print(f"wrote {out_asm}, {out_path} ({nins} instructions, {nfuncs} functions)")


if __name__ == "__main__":
    main()
