#!/usr/bin/env python3
"""Compare reconstructed C++ helpers with the original 1990 OREGON.EXE code
executed inside the Unicorn CPU emulator.

The unpacked image (re/oregon_unpacked.bin) was produced by running the
original LZEXE stub; relocation values assume a DOS load segment of 0x1010.
"""
import os, struct, subprocess, sys, random
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE, UcError
from unicorn.x86_const import *

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UNPACKED = os.environ.get("OT_UNPACKED", os.path.join(ROOT, "re", "oregon_unpacked.bin"))
PROBE = os.environ.get("OT_PROBE", os.path.join(ROOT, "build", "ot_probe"))
LOAD_SEG = 0x1010
IMAGE_LINEAR = LOAD_SEG * 16
DS_SEG = 0x3241
DS_IMAGE = 0x22310
RET_SENTINEL = 0xFFF0

class Original:
    def __init__(self):
        self.uc = Uc(UC_ARCH_X86, UC_MODE_16)
        self.uc.mem_map(0, 0x100000)
        self.image = open(UNPACKED, "rb").read()
        self.uc.mem_write(IMAGE_LINEAR, self.image)
        self.hits = []
    def seg_of_image(self, image_off):
        assert image_off % 16 == 0, hex(image_off)
        return LOAD_SEG + image_off // 16
    def setup_call(self, base, ip, stack_low_words, ss=0x3000, sp=0x8000):
        # stack_low_words are placed at [sp], [sp+2], ...
        cs = self.seg_of_image(base)
        line = IMAGE_LINEAR + base + ip
        assert (cs << 4) + ip == line, (hex(cs), hex(ip), hex(line))
        for i, w in enumerate(stack_low_words):
            self.uc.mem_write(ss * 16 + sp + 2 * i, struct.pack("<H", w & 0xffff))
        self.uc.reg_write(UC_X86_REG_CS, cs)
        self.uc.reg_write(UC_X86_REG_IP, ip)
        self.uc.reg_write(UC_X86_REG_SS, ss)
        self.uc.reg_write(UC_X86_REG_SP, sp)
        self.uc.reg_write(UC_X86_REG_DS, DS_SEG)
        self.uc.reg_write(UC_X86_REG_ES, DS_SEG)
        self.uc.reg_write(UC_X86_REG_BP, 0)
        self.cs = cs
        return line
    def run(self, line, ss=0x3000, sp=0x8000):
        uc = self.uc
        stopped = {"v": False}
        def hook(uc_, addr, size, ud):
            if uc_.reg_read(UC_X86_REG_CS) == self.cs and uc_.reg_read(UC_X86_REG_IP) == RET_SENTINEL:
                stopped["v"] = True
                uc_.emu_stop()
        h = uc.hook_add(UC_HOOK_CODE, hook)
        try:
            uc.emu_start(line, 0, count=2_000_000)
        except UcError as e:
            if not stopped["v"]:
                raise
        finally:
            uc.hook_del(h)
        assert stopped["v"], "original function did not return"
        return uc.reg_read(UC_X86_REG_AX)

def run_probe(*args):
    out = subprocess.check_output([PROBE] + [str(a) for a in args], text=True).strip()
    return out

def test_min_max(orig):
    random.seed(1234)
    for _ in range(80):
        a = random.randint(-30000, 30000)
        b = random.randint(-30000, 30000)
        # min function at 0x6060:0x7e8; stack: ret, dummy(bp+4), a(bp+6), b(bp+8)
        line = orig.setup_call(0x6060, 0x7e8, [RET_SENTINEL, 0, a, b])
        ax = orig.run(line)
        res = ax if ax < 0x8000 else ax - 0x10000
        expected = min(a, b)
        got = int(run_probe("min", a, b))
        assert got == expected and res == expected, (a, b, res, got, expected)
        line = orig.setup_call(0x6060, 0x815, [RET_SENTINEL, 0, a, b])
        ax = orig.run(line)
        res = ax if ax < 0x8000 else ax - 0x10000
        got = int(run_probe("max", a, b))
        assert got == max(a, b) and res == max(a, b), (a, b, res, got)
    print("min/max: ok (80 cases each)")

