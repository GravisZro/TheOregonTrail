#!/usr/bin/env python3
"""Search for the `uses` ordering that reproduces the original module layout.

Turbo Pascal 5.0 links units in the post-order of the main program's `uses`
clause (dependencies first, then the unit itself).  The resulting segment order
and base addresses are visible in the generated `OREGON.MAP`.  This tool tries
candidate orderings, rebuilds, and scores each build against a target module
order derived from the original image.

Usage:
  find_link_order.py [--target-order A,B,C,...] [--limit N] [--keep DIR]

The default target order is the v2.1 image order (game units plus the linked
libraries).  Candidate orderings tried, in sequence:

  1. the current `uses` clause,
  2. the target order as written,
  3. the reverse of the current clause,
  4. permutations of the game-unit block (breadth-limited by --limit).

Only `OREGON.PAS`'s `uses` clause is modified, and only in the private build
directory.
"""
import argparse
import itertools
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STAGE = Path("/tmp/stage_v2")
TARGET_ORDER = [
    "OREGONTRAIL", "UTRAVEL", "URIVER", "UHUNT", "UARRIVAL", "UMGMT",
    "ULEARN", "USAVE", "USETUP", "UOPTIONS", "UUI", "UIMAGE",
    "UFONT", "UPCX", "UMEM", "GRAPH", "CRT", "SYSTEM",
]
MAP_LINE = re.compile(r"^\s*([0-9A-F]+)H\s+([0-9A-F]+)H\s+([0-9A-F]+)H\s+(\S+)\s+CODE")
USES = re.compile(r"^uses\b(.*?);", re.S | re.I | re.M)


def read_uses(text):
    m = USES.search(text)
    if not m:
        return None
    body = m.group(1)
    return [u.strip() for u in body.replace("\n", " ").split(",") if u.strip()]


def write_uses(text, units):
    m = USES.search(text)
    if not m:
        return text
    lines = []
    cur = "uses"
    for i, u in enumerate(units):
        token = u + ("," if i + 1 < len(units) else ";")
        if len(cur) + len(token) + 1 > 78:
            lines.append(cur)
            cur = "  " + token
        else:
            cur += (" " if cur != "uses" else " ") + token
    lines.append(cur)
    return text[:m.start()] + "\n".join(lines) + text[m.end():]


def module_order(map_path):
    order = []
    for line in open(map_path):
        m = MAP_LINE.match(line)
        if m:
            order.append(m.group(4))
    return order


def score(order, target):
    """Number of modules in the correct position plus prefix bonus."""
    n = sum(1 for a, b in zip(order, target) if a == b)
    prefix = 0
    for a, b in zip(order, target):
        if a != b:
            break
        prefix += 1
    return n, prefix


def run_build(workdir: Path, uses_units):
    src = (STAGE / "OREGON.PAS").read_text()
    (workdir / "OREGON.PAS").write_bytes(
        write_uses(src, uses_units).replace("\r\n", "\n").replace("\n", "\r\n").encode("latin1"))
    batch = workdir / "GO.BAT"
    batch.write_bytes(b"@echo off\r\nTPC OREGON.PAS /GP > OR.LOG\r\n"
                      b"IF ERRORLEVEL 1 GOTO fail\r\necho DONE > DONE.TXT\r\nexit\r\n"
                      b":fail\r\necho FAIL > DONE.TXT\r\nexit\r\n")
    env = dict(os.environ)
    env["SDL_VIDEODRIVER"] = "dummy"
    try:
        subprocess.run(["dosbox", "-conf", "/dev/null", "-c", f"mount c {workdir}",
                        "-c", "c:", "-c", "GO.BAT", "-c", "exit"],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                       timeout=180)
    except subprocess.TimeoutExpired:
        return None
    done = workdir / "DONE.TXT"
    if not done.exists() or done.read_text(errors="replace").strip() != "DONE":
        return None
    return module_order(workdir / "OREGON.MAP")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--target-order", default="")
    ap.add_argument("--limit", type=int, default=8, help="max permutation candidates")
    ap.add_argument("--keep", default="")
    ap.add_argument("--uses", default="", help="literal comma-separated uses clause to test")
    args = ap.parse_args()

    target = args.target_order.split(",") if args.target_order else TARGET_ORDER
    base_uses = read_uses((STAGE / "OREGON.PAS").read_text())
    if not base_uses:
        print("cannot parse the uses clause", file=sys.stderr)
        return 2

    candidates = []
    if args.uses:
        candidates.append(("explicit", [u.strip() for u in args.uses.split(",")]))
    candidates.append(("current", base_uses))
    target_uses = [u for u in target if u in base_uses]
    target_uses += [u for u in base_uses if u not in target_uses]
    candidates.append(("target-order", target_uses))
    candidates.append(("reversed", list(reversed(base_uses))))

    # Permute only the game-unit block, keeping compiler units at the end.
    compiler = {"Crt", "Graph", "Dos", "UGlobals"}
    game = [u for u in base_uses if u not in compiler]
    tail = [u for u in base_uses if u in compiler]
    for i, perm in enumerate(itertools.permutations(game)):
        if i >= args.limit:
            break
        candidates.append((f"perm{i}", list(perm) + tail))

    if args.keep:
        work = Path(args.keep)
        if not work.exists():
            shutil.copytree(STAGE, work)
    else:
        work = Path(tempfile.mkdtemp(prefix="linkorder_", dir="/tmp"))
        shutil.copytree(STAGE, work, dirs_exist_ok=True)

    best = None
    for name, uses in candidates:
        order = run_build(work, uses)
        if order is None:
            print(f"{name:14s} build failed")
            continue
        n, prefix = score(order, target)
        exact = order == target
        print(f"{name:14s} positions {n:2d}/{len(target)}  prefix {prefix:2d}"
              f"{'  EXACT' if exact else ''}")
        if best is None or (n, prefix) > (best[0], best[1]):
            best = (n, prefix, name, uses, order)
        if exact:
            break

    if best:
        n, prefix, name, uses, order = best
        print(f"\nbest: {name}  positions {n}/{len(target)} prefix {prefix}")
        print("uses " + ", ".join(uses) + ";")
        print("built order: " + ", ".join(order))
    return 0


if __name__ == "__main__":
    sys.exit(main())
