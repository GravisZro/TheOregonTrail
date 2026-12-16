// Parity tests: compare the reconstructed C++ helpers with the original
#include <cmath>
// 16-bit OREGON.EXE routines executed by libunicorn.
//
// The unpacked image (re/oregon_unpacked.bin) is loaded at linear 0x10100
// (DOS load segment 0x1010) with DS = ES = 0x3241, matching the relocation
// base produced by the original LZEXE stub.
#include <unicorn/unicorn.h>
#include <unicorn/x86.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <string>
#include <vector>
#include "game.h"
#include "game_data.h"
#include "text_layout.h"
#include "hunting.h"
#include "raft.h"
#include "real48.h"
#include "asset_loader.h"
#include "assets_data.h"
#include <algorithm>
#include <cctype>

static constexpr uint32_t kLoadSegment = 0x1010;
static constexpr uint32_t kImageLinear = kLoadSegment * 16; // 0x10100
static constexpr uint32_t kDsSegment = 0x3241;
static constexpr uint32_t kDsImage = 0x22310;
static constexpr uint16_t kRetSentinel = 0xFFF0;
static constexpr uint32_t kScratchSs = 0x3000;
static constexpr uint16_t kScratchSp = 0x8000;

struct SentinelState {
    uint32_t linear = 0;
    bool reached = false;
};

static void sentinel_hook(uc_engine* uc, uint64_t address, uint32_t size, void* user_data) {
    (void)size;
    auto* st = static_cast<SentinelState*>(user_data);
    if ((uint32_t)address == st->linear) {
        st->reached = true;
        uc_emu_stop(uc);
    }
}

class Original {
public:
    explicit Original(const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        if (!f) { std::fprintf(stderr, "cannot open unpacked image: %s\n", path.c_str()); std::exit(2); }
        image.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        if (image.size() < 0x23830) { std::fprintf(stderr, "unpacked image too small\n"); std::exit(2); }
        uc_err err = uc_open(UC_ARCH_X86, UC_MODE_16, &uc_);
        if (err != UC_ERR_OK) { std::fprintf(stderr, "uc_open failed: %s\n", uc_strerror(err)); std::exit(2); }
        err = uc_mem_map(uc_, 0, 0x100000, UC_PROT_ALL);
        if (err != UC_ERR_OK) { std::fprintf(stderr, "uc_mem_map failed: %s\n", uc_strerror(err)); std::exit(2); }
        err = uc_mem_write(uc_, kImageLinear, image.data(), image.size());
        if (err != UC_ERR_OK) { std::fprintf(stderr, "uc_mem_write failed: %s\n", uc_strerror(err)); std::exit(2); }
    }
    ~Original() { if (uc_) uc_close(uc_); }

    uint32_t seg_of_image(uint32_t image_off) const {
        if (image_off % 16 != 0) { std::fprintf(stderr, "unaligned module base %x\n", image_off); std::exit(2); }
        return kLoadSegment + image_off / 16;
    }

    void write16(uint32_t linear, uint16_t v) {
        uint8_t b[2] = {(uint8_t)(v & 0xff), (uint8_t)(v >> 8)};
        uc_mem_write(uc_, linear, b, 2);
    }
    void write8(uint32_t linear, uint8_t v) {
        uc_mem_write(uc_, linear, &v, 1);
    }
    uint16_t read16(uint32_t linear) {
        uint8_t b[2] = {0, 0};
        uc_mem_read(uc_, linear, b, 2);
        return (uint16_t)(b[0] | (b[1] << 8));
    }
    int8_t read8s(uint32_t linear) {
        uint8_t b = 0;
        uc_mem_read(uc_, linear, &b, 1);
        return (int8_t)b;
    }
    void reg_write(int reg, uint32_t v) {
        uc_err err = uc_reg_write(uc_, reg, &v);
        if (err != UC_ERR_OK) { std::fprintf(stderr, "uc_reg_write(%d): %s\n", reg, uc_strerror(err)); std::exit(2); }
    }
    uint32_t reg_read(int reg) {
        uint32_t v = 0;
        uc_reg_read(uc_, reg, &v);
        return v;
    }

    // Calls base:ip using the compiler's calling convention stack layout.
    // stack_low_words are written at [sp], [sp+2], ...
    uint16_t call(uint32_t base, uint16_t ip, const std::vector<uint16_t>& stackWords,
                  const std::vector<std::pair<int, uint32_t>>& regs = {}) {
        uint32_t cs = seg_of_image(base);
        uint32_t start = (cs << 4) + ip;
        uint32_t expected = kImageLinear + base + ip;
        if (start != expected) {
            std::fprintf(stderr, "address mismatch: %x vs %x\n", start, expected);
            std::exit(2);
        }
        for (size_t i = 0; i < stackWords.size(); ++i)
            write16(kScratchSs * 16 + kScratchSp + 2 * i, stackWords[i]);
        reg_write(UC_X86_REG_CS, cs);
        reg_write(UC_X86_REG_IP, ip);
        reg_write(UC_X86_REG_SS, kScratchSs);
        reg_write(UC_X86_REG_SP, kScratchSp);
        reg_write(UC_X86_REG_DS, kDsSegment);
        reg_write(UC_X86_REG_ES, kDsSegment);
        reg_write(UC_X86_REG_BP, 0);
        for (auto& r : regs) reg_write(r.first, r.second);

        uint32_t sentinelLinear = (cs << 4) + kRetSentinel;
        SentinelState st{sentinelLinear, false};
        uc_hook hook = 0;
        uc_err err = uc_hook_add(uc_, &hook, UC_HOOK_CODE, (void*)sentinel_hook, &st,
                                 (uint64_t)sentinelLinear, (uint64_t)sentinelLinear);
        if (err != UC_ERR_OK) { std::fprintf(stderr, "uc_hook_add: %s\n", uc_strerror(err)); std::exit(2); }
        err = uc_emu_start(uc_, start, 0, 0, 2000000);
        uc_hook_del(uc_, hook);
        if (!st.reached) {
            std::fprintf(stderr, "original function did not return (err=%s, cs:ip=%x:%x)\n",
                         uc_strerror(err), reg_read(UC_X86_REG_CS), reg_read(UC_X86_REG_IP));
            std::exit(2);
        }
        return (uint16_t)(reg_read(UC_X86_REG_AX) & 0xffff);
    }

    void patchImage(uint32_t imageOff, const std::vector<uint8_t>& bytes) {
        uc_mem_write(uc_, kImageLinear + imageOff, bytes.data(), bytes.size());
    }

    std::vector<uint8_t> image;
    uc_engine* uc_ = nullptr;
};

static int16_t s16(uint16_t v) { return (int16_t)v; }

static bool test_min_max(Original& orig) {
    std::mt19937 rng(1234);
    std::uniform_int_distribution<int> dist(-30000, 30000);
    for (int i = 0; i < 80; ++i) {
        int a = dist(rng), b = dist(rng);
        uint16_t ax = orig.call(0x6060, 0x7e8, {kRetSentinel, 0, (uint16_t)a, (uint16_t)b});
        int16_t origMin = s16(ax);
        if (origMin != ot_min(a, b) || origMin != std::min(a, b)) {
            std::fprintf(stderr, "min mismatch: %d %d orig=%d cpp=%d\n", a, b, origMin, ot_min(a, b));
            return false;
        }
        ax = orig.call(0x6060, 0x815, {kRetSentinel, 0, (uint16_t)a, (uint16_t)b});
        int16_t origMax = s16(ax);
        if (origMax != ot_max(a, b) || origMax != std::max(a, b)) {
            std::fprintf(stderr, "max mismatch: %d %d orig=%d cpp=%d\n", a, b, origMax, ot_max(a, b));
            return false;
        }
    }
    std::printf("min/max: ok (80 cases each)\n");
    return true;
}

static bool test_rect(Original& orig) {
    std::mt19937 rng(77);
    std::uniform_int_distribution<int> dist(-100, 400);
    const uint32_t segA = 0x4000, segB = 0x4100;
    for (int i = 0; i < 100; ++i) {
        int16_t a[4], b[4];
        for (int j = 0; j < 4; ++j) a[j] = (int16_t)dist(rng);
        for (int j = 0; j < 4; ++j) b[j] = (int16_t)dist(rng);
        for (int j = 0; j < 4; ++j) {
            orig.write16(segA * 16 + j * 2, (uint16_t)a[j]);
            orig.write16(segB * 16 + j * 2, (uint16_t)b[j]);
        }
        uint16_t ax = orig.call(0x7ce0, 0x2a16,
            {kRetSentinel, 0, 0, (uint16_t)segA, 0, (uint16_t)segB});
        int origRes = (ax & 0xff) ? 1 : 0;
        Rect ra{a[0], a[1], a[2], a[3]};
        Rect rb{b[0], b[1], b[2], b[3]};
        int cppRes = ot_rects_intersect(ra, rb) ? 1 : 0;
        int expected = (b[0] > a[2] || b[3] > a[1] || a[0] > b[2] || a[3] > b[1]) ? 0 : 1;
        if (origRes != expected || cppRes != origRes) {
            std::fprintf(stderr, "rect mismatch: orig=%d cpp=%d expected=%d\n", origRes, cppRes, expected);
            return false;
        }
    }
    std::printf("AABB intersection: ok (100 cases)\n");
    return true;
}

