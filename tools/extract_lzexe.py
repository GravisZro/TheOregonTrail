#!/usr/bin/env python3
"""Decompress an LZEXE v0.91 EXE and write the flat relocated load image.

This is the generic, reproducible counterpart of the Unicorn-based
tools/unpack_lzexe.py: it drives the verified tools/UNLZEXE.EXE through
headless DOSBox, then applies the MZ relocation table for the standard load
segment 0x1010 (the layout used by the Unicorn comparison tests).

Examples:

  # v2.0 game (defaults)
  python3 tools/extract_lzexe.py

  # v2.1 OREGON.EXE extracted from the 720K disk image
  python3 tools/extract_lzexe.py \
      --source original/v2.1/OREGON.EXE \
      --output re/oregon_v21_unpacked.bin
"""
import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_SOURCE = ROOT / "original" / "v2.0" / "OREGON.EXE"
DEFAULT_OUTPUT = ROOT / "re" / "oregon_unpacked.bin"
UNLZEXE = ROOT / "tools" / "UNLZEXE.EXE"
LOAD_SEG = 0x1010


def sha256(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def run_dosbox(workdir: Path, lines, timeout=30):
    batch = workdir / "RUN.BAT"
    batch.write_bytes(("@echo off\r\n" + "\r\n".join(list(lines) + ["exit"]) + "\r\n").encode("ascii"))
    env = dict(os.environ)
    env["SDL_VIDEODRIVER"] = "dummy"
    cmd = [
        os.environ.get("DOSBOX", "dosbox"),
        "-conf",
        "/dev/null",
        "-c",
        f"mount c {workdir}",
        "-c",
        "c:",
        "-c",
        "RUN.BAT",
        "-c",
        "exit",
    ]
    result = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout)
    return result.returncode, result.stdout.decode("latin1", "replace")


def unlzexe(source: Path, workdir: Path) -> bytes:
    shutil.copy2(UNLZEXE, workdir / "UNLZEXE.EXE")
    shutil.copy2(source, workdir / "PACKED.EXE")
    code, output = run_dosbox(workdir, ["UNLZEXE PACKED.EXE UNPACKED.EXE > UNLZ.LOG"])
    unpacked = workdir / "UNPACKED.EXE"
    if code != 0 or not unpacked.exists():
        raise RuntimeError(f"UNLZEXE failed (exit {code}):\n{output}")
    log = (unpacked.parent / "UNLZ.LOG").read_text(errors="replace")
    if "unpacked file 'UNPACKED.EXE' is generated" not in log:
        raise RuntimeError(f"UNLZEXE did not report success:\n{log}")
    return unpacked.read_bytes()


def flat_image(exe: bytes) -> bytes:
    """Apply the MZ relocation table for load segment 0x1010 and return the
    flat load image (header stripped)."""
    hdr = struct.unpack_from("<14H", exe, 0)
    crlc = hdr[3]
    lfarlc = hdr[12]
    hdrsize = hdr[4] * 16
    image = bytearray(exe[hdrsize:])
    for i in range(crlc):
        off = exe[lfarlc + i * 4] | (exe[lfarlc + i * 4 + 1] << 8)
        seg = exe[lfarlc + i * 4 + 2] | (exe[lfarlc + i * 4 + 3] << 8)
        p = seg * 16 + off
        if p + 2 > len(image):
            raise RuntimeError(f"relocation out of range: seg={seg:#x} off={off:#x}")
        v = image[p] | (image[p + 1] << 8)
        v = (v + LOAD_SEG) & 0xFFFF
        image[p] = v & 0xFF
        image[p + 1] = v >> 8
    return bytes(image)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    options = parser.parse_args()

    if not options.source.exists():
        print(f"missing source: {options.source}", file=sys.stderr)
        return 2

    with tempfile.TemporaryDirectory(prefix="unlzexe_") as td:
        exe = unlzexe(options.source, Path(td))
        image = flat_image(exe)

    options.output.parent.mkdir(parents=True, exist_ok=True)
    options.output.write_bytes(image)
    print(f"wrote {options.output} ({len(image)} bytes, sha256 {sha256(image)})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
