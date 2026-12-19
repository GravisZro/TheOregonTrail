#!/usr/bin/env python3
"""Unpack the LZEXE v0.91 compressed OREGON.EXE (v2.0) using the original
decompressor stub executed inside Unicorn Engine.

The produced image is a flat memory dump of the loaded program (load segment
0x1010) trimmed to the initialised image size (0x23830 bytes).  All absolute
far-call segments in the image assume a load segment of 0x1010, matching the
layout used by the Unicorn comparison tests.
"""
import os, struct, sys
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UcError
from unicorn.x86_const import *

LOAD_SEG = 0x1010
PSP_SEG = 0x1000
IMAGE_SIZE = 0x23830

def unpack(data: bytes) -> bytes:
    uc = Uc(UC_ARCH_X86, UC_MODE_16)
    uc.mem_map(0, 0x100000)
    uc.mem_write(PSP_SEG * 16, b"\0" * 0x100)
    uc.mem_write(LOAD_SEG * 16, data[0x20:])
    entry_cs = LOAD_SEG + struct.unpack_from("<H", data, 22)[0]
    entry_ip = struct.unpack_from("<H", data, 20)[0]
    uc.reg_write(UC_X86_REG_CS, entry_cs)
    uc.reg_write(UC_X86_REG_IP, entry_ip)
    uc.reg_write(UC_X86_REG_DS, PSP_SEG)
    uc.reg_write(UC_X86_REG_ES, PSP_SEG)
    uc.reg_write(UC_X86_REG_SS, LOAD_SEG + struct.unpack_from("<H", data, 14)[0])
    uc.reg_write(UC_X86_REG_SP, struct.unpack_from("<H", data, 16)[0])
    uc.reg_write(UC_X86_REG_AX, 0)
    state = {"done": False}
    def hook(uc, addr, size, ud):
        cs = uc.reg_read(UC_X86_REG_CS)
        ip = uc.reg_read(UC_X86_REG_IP)
        if cs == LOAD_SEG and ip == 0x10a:
            state["done"] = True
            uc.emu_stop()
    uc.hook_add(UC_HOOK_CODE, hook)
    try:
        uc.emu_start((entry_cs << 4) + entry_ip, 0, count=5_000_000)
    except UcError as exc:
        if not state["done"]:
            raise
    if not state["done"]:
        raise RuntimeError("decompressor did not reach original entry point")
    mem = uc.mem_read(LOAD_SEG * 16, IMAGE_SIZE)
    return bytes(mem)

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    src = os.path.join(root, "original", "v2.0", "OREGON.EXE")
    dst = os.path.join(root, "re", "oregon_unpacked.bin")
    with open(src, "rb") as f:
        data = f.read()
    image = unpack(data)
    with open(dst, "wb") as f:
        f.write(image)
    print(f"wrote {dst} ({len(image)} bytes)")

if __name__ == "__main__":
    main()