static bool test_hunt_step(Original& orig) {
    std::mt19937 rng(99);
    std::uniform_int_distribution<int> axDist(-128, 127);
    std::uniform_int_distribution<int> txDist(-5, 20);
    std::uniform_int_distribution<int> gDist(-128, 127);
    const uint16_t ptr = 0x1000;
    for (int i = 0; i < 100; ++i) {
        int animalX = axDist(rng), targetX = txDist(rng);
        int g342 = gDist(rng), g343 = gDist(rng);
        orig.write8(kImageLinear + kDsImage + 0x342, (uint8_t)g342);
        orig.write8(kImageLinear + kDsImage + 0x343, (uint8_t)g343);
        orig.write8(kScratchSs * 16 + ptr - 0x20, (uint8_t)animalX);
        orig.call(0x6060, 0xeec, {kRetSentinel, ptr, (uint16_t)targetX});
        int8_t origFacing = (int8_t)orig.read8s(kScratchSs * 16 + ptr - 0x37);
        int16_t origOffset = (int16_t)orig.read16(kScratchSs * 16 + ptr - 0x36);
        int8_t cppFacing = 0;
        int16_t cppOffset = 0;
        ot_hunt_step((int8_t)animalX, targetX, (int8_t)g342, (int8_t)g343, &cppFacing, &cppOffset);
        if (origFacing != cppFacing || origOffset != cppOffset) {
            std::fprintf(stderr, "hunt mismatch: ax=%d tx=%d g342=%d g343=%d orig=(%d,%d) cpp=(%d,%d)\n",
                         animalX, targetX, g342, g343, origFacing, origOffset, cppFacing, cppOffset);
            return false;
        }
        int d = animalX - targetX;
        int predF = ((d > 0 && d < 4) || d < -4) ? g343 : g342;
        int ad = d < 0 ? -d : d;
        int predO = ad < 4 ? ad : 8 - ad;
        if ((int8_t)(uint8_t)predF != origFacing || predO != origOffset) {
            std::fprintf(stderr, "hunt expectation mismatch\n");
            return false;
        }
    }
    std::printf("hunting target step: ok (100 cases)\n");
    return true;
}

static bool test_hunting_tables_and_helpers(Original& orig) {
    const uint8_t* ds = orig.image.data() + kDsImage;
    // Tables copied from DS into hunting.cpp.
    for (int f = -12; f <= 11; ++f) {
        hunting::HuntRect r;
        if (!hunting::hunterFrameRect(f, r)) return false;
        const uint8_t* p = ds + 0xda + f * 8;
        int x = (int16_t)(p[0] | (p[1] << 8)), y = (int16_t)(p[2] | (p[3] << 8));
        int w = (int16_t)(p[4] | (p[5] << 8)), h = (int16_t)(p[6] | (p[7] << 8));
        if (r.x != x || r.y != y || r.w != w || r.h != h) {
            std::fprintf(stderr, "hunter rect mismatch at %d\n", f);
            return false;
        }
    }
    for (int f = 0; f < 48; ++f) {
        hunting::HuntRect r;
        if (!hunting::animalFrameRect(f, r)) return false;
        const uint8_t* p = ds + 0x1c2 + f * 8;
        int x = (int16_t)(p[0] | (p[1] << 8)), y = (int16_t)(p[2] | (p[3] << 8));
        int w = (int16_t)(p[4] | (p[5] << 8)), h = (int16_t)(p[6] | (p[7] << 8));
        if (r.x != x || r.y != y || r.w != w || r.h != h) {
            std::fprintf(stderr, "animal rect mismatch at %d\n", f);
            return false;
        }
    }
    for (int t = 0; t < 15; ++t) {
        hunting::HuntRect r;
        if (!hunting::terrainObjectRect(t, r)) return false;
        const uint8_t* p = ds + 0x13a + t * 8;
        int x = (int16_t)(p[0] | (p[1] << 8)), y = (int16_t)(p[2] | (p[3] << 8));
        int w = (int16_t)(p[4] | (p[5] << 8)), h = (int16_t)(p[6] | (p[7] << 8));
        if (r.x != x || r.y != y || r.w != w || r.h != h) {
            std::fprintf(stderr, "terrain rect mismatch at %d\n", t);
            return false;
        }
    }
    for (int a = -4; a <= 3; ++a) {
        int dx, dy;
        hunting::angleVelocity(a, dx, dy);
        const uint8_t* p = ds + 0x344 + (a + 4) * 4;
        if (dx != (int16_t)(p[0] | (p[1] << 8)) || dy != (int16_t)(p[2] | (p[3] << 8))) {
            std::fprintf(stderr, "angle velocity mismatch at %d\n", a);
            return false;
        }
        hunting::muzzleOffset(a, dx, dy);
        p = ds + 0x382 + (a + 4) * 4;
        if (dx != (int16_t)(p[0] | (p[1] << 8)) || dy != (int16_t)(p[2] | (p[3] << 8))) {
            std::fprintf(stderr, "muzzle offset mismatch at %d\n", a);
            return false;
        }
    }
    for (int t = 0; t < 6; ++t) {
        int db, dr, mb, mr;
        if (!hunting::spawnInfo(t, db, dr, mb, mr)) return false;
        const uint8_t* p = ds + 0x3a2 + t * 6;
        int mbw = p[2] | (p[3] << 8), mrw = p[4] | (p[5] << 8);
        if (db != p[0] || dr != p[1] || mb != mbw || mr != mrw) {
            std::fprintf(stderr, "spawn table mismatch at %d\n", t);
            return false;
        }
    }

    // 0x6060:0x2c9 computes aim velocity from P-0x20 (signed angle).
    const uint16_t P = 0x7000;
    uint32_t ssBase = kScratchSs * 16;
    for (int a = -4; a <= 3; ++a) {
        orig.write8(ssBase + P - 0x20, (uint8_t)(int8_t)a);
        orig.write16(ssBase + P - 0x1f, 0xaaaa);
        orig.write16(ssBase + P - 0x1d, 0xbbbb);
        orig.call(0x6060, 0x2c9, {kRetSentinel, P});
        int odx = (int16_t)orig.read16(ssBase + P - 0x1f);
        int ody = (int16_t)orig.read16(ssBase + P - 0x1d);
        int dx, dy;
        hunting::angleVelocity(a, dx, dy);
        if (odx != dx || ody != dy) {
            std::fprintf(stderr, "0x2c9 mismatch angle %d: orig (%d,%d) cpp (%d,%d)\n",
                         a, odx, ody, dx, dy);
            return false;
        }
    }

    // 0x201 updates facing/frameBase and toggles the lane flag.
    orig.write8(kImageLinear + kDsImage + 0x342, 0);
    orig.write8(kImageLinear + kDsImage + 0x343, 1);
    for (int facing : {-4, -3, -2, -1, 0, 1, 2, 3}) {
        for (int flag = 0; flag <= 1; ++flag) {
            const uint16_t lane = 2;
            const uint16_t Boff = 0x6000;
            int base = 12 + 24 * (flag ? 0 : 1);
            orig.write16(ssBase + Boff + 1, (uint16_t)base);
            orig.write8(ssBase + Boff + 4, (uint8_t)(int8_t)facing);
            orig.write8(ssBase + P - 8 + lane, (uint8_t)flag);
            orig.call(0x6060, 0x201, {kRetSentinel, P, lane, Boff, (uint16_t)kScratchSs});
            int ofb = (int16_t)orig.read16(ssBase + Boff + 1);
            int oflag = orig.read8s(ssBase + P - 8 + lane);
            int cfb = base;
            uint8_t cflag = (uint8_t)flag;
            hunting::huntApplyFacing(facing, cfb, cflag);
            if (ofb != cfb || oflag != (int)cflag) {
                std::fprintf(stderr, "0x201 mismatch facing=%d flag=%d: orig (%d,%d) cpp (%d,%d)\n",
                             facing, flag, ofb, oflag, cfb, (int)cflag);
                return false;
            }
        }
    }

    // 0x131 collision/bounds test against huntCheckCollision.
    std::mt19937 rng(4242);
    std::uniform_int_distribution<int> coord(-30, 350);
    std::uniform_int_distribution<int> size(0, 60);
    std::uniform_int_distribution<int> stdist(0, 3);
    for (int iter = 0; iter < 150; ++iter) {
        hunting::Simulation::Entity ents[18];
        for (int i = 0; i < 17; ++i) {
            ents[i].state = (uint8_t)(int)(rng() % 4);
            ents[i].x = (int16_t)coord(rng);
            ents[i].y = (int16_t)coord(rng);
            ents[i].w = (int16_t)size(rng);
            ents[i].h = (int16_t)size(rng);
        }
        // current index 17 temp entity at P-0xfa+17*9 = P-0x61
        ents[17].state = 0;
        ents[17].x = (int16_t)coord(rng);
        ents[17].y = (int16_t)coord(rng);
        ents[17].w = (int16_t)size(rng);
        ents[17].h = (int16_t)size(rng);
        for (int i = 0; i < 17; ++i) {
            uint32_t off = ssBase + P - 0xfa + i * 9;
            orig.write8(off + 0, ents[i].state);
            orig.write16(off + 1, (uint16_t)ents[i].x);
            orig.write16(off + 3, (uint16_t)ents[i].y);
            orig.write16(off + 5, (uint16_t)ents[i].w);
            orig.write16(off + 7, (uint16_t)ents[i].h);
        }
        {
            uint32_t off = ssBase + P - 0xfa + 17 * 9;
            orig.write8(off + 0, 0);
            orig.write16(off + 1, (uint16_t)ents[17].x);
            orig.write16(off + 3, (uint16_t)ents[17].y);
            orig.write16(off + 5, (uint16_t)ents[17].w);
            orig.write16(off + 7, (uint16_t)ents[17].h);
        }
        const uint16_t outOff = 0x6800;
        orig.write16(ssBase + outOff, 0xaaaa);
        uint16_t ax = orig.call(0x6060, 0x131,
            {kRetSentinel, P, outOff, (uint16_t)kScratchSs, 17});
        int origRes = (int)(ax & 0xff);
        int origIdx = (int16_t)orig.read16(ssBase + outOff);
        int cppIdx = -1;
        int cppRes = hunting::huntCheckCollision(ents, 17, ents[17], &cppIdx);
        if (origRes != cppRes || (origRes >= 1 && origRes <= 3 && origIdx != cppIdx)) {
            std::fprintf(stderr, "0x131 mismatch iter=%d orig=(%d,%d) cpp=(%d,%d)\n",
                         iter, origRes, origIdx, cppRes, cppIdx);
            return false;
        }
    }

    std::printf("hunting tables/0x2c9/0x201/0x131: ok\n");
    return true;
}

