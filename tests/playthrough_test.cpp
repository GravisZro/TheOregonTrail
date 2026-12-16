// Full-game Unicorn playthrough validation harness.
//
// Runs the original 16-bit OREGON.EXE image inside Unicorn with scripted
// keyboard input and a deterministic PRNG seed, capturing the VGA framebuffer
// at every blocking key wait.  Runs the reconstructing SDL app headlessly with
// the identical key script and seed, capturing the same framebuffer states, and
// compares every screen pixel-by-pixel through PAL.256.
#include <unicorn/unicorn.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "app_runner.h"
#include "game.h"
#include "game_data.h"

namespace fs = std::filesystem;

static constexpr uint32_t kLoadSegment = 0x1010;
static constexpr uint32_t kImageLinear = kLoadSegment * 16;
static constexpr uint32_t kPspSegment = 0x1000;
static constexpr uint32_t kDsSegment = 0x3241;
static constexpr uint32_t kDsLinear = kDsSegment * 16;
static constexpr int kScrW = 320, kScrH = 200;
static constexpr int kKeyEnter = 13;
static constexpr int kKeySpace = 32;
static constexpr int kKeyEsc = 27;

struct VirtualFile {
    std::vector<uint8_t> data;
    size_t pos = 0;
    bool writable = false;
};

class OriginalEmulator {
public:
    OriginalEmulator(const std::string& sourceDir, const std::string& unpackedPath,
                     uint32_t seed, std::vector<int> keys)
        : sourceDir_(sourceDir), unpackedPath_(unpackedPath),
          seed_(seed), keys_(std::move(keys)) {
        buildSourceMap();
    }

    void captureFramebuffer(std::vector<uint8_t>& frame) {
        if (videoMode_ == 6) {
            // CGA 640x200 2-color mode: two 8KB banks at B800:0000 / 2000.
            std::vector<uint8_t> raw(0x4000);
            uc_mem_read(uc_, 0xB8000, raw.data(), raw.size());
            frame.assign((size_t)640 * 200, 0);
            for (int y = 0; y < 200; ++y) {
                int base = (y & 1) ? 0x2000 : 0;
                int row = y >> 1;
                for (int x = 0; x < 640; ++x) {
                    uint8_t b = raw[base + row * 80 + (x >> 3)];
                    bool bit = (b >> (7 - (x & 7))) & 1;
                    frame[(size_t)y * 640 + x] = bit ? 15 : 0;
                }
            }
        } else {
            frame.assign((size_t)kScrW * kScrH, 0);
            uc_mem_read(uc_, 0xA0000, frame.data(), frame.size());
        }
    }

    std::vector<std::vector<uint8_t>> run() {
        if (!init()) return frames_;
        uint64_t maxIns = 250000000ULL; if (const char* m = std::getenv("OT_MAXINS")) maxIns = std::strtoull(m, nullptr, 0);
        uc_err err = uc_emu_start(uc_, kImageLinear + 0x10a, 0, 0, maxIns);
        if (!done_ && err != UC_ERR_OK) {
            std::fprintf(stderr, "  original emulator stopped: %s cs:ip=%04x:%04x\n",
                         uc_strerror(err), reg16(UC_X86_REG_CS), reg16(UC_X86_REG_IP));
        }
        if (!done_ && !exhausted_) {
            std::fprintf(stderr, "  original emulator hit instruction limit cs:ip=%04x:%04x\n",
                         reg16(UC_X86_REG_CS), reg16(UC_X86_REG_IP));
            if (std::getenv("OT_DEBUG")) {
                for (auto& kv : intrCounts_) std::fprintf(stderr, " intr[%02x ah=%02x]=%llu", kv.first.first, kv.first.second, (unsigned long long)kv.second);
                std::fprintf(stderr, "\n");
                uint16_t ss = reg16(UC_X86_REG_SS), sp = reg16(UC_X86_REG_SP);
                for (int i=0;i<16;i++) std::fprintf(stderr, " stk[%d]=%04x", i, rd16((uint32_t)ss*16+sp+2*i));
                std::fprintf(stderr, "\n");
            }
        }
        if (uc_) { uc_close(uc_); uc_ = nullptr; }
        return frames_;
    }
    void addVirtualFile(const std::string& name, const std::vector<uint8_t>& data) {
        vfs_[lower(name)] = data;
    }
    bool exhausted() const { return exhausted_; }
    bool reachedEnd() const { return done_ && !exhausted_; }

private:
    static void intrCb(uc_engine* uc, uint32_t intno, void* user) {
        static_cast<OriginalEmulator*>(user)->onInterrupt(uc, intno);
    }
    static void timerCb(uc_engine* uc, uint64_t addr, uint32_t size, void* user) {
        (void)uc; (void)addr; (void)size;
        static_cast<OriginalEmulator*>(user)->advanceTimer();
    }
    static void biosTickCb(uc_engine* uc, uint64_t addr, uint32_t size, void* user) {
        (void)addr; (void)size;
        OriginalEmulator* self = static_cast<OriginalEmulator*>(user);
        uint8_t t = self->rd8(0x46c);
        self->wr8(0x46c, (uint8_t)(t + 1));
        (void)uc;
    }

    void buildSourceMap() {
        std::error_code ec;
        for (auto& e : fs::directory_iterator(sourceDir_, ec)) {
            if (!e.is_regular_file()) continue;
            std::string name = e.path().filename().string();
            std::string low = name;
            std::transform(low.begin(), low.end(), low.begin(),
                           [](unsigned char c) { return (char)std::tolower(c); });
            sourceFiles_[low] = e.path().string();
        }
    }

