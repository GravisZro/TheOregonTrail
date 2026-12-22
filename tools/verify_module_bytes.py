#!/usr/bin/env python3
"""Per-module byte comparison of a rebuilt v2.1 EXE against the v2.1 image.

For every Pascal module, compare the rebuilt code at its `OREGON.MAP` start
against the same module in `re/oregon_v21_unpacked.bin`.

Only link/data-layout dependent bytes are masked:

  * far call/jump targets (their segment word depends on the final link),
  * immediates >= 0x100 (Turbo Pascal DS-relative global addresses),
  * memory displacements >= 0x100 (global/array addresses).

Opcodes, instruction lengths, registers, stack displacements and small
constants are never masked, so a module is reported OK only when its code is
byte-identical modulo those addresses.

The rebuild is linked at different absolute addresses than the original, so
this is the meaningful definition of "byte-identical" for an intermediate
build.  Full executable byte-identity additionally requires identical module
sizes, bases and DATA layout; see `re/v21_data_layout_status.md`.

Usage:
  verify_module_bytes.py EXE MAP [--image BIN] [--annotated ASM] [--linked]
"""
import argparse
import re
import sys
from pathlib import Path

import capstone

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_IMAGE = ROOT / "re" / "oregon_v21_unpacked.bin"
DEFAULT_ANN = ROOT / "re" / "oregon_v21_annotated.asm"

# v2.1 module bases and the next module base (occupied span).
TARGET = {
    "OREGONTRAIL": 0x00000, "UTRAVEL": 0x00330, "URIVER": 0x042D0,
    "UHUNT": 0x05ED0, "UARRIVAL": 0x07B60, "UMGMT": 0x0BEA0,
    "ULEARN": 0x0C540, "USAVE": 0x0CC40, "USETUP": 0x0CFA0,
    "UOPTIONS": 0x0F300, "UUI": 0x10420, "UIMAGE": 0x14D00,
}
NEXT = {
    "OREGONTRAIL": 0x00330, "UTRAVEL": 0x042D0, "URIVER": 0x05ED0,
    "UHUNT": 0x07B60, "UARRIVAL": 0x0BEA0, "UMGMT": 0x0C540,
    "ULEARN": 0x0CC40, "USAVE": 0x0CFA0, "USETUP": 0x0F300,
    "UOPTIONS": 0x10420, "UUI": 0x14D00, "UIMAGE": 0x151C0,
}
# Statically linked modules, checked with --linked.  Values are
# (image base, image end / next module base).
LINKED = {
    "ULICENSE": (0x151C0, 0x15BB0),
    "UFONT": (0x15BB0, 0x18DC0),
    "UPCX": (0x18DC0, 0x1DB80),
    "UMEM": (0x1DB80, 0x1DE90),
    "GRAPH": (0x1DE90, 0x213D0),
    "CRT": (0x213D0, 0x219F0),
    "SYSTEM": (0x219F0, 0x23480),
}
# Reconstruction-only unit with no counterpart in the original image.
EXTRA_UNITS = {
    "UGLOBALS": "reconstruction-only unit (now UINIT); its init segment is extra",
}