static bool test_hunting_turn_and_meat(Original& orig) {
    // Stub far image blit 0x14c60:0x3ea (draw crop) so 0xda4 can run.
    orig.patchImage(0x14c60 + 0x3ea, {0xca, 0x0c, 0x00});
    const uint16_t P = 0x7000;
    const uint32_t ssBase = kScratchSs * 16;
    for (int dir = 0; dir <= 1; ++dir) {
        for (int angle = -4; angle <= 3; ++angle) {
            orig.write8(ssBase + P - 0x20, (uint8_t)(int8_t)angle);
            orig.write16(ssBase + P - 0x23, (uint16_t)(angle * 3));
            orig.write8(ssBase + P - 0x21, 0);
            orig.write8(ssBase + P - 0x37, (uint8_t)dir);
            orig.write16(ssBase + P - 0x1f, 0);
            orig.write16(ssBase + P - 0x1d, 0);
            orig.call(0x6060, 0xda4, {kRetSentinel, P});
            int oa = orig.read8s(ssBase + P - 0x20);
            int ofb = (int16_t)orig.read16(ssBase + P - 0x23);
            int osf = orig.read8s(ssBase + P - 0x21);
            int odx = (int16_t)orig.read16(ssBase + P - 0x1f);
            int ody = (int16_t)orig.read16(ssBase + P - 0x1d);
            int a = angle + (dir == 0 ? 1 : -1);
            if (a < -4) a = 3;
            if (a > 3) a = -4;
            int dx, dy;
            hunting::angleVelocity(a, dx, dy);
            if (oa != a || ofb != a * 3 || osf != 0 || odx != dx || ody != dy) {
                std::fprintf(stderr, "0xda4 mismatch dir=%d angle=%d: orig=(%d,%d,%d,%d,%d) exp=(%d,%d,0,%d,%d)\n",
                             dir, angle, oa, ofb, osf, odx, ody, a, a * 3, dx, dy);
                return false;
            }
        }
    }

    // Final meat rule (0x1a13): raw >= 3 goes through float /2 and truncation.
    const uint32_t rt = 0x20a40;
    const uint16_t rc = (uint16_t)(0x30b4);
    std::vector<uint16_t> st = {kRetSentinel, rc};
    for (int raw : {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 100, 101, 999, 1999}) {
        int exp = raw;
        if (raw >= 3) {
            orig.reg_write(UC_X86_REG_AX, (uint16_t)raw);
            orig.reg_write(UC_X86_REG_DX, 0);
            orig.reg_write(UC_X86_REG_BX, 0);
            orig.reg_write(UC_X86_REG_CX, 0);
            orig.reg_write(UC_X86_REG_SI, 0);
            orig.reg_write(UC_X86_REG_DI, 0);
            orig.call(rt, 0xb14, st);
            uint16_t ax = orig.reg_read(UC_X86_REG_AX);
            uint16_t bx = orig.reg_read(UC_X86_REG_BX);
            uint16_t dx = orig.reg_read(UC_X86_REG_DX);
            orig.reg_write(UC_X86_REG_CX, 0x82);
            orig.reg_write(UC_X86_REG_SI, 0);
            orig.reg_write(UC_X86_REG_DI, 0);
            orig.reg_write(UC_X86_REG_AX, ax);
            orig.reg_write(UC_X86_REG_BX, bx);
            orig.reg_write(UC_X86_REG_DX, dx);
            orig.call(rt, 0xb06, st);
            orig.call(rt, 0xb18, st);
            exp = (int)(int16_t)orig.reg_read(UC_X86_REG_AX);
        }
        if (hunting::finalHuntMeat(raw) != exp) {
            std::fprintf(stderr, "final meat mismatch raw=%d orig=%d cpp=%d\n",
                         raw, exp, hunting::finalHuntMeat(raw));
            return false;
        }
    }
    std::printf("hunting 0xda4 turn step and result meat halving: ok\n");
    return true;
}

