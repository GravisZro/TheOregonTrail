#!/usr/bin/env python3
"""Find an UNLZEXE/LZEXE recipe that reproduces original/v2.0/OREGON.EXE byte-for-byte.

The script works on copies in a temporary directory and invokes the bundled DOS
utilities through headless DOSBox (SDL_VIDEODRIVER=dummy):

  1. Decompress original/v2.0/OREGON.EXE with tools/UNLZEXE.EXE.
  2. Try candidate LZEXE.EXE command lines on copies of the decompressed EXE.
  3. Compare each result's SHA-256 with original/v2.0/OREGON.EXE and stop at the
     first exact match.

Use --output PATH to keep a copy of the matching compressed executable.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORIGINAL = ROOT / "original" / "v2.0" / "OREGON.EXE"
UNLZEXE = ROOT / "tools" / "UNLZEXE.EXE"
LZEXE = ROOT / "tools" / "lzexe" / "LZEXE.EXE"


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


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


def decompress(workdir: Path, source: Path) -> Path:
    shutil.copy2(UNLZEXE, workdir / "UNLZEXE.EXE")
    shutil.copy2(source, workdir / "ORIGINAL.EXE")
    code, output = run_dosbox(workdir, ["UNLZEXE ORIGINAL.EXE UNPACKED.EXE > UNLZ.LOG"])
    unpacked = workdir / "UNPACKED.EXE"
    if code != 0 or not unpacked.exists():
        raise RuntimeError(f"UNLZEXE failed (exit {code}):\n{output}")
    log = (workdir / "UNLZ.LOG").read_text(errors="replace")
    if "unpacked file 'UNPACKED.EXE' is generated" not in log:
        raise RuntimeError(f"UNLZEXE did not report success:\n{log}")
    return unpacked


def lzexe_attempt(workdir: Path, unpacked: Path, input_name: str, args):
    shutil.copy2(LZEXE, workdir / "LZEXE.EXE")
    target = workdir / input_name
    shutil.copy2(unpacked, target)
    # LZEXE replaces the named input file with the compressed version.
    parts = [args[0]]
    for arg in args[1:]:
        parts.append(input_name if arg == "INPUT" else arg)
    batch_cmd = " ".join(parts)
    code, output = run_dosbox(workdir, [f"{batch_cmd} > LZ.LOG"])
    if code != 0 or not target.exists():
        return None, f"exit {code}: {output.strip()}"
    return target, ""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="copy the matching compressed EXE here")
    parser.add_argument("--keep", action="store_true", help="keep the temporary working directory")
    options = parser.parse_args()

    for required in (ORIGINAL, UNLZEXE, LZEXE):
        if not required.exists():
            print(f"missing required file: {required}", file=sys.stderr)
            return 2

    expected = sha256(ORIGINAL)
    base = Path("/tmp/opencode")
    if not base.is_dir():
        base = None
    tmp = Path(tempfile.mkdtemp(prefix="lzexe_roundtrip_", dir=base))
    try:
        unpack_dir = tmp / "unpack"
        unpack_dir.mkdir()
        unpacked = decompress(unpack_dir, ORIGINAL)

        # Candidate combinations: input filename style and LZEXE argument forms.
        input_names = ["OREGON.EXE", "OREGONU.EXE"]
        lzexe_args = [
            ["LZEXE.EXE", "INPUT"],
            ["LZEXE.EXE", "INPUT", "."],
        ]
        combinations = [
            (input_name, args)
            for input_name in input_names
            for args in lzexe_args
        ]

        matched = False
        for index, (input_name, args) in enumerate(combinations, 1):
            attempt = tmp / f"attempt_{index}"
            attempt.mkdir()
            result, error = lzexe_attempt(attempt, unpacked, input_name, args)
            recipe = " ".join(input_name if a == "INPUT" else a for a in args)
            if result is None:
                print(f"[{index}/{len(combinations)}] {recipe}: failed ({error})")
                continue
            digest = sha256(result)
            same = digest == expected
            print(f"[{index}/{len(combinations)}] {recipe}: {digest} {'MATCH' if same else 'no match'}")
            if same:
                print(f"MATCHING RECIPE: UNLZEXE -> {recipe}")
                if options.output:
                    options.output.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(result, options.output)
                    print(f"wrote {options.output}")
                matched = True
                break

        if not matched:
            print("no combination reproduced the original EXE", file=sys.stderr)
            return 1
        if options.keep:
            print(f"temporary files kept in {tmp}")
            return 0
        return 0
    finally:
        if not options.keep:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