# v2.0 module bases.
TARGET_V20 = {
    "OREGONTRAIL": 0x00000, "UTRAVEL": 0x00320, "URIVER": 0x04420,
    "UHUNT": 0x06060, "UARRIVAL": 0x07CE0, "UMGMT": 0x0C000,
    "ULEARN": 0x0C6B0, "USAVE": 0x0CDB0, "USETUP": 0x0D080,
    "UOPTIONS": 0x0F340, "UUI": 0x10490, "UIMAGE": 0x14C60,
}
NEXT_V20 = {
    "OREGONTRAIL": 0x00320, "UTRAVEL": 0x04420, "URIVER": 0x06060,
    "UHUNT": 0x07CE0, "UARRIVAL": 0x0C000, "UMGMT": 0x0C6B0,
    "ULEARN": 0x0CDB0, "USAVE": 0x0D080, "USETUP": 0x0F340,
    "UOPTIONS": 0x10490, "UUI": 0x14C60, "UIMAGE": 0x150C0,
}
LINKED_V20 = {
    "UFONT": (0x150C0, 0x182E0),
    "UPCX": (0x182E0, 0x1CE10),
    "UMEM": (0x1CE10, 0x1CEB0),
    "GRAPH": (0x1CEB0, 0x20420),
    "CRT": (0x20420, 0x20A40),
    "SYSTEM": (0x20A40, 0x22310),
}
DEFAULT_IMAGE_V20 = ROOT / "re" / "oregon_unpacked.bin"
DEFAULT_ANN_V20 = ROOT / "re" / "oregon_annotated.asm"
LINE = re.compile(r"^\s*([0-9A-F]+)H\s+[0-9A-F]+H\s+([0-9A-F]+)H\s+(\S+)\s+CODE")
ANN = re.compile(r"^0x([0-9a-f]+):([0-9a-f]+) ([0-9a-f]+)\s+(\S+)")

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
MD.detail = True


def load_exe(path):
    data = Path(path).read_bytes()
    if data[:2] != b"MZ":
        raise SystemExit(f"{path}: not an MZ executable")
    hdr = int.from_bytes(data[8:10], "little") * 16
    return data[hdr:]


def map_offsets(path):
    out = {}
    for line in open(path):
        m = LINE.match(line)
        if m:
            out[m.group(3)] = (int(m.group(1), 16), int(m.group(2), 16))
    return out


def annotations(path):
    """Return {module_base: {instruction_ip: raw_bytes}}."""
    out = {}
    for line in open(path, encoding="latin1"):
        m = ANN.match(line)
        if m:
            out.setdefault(int(m.group(1), 16), {})[int(m.group(2), 16)] = \
                bytes.fromhex(m.group(3))
    return out


def find_all(buf, pattern):
    out, i = [], buf.find(pattern)
    while i >= 0:
        out.append(i)
        i = buf.find(pattern, i + 1)
    return out


def mask_insn(raw):
    """Instruction-relative byte offsets that are link/data addresses."""
    mask = set()
    if not raw:
        return mask
    ins = next(MD.disasm(raw, 0), None)
    if ins is None:
        return mask
    if ins.mnemonic in ("lcall", "ljmp"):
        return set(range(1, len(raw)))
    for op in ins.operands:
        if op.type == capstone.x86.X86_OP_IMM and op.imm >= 0x100:
            hits = find_all(raw, (op.imm & 0xffff).to_bytes(2, "little"))
        elif op.type == capstone.x86.X86_OP_MEM and abs(op.mem.disp) >= 0x100:
            hits = find_all(raw, (op.mem.disp & 0xffff).to_bytes(2, "little"))
        else:
            continue
        if hits:
            p = hits[-1]
            mask.update((p, p + 1))
    return mask