static bool test_hunting_animal_movement(Original& orig) {
    // Stub draw-only facilities so targetStep/moveEntity can run headlessly.
    orig.patchImage(0x06060 + 0x842, {0xc2, 0x0a, 0x00}); // 842 clearRect -> ret 10
    orig.patchImage(0x14c60 + 0x3ea, {0xca, 0x0c, 0x00}); // sprite blit -> retf 12
    const uint16_t P = 0x7000;
    const uint32_t ssBase = kScratchSs * 16;
    auto entOff = [&](int i) { return ssBase + P - 0xfa + i * 9; };
    auto descOff = [&](int lane) { return ssBase + P - 0x5b + lane * 0x0b; };
    auto writeEnt = [&](int i, const hunting::Simulation::Entity& e) {
        uint32_t o = entOff(i);
        orig.write8(o + 0, e.state);
        orig.write16(o + 1, (uint16_t)e.x);
        orig.write16(o + 3, (uint16_t)e.y);
        orig.write16(o + 5, (uint16_t)e.w);
        orig.write16(o + 7, (uint16_t)e.h);
    };
    auto writeDesc = [&](int lane, const hunting::Simulation::Target& t) {
        uint32_t o = descOff(lane);
        orig.write8(o + 0, t.entity);
        orig.write16(o + 1, (uint16_t)t.frameBase);
        orig.write8(o + 3, t.subframe);
        orig.write8(o + 4, (uint8_t)t.facing);
        orig.write16(o + 5, (uint16_t)t.vx);
        orig.write16(o + 7, (uint16_t)t.vy);
        orig.write16(o + 9, (uint16_t)t.meat);
    };
    auto readEnt = [&](int i) {
        hunting::Simulation::Entity e;
        uint32_t o = entOff(i);
        e.state = orig.read8s(o + 0);
        e.x = (int16_t)orig.read16(o + 1);
        e.y = (int16_t)orig.read16(o + 3);
        e.w = (int16_t)orig.read16(o + 5);
        e.h = (int16_t)orig.read16(o + 7);
        return e;
    };
    auto readDesc = [&](int lane) {
        hunting::Simulation::Target t;
        uint32_t o = descOff(lane);
        t.entity = orig.read8s(o + 0);
        t.frameBase = (int16_t)orig.read16(o + 1);
        t.subframe = orig.read8s(o + 3);
        t.facing = orig.read8s(o + 4);
        t.vx = (int16_t)orig.read16(o + 5);
        t.vy = (int16_t)orig.read16(o + 7);
        t.meat = (int16_t)orig.read16(o + 9);
        return t;
    };
    struct Case {
        const char* name;
        hunting::Simulation::Entity self, obst;
        hunting::Simulation::Target t;
        int lane;
        uint8_t flag;
        uint32_t seed;
    };
    std::vector<Case> cases;
    {
        Case c{};
        c.name = "move_even";
        c.self = {3, 100, 50, 16, 10};
        c.obst = {0, 0, 0, 0, 0};
        c.t = {1, 4, 0, 2, 4, 1, 50};
        c.lane = 1; c.flag = 1; c.seed = 0x12345678;
        cases.push_back(c);
        c.name = "move_odd_round";
        c.self = {3, 101, 50, 16, 10};
        c.t = {1, 4, 0, -2, -4, 2, 50};
        cases.push_back(c);
        c.name = "col_bounce";
        c.self = {3, 100, 50, 16, 10};
        c.obst = {2, 112, 50, 20, 10};
        c.t = {1, 4, 0, 2, 4, 0, 50};
        cases.push_back(c);
        c.name = "lane2_move";
        c.self = {3, 30, 40, 20, 10};
        c.obst = {0, 0, 0, 0, 0};
        c.t = {2, 8, 2, 2, -4, -1, 80};
        c.lane = 2; c.flag = 1; c.seed = 0x12345678;
        cases.push_back(c);
    }
    std::mt19937 mrng(9911);
    std::uniform_int_distribution<int> mx(20, 200), my(10, 150);
    std::uniform_int_distribution<int> mw(8, 32), mh(8, 22);
    std::uniform_int_distribution<int> mvx(-1, 1), mvy(-2, 2);
    std::uniform_int_distribution<int> mfacing(-4, 3), msub(0, 2), mfb(0, 12);
    auto ri = [&](int lo, int hi) { return lo + (int)(mrng() % (uint32_t)(hi - lo + 1)); };
    for (int iter = 0; iter < 100; ++iter) {
        Case c{};
        c.name = "random";
        int lane = ri(1, 2);
        int ex = mx(mrng), ey = my(mrng), ew = mw(mrng), eh = mh(mrng);
        int vx = (ri(0, 2) - 1) * 4;
        int vy = ri(-2, 2);
        c.self = {3, (int16_t)ex, (int16_t)ey, (int16_t)ew, (int16_t)eh};
        c.t = {(uint8_t)lane, (int16_t)ri(0, 12), (uint8_t)ri(0, 2),
               (int8_t)ri(-4, 3), (int16_t)vx, (int16_t)vy, (int16_t)ri(0, 2000)};
        int newX = ex + vx; if ((newX & 1) && vx != 0) ++newX;
        if (ri(0, 1)) {
            c.obst = {2, (int16_t)(newX + ri(-ew + 1, ew - 1)),
                      (int16_t)(ey + vy + ri(-eh + 1, eh - 1)),
                      (int16_t)ew, (int16_t)eh};
        } else {
            c.obst = {0, 0, 0, 0, 0};
        }
        c.lane = lane;
        c.flag = (uint8_t)ri(0, 1);
        c.seed = (uint32_t)mrng();
        cases.push_back(c);
    }
    for (auto& c : cases) {
        for (int i = 0; i < 18; ++i) writeEnt(i, hunting::Simulation::Entity{});
        writeEnt(c.lane, c.self);
        if (c.obst.state) writeEnt(2, c.obst);
        writeDesc(c.lane, c.t);
        // Clear any snapshot byte used by moveEntity.
        orig.write8(ssBase + P - 0x61, 0);
        orig.write8(ssBase + P - 8 + c.lane, c.flag);
        orig.write16(ssBase + P - 0x30 + 2 * c.lane, 6);
        orig.write16(kImageLinear + kDsImage + 0x13fa, (uint16_t)(c.seed & 0xffff));
        orig.write16(kImageLinear + kDsImage + 0x13fc, (uint16_t)(c.seed >> 16));

        orig.call(0x6060, 0x10b2, {kRetSentinel, P, (uint16_t)c.lane});

        auto oe = readEnt(c.lane);
        auto ot = readDesc(c.lane);
        uint8_t oflag = orig.read8s(ssBase + P - 8 + c.lane);
        int operiod = (int16_t)orig.read16(ssBase + P - 0x30 + 2 * c.lane);

        hunting::Simulation sim;
        uint32_t seed = c.seed;
        sim.debugSetRng([&](int n) { return ot_random_int(seed, n); });
        sim.debugEntity(c.lane) = c.self;
        if (c.obst.state) sim.debugEntity(2) = c.obst;
        sim.debugTarget(c.lane) = c.t;
        sim.debugSetFlag(c.lane, c.flag);
        sim.debugTargetStep(c.lane);
        const auto& ce = sim.debugEntity(c.lane);
        const auto& ct = sim.debugTarget(c.lane);
        uint8_t cflag = sim.debugFlag(c.lane);
        int cperiod = sim.debugPeriod(c.lane);
        if (oe.state != ce.state || oe.x != ce.x || oe.y != ce.y ||
            ot.frameBase != ct.frameBase || ot.subframe != ct.subframe ||
            ot.facing != ct.facing || ot.vx != ct.vx || ot.vy != ct.vy ||
            ot.meat != ct.meat || oflag != cflag || operiod != cperiod) {
            std::fprintf(stderr,
                "hunting movement mismatch %s: orig ent=(%d,%d,%d) desc=(%d,%d,%d,%d,%d,%d) flag=%d per=%d; cpp ent=(%d,%d,%d) desc=(%d,%d,%d,%d,%d,%d) flag=%d per=%d\n",
                c.name, oe.state, oe.x, oe.y, ot.frameBase, ot.subframe, ot.facing, ot.vx, ot.vy, ot.meat, oflag, operiod,
                ce.state, ce.x, ce.y, ct.frameBase, ct.subframe, ct.facing, ct.vx, ct.vy, ct.meat, cflag, cperiod);
            return false;
        }
    }
    std::printf("hunting animal targetStep/movement: ok (%zu cases)\n", cases.size());
    return true;
}

static std::vector<std::pair<int, uint32_t>> realRegs(const Real48& r, bool second = false) {
    auto w = [&](int i) -> uint16_t { return (uint16_t)(r.b[i] | (r.b[i + 1] << 8)); };
    int axr = second ? UC_X86_REG_CX : UC_X86_REG_AX;
    int bxr = second ? UC_X86_REG_SI : UC_X86_REG_BX;
    int dxr = second ? UC_X86_REG_DI : UC_X86_REG_DX;
    return {{axr, w(0)}, {bxr, w(2)}, {dxr, w(4)}};
}
static Real48 regsToReal(Original& orig) {
    Real48 r;
    r.b[0] = (uint8_t)(orig.reg_read(UC_X86_REG_AX) & 0xff);
    r.b[1] = (uint8_t)((orig.reg_read(UC_X86_REG_AX) >> 8) & 0xff);
    r.b[2] = (uint8_t)(orig.reg_read(UC_X86_REG_BX) & 0xff);
    r.b[3] = (uint8_t)((orig.reg_read(UC_X86_REG_BX) >> 8) & 0xff);
    r.b[4] = (uint8_t)(orig.reg_read(UC_X86_REG_DX) & 0xff);
    r.b[5] = (uint8_t)((orig.reg_read(UC_X86_REG_DX) >> 8) & 0xff);
    return r;
}
static bool test_real48_parity(Original& orig) {
    std::mt19937 rng(31337);
    const std::vector<uint16_t> ret = {kRetSentinel, (uint16_t)orig.seg_of_image(0x20a40)};
    // Conversions int32 -> Real48 (0xb14).
    std::uniform_int_distribution<int32_t> idist(-1000000, 1000000);
    for (int i = 0; i < 100; ++i) {
        int32_t v = (i == 0) ? 0 : (i == 1 ? 1 : (i == 2 ? -1 : idist(rng)));
        auto regs = std::vector<std::pair<int, uint32_t>>{
            {UC_X86_REG_AX, (uint32_t)((uint16_t)v)},
            {UC_X86_REG_DX, (uint32_t)((uint16_t)(((uint32_t)v) >> 16))}};
        orig.call(0x20a40, 0xb14, ret, regs);
        Real48 o = regsToReal(orig);
        Real48 c = Real48::fromInt(v);
        if (o != c) {
            std::fprintf(stderr, "real48 fromInt mismatch v=%d orig=%02x%02x%02x%02x%02x%02x cpp=%02x%02x%02x%02x%02x%02x\n",
                         v, o.b[0],o.b[1],o.b[2],o.b[3],o.b[4],o.b[5],
                         c.b[0],c.b[1],c.b[2],c.b[3],c.b[4],c.b[5]);
            return false;
        }
    }
    // Conversions Real48 -> int32 trunc/round (0xb18/0xb20).
    std::uniform_real_distribution<double> ddist(-100000.0, 100000.0);
    for (int i = 0; i < 150; ++i) {
        double d = ddist(rng);
        Real48 r = Real48::fromDouble(d);
        auto regs = realRegs(r);
        orig.call(0x20a40, 0xb18, ret, regs);
        int32_t ot = (int32_t)((uint32_t)orig.reg_read(UC_X86_REG_AX) |
                               ((uint32_t)(uint16_t)orig.reg_read(UC_X86_REG_DX) << 16));
        int32_t ct = r.toIntTrunc();
        regs = realRegs(r);
        orig.call(0x20a40, 0xb20, ret, regs);
        int32_t orr = (int32_t)((uint32_t)orig.reg_read(UC_X86_REG_AX) |
                                ((uint32_t)(uint16_t)orig.reg_read(UC_X86_REG_DX) << 16));
        int32_t crr = r.toIntRound();
        if (ot != ct || orr != crr) {
            std::fprintf(stderr, "real48 toInt mismatch d=%.6f trunc o=%d c=%d round o=%d c=%d\n",
                         d, ot, ct, orr, crr);
            return false;
        }
    }
    // Arithmetic +,-,*,/.
    for (int i = 0; i < 200; ++i) {
        double x = ddist(rng), y = ddist(rng);
        if (std::fabs(x) < 0.01) x = 1.5;
        if (std::fabs(y) < 0.01) y = -2.25;
        Real48 a = Real48::fromDouble(x), b = Real48::fromDouble(y);
        struct Case { uint16_t fn; Real48 expected; const char* name; };
        std::vector<Case> cases = {
            {0xaee, Real48::add(a, b), "add"},
            {0xaf4, Real48::sub(a, b), "sub"},
            {0xb00, Real48::mul(a, b), "mul"},
            {0xb06, Real48::div(a, b), "div"},
        };
        for (auto& cs : cases) {
            auto regs = realRegs(a);
            auto r2 = realRegs(b, true);
            regs.insert(regs.end(), r2.begin(), r2.end());
            orig.call(0x20a40, cs.fn, ret, regs);
            Real48 o = regsToReal(orig);
            if (o != cs.expected) {
                std::fprintf(stderr, "real48 %s mismatch x=%.9g y=%.9g\n ORIG=%02x%02x%02x%02x%02x%02x (%.9g)\n CPP =%02x%02x%02x%02x%02x%02x (%.9g)\n",
                    cs.name, x, y,
                    o.b[0],o.b[1],o.b[2],o.b[3],o.b[4],o.b[5],o.toDouble(),
                    cs.expected.b[0],cs.expected.b[1],cs.expected.b[2],cs.expected.b[3],cs.expected.b[4],cs.expected.b[5],cs.expected.toDouble());
                return false;
            }
        }
    }
    std::printf("Real48 conversions/add/sub/mul/div: ok\n");
    return true;
}

