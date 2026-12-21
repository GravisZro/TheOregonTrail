#!/usr/bin/env python3
"""Extract and inspect the TP 5.0 TPC.EXE MZ image.

Usage: analyze.py [TPC.EXE]
Writes tpc_load.bin and prints header, segment list hints and key strings.
"""
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
EXE = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "other/compiler/TPC.EXE"
OUT = Path(__file__).with_name("tpc_load.bin")

data = EXE.read_bytes()
hdr = struct.unpack_from("<14H", data, 0)
h = hdr[4] * 16
load = data[h:]
OUT.write_bytes(load)
print("header bytes", hex(h), "load bytes", hex(len(load)))
print("cs", hex(hdr[11]), "ip", hex(hdr[10]), "ss", hex(hdr[7]), "sp", hex(hdr[8]))
for s in (b"DATA", b"Data segment too large", b"HEAP", b"Publics by Value"):
    off = load.find(s)
    print(f"{s.decode():24s} load+{off:#06x}" if off >= 0 else f"{s!r} not found")
try:
    subprocess.run(["ndisasm", "-b", "16", str(OUT)], check=True)
except FileNotFoundError:
    print("ndisasm not installed")