def sweep(stream, lo, hi, mask):
    """Mask address operands found by a linear sweep of [lo, hi)."""
    ip = lo
    while ip < hi:
        ins = next(MD.disasm(stream[ip:ip + 16], ip), None)
        if ins is None or ip + ins.size > hi:
            break
        for k in mask_insn(stream[ip:ip + ins.size]):
            mask.add(ip + k)
        ip += ins.size


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("exe", help="rebuilt OREGON.EXE")
    ap.add_argument("map", help="rebuilt OREGON.MAP")
    ap.add_argument("--image", default=str(DEFAULT_IMAGE),
                    help="flat original image (default: re/oregon_v21_unpacked.bin)")
    ap.add_argument("--annotated", default=str(DEFAULT_ANN),
                    help="annotated disassembly (default: re/oregon_v21_annotated.asm)")
    ap.add_argument("--linked", action="store_true",
                    help="also check ULICENSE/UFONT/UPCX/UMEM/GRAPH/CRT/SYSTEM")
    ap.add_argument("--v20", action="store_true",
                    help="use the v2.0 image/module bases and annotations")
    args = ap.parse_args()

    image_path = args.image
    ann_path = args.annotated
    target_tab = TARGET
    next_tab = NEXT
    linked_tab = LINKED
    if args.v20:
        if args.image == str(DEFAULT_IMAGE):
            image_path = str(DEFAULT_IMAGE_V20)
        if args.annotated == str(DEFAULT_ANN):
            ann_path = str(DEFAULT_ANN_V20)
        target_tab = TARGET_V20
        next_tab = NEXT_V20
        linked_tab = LINKED_V20
    image = Path(image_path).read_bytes()
    new = load_exe(args.exe)
    sizes = map_offsets(args.map)
    anns = annotations(ann_path)
    targets = dict(target_tab)
    spans = {name: next_tab[name] - base for name, base in target_tab.items()}
    if args.linked:
        for name, (base, end) in linked_tab.items():
            targets[name] = base
            spans[name] = end - base

    print(f"{'module':11s} {'comp':>6s} {'span':>6s} {'orig_end':>8s} "
          f"{'exact':>7s}/{'cmp':<6s} {'first_diff':>10s}  verdict")
    all_ok = True
    for name, base in targets.items():
        if name not in sizes:
            print(f"{name:11s} (not in map)")
            all_ok = False
            continue
        st, sz = sizes[name]
        span = spans[name]
        orig = image[base:base + span]
        orig_end = max((i + 1 for i, b in enumerate(orig) if b), default=0)
        n = min(sz, span)
        new_mod = new[st:st + n]

        mask = set()
        # Use the original annotation boundaries where available...
        for ip, raw in anns.get(base, {}).items():
            if ip + len(raw) > n:
                continue
            for stream in (orig, new_mod):
                ins = next(MD.disasm(stream[ip:ip + len(raw) + 2], ip), None)
                if ins is None or ip + ins.size > n:
                    continue
                for k in mask_insn(stream[ip:ip + ins.size]):
                    mask.add(ip + k)
        # ...and sweep gaps the recursive annotation did not mark (unit
        # initialisation branches / reachable-but-unlabelled code).
        marked = sorted(anns.get(base, {}))
        prev = 0
        for ip in marked:
            if ip > prev:
                sweep(orig, prev, ip, mask)
                sweep(new_mod, prev, ip, mask)
            prev = max(prev, ip + len(anns[base][ip]))
        if prev < n:
            sweep(orig, prev, n, mask)
            sweep(new_mod, prev, n, mask)

        diff = [i for i in range(n) if i not in mask and orig[i] != new_mod[i]]
        exact = n - len(diff)
        size_ok = sz <= span and sz >= orig_end
        ok = size_ok and not diff
        if not ok:
            all_ok = False
        fd = f"{diff[0]:#x}" if diff else "none"
        extra = ""
        if sz > span:
            extra = f" size+{sz - span:#x}"
        elif sz < orig_end:
            extra = f" size-{orig_end - sz:#x}"
        print(f"{name:11s} {sz:#6x} {span:#6x} {orig_end:#8x} "
              f"{exact:7d}/{n:<6d} {fd:>10s}  {'OK' if ok else 'DIFF'}{extra}")
        if diff:
            i = diff[0]
            lo, hi = max(0, i - 6), min(n, i + 10)
            print(f"    @ {i:#05x}: rebuilt {new_mod[lo:hi].hex()}  "
                  f"image {orig[lo:hi].hex()}")

    if args.linked:
        print("\nExtra reconstruction-only units (no original counterpart):")
        for name, note in EXTRA_UNITS.items():
            if name in sizes:
                st, sz = sizes[name]
                print(f"  {name:11s} {sz:#6x} bytes at {st:#07x}: {note}")
                all_ok = False

    print("\nALL MODULES BYTE-IDENTICAL MODULO LINK/DATA ADDRESSES"
          if all_ok else "\nSOME MODULES DIFFER")
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main())
