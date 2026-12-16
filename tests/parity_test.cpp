// Parity tests: compare the reconstructed C++ helpers with the original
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
    uint16_t call(uint32_t base, uint16_t ip, const std::vector<uint16_t>& stackWords) {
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

int main(int argc, char** argv) {
    std::string unpacked = argc >= 2 ? argv[1] : "re/oregon_unpacked.bin";
    Original orig(unpacked);
    bool ok = true;
    ok = test_min_max(orig) && ok;
    ok = test_rect(orig) && ok;
    ok = test_hunt_step(orig) && ok;
    ok = test_landmarks(orig) && ok;
    if (!ok) return 1;
    std::printf("all comparisons against original binary passed\n");
    return 0;
}