static bool test_prng_parity(Original& orig) {
    std::mt19937 rng(4242);
    uint32_t dsBase = kDsSegment * 16;
    const std::vector<uint16_t> retNear = {kRetSentinel};
    const std::vector<uint16_t> retFar = {kRetSentinel, (uint16_t)orig.seg_of_image(0x20a40)};
    uint32_t seeds[] = {1u, 0x12345678u, 0xdeadbeefu, 0x0000ffffu, 0x80000001u};
    for (auto s : seeds) {
        orig.write16(dsBase + 0x13fa, (uint16_t)(s & 0xffff));
        orig.write16(dsBase + 0x13fc, (uint16_t)(s >> 16));
        orig.call(0x20a40, 0xb89, retNear);
        uint32_t os = (uint32_t)orig.read16(dsBase + 0x13fa) |
                      ((uint32_t)orig.read16(dsBase + 0x13fc) << 16);
        uint32_t cs = ot_seed_advance(s);
        if (os != cs) {
            std::fprintf(stderr, "prng seed mismatch s=%08x orig=%08x cpp=%08x\n", s, os, cs);
            return false;
        }
        // Integer random helper.
        for (int n : {2, 3, 6, 10, 1000}) {
            orig.write16(dsBase + 0x13fa, (uint16_t)(s & 0xffff));
            orig.write16(dsBase + 0x13fc, (uint16_t)(s >> 16));
            std::vector<uint16_t> rt = retFar;
            rt.push_back((uint16_t)n);
            uint16_t ax = orig.call(0x20a40, 0xb3a, rt);
            int oi = (int16_t)ax;
            uint32_t cseed = s;
            int ci = ot_random_int(cseed, n);
            if (oi != ci || cseed != ot_seed_advance(s)) {
                std::fprintf(stderr, "prng int mismatch s=%08x n=%d orig=%d cpp=%d\n", s, n, oi, ci);
                return false;
            }
        }
        // Real random helper 0xb50.
        orig.write16(dsBase + 0x13fa, (uint16_t)(s & 0xffff));
        orig.write16(dsBase + 0x13fc, (uint16_t)(s >> 16));
        orig.call(0x20a40, 0xb50, retFar);
        Real48 o = regsToReal(orig);
        uint32_t cseed = s;
        Real48 c = ot_random_real(cseed);
        if (o != c) {
            std::fprintf(stderr, "prng real mismatch s=%08x\n ORIG=%02x%02x%02x%02x%02x%02x\n CPP =%02x%02x%02x%02x%02x%02x\n",
                         s, o.b[0],o.b[1],o.b[2],o.b[3],o.b[4],o.b[5],
                         c.b[0],c.b[1],c.b[2],c.b[3],c.b[4],c.b[5]);
            return false;
        }
    }
    std::printf("original PRNG seed/random int/Real48: ok\n");
    return true;
}

static bool test_raft_tables_and_collision(Original& orig) {
    const uint8_t* ds = orig.image.data() + kDsImage;
    for (int i = 0; i < 14; ++i) {
        raft::FloatRect r;
        if (!raft::mainRect(i, r)) return false;
        const uint8_t* p = ds + 0x522 + i * 8;
        int x = (int16_t)(p[0] | (p[1] << 8)), y = (int16_t)(p[2] | (p[3] << 8));
        int w = (int16_t)(p[4] | (p[5] << 8)), h = (int16_t)(p[6] | (p[7] << 8));
        if (r.x != x || r.y != y || r.w != w || r.h != h) {
            std::fprintf(stderr, "raft main rect mismatch %d\n", i);
            return false;
        }
    }
    for (int i = 0; i < 5; ++i) {
        raft::FloatRect r;
        if (!raft::splashRect(i, r)) return false;
        const uint8_t* p = ds + 0x592 + i * 8;
        int x = (int16_t)(p[0] | (p[1] << 8)), y = (int16_t)(p[2] | (p[3] << 8));
        int w = (int16_t)(p[4] | (p[5] << 8)), h = (int16_t)(p[6] | (p[7] << 8));
        if (r.x != x || r.y != y || r.w != w || r.h != h) {
            std::fprintf(stderr, "raft splash rect mismatch %d\n", i);
            return false;
        }
    }
    for (int i = 0; i < 10; ++i) {
        int ox, oy;
        if (!raft::waveOffset(i, ox, oy)) return false;
        int x = (int16_t)(ds[0x5ba + i * 2] | (ds[0x5bb + i * 2] << 8));
        int y = (int16_t)(ds[0x5ce + i * 2] | (ds[0x5cf + i * 2] << 8));
        if (ox != x || oy != y) {
            std::fprintf(stderr, "raft wave offset mismatch %d\n", i);
            return false;
        }
    }

    // Emulate 0x7ce0:0x3399 collision geometry against collisionGeometry().
    const uint16_t P = 0x7000;
    const uint32_t ssBase = kScratchSs * 16;
    const uint16_t framePtr = 0x6500;
    const uint16_t outFrontOff = 0x6600, outStateOff = 0x6602;
    orig.write16(ssBase + framePtr + 4, P);
    std::mt19937 rng(9876);
    std::uniform_int_distribution<int> coord(-50, 400);
    for (int iter = 0; iter < 300; ++iter) {
        raft::Obj raftObj, obst;
        raftObj.x = (int16_t)coord(rng); raftObj.yb = (int16_t)coord(rng);
        raftObj.xr = raftObj.x + 35; raftObj.yt = raftObj.yb - 26;
        obst.x = (int16_t)coord(rng); obst.yb = (int16_t)coord(rng);
        obst.xr = obst.x + 20; obst.yt = obst.yb - 19;
        // Write objects at P-0x64 (object0) and P-0x4e (object2).
        auto writeObj = [&](uint32_t off, const raft::Obj& o) {
            uint32_t a = ssBase + off;
            orig.write16(a + 0, (uint16_t)o.x);
            orig.write16(a + 2, (uint16_t)o.yb);
            orig.write16(a + 4, (uint16_t)o.xr);
            orig.write16(a + 6, (uint16_t)o.yt);
            orig.write16(a + 8, (uint16_t)o.frame);
            orig.write8(a + 10, o.active);
        };
        writeObj(P - 0x64, raftObj);
        writeObj(P - 0x64 + 2 * 11, obst);
        orig.write16(ssBase + outFrontOff, 0xaaaa);
        orig.write16(ssBase + outStateOff, 0xbbbb);
        orig.call(0x7ce0, 0x3399,
            {kRetSentinel, framePtr, outFrontOff, (uint16_t)kScratchSs,
             outStateOff, (uint16_t)kScratchSs, 2});
        int origFront = (int16_t)orig.read16(ssBase + outFrontOff);
        int origState = (int16_t)orig.read16(ssBase + outStateOff);
        int cppFront = 0, cppState = 0;
        raft::collisionGeometry(raftObj, obst, cppFront, cppState);
        if (origFront != cppFront || origState != cppState) {
            std::fprintf(stderr,
                "raft collision mismatch iter=%d raft=(%d,%d,%d,%d) obst=(%d,%d,%d,%d) orig=(%d,%d) cpp=(%d,%d)\n",
                iter, raftObj.x, raftObj.yb, raftObj.xr, raftObj.yt,
                obst.x, obst.yb, obst.xr, obst.yt,
                origFront, origState, cppFront, cppState);
            return false;
        }
    }
    std::printf("raft FLOAT tables and 0x3399 collision geometry: ok\n");
    return true;
}

static bool test_landmarks(Original& orig) {
    const uint8_t* blob = orig.image.data() + kDsImage;
    for (int i = 0; i < 18; ++i) {
        const uint8_t* rec = blob + 0x896 + i * 0x25;
        uint8_t len = rec[0];
        std::string name((const char*)rec + 1, len);
        const uint8_t* f = blob + 0x8b2 + i * 0x25;
        uint16_t x = (uint16_t)(f[5] | (f[6] << 8));
        uint16_t y = (uint16_t)(f[7] | (f[8] << 8));
        const LandmarkDef& l = kLandmarks[i];
        if (name != l.name || f[0] != l.field0 || f[1] != l.next || f[2] != l.alt_next ||
            f[3] != l.distance || f[4] != l.alt_distance || x != l.map_x || y != l.map_y) {
            std::fprintf(stderr, "landmark mismatch at %d: orig=%s cpp=%s\n", i, name.c_str(), l.name);
            return false;
        }
    }
    std::printf("landmark table vs emulated original memory: ok (18 records)\n");
    return true;
}