def test_rect(orig):
    random.seed(77)
    ss = 0x3000
    for _ in range(100):
        a = [random.randint(-100, 400) for _ in range(4)]
        b = [random.randint(-100, 400) for _ in range(4)]
        # write rects into image memory in segment 0x4000 (flat region far from game)
        segA, segB = 0x4000, 0x4100
        for i, v in enumerate(a):
            orig.uc.mem_write(segA * 16 + i * 2, struct.pack("<h", v))
        for i, v in enumerate(b):
            orig.uc.mem_write(segB * 16 + i * 2, struct.pack("<h", v))
        # far pointers passed at bp+6 (A off,seg) and bp+0xa (B off,seg)
        line = orig.setup_call(0x7ce0, 0x2a16, [RET_SENTINEL, 0, 0, segA, 0, segB])
        ax = orig.run(line)
        orig_res = 1 if (ax & 0xff) else 0
        got = int(run_probe("rect4", *a, *b))
        # C++ predicate mirrors: !(B[0]>A[4] || B[6]>A[2] || A[0]>B[4] || A[6]>B[2])
        expected = 0 if (b[0] > a[2] or b[3] > a[1] or a[0] > b[2] or a[3] > b[1]) else 1
        assert orig_res == expected and got == orig_res, (a, b, orig_res, got, expected)
    print("AABB intersection: ok (100 cases)")

def test_hunt_step(orig):
    random.seed(99)
    ss = 0x3000
    ptr = 0x1000
    for _ in range(100):
        animal_x = random.randint(-128, 127)
        target_x = random.randint(-5, 20)
        g342 = random.randint(-128, 127)
        g343 = random.randint(-128, 127)
        # set globals DS:0x342 / 0x343
        orig.uc.mem_write(IMAGE_LINEAR + DS_IMAGE + 0x342, bytes([g342 & 0xff, g343 & 0xff]))
        orig.uc.mem_write(ss * 16 + ptr - 0x20, bytes([animal_x & 0xff]))
        # args: ptr at bp+4, target at bp+6 => stack [ret, ptr, target]
        line = orig.setup_call(0x6060, 0xeec, [RET_SENTINEL, ptr, target_x], ss=ss)
        orig.run(line)
        facing = struct.unpack("<b", orig.uc.mem_read(ss * 16 + ptr - 0x37, 1))[0]
        offset = struct.unpack("<h", orig.uc.mem_read(ss * 16 + ptr - 0x36, 2))[0]
        got = run_probe("hunt", animal_x, target_x, g342, g343).split()
        got_f, got_o = int(got[0]), int(got[1])
        assert facing == got_f and offset == got_o, (animal_x, target_x, g342, g343, facing, offset, got)

        d = animal_x - target_x
        pred_f = g343 if ((d > 0 and d < 4) or d < -4) else g342
        ad = abs(d)
        pred_o = ad if ad < 4 else 8 - ad
        # sign-normalize globals for comparison (original stores low byte)
        def s8(v): v &= 0xff; return v - 256 if v >= 128 else v
        assert facing == s8(pred_f) and offset == pred_o
    print("hunting target step: ok (100 cases)")

def test_landmarks(orig):
    lines = run_probe("landmarks").splitlines()
    assert len(lines) == 18
    blob = orig.image[DS_IMAGE:DS_IMAGE + 0x1520]
    for i, line in enumerate(lines):
        name, f0, nxt, alt, dist, altd, mx, my = line.split("|")
        start = 0x896 + i * 0x25
        rec = blob[start:start + 0x25]
        L = rec[0]
        oname = rec[1:1 + L].decode("latin1")
        f = blob[0x8b2 + i * 0x25:0x8b2 + i * 0x25 + 9]
        ox = f[5] | (f[6] << 8)
        oy = f[7] | (f[8] << 8)
        tr = (oname, f[0], f[1], f[2], f[3], f[4], ox, oy)
        cr = (name, int(f0), int(nxt), int(alt), int(dist), int(altd), int(mx), int(my))
        assert tr == cr, (tr, cr)
    print("landmark table vs emulated original memory: ok (18 records)")

def main():
    if not os.path.exists(PROBE):
        print("probe executable not found:", PROBE)
        return 2
    orig = Original()
    test_min_max(orig)
    test_rect(orig)
    test_hunt_step(orig)
    test_landmarks(orig)
    print("all comparisons against original binary passed")
    return 0

if __name__ == "__main__":
    sys.exit(main())
