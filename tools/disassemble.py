#!/usr/bin/env python3
"""Generate NASM (ndisasm) disassembly of the unpacked game image and an
annotated recursive disassembly of all code reachable from the entry point."""
import os, subprocess, sys, re, collections
import capstone

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, "re", "oregon_unpacked.bin")
LOAD = 0x1010
DS_IMAGE_BASE = 0x22310

def main():
    data = open(BIN, "rb").read()
    # 1) flat NASM disassembly
    out_asm = os.path.join(ROOT, "re", "oregon.asm")
    with open(out_asm, "w") as f:
        subprocess.run(["ndisasm", "-b16", "-o0", BIN], stdout=f, check=True)
    # 2) recursive annotated disassembly (segment:ip, strings, DS globals)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    md.detail = True
    def pstr(off):
        if 0 <= off < len(data):
            L = data[off]
            if 4 <= L <= 230 and off + 1 + L <= len(data):
                s = data[off+1:off+1+L]
                if sum(32 <= c < 127 for c in s) >= 0.6 * len(s):
                    return "".join(chr(c) if 32 <= c < 127 else f"<{c:02x}>" for c in s)
        return None
    seen = {}
    funcs = set()
    work = [(0, 0x10a)]
    while work:
        base, ip = work.pop()
        key = (base, ip); off = base + ip
        if key in seen or not (0 <= off < len(data)):
            continue
        ins = next(md.disasm(data[off:off+16], ip), None)
        if not ins:
            continue
        seen[key] = ins
        m = ins.mnemonic; ops = ins.operands; sz = ins.size
        if m in ("call", "lcall"):
            if len(ops) == 2 and ops[0].type == 2 and ops[1].type == 2:
                b = (ops[0].imm - LOAD) * 16; i = ops[1].imm
                if 0 <= b + i < len(data):
                    work.append((b, i)); funcs.add((b, i))
            elif len(ops) == 1 and ops[0].type == 2:
                i = ops[0].imm
                if 0 <= base + i < len(data):
                    work.append((base, i)); funcs.add((base, i))
        elif m in ("jmp", "ljmp"):
            if len(ops) == 2 and ops[0].type == 2 and ops[1].type == 2:
                b = (ops[0].imm - LOAD) * 16; i = ops[1].imm
                if 0 <= b + i < len(data):
                    work.append((b, i)); funcs.add((b, i))
                continue
            if len(ops) == 1 and ops[0].type == 2 and 0 <= base + ops[0].imm < len(data):
                work.append((base, ops[0].imm))
                continue
        elif m.startswith("j") or m.startswith("loop"):
            if len(ops) == 1 and ops[0].type == 2 and 0 <= base + ops[0].imm < len(data):
                work.append((base, ops[0].imm))
        if not (m.startswith("ret") or m in ("jmp", "ljmp", "int3", "hlt")):
            work.append((base, ip + sz))
    out_path = os.path.join(ROOT, "re", "oregon_annotated.asm")
    with open(out_path, "w") as f:
        f.write("; Annotated recursive disassembly of The Oregon Trail (1990) v2.0\n")
        f.write("; Segment bases are image offsets; DS globals are at image offset 0x22310\n")
        for (base, ip), ins in sorted(seen.items()):
            off = base + ip
            comment = ""
            if (base, ip) in funcs:
                comment += " ; FUNC"
            mm = re.search(r"\b(di|si|bx|ax|cx|dx), (0x[0-9a-f]+|\d+)$", f"{ins.mnemonic} {ins.op_str}")
            if mm and ins.mnemonic == "mov":
                imm = int(mm.group(2), 0)
                if imm >= 0x80:
                    s = pstr(base + imm)
                    if s:
                        comment += f" ; CSSTR[{base+imm:#x}]={s[:140]!r}"
            f.write(f"{base:#07x}:{ip:04x} {ins.bytes.hex():<14} {ins.mnemonic} {ins.op_str}{comment}\n")
    # 3) function list / string map
    fmap = []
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
    with open(os.path.join(ROOT, "re", "functions.txt"), "w") as f:
        for (b, ip), strs in sorted(byfunc.items()):
            f.write(f"{b:#07x}:{ip:04x} " + " | ".join(strs[:8]) + "\n")
    print(f"wrote {out_asm} and {out_path} ({len(seen)} instructions, {len(funcs)} functions)")

if __name__ == "__main__":
    main()