// --- Font decode parity -------------------------------------------------
// Emulates the original font loader at image 0x150c0:0x0f32 with hooks for
// DOS int 21h file operations.  The loader writes its decoded font object into
// a caller-supplied segment (returned by its allocator helper).
struct FontLoadContext {
    uc_engine* uc = nullptr;
    uint32_t filepos = 0;
};
static void font_intr(uc_engine* uc, uint32_t intno, void* ud) {
    auto* ctx = static_cast<FontLoadContext*>(ud);
    if (intno != 0x21) { uc_emu_stop(uc); return; }
    auto r = [&](int reg) { uint32_t v = 0; uc_reg_read(uc, reg, &v); return v; };
    auto w = [&](int reg, uint32_t v) { uc_reg_write(uc, reg, &v); };
    auto setcf = [&](bool cf) {
        uint32_t f = 0; uc_reg_read(uc, UC_X86_REG_EFLAGS, &f);
        if (cf) f |= 1u; else f &= ~1u;
        uc_reg_write(uc, UC_X86_REG_EFLAGS, &f);
    };
    uint32_t ax = r(UC_X86_REG_AX), cx = r(UC_X86_REG_CX), dx = r(UC_X86_REG_DX);
    uint8_t ah = (uint8_t)(ax >> 8);
    if (ah == 0x3d) { // open
        uint32_t ds = r(UC_X86_REG_DS);
        uint32_t lin = (ds << 4) + dx;
        std::string path;
        uint8_t c = 0;
        while (lin < 0x100000 && uc_mem_read(uc, lin, &c, 1) == UC_ERR_OK && c && path.size() < 260) {
            path.push_back((char)c); ++lin;
        }
        if (path == "BIT8X8.GFT") { ctx->filepos = 0; w(UC_X86_REG_AX, 5); setcf(false); }
        else { w(UC_X86_REG_AX, 0xffff); setcf(true); }
    } else if (ah == 0x3f) { // read
        uint32_t ds = r(UC_X86_REG_DS);
        uint32_t buf = (ds << 4) + dx;
        uint32_t n = cx;
        if (ctx->filepos + n > asset_bit8x8_gft_size) n = (uint32_t)(asset_bit8x8_gft_size - ctx->filepos);
        if (n) uc_mem_write(uc, buf, asset_bit8x8_gft + ctx->filepos, n);
        ctx->filepos += n;
        w(UC_X86_REG_AX, n);
        setcf(false);
    } else if (ah == 0x42) { // seek from start
        ctx->filepos = dx;
        w(UC_X86_REG_AX, dx); w(UC_X86_REG_DX, 0);
        setcf(false);
    } else if (ah == 0x3e) { // close
        w(UC_X86_REG_AX, 0);
        setcf(false);
    } else {
        w(UC_X86_REG_AX, 0);
        setcf(false);
    }
}

static bool test_font_decode(Original& orig) {
    BitmapFont font;
    if (!font.decodeGft(asset_bit8x8_gft, asset_bit8x8_gft_size)) {
        std::fprintf(stderr, "C++ GFT decode failed\n");
        return false;
    }
    // Call the original loader: base 0x150c0, IP 0x0f32.
    // Args: out_offset=0, out_segment=0x5000, filename far pointer.
    const uint16_t outSeg = 0x5000;
    const uint16_t fnSeg = 0x4000, fnOff = 0x100;
    const char* fn = "BIT8X8.GFT";
    uint8_t L = (uint8_t)std::strlen(fn);
    orig.write8(fnSeg * 16 + fnOff, L);
    uc_mem_write(orig.uc_, fnSeg * 16 + fnOff + 1, fn, L);
    // zero output segment
    std::vector<uint8_t> zero(0x1000, 0);
    uc_mem_write(orig.uc_, outSeg * 16, zero.data(), zero.size());

    FontLoadContext ctx{orig.uc_, 0};
    uc_hook hintr = 0;
    uc_err err = uc_hook_add(orig.uc_, &hintr, UC_HOOK_INTR, (void*)font_intr, &ctx, 1, 0);
    if (err != UC_ERR_OK) return false;
    uint16_t ax = orig.call(0x150c0, 0x0f32,
        {kRetSentinel, 0x251c, 0, outSeg, fnOff, fnSeg});
    uc_hook_del(orig.uc_, hintr);
    if (ax != 0) {
        std::fprintf(stderr, "original font loader returned error %x\n", ax);
        return false;
    }
    std::vector<uint8_t> mem(0x1000, 0);
    uc_mem_read(orig.uc_, outSeg * 16, mem.data(), mem.size());
    // Widths: 256 words at object + 0x54.
    for (int i = 0; i < 256; ++i) {
        uint16_t ow = (uint16_t)(mem[0x54 + i * 2] | (mem[0x55 + i * 2] << 8));
        if ((int)ow != (int)font.widths[i]) {
            std::fprintf(stderr, "font width mismatch ch=%d orig=%u cpp=%u\n", i, ow, font.widths[i]);
            return false;
        }
    }
    // Decoded bitmap pointer is stored as a far pointer at object + 0x4c.
    uint16_t glyphBase = (uint16_t)(mem[0x4c] | (mem[0x4d] << 8));
    if (glyphBase + 8 * 256 > mem.size()) {
        std::fprintf(stderr, "unexpected glyph base %x\n", glyphBase);
        return false;
    }
    for (int ch = 0; ch < 256; ++ch) {
        for (int row = 0; row < 8; ++row) {
            uint8_t og = mem[glyphBase + row * 256 + ch];
            uint8_t cg = font.glyphRow((unsigned char)ch, row);
            if (og != cg) {
                std::fprintf(stderr, "font glyph mismatch ch=%d row=%d orig=%02x cpp=%02x\n", ch, row, og, cg);
                return false;
            }
        }
    }
    if (font.glyphRow('A', 0) != 0x38 || font.glyphRow('A', 1) != 0x6c) {
        std::fprintf(stderr, "unexpected 'A' glyph\n");
        return false;
    }
    std::printf("BIT8X8.GFT font decode: ok (256 glyphs x 8 rows + widths)\n");
    return true;
}

// --- Text metrics / wrapping parity -------------------------------------
static void writePascal(Original& orig, uint16_t seg, uint16_t off, const std::string& s) {
    uint8_t L = (uint8_t)std::min<size_t>(s.size(), 255);
    orig.write8(seg * 16 + off, L);
    if (L) uc_mem_write(orig.uc_, seg * 16 + off + 1, s.data(), L);
}
static std::string readPascal(Original& orig, uint16_t seg, uint16_t off) {
    uint8_t L = 0;
    uc_mem_read(orig.uc_, seg * 16 + off, &L, 1);
    std::string s(L, '\0');
    if (L) uc_mem_read(orig.uc_, seg * 16 + off + 1, &s[0], L);
    return s;
}

static bool test_raft_move_parity(Original& orig) {
    // 0x7ce0:0x2d9d applies delta (with |delta|>1 divided by 2 via Real48
    // truncation) to object 0 and redraws the scene (stubbed here).
    const uint32_t patchOff = 0x7ce0 + 0x2a83;
    uint8_t saved = orig.image[patchOff];
    orig.patchImage(patchOff, {0xc3}); // ret
    const uint16_t P = 0x7000;
    const uint32_t ssBase = kScratchSs * 16;
    const uint32_t objAddr = ssBase + P - 0x64;
    bool ok = true;
    for (int delta = -4; delta <= 4 && ok; ++delta) {
        if (delta == 0) continue; // zero delta calls the 6 ms timer stub
        int x = 100, yb = 80, xr = 135, yt = 54;
        orig.write16(objAddr + 0, (uint16_t)x);
        orig.write16(objAddr + 2, (uint16_t)yb);
        orig.write16(objAddr + 4, (uint16_t)xr);
        orig.write16(objAddr + 6, (uint16_t)yt);
        orig.write16(objAddr + 8, 0);
        orig.write8(objAddr + 10, 0);
        orig.call(0x7ce0, 0x2d9d, {kRetSentinel, P, (uint16_t)delta});
        int d = (std::abs(delta) > 1) ? (delta / 2) : delta;
        int ox = (int16_t)orig.read16(objAddr + 0);
        int oyb = (int16_t)orig.read16(objAddr + 2);
        int oxr = (int16_t)orig.read16(objAddr + 4);
        int oyt = (int16_t)orig.read16(objAddr + 6);
        if (ox != x + 2 * d || oyb != yb + d || oxr != xr + 2 * d || oyt != yt + d) {
            std::fprintf(stderr, "raft move mismatch delta=%d orig=(%d,%d,%d,%d) exp=(%d,%d,%d,%d)\n",
                         delta, ox, oyb, oxr, oyt, x + 2 * d, yb + d, xr + 2 * d, yt + d);
            ok = false;
        }
    }
    orig.patchImage(patchOff, {saved});
    if (ok) std::printf("raft 0x2d9d movement/delta clamp: ok\n");
    return ok;
}