    uint8_t rd8(uint32_t linear) {
        uint8_t b = 0;
        uc_mem_read(uc_, linear, &b, 1);
        return b;
    }
    uint16_t rd16(uint32_t linear) {
        uint8_t b[2] = {};
        uc_mem_read(uc_, linear, b, 2);
        return (uint16_t)(b[0] | (b[1] << 8));
    }
    uint32_t rd32(uint32_t linear) {
        uint8_t b[4] = {};
        uc_mem_read(uc_, linear, b, 4);
        return (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
               ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    }
    void wr8(uint32_t linear, uint8_t v) { uc_mem_write(uc_, linear, &v, 1); }
    void wr16(uint32_t linear, uint16_t v) {
        uint8_t b[2] = {(uint8_t)(v & 0xff), (uint8_t)(v >> 8)};
        uc_mem_write(uc_, linear, b, 2);
    }
    void wr32(uint32_t linear, uint32_t v) {
        uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
        uc_mem_write(uc_, linear, b, 4);
    }
    uint16_t reg16(int reg) {
        uint32_t v = 0;
        uc_reg_read(uc_, reg, &v);
        return (uint16_t)v;
    }
    void setReg(int reg, uint32_t v) { uc_reg_write(uc_, reg, &v); }
    void setCF(bool cf) {
        uint32_t f = 0;
        uc_reg_read(uc_, UC_X86_REG_EFLAGS, &f);
        if (cf) f |= 1; else f &= ~1u;
        uc_reg_write(uc_, UC_X86_REG_EFLAGS, &f);
    }
    void setZF(bool zf) {
        uint32_t f = 0;
        uc_reg_read(uc_, UC_X86_REG_EFLAGS, &f);
        if (zf) f |= 0x40; else f &= ~0x40u;
        uc_reg_write(uc_, UC_X86_REG_EFLAGS, &f);
    }
    std::string cstr(uint16_t seg, uint16_t off) {
        std::string s;
        uint32_t p = (uint32_t)seg * 16 + off;
        for (int i = 0; i < 260; ++i) {
            uint8_t b = rd8(p + i);
            if (!b) break;
            s.push_back((char)b);
        }
        return s;
    }
    static std::string lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return (char)std::tolower(c); });
        return s;
    }
    std::vector<uint8_t>& vfsFile(const std::string& rawName) {
        std::string name = lower(rawName);
        auto it = vfs_.find(name);
        if (it != vfs_.end()) return it->second;
        std::vector<uint8_t> data;
        auto sit = sourceFiles_.find(name);
        if (sit != sourceFiles_.end()) {
            std::ifstream f(sit->second, std::ios::binary);
            data.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        return vfs_.emplace(name, std::move(data)).first->second;
    }

    bool init() {
        std::ifstream f(unpackedPath_, std::ios::binary);
        if (!f) { std::fprintf(stderr, "cannot open %s\n", unpackedPath_.c_str()); return false; }
        std::vector<uint8_t> img((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (img.size() < 0x23830) return false;
        // The VGA driver polls VGA input-status retrace bits via IN; Unicorn has
        // no real VGA port.  Bypass the two wait branches (pixel writes are
        // otherwise identical to the original BGI VGA256 driver).
        img[0x20a0c] = 0x90; img[0x20a0d] = 0x90;
        img[0x20a12] = 0x90; img[0x20a13] = 0x90;
        // 0x10490:0x4df is the blocking scenery/landmark key-wait routine
        // (it also drives PC-speaker music while waiting).  Replace it with
        // "int 0x60; retf 0xc"; our hook captures the screen, consumes the
        // next scripted key, writes it to the output arg, and returns.
        img[0x10490 + 0x4df] = 0xcd;
        img[0x10490 + 0x4e0] = 0x60;
        img[0x10490 + 0x4e1] = 0xca;
        img[0x10490 + 0x4e2] = 0x0c;
        img[0x10490 + 0x4e3] = 0x00;


        if (uc_open(UC_ARCH_X86, UC_MODE_16, &uc_) != UC_ERR_OK) return false;
        uc_mem_map(uc_, 0, 0x100000, UC_PROT_ALL);
        uc_mem_write(uc_, kImageLinear, img.data(), img.size());
        std::vector<uint8_t> psp(0x100, 0);
        uc_mem_write(uc_, kPspSegment * 16, psp.data(), psp.size());
        wr16(kPspSegment * 16 + 2, 0x9fff);

        setReg(UC_X86_REG_CS, kLoadSegment);
        setReg(UC_X86_REG_IP, 0x010a);
        setReg(UC_X86_REG_DS, kPspSegment);
        setReg(UC_X86_REG_ES, kPspSegment);
        setReg(UC_X86_REG_SS, 0x35fb);
        setReg(UC_X86_REG_SP, 0x9c40);
        setReg(UC_X86_REG_AX, 0x1000);

        uc_hook_add(uc_, &hookIntr_, UC_HOOK_INTR, (void*)intrCb, this, 1, 0);
        // Timer-tick loops in the original code read the 32-bit counter at
        // DS:0x153e/0x1540, normally updated by the INT 1Ch handler.  Advance it
        // once per loop iteration so timed waits finish deterministically.
        static const uint32_t kTimerLoops[] = {
            0x10490 + 0x41cd, // MECC logo 100-tick wait
            0x06060 + 0x17f6, // hunting frame timer
            0x07ce0 + 0x402b, // raft frame timer
        };
        for (uint32_t off : kTimerLoops)
            uc_hook_add(uc_, &hookTime_, UC_HOOK_CODE, (void*)timerCb, this,
                        (uint64_t)kImageLinear + off, (uint64_t)kImageLinear + off);
        uc_hook_add(uc_, &hookBiosTick_, UC_HOOK_CODE, (void*)biosTickCb, this,
                    (uint64_t)0x30520 + 0x71, (uint64_t)0x30520 + 0x71);
        return true;
    }

    void advanceTimer() {
        uint32_t v = rd32(kDsLinear + 0x153e);
        wr32(kDsLinear + 0x153e, v + 1);
    }

    std::map<std::pair<uint32_t,uint8_t>,uint64_t> intrCounts_;
    void onInterrupt(uc_engine* uc, uint32_t intno) {
        uint16_t ax = reg16(UC_X86_REG_AX);
        uint8_t ah = (uint8_t)(ax >> 8), al = (uint8_t)(ax & 0xff);
        intrCounts_[{(uint32_t)intno, ah}]++;
        uint16_t bx = reg16(UC_X86_REG_BX);
        uint16_t cx = reg16(UC_X86_REG_CX);
        uint16_t dx = reg16(UC_X86_REG_DX);
        switch (intno) {
        case 0x21: {
            if (ah == 0x35) {
                setCF(false); setReg(UC_X86_REG_BX, 0); setReg(UC_X86_REG_ES, 0);
            } else if (ah == 0x25) {
                setCF(false);
            } else if (ah == 0x30) {
                setCF(false); setReg(UC_X86_REG_AX, 3);
                setReg(UC_X86_REG_BX, 0); setReg(UC_X86_REG_CX, 0);
            } else if (ah == 0x2c) {
                setCF(false);
                // Runtime randomize() stores CX:DX into DS:13fa/13fc.
                // Preserve the harness seed on the first call, then echo the
                // current PRNG state so a later randomize cannot desync it.
                if (!timeSeeded_) {
                    setReg(UC_X86_REG_CX, (uint16_t)(seed_ & 0xffff));
                    setReg(UC_X86_REG_DX, (uint16_t)(seed_ >> 16));
                    timeSeeded_ = true;
                } else {
                    setReg(UC_X86_REG_CX, rd16(kDsLinear + 0x13fa));
                    setReg(UC_X86_REG_DX, rd16(kDsLinear + 0x13fc));
                }
            } else if (ah == 0x2a) {
                setCF(false); setReg(UC_X86_REG_CX, 1990); setReg(UC_X86_REG_DX, 0x0101);
            } else if (ah == 0x3d) {
                std::string name = cstr(reg16(UC_X86_REG_DS), dx);
                std::string low = lower(name);
                if (std::getenv("OT_DEBUG")) std::fprintf(stderr, "open %s\n", name.c_str());
                bool found = sourceFiles_.count(low) || vfs_.count(low);
                if (!found) {
                    setCF(true); setReg(UC_X86_REG_AX, 2);
                } else {
                    int h = nextHandle_++;
                    VirtualFile vf;
                    vf.data = vfsFile(name); // copy snapshot; sync on close
                    vf.pos = 0;
                    vf.writable = (al & 3) != 0;
                    handles_[h] = std::move(vf);
                    handleNames_[h] = low;
                    setCF(false); setReg(UC_X86_REG_AX, (uint16_t)h);
                }
            } else if (ah == 0x3c) {
                std::string name = cstr(reg16(UC_X86_REG_DS), dx);
                std::string low = lower(name);
                vfs_[low].clear();
                int h = nextHandle_++;
                VirtualFile vf; vf.writable = true;
                handles_[h] = std::move(vf);
                handleNames_[h] = low;
                setCF(false); setReg(UC_X86_REG_AX, (uint16_t)h);
            } else if (ah == 0x3e) {
                auto it = handles_.find(bx);
                if (it != handles_.end()) {
                    if (it->second.writable) vfs_[handleNames_[bx]] = it->second.data;
                    handles_.erase(it); handleNames_.erase(bx);
                }
                setCF(false);
            } else if (ah == 0x3f) {
                auto it = handles_.find(bx);
                if (it == handles_.end() || bx <= 2) {
                    setCF(it == handles_.end()); setReg(UC_X86_REG_AX, 0);
                } else {
                    VirtualFile& vf = it->second;
                    size_t n = std::min<size_t>(cx, vf.data.size() > vf.pos ? vf.data.size() - vf.pos : 0);
                    uint32_t dst = (uint32_t)reg16(UC_X86_REG_DS) * 16 + dx;
                    if (n) {
                        uc_mem_write(uc_, dst, vf.data.data() + vf.pos, n);
                        // Driver overlays (e.g. CGA.BGI after VGA256.BGI) are
                        // loaded into previously executed memory; flush stale
                        // translated blocks so the new code is decoded.
                        uc_ctl_remove_cache(uc_, dst, dst + (uint32_t)n);
                    }
                    vf.pos += n;
                    setCF(false); setReg(UC_X86_REG_AX, (uint16_t)n);
                }
            } else if (ah == 0x40) {
                auto it = handles_.find(bx);
                if (it == handles_.end() || bx <= 2) {
                    setCF(it == handles_.end()); setReg(UC_X86_REG_AX, cx);
                } else {
                    VirtualFile& vf = it->second;
                    size_t need = vf.pos + cx;
                    if (vf.data.size() < need) vf.data.resize(need);
                    std::vector<uint8_t> tmp(cx);
                    if (cx) uc_mem_read(uc_, (uint32_t)reg16(UC_X86_REG_DS) * 16 + dx,
                                        tmp.data(), cx);
                    if (cx) std::memcpy(vf.data.data() + vf.pos, tmp.data(), cx);
                    vf.pos += cx;
                    setCF(false); setReg(UC_X86_REG_AX, cx);
                }
            } else if (ah == 0x42) {
                auto it = handles_.find(bx);
                if (it == handles_.end()) {
                    setCF(true); setReg(UC_X86_REG_AX, 0);
                } else {
                    int64_t off = (int64_t)(((uint32_t)cx << 16) | dx);
                    if (off & 0x80000000LL) off -= 0x100000000LL;
                    int64_t pos = (int64_t)it->second.pos;
                    if (al == 0) pos = off;
                    else if (al == 1) pos += off;
                    else pos = (int64_t)it->second.data.size() + off;
                    if (pos < 0) pos = 0;
                    if (pos > (int64_t)it->second.data.size()) pos = (int64_t)it->second.data.size();
                    it->second.pos = (size_t)pos;
                    setCF(false);
                    setReg(UC_X86_REG_DX, (uint16_t)((uint64_t)pos >> 16));
                    setReg(UC_X86_REG_AX, (uint16_t)((uint64_t)pos & 0xffff));
                }
            } else if (ah == 0x43) {
                if (al == 0) { setReg(UC_X86_REG_CX, 0x20); setCF(false); }
                else setCF(false);
            } else if (ah == 0x41) {
                std::string name = lower(cstr(reg16(UC_X86_REG_DS), dx));
                vfs_.erase(name);
                setCF(false);
            } else if (ah == 0x48) {
                if (freeBlocks_.empty()) freeBlocks_[0xC800] = kAllocTop_ - 0xC800 + 1;
                if (bx == 0xffff) {
                    uint16_t maxFree = 0;
                    for (auto& kv : freeBlocks_) maxFree = std::max<uint16_t>(maxFree, kv.second);
                    setReg(UC_X86_REG_BX, maxFree);
                    setCF(true);
                } else {
                    bool ok = false;
                    for (auto it = freeBlocks_.begin(); it != freeBlocks_.end(); ++it) {
                        if (it->second >= bx) {
                            uint16_t seg = it->first;
                            uint16_t rem = (uint16_t)(it->second - bx);
                            freeBlocks_.erase(it);
                            if (rem) freeBlocks_[(uint16_t)(seg + bx)] = rem;
                            allocations_[seg] = bx;
                            setCF(false); setReg(UC_X86_REG_AX, seg);
                            ok = true;
                            break;
                        }
                    }
                    if (!ok) {
                        uint16_t maxFree = 0;
                        for (auto& kv : freeBlocks_) maxFree = std::max<uint16_t>(maxFree, kv.second);
                        setReg(UC_X86_REG_BX, maxFree);
                        setReg(UC_X86_REG_AX, 8);
                        setCF(true);
                    }
                }
            } else if (ah == 0x49) {
                uint16_t seg = reg16(UC_X86_REG_ES);
                auto it = allocations_.find(seg);
                if (it != allocations_.end()) {
                    freeBlocks_[seg] = it->second;
                    allocations_.erase(it);
                    // Coalesce adjacent free blocks.
                    auto cur = freeBlocks_.find(seg);
                    if (cur != freeBlocks_.begin()) {
                        auto prev = std::prev(cur);
                        if ((uint32_t)prev->first + prev->second == cur->first) {
                            prev->second = (uint16_t)(prev->second + cur->second);
                            freeBlocks_.erase(cur);
                            cur = prev;
                        }
                    }
                    auto next = std::next(cur);
                    if (next != freeBlocks_.end() &&
                        (uint32_t)cur->first + cur->second == next->first) {
                        cur->second = (uint16_t)(cur->second + next->second);
                        freeBlocks_.erase(next);
                    }
                    setCF(false);
                } else {
                    setCF(true);
                }
            } else if (ah == 0x4a) {
                setCF(false);
            } else if (ah == 0x44) {
                setCF(false); setReg(UC_X86_REG_AX, 0);
            } else if (ah == 0x33) {
                setCF(false); setReg(UC_X86_REG_DX, 0);
            } else if (ah == 0x19) {
                setReg(UC_X86_REG_AX, 2);
            } else if (ah == 0x4c || ah == 0x00) {
                if (std::getenv("OT_DEBUG")) std::fprintf(stderr, "int21 exit ah=%02x\n", ah);
                done_ = true; uc_emu_stop(uc_);
            } else {
                setCF(false);
            }
            break;
        }
        case 0x10: {
            if (ah == 0x0f) {
                if (std::getenv("OT_DEBUG")) std::fprintf(stderr, "int10 mode=%02x\n", videoMode_);
                setReg(UC_X86_REG_AX, ((uint32_t)0x28 << 8) | videoMode_);
                setReg(UC_X86_REG_BX, 0);
            } else if (ah == 0x00) {
                if (std::getenv("OT_DEBUG")) std::fprintf(stderr, "setmode=%02x\n", al & 0x7f);
                videoMode_ = al & 0x7f;
            } else if (ah == 0x1a) {
                setReg(UC_X86_REG_AX, 0x1a1a);
                setReg(UC_X86_REG_BX, 0x0008);
            }
            break;
        }
        case 0x16: {
            if (std::getenv("OT_DEBUG")) {
                uint16_t ss = reg16(UC_X86_REG_SS), sp = reg16(UC_X86_REG_SP);
                uint32_t sb = (uint32_t)ss * 16 + sp;
                std::fprintf(stderr, "int16 ah=%02x at %04x:%04x stk=%04x:%04x %04x %04x %04x %04x %04x %04x\n", ah,
                    reg16(UC_X86_REG_CS), reg16(UC_X86_REG_IP),
                    rd16(sb + 2), rd16(sb),
                    rd16(sb + 4), rd16(sb + 6), rd16(sb + 8), rd16(sb + 10), rd16(sb + 12), rd16(sb + 14));
            }
            if ((ah == 0x01 || ah == 0x11) && pollCount_++ < 100) {
                // MECC startup logo: 100 timer-tick iterations that poll kbhit
                // but should not consume a scripted key.
                setReg(UC_X86_REG_AX, 0);
                setZF(true);
                break;
            }
            if (ah == 0x01 || ah == 0x11) {
                // Nonblocking kbhit polls (travel animation, etc.) must not
                // consume keys intended for the next blocking prompt.  Only
                // when the script is exhausted does a repeated idle poll act
                // as the final captured wait frame.
                if (keyIndex_ >= keys_.size() && ++noKeyPolls_ >= 1) {
                    // fall through to capture final frame and stop
                } else {
                    setReg(UC_X86_REG_AX, 0);
                    setZF(true);
                    break;
                }
            }
            if (ah == 0x00 || ah == 0x10 || ah == 0x01 || ah == 0x11) {
                if (std::getenv("OT_DEBUG")) {
                    uint32_t sd = (uint32_t)rd16(kDsLinear + 0x13fa) | ((uint32_t)rd16(kDsLinear + 0x13fc) << 16);
                    std::fprintf(stderr, "keywait frame=%zu keyidx=%zu mode=%d seed=%08x g1740=%u g15ea=%u\n",
                        frames_.size()+1, keyIndex_, videoMode_, sd,
                        rd16(kDsLinear + 0x1740), rd16(kDsLinear + 0x15ea));
                }
                std::vector<uint8_t> frame;
                captureFramebuffer(frame);
                frames_.push_back(std::move(frame));
                if (!seedApplied_) {
                    wr16(kDsLinear + 0x13fa, (uint16_t)(seed_ & 0xffff));
                    wr16(kDsLinear + 0x13fc, (uint16_t)(seed_ >> 16));
                    seedApplied_ = true;
                }
                if (keyIndex_ >= keys_.size()) {
                    exhausted_ = true; done_ = true;
                    uc_emu_stop(uc_);
                    break;
                }
                int k = keys_[keyIndex_++];
                noKeyPolls_ = 0;
                uint16_t code = 0;
                if (k >= 0x100) {
                    // Extended-key encoding: 0x100+scan code.
                    uint8_t scan = (uint8_t)(k - 0x100);
                    code = (uint16_t)(scan << 8);
                } else {
                    code = (uint16_t)(k & 0xff);
                }
                setReg(UC_X86_REG_AX, code);
                if (ah == 0x01 || ah == 0x11) setZF(false);
            } else if (ah == 0x02) {
                setReg(UC_X86_REG_AX, 0);
            }
            break;
        }
        case 0x60: {
            std::vector<uint8_t> frame;
            captureFramebuffer(frame);
            frames_.push_back(std::move(frame));
            if (!seedApplied_) {
                wr16(kDsLinear + 0x13fa, (uint16_t)(seed_ & 0xffff));
                wr16(kDsLinear + 0x13fc, (uint16_t)(seed_ >> 16));
                seedApplied_ = true;
            }
            if (keyIndex_ >= keys_.size()) {
                exhausted_ = true; done_ = true; uc_emu_stop(uc_);
                break;
            }
            int k = keys_[keyIndex_++];
            uint16_t code = k >= 0x100 ? (uint16_t)((k - 0x100) << 8) : (uint16_t)(k & 0xff);
            // Unicorn's INT hook sees SP at the lcall return frame:
            // [sp]=retIP,[sp+2]=retCS,[sp+4]=arg1 offset,[sp+6]=arg1 seg.
            uint16_t sp = reg16(UC_X86_REG_SP);
            uint32_t sb = (uint32_t)reg16(UC_X86_REG_SS) * 16 + sp;
            uint16_t argOff = rd16(sb + 4);
            uint16_t argSeg = rd16(sb + 6);
            if (argSeg) wr8((uint32_t)argSeg * 16 + argOff, (uint8_t)(code & 0xff));
            setReg(UC_X86_REG_AX, code);
            break;
        }
        case 0x67:
        case 0x23:
        default:
            break;
        }
    }

    std::string sourceDir_;
    std::string unpackedPath_;
    uint32_t seed_ = 0;
    std::vector<int> keys_;
    size_t keyIndex_ = 0;
    bool seedApplied_ = false;
    bool timeSeeded_ = false;
    bool exhausted_ = false;
    bool done_ = false;
    unsigned pollCount_ = 0;
    unsigned noKeyPolls_ = 0;
    uint8_t videoMode_ = 3;
    static constexpr uint16_t kAllocTop_ = 0xFFFF;
    std::map<uint16_t, uint16_t> freeBlocks_;
    std::map<uint16_t, uint16_t> allocations_;
    uc_engine* uc_ = nullptr;
    uc_hook hookIntr_ = 0, hookTime_ = 0, hookBiosTick_ = 0;
    std::map<std::string, std::string> sourceFiles_;
    std::unordered_map<std::string, std::vector<uint8_t>> vfs_;
    std::unordered_map<int, VirtualFile> handles_;
    std::unordered_map<int, std::string> handleNames_;
    int nextHandle_ = 5;
    std::vector<std::vector<uint8_t>> frames_;
};

struct HostPalette {
    uint8_t rgb[256][3]{};
};

static bool loadPalette(const std::string& sourceDir, HostPalette& p) {
    std::ifstream f(sourceDir + "/PAL.256", std::ios::binary);
    if (!f) return false;
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (b.size() < 768) return false;
    std::memcpy(p.rgb, b.data() + b.size() - 768, 768);
    return true;
}

struct Scenario {
    std::string name;
    uint32_t seed;
    std::vector<int> keys;
    std::vector<uint8_t> gamesRec;
};

static std::vector<int> charKeys(const std::string& s) {
    std::vector<int> k;
    for (unsigned char c : s) k.push_back((int)c);
    return k;
}

// Scripted key sequence for a complete banker setup through the initial
// Independence scene, ending at the first travel menu.
static std::vector<int> bankerSetupKeys() {
    std::vector<int> keys;
    auto addStr = [&](const std::string& t) { for (unsigned char c : t) keys.push_back((int)c); };
    auto add = [&](const std::string& t) { for (unsigned char c : t) keys.push_back((int)c); };
    auto enter = [&]() { keys.push_back(kKeyEnter); };
    auto space = [&]() { keys.push_back(kKeySpace); };
    add("1"); enter(); add("1"); enter();
    addStr("Zeke"); enter(); addStr("Anna"); enter(); addStr("Mary"); enter();
    addStr("Joey"); enter(); addStr("Beth"); enter();
    add("Y"); enter(); add("1"); enter();
    for (int i = 0; i < 4; ++i) space();
    add("1"); enter(); add("3"); enter();
    add("2"); enter(); addStr("500"); enter();
    add("3"); enter(); add("5"); enter();
    add("4"); enter(); add("5"); enter();
    add("5"); enter(); add("1"); enter();
    add("1"); enter(); add("1"); enter();
    space(); space(); space();
    return keys;
}

static bool compareFrames(const std::string& name, uint32_t seed, const HostPalette& pal,
                          const std::vector<std::vector<uint8_t>>& orig,
                          const std::vector<std::vector<uint8_t>>& rec) {
    size_t n = std::max(orig.size(), rec.size());
    bool ok = orig.size() == rec.size();
    if (orig.size() != rec.size()) {
        std::fprintf(stderr, "[%s] frame count mismatch: original=%zu reconstruction=%zu\n",
                     name.c_str(), orig.size(), rec.size());
    }
    size_t totalDiffPixels = 0;
    for (size_t fi = 0; fi < n; ++fi) {
        if (fi >= orig.size()) {
            std::fprintf(stderr, "[%s] frame %zu missing in original\n", name.c_str(), fi);
            ok = false; continue;
        }
        if (fi >= rec.size()) {
            std::fprintf(stderr, "[%s] frame %zu missing in reconstruction\n", name.c_str(), fi);
            ok = false; continue;
        }
        if (orig[fi].size() != rec[fi].size()) {
            std::fprintf(stderr, "[%s] frame %zu size mismatch: original=%zu reconstruction=%zu\n",
                         name.c_str(), fi, orig[fi].size(), rec[fi].size());
            ok = false; continue;
        }
        int fw = orig[fi].size() == (size_t)640 * 200 ? 640 : kScrW;
        int fh = orig[fi].size() == (size_t)640 * 200 ? 200 : kScrH;
        if (orig[fi].size() != (size_t)fw * fh) { ok = false; continue; }
        size_t diff = 0;
        int fx = -1, fy = -1, oc = 0, rc = 0;
        for (int y = 0; y < fh; ++y) {
            for (int x = 0; x < fw; ++x) {
                size_t idx = (size_t)y * fw + x;
                uint8_t a = orig[fi][idx], b = rec[fi][idx];
                if (std::memcmp(pal.rgb[a], pal.rgb[b], 3) != 0) {
                    if (diff == 0) { fx = x; fy = y; oc = a; rc = b; }
                    ++diff;
                }
            }
        }
        totalDiffPixels += diff;
        if (std::getenv("OT_DUMP_ALL")) {
            char p1[512], p2[512];
            std::snprintf(p1, sizeof(p1), "%s/%s_f%zu_orig.fb", std::getenv("OT_DUMP_ALL"), name.c_str(), fi);
            std::ofstream f1(p1, std::ios::binary); f1.write((const char*)orig[fi].data(), orig[fi].size());
            std::snprintf(p2, sizeof(p2), "%s/%s_f%zu_rec.fb", std::getenv("OT_DUMP_ALL"), name.c_str(), fi);
            std::ofstream f2(p2, std::ios::binary); f2.write((const char*)rec[fi].data(), rec[fi].size());
        }
        if (diff) {
            ok = false;
            std::fprintf(stderr,
                "[%s] frame %zu: %zu differing pixels; first at (%d,%d) orig idx=%d rgb=%d,%d,%d rec idx=%d rgb=%d,%d,%d\n",
                name.c_str(), fi, diff, fx, fy, oc, pal.rgb[oc][0], pal.rgb[oc][1], pal.rgb[oc][2],
                rc, pal.rgb[rc][0], pal.rgb[rc][1], pal.rgb[rc][2]);
            if (const char* dumpDir = std::getenv("OT_PLAY_DUMP")) {
                char path[512];
                std::snprintf(path, sizeof(path), "%s/%s_f%zu_orig.fb", dumpDir, name.c_str(), fi);
                std::ofstream f1(path, std::ios::binary);
                f1.write((const char*)orig[fi].data(), orig[fi].size());
                std::snprintf(path, sizeof(path), "%s/%s_f%zu_rec.fb", dumpDir, name.c_str(), fi);
                std::ofstream f2(path, std::ios::binary);
                f2.write((const char*)rec[fi].data(), rec[fi].size());
            }
        }
    }
    if (ok) {
        std::printf("[%s] PASS: %zu frames pixel-perfect (seed 0x%08x)\n",
                    name.c_str(), orig.size(), seed);
    } else {
        std::printf("[%s] FAIL: %zu/%zu frames, %zu differing pixels total\n",
                    name.c_str(), orig.size(), rec.size(), totalDiffPixels);
    }
    return ok;
}

int main(int argc, char** argv) {
    std::string sourceDir = argc >= 2 ? argv[1] : "original";
    std::string unpacked = argc >= 3 ? argv[2] : "re/oregon_unpacked.bin";
    HostPalette pal;
    if (!loadPalette(sourceDir, pal)) {
        std::fprintf(stderr, "cannot load PAL.256\n");
        return 2;
    }

    std::vector<Scenario> scenarios;
    // Main menu + "Learn about the trail" page sequence and sound toggle.
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        add(charKeys("2")); keys.push_back(kKeyEnter);
        for (int i = 0; i < 8; ++i) keys.push_back(kKeySpace);
        add(charKeys("4")); keys.push_back(kKeyEnter);
        keys.push_back(kKeySpace);
        add(charKeys("6")); keys.push_back(kKeyEnter);
        scenarios.push_back({"main_menu_learn_sound", 0x12345678u, keys});
    }
    // The Oregon Top Ten from main menu.
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        add(charKeys("3")); keys.push_back(kKeyEnter);
        keys.push_back(kKeySpace);
        add(charKeys("6")); keys.push_back(kKeyEnter);
        scenarios.push_back({"top_ten_screen", 0x12345678u, keys});
    }

    // Management options: current/original Top Ten, joystick toggle, return.
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("1")); enter(); keys.push_back(kKeySpace);
        add(charKeys("2")); enter(); keys.push_back(kKeySpace);
        add(charKeys("6")); enter(); keys.push_back(kKeySpace);
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"management_options", 0x12345678u, keys});
    }

    // New game setup: banker, names, confirmation, month, Matt's store.
    {
        std::vector<int> keys;
        auto addStr = [&](const std::string& t) { for (unsigned char c : t) keys.push_back((int)c); };
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        auto space = [&]() { keys.push_back(kKeySpace); };
        add(charKeys("1")); enter();              // travel the trail
        add(charKeys("1")); enter();              // banker
        addStr("Zeke"); enter();
        addStr("Anna"); enter();
        addStr("Mary"); enter();
        addStr("Joey"); enter();
        addStr("Beth"); enter();
        add(charKeys("Y")); enter();              // names correct
        add(charKeys("1")); enter();              // March
        for (int i = 0; i < 4; ++i) space();      // store intro
        add(charKeys("1")); enter(); add(charKeys("3")); enter();          // 3 yoke oxen
        add(charKeys("2")); enter(); addStr("500"); enter();               // 500 lb food
        add(charKeys("3")); enter(); add(charKeys("5")); enter();          // 5 sets clothes
        add(charKeys("4")); enter(); add(charKeys("5")); enter();          // 5 boxes ammo
        add(charKeys("5")); enter();
        add(charKeys("1")); enter();
        add(charKeys("1")); enter();
        add(charKeys("1")); enter();              // one of each spare part
        space();                                  // leave store
        space();                                  // final message
        space();                                  // Independence scene
        scenarios.push_back({"new_game_banker_setup", 0x12345678u, keys});
    }

    // Initial travel menu options (each scenario returns to/sits at a menu).
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("2")) keys.push_back(c);
        keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_supplies", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("4")) keys.push_back(c);
        keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_pace", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("5")) keys.push_back(c);
        keys.push_back(kKeyEnter);
        keys.push_back('2'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_rations", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("6")) keys.push_back(c);
        keys.push_back(kKeyEnter);
        keys.push_back('0'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_rest", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("9")) keys.push_back(c);
        keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_store", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        for (unsigned char c : std::string("9")) keys.push_back(c);
        keys.push_back(kKeyEnter);
        keys.push_back('8'); keys.push_back(kKeyEnter);
        keys.push_back('2'); keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_store_leave_supplies", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('9'); keys.push_back(kKeyEnter);
        keys.push_back('7'); keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back('0'); keys.push_back(kKeyEnter);
        keys.push_back('8'); keys.push_back(kKeyEnter);
        keys.push_back('2'); keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_store_buy_food", 0x12345678u, keys});
    }

    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('3'); keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_map", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('8'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_talk", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('1'); keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_first_day", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('7'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_trade", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('7'); keys.push_back(kKeyEnter);
        keys.push_back('N'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_trade_no", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('7'); keys.push_back(kKeyEnter);
        keys.push_back('Y'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_trade_yes", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('7'); keys.push_back(kKeyEnter);
        keys.push_back('Y'); keys.push_back(kKeyEnter);
        keys.push_back('2'); keys.push_back(kKeyEnter); keys.push_back(kKeySpace);
        scenarios.push_back({"travel_trade_yes_supplies", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('6'); keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_rest_one_day", 0x12345678u, keys});
    }
    {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('6'); keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back(kKeyEnter);
        scenarios.push_back({"travel_rest_one_status", 0x12345678u, keys});
    }
    for (char days : {'3', '7', '9'}) {
        std::vector<int> keys = bankerSetupKeys();
        keys.push_back('6'); keys.push_back(kKeyEnter);
        keys.push_back(days); keys.push_back(kKeyEnter);
        keys.push_back('1'); keys.push_back(kKeyEnter);
        std::string nm = std::string("travel_rest_") + days + "_status";
        scenarios.push_back({nm, 0x12345678u, keys});
    }

    // Continue-saved-game scenario at Independence (validates save load flow).
    {
        Game g;
        g.newGame();
        g.setOccupation(Occupation::Banker);
        g.initParty({"Zeke", "Anna", "Mary", "Joey", "Beth"});
        g.month = 2; g.day = 1; g.year = 1848;
        g.oxen = 6; g.food = 500; g.clothing = 5; g.bullets = 100;
        g.wheels = 1; g.axles = 1; g.tongues = 1; g.cashCents = 129000;
        g.pace = 0; g.rations = 0; g.weather = 1;
        g.currentLandmark = 0; g.nextLandmark = 1; g.distanceRemaining = 102;
        g.totalMiles = 0; g.milesTraveled = 0;
        std::vector<uint8_t> gr(40 * 143, 0);
        g.encodeSaveRecord(gr.data());
        std::vector<int> keys;
        keys.push_back('1'); keys.push_back(kKeyEnter);
        keys.push_back('Y'); keys.push_back(kKeyEnter);
        keys.push_back(kKeySpace);
        scenarios.push_back({"continue_independence", 0x12345678u, keys, gr});
    }
    // Continue-saved-game scenarios at selected landmarks.
    auto makeSave = [](int cur, int next, int dist) {
        Game g;
        g.newGame();
        g.setOccupation(Occupation::Banker);
        g.initParty({"Zeke", "Anna", "Mary", "Joey", "Beth"});
        g.month = 2; g.day = 5; g.year = 1848;
        g.oxen = 6; g.food = 500; g.clothing = 5; g.bullets = 100;
        g.wheels = 1; g.axles = 1; g.tongues = 1; g.cashCents = 129000;
        g.pace = 0; g.rations = 0; g.weather = 1;
        g.currentLandmark = cur; g.nextLandmark = next; g.distanceRemaining = dist;
        g.totalMiles = 304; g.milesTraveled = 0;
        std::vector<uint8_t> gr(40 * 143, 0);
        g.encodeSaveRecord(gr.data());
        return gr;
    };
    for (int lm = 1; lm <= 16; ++lm) {
        auto gr = makeSave(lm, kLandmarks[lm].next, kLandmarks[lm].distance);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
        char nm[64];
        std::snprintf(nm, sizeof(nm), "continue_lm_%02d", lm);
        scenarios.push_back({nm, 0x12345678u, keys, gr});
    }
    for (int lm : {1, 2, 7, 9, 12, 16}) {
        auto gr = makeSave(lm, kLandmarks[lm].next, kLandmarks[lm].distance);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter};
        char nm[64];
        std::snprintf(nm, sizeof(nm), "continue_lm_%02d_go", lm);
        scenarios.push_back({nm, 0x12345678u, keys, gr});
        if (lm == 2 || lm == 9 || lm == 12) {
            auto k2 = keys; k2.push_back(kKeySpace);
            std::snprintf(nm, sizeof(nm), "continue_lm_%02d_rivermenu", lm);
            scenarios.push_back({nm, 0x12345678u, k2, gr});
            for (int opt : {1, 2, 3}) {
                auto k3 = k2; k3.push_back((char)('0' + opt)); k3.push_back(kKeyEnter);
                std::snprintf(nm, sizeof(nm), "continue_lm_%02d_river_opt%d", lm, opt);
                scenarios.push_back({nm, 0x12345678u, k3, gr});
                if (lm == 12 && opt == 3) {
                    auto k4 = k3; k4.push_back('N'); k4.push_back(kKeyEnter);
                    scenarios.push_back({"continue_lm_12_guide_no", 0x12345678u, k4, gr});
                    auto k5 = k3; k5.push_back('Y'); k5.push_back(kKeyEnter);
                    scenarios.push_back({"continue_lm_12_guide_yes", 0x12345678u, k5, gr});
                    k5.push_back(kKeySpace);
                    scenarios.push_back({"continue_lm_12_guide_accept", 0x12345678u, k5, gr});
                }
            }
        }
    }
    {
        auto gr = makeSave(1, kLandmarks[1].next, kLandmarks[1].distance);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace};
        scenarios.push_back({"continue_lm_01_rivermenu", 0x12345678u, keys, gr});
        for (auto pr : std::vector<std::pair<const char*, int>>{
                 {"ferry", '3'}, {"caulk", '2'}, {"ford", '1'},
                 {"wait", '4'}, {"info", '5'}}) {
            auto k2 = keys;
            k2.push_back(pr.second); k2.push_back(kKeyEnter);
            std::string nm = std::string("continue_lm_01_river_") + pr.first;
            scenarios.push_back({nm, 0x12345678u, k2, gr});
        }
        {
            auto k2 = keys; k2.push_back('3'); k2.push_back(kKeyEnter);
            k2.push_back('N'); k2.push_back(kKeyEnter);
            scenarios.push_back({"continue_lm_01_ferry_no", 0x12345678u, k2, gr});
            auto k3 = k2; k3.push_back('Y'); k3.push_back(kKeyEnter);
            scenarios.push_back({"continue_lm_01_ferry_yes", 0x12345678u, k3, gr});
            auto k4 = keys; k4.push_back('3'); k4.push_back(kKeyEnter);
            k4.push_back('Y'); k4.push_back(kKeyEnter);
            scenarios.push_back({"continue_lm_01_ferry_accept", 0x12345678u, k4, gr});
        }
    }
    // Branch choice popups at South Pass (7) and Blue Mountains (14).
    for (int lm : {7, 14}) {
        auto gr = makeSave(lm, kLandmarks[lm].next, kLandmarks[lm].distance);
        std::vector<int> base = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter};
        for (int ch = 1; ch <= 2; ++ch) {
            auto k = base; k.push_back((char)('0' + ch)); k.push_back(kKeyEnter);
            char nm[64]; std::snprintf(nm, sizeof(nm), "branch_lm%02d_choice%d", lm, ch);
            scenarios.push_back({nm, 0x12345678u, k, gr});
            k.push_back(kKeySpace);
            std::snprintf(nm, sizeof(nm), "branch_lm%02d_choice%d_motion", lm, ch);
            scenarios.push_back({nm, 0x12345678u, k, gr});
        }
        {
            auto k = base; k.push_back('3'); k.push_back(kKeyEnter);
            char nm[64]; std::snprintf(nm, sizeof(nm), "branch_lm%02d_map", lm);
            scenarios.push_back({nm, 0x12345678u, k, gr});
        }
    }
    // Dalles choices (16): Barlow prompt, no/yes, insufficient cash, float.
    {
        auto gr = makeSave(16, 17, kLandmarks[16].distance);
        std::vector<int> base = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter};
        {
            auto k = base; k.push_back('2'); k.push_back(kKeyEnter);
            scenarios.push_back({"dalles_barlow_prompt", 0x12345678u, k, gr});
            auto k2 = k; k2.push_back('N'); k2.push_back(kKeyEnter);
            scenarios.push_back({"dalles_barlow_no", 0x12345678u, k2, gr});
            auto k3 = k; k3.push_back('Y'); k3.push_back(kKeyEnter);
            scenarios.push_back({"dalles_barlow_yes", 0x12345678u, k3, gr});
        }
        {
            auto k = base; k.push_back('1'); k.push_back(kKeyEnter);
            scenarios.push_back({"dalles_float", 0x12345678u, k, gr});
        }
        {
            auto k = base; k.push_back('2'); k.push_back(kKeyEnter);
            k.push_back('Y'); k.push_back(kKeyEnter);
            k.push_back(kKeySpace);
            scenarios.push_back({"dalles_barlow_motion", 0x12345678u, k, gr});
            k.push_back(kKeySpace);
            scenarios.push_back({"dalles_barlow_after", 0x12345678u, k, gr});
        }
    }

    {
        auto gr = makeSave(17, 17, 0);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
        scenarios.push_back({"victory_from_save_lm17", 0x12345678u, keys, gr});
    }
    // Shallow Kansas River (weather Real48 = 0 => depth 1.0) branches.
    {
        auto gr = makeSave(1, kLandmarks[1].next, kLandmarks[1].distance);
        real48ToBytes(Real48::fromInt(0), &gr[0x64]);
        real48ToBytes(Real48::fromInt(0), &gr[0x6a]);
        std::vector<int> base = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace};
        for (auto pr : std::vector<std::pair<const char*, int>>{
                 {"ford", '1'}, {"caulk", '2'}, {"ferry", '3'}}) {
            auto k = base; k.push_back(pr.second); k.push_back(kKeyEnter);
            scenarios.push_back({std::string("shallow_kansas_") + pr.first,
                                 0x12345678u, k, gr});
        }
    }
    // Ferry with no cash: insufficient-money message.
    {
        auto gr = makeSave(1, kLandmarks[1].next, kLandmarks[1].distance);
        real48ToBytes(Real48::fromInt(0), &gr[0x4a]);
        std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                              '1', kKeyEnter, kKeySpace,
                              '3', kKeyEnter, 'Y', kKeyEnter};
        scenarios.push_back({"ferry_no_cash", 0x12345678u, k, gr});
    }
    // Guide with no clothing: insufficient-clothing message.
    {
        auto gr = makeSave(12, kLandmarks[12].next, kLandmarks[12].distance);
        gr[0x44] = 0;
        std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                              '1', kKeyEnter, kKeySpace, '3', kKeyEnter};
        scenarios.push_back({"guide_no_clothing", 0x12345678u, k, gr});
    }
    // Map screen with visited history and partial leg progress.
    {
        auto gr = makeSave(1, 2, 83);
        gr[0x70] = 0; gr[0x71] = 1; gr[0x72] = 0; gr[0x82] = 2;
        gr[0x85] = 0; gr[0x86] = 0;
        gr[0x87] = 83; gr[0x88] = 2;
        std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                              '3', kKeyEnter};
        scenarios.push_back({"map_history_route", 0x12345678u, k, gr});
        gr[0x70] = 0; gr[0x71] = 0; gr[0x72] = 0; gr[0x82] = 0;
        gr[0x85] = 0; gr[0x86] = 0; gr[0x87] = 83; gr[0x88] = 2;
        scenarios.push_back({"map_blank_route", 0x12345678u, k, gr});
    }

    bool ok = true;
    for (const auto& sc : scenarios) {
        if (const char* want = std::getenv("OT_SCENARIO")) if (sc.name != want) continue;
        std::fprintf(stderr, "SCENARIO %s\n", sc.name.c_str());
        std::string workDir = "/tmp/ot_play_" + sc.name;
        std::error_code ec;
        fs::remove_all(workDir, ec);
        fs::create_directories(workDir, ec);
        if (!sc.gamesRec.empty()) {
            std::ofstream gf(workDir + "/GAMES.REC", std::ios::binary);
            gf.write((const char*)sc.gamesRec.data(), sc.gamesRec.size());
        }
        OriginalEmulator emu(sourceDir, unpacked, sc.seed, sc.keys);
        if (!sc.gamesRec.empty()) emu.addVirtualFile("GAMES.REC", sc.gamesRec);
        auto origFrames = emu.run();
        auto recFrames = runReconstructionReplay(sc.keys, sc.seed, workDir);
        char label[256];
        std::snprintf(label, sizeof(label), "%s", sc.name.c_str());
        if (!compareFrames(label, sc.seed, pal, origFrames, recFrames)) ok = false;
    }
    if (!ok) {
        std::fprintf(stderr, "playthrough validation found pixel differences\n");
        return 1;
    }
    std::printf("all playthroughs pixel-perfect\n");
    return 0;
}