static bool test_raft_formatting_and_wrap(Original& orig) {
    // 0x10490:0x3244 formats "<count> <singular/plural resource label>".
    const uint16_t outSeg = 0x4000, outOff = 0x400;
    for (int idx = 0; idx <= 6; ++idx) {
        for (int count : {1, 2, 7}) {
            orig.write8(outSeg * 16 + outOff, 0);
            orig.call(0x10490, 0x3244,
                {kRetSentinel, 0x2059, (uint16_t)count, (uint16_t)idx, outOff, outSeg});
            std::string got = readPascal(orig, outSeg, outOff);
            std::string cpp = raft::resourceLossLine(idx, count);
            if (got != cpp) {
                std::fprintf(stderr, "raft loss label mismatch idx=%d count=%d ORIG=[%s] CPP=[%s]\n",
                             idx, count, got.c_str(), cpp.c_str());
                return false;
            }
        }
    }
    // 0x10490:0x1938 wrapping of the exact raft popup messages.
    std::vector<std::string> msgs = {
        "The raft has hit a rock.",
        "The raft has hit a rock.  You have lost:\\",
        "The raft has hit the shore.  You have lost:\\",
        "The raft has missed the landing.",
        "The raft has missed the landing.  You have lost:\\",
        "The raft has hit a rock.  The raft is destroyed; everything has been lost.",
        "The raft has hit a rock.  The raft is destroyed; everything has been lost.\\",
        "The raft has hit the shore.  The raft is destroyed; everything has been lost.",
        "Use the arrow keys to guide\\your raft through the rushing\\waters of the Columbia River.",
        "After passing the third direction sign, land your raft at the trail to the Willamette Valley."
    };
    const uint16_t strSeg = 0x4000, strOff = 0x100;
    for (auto& msg : msgs) {
        writePascal(orig, strSeg, strOff, msg);
        orig.write8(outSeg * 16 + outOff, 0);
        orig.call(0x10490, 0x1938,
            {kRetSentinel, 0x2059, strOff, strSeg, 240, outOff, outSeg});
        std::string got = readPascal(orig, outSeg, outOff);
        std::string cpp = otWrapText(msg, 240);
        if (got != cpp) {
            std::fprintf(stderr, "raft wrap mismatch for '%s'\nORIG=[%s]\nCPP =[%s]\n",
                         msg.c_str(), got.c_str(), cpp.c_str());
            return false;
        }
    }
    std::printf("raft 0x3244 loss labels and 0x1938 popup wrapping: ok\n");
    return true;
}

static bool test_money_format(Original& orig) {
    const uint16_t outSeg = 0x4000, outOff = 0x300;
    std::vector<double> values = {0.0, 0.5, 5.0, 9.0, 12.34, 40.0, 105.0, 1234.56, 1600.0};
    for (double v : values) {
        for (int flag : {0, 1}) {
            Real48 r = Real48::fromDouble(v);
            uint16_t lo = (uint16_t)(r.b[0] | (r.b[1] << 8));
            uint16_t mi = (uint16_t)(r.b[2] | (r.b[3] << 8));
            uint16_t hi = (uint16_t)(r.b[4] | (r.b[5] << 8));
            writePascal(orig, outSeg, outOff, "");
            orig.call(0x10490, 0x2ccc,
                {kRetSentinel, 0x2059, (uint16_t)flag, lo, mi, hi, outOff, outSeg});
            std::string got = readPascal(orig, outSeg, outOff);
            int cents = (int)std::llround(v * 100.0);
            std::string cpp = otFormatMoneyCents(cents, flag != 0);
            if (got != cpp) {
                std::fprintf(stderr, "money format mismatch v=%g flag=%d ORIG=[%s] CPP=[%s]\n",
                             v, flag, got.c_str(), cpp.c_str());
                return false;
            }
        }
    }
    std::printf("money formatter 0x2ccc: ok (%zu values)\n", values.size());
    return true;
}

static bool test_fort_price_format(Original& orig) {
    const uint16_t outSeg = 0x4000, outOff = 0x300;
    struct Case { double v; int width; int decimals; int bufSize; };
    std::vector<Case> cases = {
        {0.0, 5, 2, 6}, {0.25, 5, 2, 6}, {0.5, 5, 2, 6}, {2.5, 5, 2, 6},
        {12.5, 5, 2, 6}, {25.0, 5, 2, 6}, {50.0, 5, 2, 6},
        {0.0, 8, 2, 8}, {25.0, 8, 2, 8}, {105.0, 8, 2, 8}, {1234.56, 8, 2, 8}
    };
    for (const auto& c : cases) {
        Real48 r = Real48::fromDouble(c.v);
        uint16_t lo = (uint16_t)(r.b[0] | (r.b[1] << 8));
        uint16_t mi = (uint16_t)(r.b[2] | (r.b[3] << 8));
        uint16_t hi = (uint16_t)(r.b[4] | (r.b[5] << 8));
        writePascal(orig, outSeg, outOff, "");
        orig.call(0x20a40, 0x107c,
            {kRetSentinel, 0x30b4, (uint16_t)c.bufSize, outOff, outSeg,
             (uint16_t)c.decimals, (uint16_t)c.width, lo, mi, hi});
        std::string got = readPascal(orig, outSeg, outOff);
        long long cents = (long long)std::llround(c.v * 100.0);
        std::string num = std::to_string(cents / 100) + "." +
                          (cents % 100 < 10 ? "0" : "") + std::to_string(cents % 100);
        if ((int)num.size() < c.width) num = std::string(c.width - num.size(), ' ') + num;
        if (got != num) {
            std::fprintf(stderr, "fort format mismatch v=%g width=%d ORIG=[%s] CPP=[%s]\n",
                         c.v, c.width, got.c_str(), num.c_str());
            return false;
        }
    }
    std::printf("fort real formatter 0x20a40:0x107c: ok (%zu cases)\n", cases.size());
    return true;
}

static bool test_text_metrics(Original& orig) {
    const uint16_t strSeg = 0x4000, strOff = 0x100;
    std::vector<std::string> samples = {
        "", "A", "Hello, Oregon!", "The Oregon Trail Version 2.0",
        "Please insert The Oregon Trail Disk 2."
    };
    for (auto& s : samples) {
        writePascal(orig, strSeg, strOff, s);
        uint16_t ax = orig.call(0x10490, 0x0e17,
            {kRetSentinel, 0x2059, strOff, strSeg});
        int origW = (int16_t)ax;
        int cppW = otStringWidthPx(s);
        if (origW != cppW || cppW != (int)s.size() * 8) {
            std::fprintf(stderr, "text width mismatch '%s' orig=%d cpp=%d\n", s.c_str(), origW, cppW);
            return false;
        }
    }
    std::printf("text pixel width (0xe17): ok (%zu strings)\n", samples.size());
    return true;
}

static bool test_text_wrap(Original& orig) {
    const uint16_t strSeg = 0x4000, strOff = 0x100;
    const uint16_t outSeg = 0x4000, outOff = 0x1000;
    std::vector<std::string> samples = {
        "You must cross the river in order to continue.  The river at this point is currently 500 feet across, and 3 feet deep in the middle.",
        "Traveling to Oregon isn't easy!\\But if you're a banker, you'll\\have more money for supplies\\and a farmer.",
        "The trail divides here.  You may:  1. head for Fort Bridger  2. head for Green River  3. see the map",
        "1. Oxen ($40 / yoke of 2)  2. Food (20 cents / pound)  3. Clothing ($10 / set)  4. Ammunition ($2 / box of 20)",
        "5. Change food rations",
        "Hello, I'm Matt.  So you're going to Oregon!  I can fix you up with what you need: - a team of oxen to pull your wagon - clothing for both summer and winter - plenty of food for the trip - ammunition for your rifles - spare parts for your wagon",
        "The Oregon Top Ten",
        "Learn about the trail: rivers, plains, mountains, supplies, hunting, and the Columbia River."
    };
    std::vector<int> widths = {160, 200, 228, 240, 280, 296};
    int cases = 0;
    for (auto& s : samples) {
        for (int w : widths) {
            writePascal(orig, strSeg, strOff, s);
            orig.write8(outSeg * 16 + outOff, 0);
            uint16_t ax = orig.call(0x10490, 0x1938,
                {kRetSentinel, 0x2059, strOff, strSeg, (uint16_t)w, outOff, outSeg});
            (void)ax;
            std::string origOut = readPascal(orig, outSeg, outOff);
            std::string cppOut = otWrapText(s, w);
            if (origOut != cppOut) {
                std::fprintf(stderr, "wrap mismatch w=%d len=%zu\nORIG=[%s]\nCPP =[%s]\n",
                             w, s.size(), origOut.c_str(), cppOut.c_str());
                return false;
            }
            ++cases;
        }
    }
    // Random realistic word streams (no unbroken words longer than 12 chars).
    std::mt19937 rng(2024);
    static const char* words[] = {"the","quick","brown","fox","jumps","over","lazy","dog",
        "Oregon","Trail","wagon","river","crossing","pioneer","supplies","fort",
        "Independence","Missouri","Columbia","Willamette","apples","flour","ammunition"};
    for (int t = 0; t < 30; ++t) {
        std::string s;
        int n = 4 + (int)(rng() % 18);
        for (int i = 0; i < n; ++i) {
            if (i) s.push_back(' ');
            s += words[rng() % (sizeof(words) / sizeof(words[0]))];
        }
        int w = 160 + (int)(rng() % 140);
        writePascal(orig, strSeg, strOff, s);
        orig.write8(outSeg * 16 + outOff, 0);
        orig.call(0x10490, 0x1938,
            {kRetSentinel, 0x2059, strOff, strSeg, (uint16_t)w, outOff, outSeg});
        std::string origOut = readPascal(orig, outSeg, outOff);
        std::string cppOut = otWrapText(s, w);
        if (origOut != cppOut) {
            std::fprintf(stderr, "random wrap mismatch w=%d\nORIG=[%s]\nCPP =[%s]\n",
                         w, origOut.c_str(), cppOut.c_str());
            return false;
        }
        ++cases;
    }
    std::printf("word wrap (0x1938): ok (%d cases)\n", cases);
    return true;
}

// Verify the menu layout dimensions guarantee no clipped lines for the actual
// option/intro strings used by the SDL menus, using original metrics.
static bool test_text_print_1855(Original& orig) {
    // Stub the font-draw provider 0x150c0:0x301f (called indirectly by 0xebd)
    // with xor ax,ax; retf 8 so 0x1855 runs its line-splitting/cursor logic
    // without needing the VGA planar blitter.
    orig.patchImage(0x150c0 + 0x301f, {0x31, 0xc0, 0xca, 0x08, 0x00});
    const uint16_t strSeg = 0x4000, strOff = 0x100;
    const int X = 36, Y = 63;
    std::vector<std::string> samples = {
        "", "Hello", "You may:\\\\  1. Travel\\  2. Learn",
        "line1\\line2\\line3", "line1\\line2\\", "a\\\\\\\\b",
        "  Name            Points    Rating\\\\"
    };
    for (auto& s : samples) {
        writePascal(orig, strSeg, strOff, s);
        orig.call(0x10490, 0x1855,
            {kRetSentinel, 0x2059, strOff, strSeg, (uint16_t)Y, (uint16_t)X});
        int cppFinalY = 0, cppEndX = 0, cppEndY = 0;
        otPascalLines(s, X, Y, &cppFinalY, &cppEndX, &cppEndY);
        uint32_t ds = kDsSegment * 16;
        int origFinalY = (int)orig.read16(ds + 0x157c);
        int origStartX = (int)orig.read16(ds + 0x157a);
        int origEndX = (int)orig.read16(ds + 0x157e);
        int origEndY = (int)orig.read16(ds + 0x1580);
        if (origStartX != X || origFinalY != cppFinalY ||
            origEndX != cppEndX || origEndY != cppEndY) {
            std::fprintf(stderr,
                "1855 text layout mismatch for '%s': orig startX=%d finalY=%d end=(%d,%d), cpp finalY=%d end=(%d,%d)\n",
                s.c_str(), origStartX, origFinalY, origEndX, origEndY,
                cppFinalY, cppEndX, cppEndY);
            return false;
        }
    }
    std::printf("text printer 0x1855 line/cursor layout: ok (%zu strings)\n", samples.size());
    return true;
}

static bool test_date_format(Original& orig) {
    // 0x10490:0x2c1e builds "<Month> <day>, <year>" from DS:15c1 (1-based
    // month slot), DS:15c0 (day), DS:15c2 (year).
    const uint16_t outSeg = 0x4000, outOff = 0x300;
    uint32_t ds = kDsSegment * 16;
    orig.write8(ds + 0x15c1, 3); // March
    orig.write8(ds + 0x15c0, 1);
    orig.write16(ds + 0x15c2, 1848);
    orig.write8(outSeg * 16 + outOff, 0);
    orig.call(0x10490, 0x2c1e, {kRetSentinel, 0x2059, outOff, outSeg});
    std::string got = readPascal(orig, outSeg, outOff);
    if (got != "March 1, 1848") {
        std::fprintf(stderr, "date format mismatch: got '%s'\n", got.c_str());
        return false;
    }
    std::printf("date formatter 0x2c1e: ok ('%s')\n", got.c_str());
    return true;
}

static bool test_menu_layout(Original& orig) {
    const uint16_t strSeg = 0x4000, strOff = 0x100;
    const uint16_t outSeg = 0x4000, outOff = 0x1000;
    const int panelW = 320 - 12;
    const int maxChars = (panelW - 12) / 8; // 37
    std::vector<std::string> menuStrings = {
        "1. Travel the trail", "2. Learn about the trail", "3. See the Oregon Top Ten",
        "4. Turn sound off", "5. Choose Management Options", "6. End",
        "1. Oxen ($40 / yoke of 2)", "2. Food (20 cents / pound)",
        "3. Clothing ($10 / set)", "4. Ammunition ($2 / box of 20)",
        "5. Spare parts ($10 each)", "6. Leave store",
        "1. Be a banker from Boston", "2. Be a carpenter from Ohio",
        "3. Be a farmer from Illinois", "4. Find out the differences between these choices",
        "1. Continue on trail", "2. Check supplies", "3. Look at map",
        "4. Change pace", "5. Change food rations", "6. Stop to rest",
        "7. Attempt to trade", "8. Talk to people", "9. Buy supplies", "8. Hunt for food",
        "You must cross the river in order to continue.  The river at this point is currently 500 feet across, and 3 feet deep in the middle.",
        "There are 2 oxen in a yoke; I recommend at least 3 yoke. I charge $40 a yoke. How many yoke do you want?",
        "You'll need warm clothing in the mountains. I recommend taking at least 2 sets of clothes per person. Each set is $10.00. How many sets of clothes do you want?"
    };
    for (auto& s : menuStrings) {
        // Check width metric matches original helper.
        writePascal(orig, strSeg, strOff, s);
        uint16_t ax = orig.call(0x10490, 0x0e17, {kRetSentinel, 0x2059, strOff, strSeg});
        if ((int16_t)ax != otStringWidthPx(s)) {
            std::fprintf(stderr, "menu metric mismatch: %s\n", s.c_str());
            return false;
        }
        // Compare wrapping for menu panel width.
        orig.write8(outSeg * 16 + outOff, 0);
        orig.call(0x10490, 0x1938,
            {kRetSentinel, 0x2059, strOff, strSeg, (uint16_t)(maxChars * 8), outOff, outSeg});
        std::string origOut = readPascal(orig, outSeg, outOff);
        auto lines = wrapDisplayLines(s, maxChars);
        std::string joined;
        for (size_t i = 0; i < lines.size(); ++i) {
            if (i) joined.push_back('\\');
            joined += lines[i];
            // ensure no rendered line exceeds panel text width
            if ((int)lines[i].size() > maxChars) {
                std::fprintf(stderr, "menu line too wide: '%s'\n", lines[i].c_str());
                return false;
            }
        }
        if (joined != origOut) {
            std::fprintf(stderr, "menu wrap mismatch for '%s'\nORIG=[%s]\nCPP =[%s]\n",
                         s.c_str(), origOut.c_str(), joined.c_str());
            return false;
        }
    }
    // Check the travel-menu compact column widths also wrap within the panel.
    struct ColCase { const char* s; int chars; };
    std::vector<ColCase> cols = {
        {"5. Change food rations", 20}, {"7. Attempt to trade", 18}, {"8. Talk to people", 18},
        {"6. Stop to rest", 18}, {"9. Buy supplies", 18}
    };
    for (auto& c : cols) {
        auto lines = wrapDisplayLines(c.s, c.chars);
        for (auto& ln : lines)
            if ((int)ln.size() > c.chars) {
                std::fprintf(stderr, "travel column line too wide: '%s'\n", ln.c_str());
                return false;
            }
    }
    std::printf("menu/font layout metrics: ok (%zu strings)\n", menuStrings.size());
    return true;
}

int main(int argc, char** argv) {
    std::string unpacked = argc >= 2 ? argv[1] : "re/oregon_unpacked.bin";
    Original orig(unpacked);
    bool ok = true;
    ok = test_min_max(orig) && ok;
    ok = test_rect(orig) && ok;
    ok = test_hunt_step(orig) && ok;
    ok = test_hunting_tables_and_helpers(orig) && ok;
    ok = test_hunting_turn_and_meat(orig) && ok;
    ok = test_hunting_animal_movement(orig) && ok;
    ok = test_real48_parity(orig) && ok;
    ok = test_prng_parity(orig) && ok;
    ok = test_money_format(orig) && ok;
    ok = test_fort_price_format(orig) && ok;
    ok = test_raft_tables_and_collision(orig) && ok;
    ok = test_raft_move_parity(orig) && ok;
    ok = test_raft_formatting_and_wrap(orig) && ok;
    ok = test_landmarks(orig) && ok;
    ok = test_font_decode(orig) && ok;
    ok = test_text_metrics(orig) && ok;
    ok = test_text_wrap(orig) && ok;
    ok = test_menu_layout(orig) && ok;
    ok = test_text_print_1855(orig) && ok;
    ok = test_date_format(orig) && ok;
    if (!ok) return 1;
    std::printf("all comparisons against original binary passed\n");
    return 0;
}
