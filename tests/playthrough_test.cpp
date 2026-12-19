// Full-game Unicorn playthrough validation harness.
//
// Runs the original 16-bit OREGON.EXE image inside Unicorn with scripted
// keyboard input and a deterministic PRNG seed, capturing the VGA framebuffer
// at every blocking key wait.  Runs the reconstructing SDL app headlessly with
// the identical key script and seed, capturing the same framebuffer states, and
// compares every screen pixel-by-pixel through PAL.256.
//
// Environment controls:
//   OT_SCENARIO=name[,prefix*...]  run only matching scenarios
//   OT_LIST_SCENARIOS=1           list scenario names and exit
//   OT_JOBS=N                     parallel worker processes (default <=8)
#include <unicorn/unicorn.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>
#include <thread>
#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif
#include "app_runner.h"
#include "game.h"
#include "game_data.h"
#include "render.h"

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

// Memory layout parameters for the emulated executable.  The default matches
// the original unpacked image loaded at 0x1010; oregon2() matches the MZ
// executable produced by the reconstructed Pascal build.
struct EmuLayout {
    bool mz = false;
    uint32_t loadSeg = kLoadSegment;
    uint32_t dsSeg = kDsSegment;
    uint32_t randSeedOff = 0x13fa;
    uint32_t timerOff = 0x153e;
    uint32_t uuiBase = 0x10490;
    uint32_t uhuntBase = 0x06060;
    uint32_t uarrivalBase = 0x07ce0;
    uint32_t crtBase = 0x20420;
    uint32_t entryIp = 0x10a;
    uint32_t keyWaitOff = 0x4df;
    uint32_t logoLoopOff = 0x41cd;
    uint32_t huntLoopOff = 0x17f6;
    uint32_t raftLoopOff = 0x402b;
    uint32_t raftFrameOff = 0x3e82;
    uint32_t raftStopOff = 0x4316;

    static EmuLayout oregon2() {
        EmuLayout l;
        l.mz = true;
        l.dsSeg = 0x32a6;
        l.randSeedOff = 0x3776;
        l.timerOff = 0x7b6c;
        l.uuiBase = 0x10900;
        l.uhuntBase = 0x06060;
        l.uarrivalBase = 0x07ce0;
        l.crtBase = 0x20460;
        l.entryIp = 0x10a;
        l.keyWaitOff = 0x4df;
        l.logoLoopOff = 0x41cd;
        l.huntLoopOff = 0x17f6;
        l.raftLoopOff = 0x402b;
        l.raftFrameOff = 0x3e82;
        l.raftStopOff = 0x4316;
        return l;
    }
};

struct VirtualFile {
    std::vector<uint8_t> data;
    size_t pos = 0;
    bool writable = false;
};

class OriginalEmulator {
public:
    OriginalEmulator(const std::string& sourceDir, const std::string& unpackedPath,
                     uint32_t seed, std::vector<int> keys,
                     EmuLayout layout = EmuLayout())
        : sourceDir_(sourceDir), unpackedPath_(unpackedPath),
          seed_(seed), keys_(std::move(keys)), layout_(layout) {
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
        uc_err err = uc_emu_start(uc_, layout_.loadSeg * 16 + layout_.entryIp, 0, 0, maxIns);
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
    void setRaftScript(const std::map<int, int>& keys, const std::set<int>& captures,
                       bool stopAtRaftEnd = false) {
        raftKeys_ = keys;
        raftCaptures_ = captures;
        raftStopAtEnd_ = stopAtRaftEnd;
    }
    void setCaptureRiverDelays(bool on) { captureRiverDelays_ = on; }
    void setCaptureTrailDelays(bool on) { captureTrailDelays_ = on; }
    const std::vector<std::vector<uint8_t>>& riverFrames() const { return riverFrames_; }
    bool exhausted() const { return exhausted_; }
    bool reachedEnd() const { return done_ && !exhausted_; }
    const std::vector<int>& delayTrace() const { return delays_; }
    const std::vector<std::vector<uint8_t>>& trailFrames() const { return trailFrames_; }

private:
    static void delayCb(uc_engine* uc, uint64_t addr, uint32_t size, void* user) {
        (void)uc; (void)addr; (void)size;
        OriginalEmulator* self = static_cast<OriginalEmulator*>(user);
        uint16_t ss = self->reg16(UC_X86_REG_SS), sp = self->reg16(UC_X86_REG_SP);
        uint16_t ms = self->rd16((uint32_t)ss * 16 + sp + 4);
        uint16_t retCs = self->rd16((uint32_t)ss * 16 + sp + 2);
        // Record only delays initiated directly by the travel module
        // (day-loop/animation/status/event pacing), excluding sound/menu
        // pacing loops in other modules.
        if (retCs == 0x1042) {
            self->delays_.push_back((int)ms);
            if (self->captureTrailDelays_) {
                std::vector<uint8_t> frame;
                self->captureFramebuffer(frame);
                self->trailFrames_.push_back(std::move(frame));
            }
        }
        // River-crossing animation delay calls come from module 0x04420
        // (runtime CS 0x1452); each entry captures the framebuffer before
        // the delay so intermediate animation frames can be compared.
        if (self->captureRiverDelays_ && retCs == 0x1452) {
            std::vector<uint8_t> frame;
            self->captureFramebuffer(frame);
            self->riverFrames_.push_back(std::move(frame));
        }
    }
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
    static void raftStopCb(uc_engine* uc, uint64_t addr, uint32_t size, void* user) {
        (void)addr; (void)size;
        OriginalEmulator* self = static_cast<OriginalEmulator*>(user);
        if (self->raftStopAtEnd_) {
            self->done_ = true;
            self->exhausted_ = true;
            uc_emu_stop(uc);
        }
    }
    static void raftFrameCb(uc_engine* uc, uint64_t addr, uint32_t size, void* user) {
        (void)uc; (void)addr; (void)size;
        OriginalEmulator* self = static_cast<OriginalEmulator*>(user);
        uint16_t ss = self->reg16(UC_X86_REG_SS), bp = self->reg16(UC_X86_REG_BP);
        uint16_t P = self->rd16((uint32_t)ss * 16 + bp + 4);
        int f4 = (int)self->rd16((uint32_t)ss * 16 + (uint16_t)(P - 0xf4));
        self->raftFrame_ = f4;
        self->raftKeyOffered_ = false;
        self->raftKeyUsed_ = false;
        auto kit = self->raftKeys_.find(f4);
        if (kit != self->raftKeys_.end()) {
            self->raftKeyPending_ = true;
            self->raftKeyCode_ = kit->second;
        } else {
            self->raftKeyPending_ = false;
        }
        if (self->raftCaptures_.count(f4)) {
            std::vector<uint8_t> frame;
            self->captureFramebuffer(frame);
            self->frames_.push_back(std::move(frame));
        }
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
        uint16_t initSs = 0x35fb, initSp = 0x9c40;
        if (layout_.mz) {
            if (img.size() < 32) return false;
            auto rd16f = [&](size_t o) -> uint16_t { return (uint16_t)(img[o] | (img[o + 1] << 8)); };
            if (rd16f(0) != 0x5a4d) return false;
            uint16_t relocCount = rd16f(6);
            uint16_t hdrParas = rd16f(8);
            uint16_t eSs = rd16f(14);
            uint16_t eSp = rd16f(16);
            uint16_t eIp = rd16f(20);
            uint16_t relocOff = rd16f(24);
            size_t hdrBytes = (size_t)hdrParas * 16;
            if (hdrBytes > img.size()) return false;
            std::vector<uint8_t> loaded(img.begin() + hdrBytes, img.end());
            for (uint16_t i = 0; i < relocCount; ++i) {
                size_t p = (size_t)relocOff + i * 4;
                if (p + 4 > img.size()) return false;
                uint16_t ro = rd16f(p), rs = rd16f(p + 2);
                size_t t = (size_t)rs * 16 + ro;
                if (t + 2 > loaded.size()) return false;
                uint16_t w = (uint16_t)(loaded[t] | (loaded[t + 1] << 8));
                w = (uint16_t)(w + layout_.loadSeg);
                loaded[t] = (uint8_t)(w & 0xff);
                loaded[t + 1] = (uint8_t)(w >> 8);
            }
            img.swap(loaded);
            layout_.entryIp = eIp;
            initSs = (uint16_t)(layout_.loadSeg + eSs);
            initSp = eSp;
        } else {
            if (img.size() < 0x23830) return false;
        }
        // The VGA driver polls VGA input-status retrace bits via IN; Unicorn has
        // no real VGA port.  Bypass the two wait branches (pixel writes are
        // otherwise identical to the original BGI VGA256 driver).
        img[layout_.crtBase + 0x5ec] = 0x90; img[layout_.crtBase + 0x5ed] = 0x90;
        img[layout_.crtBase + 0x5f2] = 0x90; img[layout_.crtBase + 0x5f3] = 0x90;
        // UUI key-wait routine: replace with "int 0x60; retf 0xc"; our hook
        // captures the screen, consumes the next scripted key, writes it to
        // the output arg, and returns.
        uint32_t kw = layout_.uuiBase + layout_.keyWaitOff;
        img[kw] = 0xcd;
        img[kw + 1] = 0x60;
        img[kw + 2] = 0xca;
        img[kw + 3] = 0x0c;
        img[kw + 4] = 0x00;

        if (uc_open(UC_ARCH_X86, UC_MODE_16, &uc_) != UC_ERR_OK) return false;
        uc_mem_map(uc_, 0, 0x100000, UC_PROT_ALL);
        uc_mem_write(uc_, layout_.loadSeg * 16, img.data(), img.size());
        std::vector<uint8_t> psp(0x100, 0);
        uc_mem_write(uc_, kPspSegment * 16, psp.data(), psp.size());
        wr16(kPspSegment * 16 + 2, 0x9fff);

        setReg(UC_X86_REG_CS, layout_.loadSeg);
        setReg(UC_X86_REG_IP, layout_.entryIp);
        setReg(UC_X86_REG_DS, kPspSegment);
        setReg(UC_X86_REG_ES, kPspSegment);
        setReg(UC_X86_REG_SS, initSs);
        setReg(UC_X86_REG_SP, initSp);
        if (!layout_.mz) setReg(UC_X86_REG_AX, 0x1000);

        uc_hook_add(uc_, &hookIntr_, UC_HOOK_INTR, (void*)intrCb, this, 1, 0);
        // Timer-tick loops read the 32-bit counter normally updated by INT 1Ch.
        // Advance it once per loop iteration so timed waits finish deterministically.
        const uint32_t timerLoops[] = {
            layout_.uuiBase + layout_.logoLoopOff,         // MECC logo 100-tick wait
            layout_.uhuntBase + layout_.huntLoopOff,       // hunting frame timer
            layout_.uarrivalBase + layout_.raftLoopOff,    // raft frame timer
        };
        uint32_t imgLinear = layout_.loadSeg * 16;
        for (uint32_t off : timerLoops)
            uc_hook_add(uc_, &hookTime_, UC_HOOK_CODE, (void*)timerCb, this,
                        (uint64_t)imgLinear + off, (uint64_t)imgLinear + off);
        // Raft loop body fires once per simulation frame before input polling.
        uc_hook_add(uc_, &hookRaft_, UC_HOOK_CODE, (void*)raftFrameCb, this,
                    (uint64_t)imgLinear + layout_.uarrivalBase + layout_.raftFrameOff,
                    (uint64_t)imgLinear + layout_.uarrivalBase + layout_.raftFrameOff);
        uc_hook_add(uc_, &hookRaft_, UC_HOOK_CODE, (void*)raftStopCb, this,
                    (uint64_t)imgLinear + layout_.uarrivalBase + layout_.raftStopOff,
                    (uint64_t)imgLinear + layout_.uarrivalBase + layout_.raftStopOff);
        uint64_t biosTickLinear = (uint64_t)imgLinear + layout_.crtBase + 0x71;
        uc_hook_add(uc_, &hookBiosTick_, UC_HOOK_CODE, (void*)biosTickCb, this,
                    biosTickLinear, biosTickLinear);
        uint64_t delayLinear = (uint64_t)imgLinear + layout_.crtBase + 0x29e;
        uc_hook_add(uc_, &hookDelay_, UC_HOOK_CODE, (void*)delayCb, this,
                    delayLinear, delayLinear);
        return true;
    }

    void advanceTimer() {
        uint32_t dsLinear = layout_.dsSeg * 16;
        uint32_t v = rd32(dsLinear + layout_.timerOff);
        wr32(dsLinear + layout_.timerOff, v + 1);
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
                    setReg(UC_X86_REG_CX, rd16(layout_.dsSeg * 16 + layout_.randSeedOff));
                    setReg(UC_X86_REG_DX, rd16(layout_.dsSeg * 16 + layout_.randSeedOff + 2));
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
            if ((ah == 0x00 || ah == 0x10) && raftKeyPending_ && raftKeyOffered_) {
                // Follow-up read from runtime 0x30c after our AH=01 reported
                // available input for the current raft frame.  Consume the
                // timed raft key without treating it as a blocking wait.
                raftKeyOffered_ = false;
                raftKeyUsed_ = true;
                setReg(UC_X86_REG_AX, (uint16_t)raftKeyCode_);
                break;
            }
            if ((ah == 0x01 || ah == 0x11) && raftKeyPending_ && !raftKeyUsed_) {
                // Raft polls the keyboard non-blockingly every frame.  Report
                // the frame-scripted key as available; the following AH=00
                // returns the actual key without capturing a wait frame.
                raftKeyOffered_ = true;
                setReg(UC_X86_REG_AX, 0);
                setZF(false);
                break;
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
                    uint32_t dsLinear = layout_.dsSeg * 16;
                uint32_t sd = (uint32_t)rd16(dsLinear + layout_.randSeedOff) | ((uint32_t)rd16(dsLinear + layout_.randSeedOff + 2) << 16);
                    std::fprintf(stderr, "keywait frame=%zu keyidx=%zu mode=%d seed=%08x g1740=%u g15ea=%u\n",
                        frames_.size()+1, keyIndex_, videoMode_, sd,
                        rd16(kDsLinear + 0x1740), rd16(kDsLinear + 0x15ea));
                }
                std::vector<uint8_t> frame;
                captureFramebuffer(frame);
                frames_.push_back(std::move(frame));
                if (!seedApplied_) {
                    wr16(layout_.dsSeg * 16 + layout_.randSeedOff, (uint16_t)(seed_ & 0xffff));
                    wr16(layout_.dsSeg * 16 + layout_.randSeedOff + 2, (uint16_t)(seed_ >> 16));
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
                wr16(layout_.dsSeg * 16 + layout_.randSeedOff, (uint16_t)(seed_ & 0xffff));
                wr16(layout_.dsSeg * 16 + layout_.randSeedOff + 2, (uint16_t)(seed_ >> 16));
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

    EmuLayout layout_;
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
    uc_hook hookIntr_ = 0, hookTime_ = 0, hookBiosTick_ = 0, hookRaft_ = 0;
    uc_hook hookDelay_ = 0;
    std::vector<int> delays_;
    std::map<int, int> raftKeys_;
    std::set<int> raftCaptures_;
    bool raftStopAtEnd_ = false;
    bool captureRiverDelays_ = false;
    bool captureTrailDelays_ = false;
    std::vector<std::vector<uint8_t>> trailFrames_;
    std::vector<std::vector<uint8_t>> riverFrames_;
    int raftFrame_ = 0;
    bool raftKeyPending_ = false;
    bool raftKeyOffered_ = false;
    bool raftKeyUsed_ = false;
    int raftKeyCode_ = 0;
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

struct PolygonCheck {
    const char* label;
    int frame;
    int x1, y1, x2, y2;
    uint8_t expectedColor;
    int minPixels;
};

struct Scenario {
    std::string name;
    uint32_t seed;
    std::vector<int> keys;
    std::vector<uint8_t> gamesRec;
    std::vector<uint8_t> tombRec;
    std::map<int, int> raftKeys;
    std::set<int> raftCaptures;
    bool raftStopAtEnd = false;
    bool checkTrailTiming = false;
    bool requireFullTrailTiming = false;
    bool checkMapDisplay = false;
    bool checkRiverAnimation = false;
    bool checkTransitions = false;
    int exactTransitions = -1;
    std::vector<PolygonCheck> polygonChecks;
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

static bool test_transition_capture_mechanics() {
    render::headless = true;
    render::cgaMode = false;
    render::setCaptureTransitions(true);
    render::clearCapturedTransitions();
    // A direct present (no transition) must not record a progressive sequence.
    render::clear(0);
    render::fillRect(0, 0, 4, 4, 7);
    render::present();
    if (!render::capturedTransitions().empty()) {
        std::fprintf(stderr, "transition mechanics: direct present recorded frames\n");
        render::setCaptureTransitions(false);
        return false;
    }
    // A progressive present records the exact draw order: clear, fill 1, fill 2.
    render::clear(0);
    render::fillRect(0, 0, 2, 2, 3);
    render::fillRect(2, 2, 2, 2, 5);
    render::presentReveal();
    const auto& trs = render::capturedTransitions();
    if (trs.size() != 1 || trs[0].size() < 3 ||
        trs[0].front().size() != (size_t)kScrW * kScrH ||
        trs[0].front()[0] != 0 || trs[0][1][0] != 3 ||
        trs[0].back()[0] != 3 || trs[0].back()[(size_t)2 * kScrW + 2] != 5) {
        std::fprintf(stderr, "transition mechanics: draw-order capture mismatch\n");
        render::setCaptureTransitions(false);
        return false;
    }
    // A partial transition starts from the current screen and records the change.
    render::clearCapturedTransitions();
    render::clear(0);
    render::fillRect(0, 0, 4, 4, 11);
    render::present();
    render::beginTransition();
    render::fillRect(0, 0, 1, 1, 12);
    render::presentReveal();
    const auto& part = render::capturedTransitions();
    if (part.size() != 1 || part[0].size() < 2 ||
        part[0].front()[0] != 11 || part[0].back()[0] != 12) {
        std::fprintf(stderr, "transition mechanics: partial transition capture mismatch\n");
        render::setCaptureTransitions(false);
        return false;
    }
    // CGA map/screen drawing has no progressive transition capture path.
    render::clearCapturedTransitions();
    render::cgaMode = true;
    render::cgaClear(0);
    render::cgaSet(1, 1, 1);
    render::presentReveal();
    if (!render::capturedTransitions().empty()) {
        std::fprintf(stderr, "transition mechanics: CGA path recorded transition\n");
        render::cgaMode = false;
        render::setCaptureTransitions(false);
        return false;
    }
    render::cgaMode = false;
    render::setCaptureTransitions(false);
    render::clearCapturedTransitions();
    return true;
}

static bool validateTransitions(const Scenario& sc, const ReplayExtras& extras) {
    if (!sc.checkTransitions) return true;
    const auto& trs = extras.transitions;
    if (trs.empty()) {
        std::fprintf(stderr, "[%s] FAIL: no progressive transitions captured\n",
                     sc.name.c_str());
        return false;
    }
    if (sc.exactTransitions >= 0 && (int)trs.size() != sc.exactTransitions) {
        std::fprintf(stderr, "[%s] FAIL: transition count orig-expected=%d rec=%zu\n",
                     sc.name.c_str(), sc.exactTransitions, trs.size());
        return false;
    }
    size_t progressiveFrames = 0;
    for (size_t ti = 0; ti < trs.size(); ++ti) {
        const auto& seq = trs[ti];
        if (seq.size() < 2) {
            std::fprintf(stderr, "[%s] FAIL: transition %zu not progressive (%zu frames)\n",
                         sc.name.c_str(), ti, seq.size());
            return false;
        }
        for (size_t fi = 0; fi < seq.size(); ++fi) {
            if (seq[fi].size() != (size_t)kScrW * kScrH) {
                std::fprintf(stderr, "[%s] FAIL: transition %zu frame %zu bad size %zu\n",
                             sc.name.c_str(), ti, fi, seq[fi].size());
                return false;
            }
            if (fi > 0 && seq[fi] == seq[fi - 1]) {
                std::fprintf(stderr, "[%s] FAIL: transition %zu duplicate frame %zu\n",
                             sc.name.c_str(), ti, fi);
                return false;
            }
        }
        if (seq.front() == seq.back()) {
            std::fprintf(stderr, "[%s] FAIL: transition %zu has no visual change\n",
                         sc.name.c_str(), ti);
            return false;
        }
        progressiveFrames += seq.size();
    }
    std::printf("[%s] PASS: %zu progressive transitions valid (%zu draw-order frames)\n",
                sc.name.c_str(), trs.size(), progressiveFrames);
    return true;
}

static bool validatePolygonChecks(const Scenario& sc,
                                  const std::vector<std::vector<uint8_t>>& orig,
                                  const std::vector<std::vector<uint8_t>>& rec)
{
    bool ok = true;
    for (const auto& pc : sc.polygonChecks) {
        if (pc.frame < 0 || (size_t)pc.frame >= orig.size() ||
            (size_t)pc.frame >= rec.size()) {
            std::fprintf(stderr, "[%s] FAIL: polygon %s missing frame %d\n",
                         sc.name.c_str(), pc.label, pc.frame);
            ok = false;
            continue;
        }
        const auto& of = orig[pc.frame];
        const auto& rf = rec[pc.frame];
        if (of.size() != (size_t)kScrW * kScrH || rf.size() != of.size()) {
            std::fprintf(stderr, "[%s] FAIL: polygon %s frame %d size mismatch\n",
                         sc.name.c_str(), pc.label, pc.frame);
            ok = false;
            continue;
        }
        int polyPixels = 0;
        int diffs = 0;
        for (int y = pc.y1; y <= pc.y2; ++y) {
            for (int x = pc.x1; x <= pc.x2; ++x) {
                size_t idx = (size_t)y * kScrW + x;
                if (of[idx] == pc.expectedColor) ++polyPixels;
                if (of[idx] != rf[idx]) ++diffs;
            }
        }
        if (diffs != 0 || polyPixels < pc.minPixels) {
            std::fprintf(stderr,
                         "[%s] FAIL: polygon %s frame %d bbox=(%d,%d)-(%d,%d) "
                         "color=%u pixels=%d min=%d diffs=%d\n",
                         sc.name.c_str(), pc.label, pc.frame,
                         pc.x1, pc.y1, pc.x2, pc.y2,
                         (unsigned)pc.expectedColor, polyPixels, pc.minPixels, diffs);
            ok = false;
        } else {
            std::printf("[%s] PASS: polygon %s pixel-perfect (%dx%d, %d color-%u pixels)\n",
                        sc.name.c_str(), pc.label,
                        pc.x2 - pc.x1 + 1, pc.y2 - pc.y1 + 1,
                        polyPixels, (unsigned)pc.expectedColor);
        }
    }
    return ok;
}

static bool runScenario(const Scenario& sc, const std::string& sourceDir,
                        const std::string& unpacked, const HostPalette& pal)
{
    bool ok = true;
    std::fprintf(stderr, "SCENARIO %s\n", sc.name.c_str());
    std::string workDir = "/tmp/ot_play_" + sc.name;
    std::error_code ec;
    fs::remove_all(workDir, ec);
    fs::create_directories(workDir, ec);
    if (!sc.gamesRec.empty()) {
        std::ofstream gf(workDir + "/GAMES.REC", std::ios::binary);
        gf.write((const char*)sc.gamesRec.data(), sc.gamesRec.size());
    }
    if (!sc.tombRec.empty()) {
        std::ofstream tf(workDir + "/TOMB.REC", std::ios::binary);
        tf.write((const char*)sc.tombRec.data(), sc.tombRec.size());
    }
    OriginalEmulator emu(sourceDir, unpacked, sc.seed, sc.keys);
    if (!sc.gamesRec.empty()) emu.addVirtualFile("GAMES.REC", sc.gamesRec);
    if (!sc.tombRec.empty()) emu.addVirtualFile("TOMB.REC", sc.tombRec);
    bool hasRaftScript = !sc.raftKeys.empty() || !sc.raftCaptures.empty();
    if (hasRaftScript) emu.setRaftScript(sc.raftKeys, sc.raftCaptures, sc.raftStopAtEnd);
    if (sc.checkRiverAnimation) emu.setCaptureRiverDelays(true);
    if (sc.checkTrailTiming) emu.setCaptureTrailDelays(true);
    auto origFrames = emu.run();
    if (const char* dutPath = std::getenv("OT_DUT_EXE")) {
        if (!*dutPath) return true;
        OriginalEmulator dut(sourceDir, dutPath, sc.seed, sc.keys, EmuLayout::oregon2());
        if (!sc.gamesRec.empty()) dut.addVirtualFile("GAMES.REC", sc.gamesRec);
        if (!sc.tombRec.empty()) dut.addVirtualFile("TOMB.REC", sc.tombRec);
        if (hasRaftScript) dut.setRaftScript(sc.raftKeys, sc.raftCaptures, sc.raftStopAtEnd);
        if (sc.checkRiverAnimation) dut.setCaptureRiverDelays(true);
        if (sc.checkTrailTiming) dut.setCaptureTrailDelays(true);
        auto dutFrames = dut.run();
        bool dutOk = compareFrames(sc.name, sc.seed, pal, origFrames, dutFrames);
        if (!validatePolygonChecks(sc, origFrames, dutFrames)) dutOk = false;
        if (sc.checkRiverAnimation) {
            std::string animLabel = sc.name + "_river_anim";
            if (emu.riverFrames().empty() ||
                !compareFrames(animLabel.c_str(), sc.seed, pal, emu.riverFrames(), dut.riverFrames())) {
                std::fprintf(stderr, "[%s] FAIL: river crossing animation frames (DUT)\n", sc.name.c_str());
                dutOk = false;
            } else {
                std::printf("[%s] PASS: river crossing animation DUT (%zu frames pixel-perfect)\n",
                            sc.name.c_str(), emu.riverFrames().size());
            }
        }
        if (sc.checkTrailTiming) {
            if (emu.delayTrace() != dut.delayTrace()) {
                std::fprintf(stderr, "[%s] FAIL: trail delay trace DUT mismatch (orig=%zu dut=%zu)\n",
                             sc.name.c_str(), emu.delayTrace().size(), dut.delayTrace().size());
                dutOk = false;
            } else if (!compareFrames((sc.name + "_trail_delays").c_str(), sc.seed, pal,
                                      emu.trailFrames(), dut.trailFrames())) {
                dutOk = false;
            } else {
                std::printf("[%s] PASS: trail delay trace/frames DUT (%zu frames)\n",
                            sc.name.c_str(), emu.trailFrames().size());
            }
        }
        if (dutOk) std::printf("[%s] PASS: DUT scenario complete\n", sc.name.c_str());
        else std::fprintf(stderr, "[%s] FAIL: DUT scenario had differences\n", sc.name.c_str());
        return dutOk;
    }
    ReplayRaftScript raftScript;
    if (hasRaftScript) {
        raftScript.keys = sc.raftKeys;
        raftScript.captures = sc.raftCaptures;
        raftScript.stopAtRaftEnd = sc.raftStopAtEnd;
    }
    ReplayExtras extras;
    render::setCaptureTransitions(sc.checkTransitions);
    render::clearCapturedTransitions();
    auto recFrames = runReconstructionReplay(
        sc.keys, sc.seed, workDir, hasRaftScript ? &raftScript : nullptr, &extras);
    render::setCaptureTransitions(false);
    render::clearCapturedTransitions();
    char label[256];
    std::snprintf(label, sizeof(label), "%s", sc.name.c_str());
    if (!compareFrames(label, sc.seed, pal, origFrames, recFrames)) ok = false;
    if (!validatePolygonChecks(sc, origFrames, recFrames)) ok = false;
    if (!validateTransitions(sc, extras)) ok = false;
    if (sc.checkRiverAnimation) {
        std::string animLabel = sc.name + "_river_anim";
        const auto& origAnim = emu.riverFrames();
        if (origAnim.empty() ||
            !compareFrames(animLabel.c_str(), sc.seed, pal, origAnim,
                           extras.animationFrames)) {
            std::fprintf(stderr, "[%s] FAIL: river crossing animation frames\n",
                         sc.name.c_str());
            ok = false;
        } else {
            std::printf("[%s] PASS: river crossing animation (%zu frames pixel-perfect)\n",
                        sc.name.c_str(), origAnim.size());
        }
    }
    if (sc.checkTrailTiming) {
        const auto& od = emu.delayTrace();
        const auto& rd = extras.delays;
        bool timingOk = !od.empty() && od.size() == rd.size();
        // Exact ordered match of every on-trail pacing delay.
        for (size_t i = 0; timingOk && i < od.size(); ++i)
            if (od[i] != rd[i]) timingOk = false;
        long long total = 0;
        bool hasDayLoop = false, hasAnimStep = false, hasStatus = false;
        bool hasPace500 = false, hasLoseDay = false;
        for (int d : od) {
            total += d;
            if (d == 300) hasDayLoop = true;
            if (d == 60) hasAnimStep = true;
            if (d == 50) hasStatus = true;
            if (d == 500) hasPace500 = true;
            if (d == 1000 || d == 650) hasLoseDay = true;
        }
        if (sc.requireFullTrailTiming &&
            (total <= 0 || !hasDayLoop || !hasAnimStep || !hasStatus ||
             !hasPace500 || !hasLoseDay))
            timingOk = false;
        if (timingOk) {
            std::printf("[%s] PASS: on-trail timing trace matches original (%zu delays, total %lld ms)\n",
                        sc.name.c_str(), od.size(), total);
        } else {
            std::fprintf(stderr, "[%s] FAIL: on-trail delay trace mismatch (orig=%zu rec=%zu origTotal=%lld)\n",
                         sc.name.c_str(), od.size(), rd.size(), total);
            size_t lim = std::min(od.size(), rd.size());
            for (size_t i = 0; i < lim; ++i) {
                if (od[i] != rd[i]) {
                    std::fprintf(stderr, "  first diff at %zu: orig=%d rec=%d\n", i, od[i], rd[i]);
                    break;
                }
            }
            timingOk = false;
        }
        if (!timingOk) ok = false;
        const auto& of = emu.trailFrames();
        const auto& rf = extras.delayFrames;
        size_t frameDiffs = 0;
        if (of.size() != rf.size()) {
            std::fprintf(stderr, "[%s] trail delay frame count mismatch: orig=%zu rec=%zu\n",
                         sc.name.c_str(), of.size(), rf.size());
            timingOk = false;
        } else {
            for (size_t fi = 0; fi < of.size(); ++fi) {
                if (of[fi].size() != rf[fi].size()) {
                    frameDiffs += 1;
                    continue;
                }
                bool frameDiff = false;
                for (size_t pi = 0; pi < of[fi].size(); ++pi) {
                    if (std::memcmp(pal.rgb[of[fi][pi]], pal.rgb[rf[fi][pi]], 3) != 0) {
                        frameDiff = true;
                        if (frameDiffs < 3) {
                            int fw = of[fi].size() == (size_t)640 * 200 ? 640 : kScrW;
                            std::fprintf(stderr,
                                "[%s] trail delay frame %zu (delay=%d) first diff at (%zu,%zu) orig=%u rec=%u\n",
                                sc.name.c_str(), fi, rd[fi], pi % fw, pi / fw, of[fi][pi], rf[fi][pi]);
                        }
                        break;
                    }
                }
                if (frameDiff) ++frameDiffs;
            }
            if (frameDiffs > 0) {
                std::fprintf(stderr, "[%s] trail delay frames differing: %zu/%zu\n",
                             sc.name.c_str(), frameDiffs, of.size());
                timingOk = false;
            } else if (of.size() > 0) {
                std::printf("[%s] PASS: trail delay frames pixel-perfect (%zu frames)\n",
                            sc.name.c_str(), of.size());
            }
        }
        if (!timingOk) ok = false;
    }
    if (sc.checkMapDisplay) {
        // Libunicorn test for the map's displayed scaling: original CGA
        // 640x200 frames must map pixel-perfectly onto the 960x600 SDL
        // output (same 4:3 logical screen area as 320x200 screens), not
        // be letterboxed/shrunk.  Compare reconstruction's presented CGA
        // buffer against deterministic full-window nearest-neighbor
        // scaling of the original emulator's captured map frame.
        const int OW = 960, OH = 600;
        bool mapOk = false, sawMap = false;
        for (size_t fi = 0; fi < origFrames.size(); ++fi) {
            if (origFrames[fi].size() != (size_t)640 * 200) continue;
            sawMap = true;
            if (fi >= extras.presentedCga.size() ||
                extras.presentedCga[fi].size() != (size_t)OW * OH) {
                mapOk = false;
                break;
            }
            std::vector<uint8_t> expected((size_t)OW * OH, 0);
            for (int y = 0; y < OH; ++y) {
                int sy = y * 200 / OH;
                for (int x = 0; x < OW; ++x) {
                    int sx = x * 640 / OW;
                    expected[(size_t)y * OW + x] =
                        origFrames[fi][(size_t)sy * 640 + sx] ? 15 : 0;
                }
            }
            if (expected != extras.presentedCga[fi]) { mapOk = false; break; }
            mapOk = true;
        }
        if (sawMap && mapOk) {
            std::printf("[%s] PASS: map display scaling pixel-perfect (960x600)\n",
                        sc.name.c_str());
        } else {
            std::fprintf(stderr, "[%s] FAIL: map display scaling check (sawMap=%d)\n",
                         sc.name.c_str(), (int)sawMap);
            ok = false;
        }
    }
    if (ok)
        std::printf("[%s] PASS: scenario complete\n", sc.name.c_str());
    else
        std::fprintf(stderr, "[%s] FAIL: scenario had differences\n", sc.name.c_str());
    return ok;
}

static bool scenarioMatches(const std::string& name, const std::string& token)
{
    if (token.empty()) return false;
    if (token.back() == '*') {
        std::string prefix = token.substr(0, token.size() - 1);
        return name.compare(0, prefix.size(), prefix) == 0;
    }
    return name == token;
}

int main(int argc, char** argv) {
    std::string sourceDir = argc >= 2 ? argv[1] : "original/v2.0";
    std::string unpacked = argc >= 3 ? argv[2] : "re/oregon_unpacked.bin";
    HostPalette pal;
    if (!loadPalette(sourceDir, pal)) {
        std::fprintf(stderr, "cannot load PAL.256\n");
        return 2;
    }

    if (!test_transition_capture_mechanics()) return 2;

    // JOYCAL.REC calibration byte-format round trip (SDL joystick axes are
    // stored as four little-endian words plus the enabled flag).
    {
        std::array<uint8_t, 9> cal = { 12, 0, 111, 0, 7, 0, 99, 0, 1 };
        render::joystickLoadCalibration(cal);
        int xMin = 0, xMax = 0, yMin = 0, yMax = 0;
        render::joystickGetCalibration(xMin, xMax, yMin, yMax);
        std::array<uint8_t, 9> out {};
        render::joystickStoreCalibration(out, false);
        if (xMin != 12 || xMax != 111 || yMin != 7 || yMax != 99 ||
            out[0] != 12 || out[2] != 111 || out[4] != 7 || out[6] != 99 ||
            out[8] != 0) {
            std::fprintf(stderr, "joystick calibration round-trip failed\n");
            return 2;
        }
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

    // Top Ten "points are earned" explanation pages (Y branch).
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        add(charKeys("3")); keys.push_back(kKeyEnter);
        add(charKeys("Y")); keys.push_back(kKeyEnter);
        for (int i = 0; i < 3; ++i) keys.push_back(kKeySpace);
        add(charKeys("6")); keys.push_back(kKeyEnter);
        scenarios.push_back({"top_ten_points_pages", 0x12345678u, keys});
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

    // Management options: joystick calibration prompts (no SDL joystick in
    // headless replay -> original emulator also has no joystick hardware).
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("7")); enter();
        add(charKeys("Y")); enter();
        keys.push_back(kKeySpace);
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"calibration_no_joystick", 0x12345678u, keys});
    }

    // Management erase dialogs: Top Ten list, tombstone messages, and saved
    // games (empty and populated branches).
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("3")); enter(); add(charKeys("Y")); enter();
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"management_erase_topten", 0x12345678u, keys});
    }
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("4")); enter(); add(charKeys("Y")); enter();
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"management_erase_tombstones", 0x12345678u, keys});
    }
    {
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("5")); enter(); keys.push_back(kKeySpace);
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"management_erase_savedgames_none", 0x12345678u, keys});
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

    // Occupation menu option 4 ("find out the differences") advice screen.
    {
        std::vector<int> keys;
        auto addStr = [&](const std::string& t) { for (unsigned char c : t) keys.push_back((int)c); };
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        auto space = [&]() { keys.push_back(kKeySpace); };
        add(charKeys("1")); enter();
        add(charKeys("4")); enter(); space();
        add(charKeys("1")); enter();
        addStr("Zeke"); enter(); addStr("Anna"); enter(); addStr("Mary"); enter();
        addStr("Joey"); enter(); addStr("Beth"); enter();
        add(charKeys("Y")); enter();
        add(charKeys("1")); enter();
        for (int i = 0; i < 4; ++i) space();
        add(charKeys("1")); enter(); add(charKeys("3")); enter();
        add(charKeys("2")); enter(); addStr("500"); enter();
        add(charKeys("3")); enter(); add(charKeys("5")); enter();
        add(charKeys("4")); enter(); add(charKeys("5")); enter();
        add(charKeys("5")); enter(); add(charKeys("1")); enter();
        add(charKeys("1")); enter(); add(charKeys("1")); enter();
        space(); space(); space();
        scenarios.push_back({"occupation_advice", 0x12345678u, keys});
    }

    // New-game month menu option 6 ("Ask for advice").
    {
        std::vector<int> keys;
        auto addStr = [&](const std::string& t) { for (unsigned char c : t) keys.push_back((int)c); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        auto space = [&]() { keys.push_back(kKeySpace); };
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        addStr("Zeke"); enter(); addStr("Anna"); enter(); addStr("Mary"); enter();
        addStr("Joey"); enter(); addStr("Beth"); enter();
        for (unsigned char c : std::string("Y")) keys.push_back(c); enter();
        for (unsigned char c : std::string("6")) keys.push_back(c); enter();
        space();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        for (int i = 0; i < 4; ++i) space();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        for (unsigned char c : std::string("3")) keys.push_back(c); enter();
        for (unsigned char c : std::string("2")) keys.push_back(c); enter();
        addStr("500"); enter();
        for (unsigned char c : std::string("3")) keys.push_back(c); enter();
        for (unsigned char c : std::string("5")) keys.push_back(c); enter();
        for (unsigned char c : std::string("4")) keys.push_back(c); enter();
        for (unsigned char c : std::string("5")) keys.push_back(c); enter();
        for (unsigned char c : std::string("5")) keys.push_back(c); enter();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        for (unsigned char c : std::string("1")) keys.push_back(c); enter();
        space(); space(); space();
        scenarios.push_back({"month_advice", 0x12345678u, keys});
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
    {
        auto gr = makeSave(0, kLandmarks[0].next, kLandmarks[0].distance);
        std::vector<int> keys;
        auto add = [&](const std::vector<int>& k) { keys.insert(keys.end(), k.begin(), k.end()); };
        auto enter = [&]() { keys.push_back(kKeyEnter); };
        add(charKeys("5")); enter();
        add(charKeys("5")); enter();
        add(charKeys("2")); enter();
        keys.push_back('Y'); enter();
        add(charKeys("8")); enter();
        add(charKeys("6")); enter();
        scenarios.push_back({"management_erase_savedgames_all", 0x12345678u, keys, gr});
    }
    // Continue a saved game between landmarks: initial travel screen shows the
    // "Your party is now <n> miles past ..." screen and drops landmark mode.
    {
        auto gr = makeSave(0, kLandmarks[0].next, kLandmarks[0].distance);
        gr[0x85] = 10; // MilesSinceLandmark = 10
        gr[0x86] = 0;
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 kKeySpace};
        scenarios.push_back({"continue_mid_leg", 0x12345678u, keys, gr});
    }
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
                    scenarios.back().checkRiverAnimation = true;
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
            auto kr = k;
            for (int i = 0; i < 8; ++i) kr.push_back(kKeySpace);
            scenarios.push_back({"dalles_barlow_route", 0x12345678u, kr, gr});
            auto ky = k;
            ky.push_back('Y'); ky.push_back(kKeyEnter);
            for (int i = 0; i < 8; ++i) ky.push_back(kKeySpace);
            scenarios.push_back({"dalles_barlow_wheel_yes", 0x12345678u, ky, gr});
            auto kn = k;
            kn.push_back('N'); kn.push_back(kKeyEnter);
            for (int i = 0; i < 12; ++i) kn.push_back(kKeySpace);
            scenarios.push_back({"dalles_barlow_wheel_no", 0x12345678u, kn, gr});
            auto kv = ky;
            kv.push_back('A'); kv.push_back('l'); kv.push_back(kKeyEnter);
            kv.push_back('N'); kv.push_back(kKeyEnter);
            kv.push_back(kKeySpace);
            kv.push_back('1'); kv.push_back(kKeyEnter);
            scenarios.push_back({"dalles_barlow_victory", 0x12345678u, kv, gr});
        }
    }

    // Gravesite event on the Chimney Rock -> Fort Laramie leg.  A custom
    // TOMB.REC slot 0 record placed at the same landmark (current==next)
    // triggers the DS:0x1742/1743/1745 condition on the first travel day.
    {
        auto gr = makeSave(4, 5, 25);
        gr[0x60] = 2;
        std::array<uint8_t, 55> rec{};
        rec[0] = 4; rec[1] = 4; rec[2] = 0;
        rec[3] = 6; std::memcpy(rec.data() + 4, "Voland", 6);
        const char* ep = "Hey Hey Hey! Come out and play";
        rec[14] = (uint8_t)std::strlen(ep);
        std::memcpy(rec.data() + 15, ep, rec[14]);
        std::vector<uint8_t> tomb(110, 0);
        std::vector<uint8_t> rec2(55, 0);
        std::memcpy(tomb.data(), rec.data(), 55);
        std::memcpy(tomb.data() + 55, rec2.data(), 55);
        std::vector<int> base = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace};
        auto ky = base; ky.push_back('Y'); ky.push_back(kKeyEnter);
        ky.push_back(kKeySpace);
        for (int i = 0; i < 12; ++i) ky.push_back(kKeySpace);
        Scenario sy{"event_gravesite_yes", 0x12345678u, ky, gr};
        sy.tombRec = tomb;
        // Original UUI 0x10490:0x2933 FillPoly(4, DS:0xC70) draws the
        // left tombstone shadow polygon; frame 10 is the tombstone screen.
        sy.polygonChecks.push_back({"tombstone_shadow_fillpoly", 10,
                                    94, 98, 100, 165, 21, 300});
        scenarios.push_back(std::move(sy));
        auto kn = base; kn.push_back('N'); kn.push_back(kKeyEnter);
        for (int i = 0; i < 12; ++i) kn.push_back(kKeySpace);
        Scenario sn{"event_gravesite_no", 0x12345678u, kn, gr};
        sn.tombRec = tomb;
        scenarios.push_back(std::move(sn));
    }

    // Numeric selection dispatch at a fort: stop the first travel day with
    // Enter at an event prompt (clearing DS:0x1729 talk flag), then choose
    // 8. Hunt for food (must open hunting instructions, not Talk to people).
    {
        auto gr = makeSave(3, 4, 250);
        real48ToBytes(Real48::fromInt(31), &gr[0x6a]); // force Snow bound
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace,
                                 kKeyEnter, // event prompt Enter stops day loop
                                 '8', kKeyEnter};
        scenarios.push_back({"fort_menu_8_hunt_after_stop", 0x12345678u, keys, gr});
    }

    // Exhaustive travel-menu numeric option coverage both at a store
    // landmark and between landmarks (including hunting).
    {
        auto addOpt = [](std::vector<int>& k, const std::string& s) {
            for (unsigned char c : s) k.push_back((int)c);
        };
        auto enter = [](std::vector<int>& k) { k.push_back(kKeyEnter); };
        auto space = [](std::vector<int>& k) { k.push_back(kKeySpace); };

        // At a store landmark (Fort Kearney, landmark 3): options 2..9,
        // including 8. Talk to people and 9. Buy supplies.
        {
            auto gr = makeSave(3, 4, 250);
            std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
            // 2. Check supplies
            addOpt(k, "2"); enter(k); space(k);
            // 3. Look at map
            addOpt(k, "3"); enter(k); space(k);
            // 4. Change pace -> 4. find out what paces mean -> help -> 1
            addOpt(k, "4"); enter(k);
            addOpt(k, "4"); enter(k); space(k);
            addOpt(k, "1"); enter(k);
            // 5. Change food rations -> 2. meager
            addOpt(k, "5"); enter(k);
            addOpt(k, "2"); enter(k);
            // 6. Stop to rest -> 1 day
            addOpt(k, "6"); enter(k);
            addOpt(k, "1"); enter(k);
            // 7. Attempt to trade -> accept offer
            addOpt(k, "7"); enter(k);
            addOpt(k, "Y"); enter(k);
            // 8. Talk to people
            addOpt(k, "8"); enter(k); space(k);
            // 9. Buy supplies (fort store) -> 8. Leave store
            addOpt(k, "9"); enter(k);
            addOpt(k, "8"); enter(k);
            scenarios.push_back({"travel_menu_all_at_store_landmark",
                                 0x12345678u, k, gr});
        }

        // Between landmarks (Chimney Rock leg stopped by an event): at the
        // landmark first talk (8) then Continue; after the stop the menu has
        // 8. Hunt for food (and no 9), exercising options 1..8 plus hunting.
        {
            auto gr = makeSave(4, 5, 86);
            real48ToBytes(Real48::fromInt(31), &gr[0x6a]); // force Snow bound
            std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
            // 8. Talk to people at the non-store landmark.
            addOpt(k, "8"); enter(k); space(k);
            // 1. Continue on trail; Snow bound prompt Enter stops the day
            // immediately, leaving the party between landmarks.
            addOpt(k, "1"); enter(k);
            space(k); // distance popup
            enter(k); // event prompt Enter -> stop day loop
            // Between landmarks: 9 is not accepted; 2. Check supplies.
            addOpt(k, "9");
            addOpt(k, "2"); enter(k); space(k);
            // 3. Look at map
            addOpt(k, "3"); enter(k); space(k);
            // 4. Change pace -> help -> steady
            addOpt(k, "4"); enter(k);
            addOpt(k, "4"); enter(k); space(k);
            addOpt(k, "1"); enter(k);
            // 5. Change food rations -> meager
            addOpt(k, "5"); enter(k);
            addOpt(k, "2"); enter(k);
            // 6. Stop to rest -> 1 day
            addOpt(k, "6"); enter(k);
            addOpt(k, "1"); enter(k);
            // 7. Attempt to trade -> accept offer
            addOpt(k, "7"); enter(k);
            addOpt(k, "Y"); enter(k);
            // 8. Hunt for food: instructions SPACE, run out the hunt timer,
            // result screen SPACE.
            addOpt(k, "8"); enter(k);
            space(k); // instructions
            space(k); // result screen after no-input hunt
            scenarios.push_back({"travel_menu_all_between_landmarks",
                                 0x12345678u, k, gr});
        }
    }

    // Landmark arrival flow: low remaining distance forces arrival on the
    // first travel day, exercising the outer 0x320:0x11d / 0x3f93 / 0x3a6 /
    // 0x4d4 landmark scene, prompt, look-around scene, map-history append and
    // post-arrival state transition.
    {
        auto gr = makeSave(0, 1, 1);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace};
        keys.push_back('Y'); keys.push_back(kKeyEnter);
        keys.push_back(kKeySpace);
        scenarios.push_back({"arrival_lm01_yes", 0x12345678u, keys, gr});
        std::vector<int> kn = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                               '1', kKeyEnter, kKeySpace,
                               'N', kKeyEnter};
        kn.push_back(kKeySpace);
        scenarios.push_back({"arrival_lm01_no", 0x12345678u, kn, gr});
    }

    // Party member death from poor health: maxed health penalty plus an
    // active illness on every member makes the next daily update kill a
    // member; the death notice must be shown even though survivors remain.
    {
        auto gr = makeSave(3, 4, 250);
        real48ToBytes(Real48::fromInt(139), &gr[0x50]);
        for (int i = 0; i < 5; ++i) {
            gr[0x56 + i] = 1; // ill
            gr[0x5b + i] = 10;
        }
        gr[0x42] = gr[0x43] = 0; // food 0
        gr[0x44] = 0;            // clothing 0
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '6', kKeyEnter, '1', kKeyEnter, kKeySpace};
        scenarios.push_back({"party_member_death", 0x12345678u, keys, gr});
    }

    // Party member death from the daily illness event (event index 3):
    // the initial health penalty makes event 3 trigger on the first day, and
    // every member is already ill so the selected member dies.
    {
        auto gr = makeSave(3, 4, 250);
        real48ToBytes(Real48::fromInt(105), &gr[0x50]);
        for (int i = 0; i < 5; ++i) {
            gr[0x56 + i] = 1;
            gr[0x5b + i] = 10;
        }
        gr[0x42] = gr[0x43] = 0;
        gr[0x44] = 0;
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace, kKeySpace,
                                 kKeyEnter, kKeySpace};
        scenarios.push_back({"party_member_death_illness_event",
                             0x12345679u, keys, gr});
    }
    // Party member drowning during a river ford: high raw weather makes the
    // Kansas River 21 feet deep, so non-leader members drown on the ford.
    {
        auto gr = makeSave(1, 2, 83);
        real48ToBytes(Real48::fromInt(10), &gr[0x64]);
        real48ToBytes(Real48::fromInt(10), &gr[0x6a]);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, kKeySpace};
        scenarios.push_back({"party_member_death_river_drown",
                             0x12345678u, keys, gr});
        scenarios.back().checkRiverAnimation = true;
    }

    // Targeted event-handler validation scenario (Bad Water / water/grass).
    {
        auto gr = makeSave(16, 17, kLandmarks[16].distance);
        real48ToBytes(Real48::fromDouble(0.05), &gr[0x64]);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter,
                                 '2', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
        for (int i = 0; i < 12; ++i) keys.push_back(kKeySpace);
        scenarios.push_back({"event_badwater", 0x12345678u, keys, gr});
        scenarios.back().checkTrailTiming = true;
        // Additional PRNG seeds exercise the remaining event branches:
        // health-accumulator scaling, the 110% arrival-distance clamp,
        // fractional-ox speed, abandoned-wagon/thief prompt-bar restore,
        // and the fire-wagon TRAVELOX overlay/restore path.
        struct EventSeedCase { const char* name; uint32_t seed; };
        for (const auto& ec : std::vector<EventSeedCase>{
                 {"event_badwater_seed85", 0x12345685u},
                 {"event_badwater_seed89", 0x12345689u},
                 {"event_badwater_seed96", 0x12345696u},
                 {"event_badwater_seed98", 0x12345698u},
                 {"event_badwater_seed9a", 0x1234569au}}) {
            scenarios.push_back({ec.name, ec.seed, keys, gr});
        }
    }
    // Targeted event/victory scenarios exercising exact event handlers.
    {
        auto base = makeSave(16, 17, kLandmarks[16].distance);
        std::vector<int> keys = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter,
                                 '2', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
        auto routeKeys = keys;
        for (int i = 0; i < 12; ++i) routeKeys.push_back(kKeySpace);
        {
            auto gr = base;
            real48ToBytes(Real48::fromInt(31), &gr[0x6a]);
            scenarios.push_back({"event_snowbound", 0x12345678u, routeKeys, gr});
            scenarios.back().checkTrailTiming = true;
            scenarios.back().requireFullTrailTiming = true;
        }
        {
            auto gr = base;
            gr[0x47] = gr[0x48] = gr[0x49] = 0;
            auto k2 = keys;
            k2.push_back(kKeySpace); // pass Heavy fog prompt
            k2.push_back('N'); k2.push_back(kKeyEnter);
            for (int i = 0; i < 16; ++i) k2.push_back(kKeySpace);
            scenarios.push_back({"event_wheel_nospare", 0x12345678u, k2, gr});
            scenarios.back().checkTrailTiming = true;
        }
        {
            auto gr = makeSave(17, 17, 0);
            gr[0] = 1; // carpenter multiplier/top-ten victory path
            std::vector<int> k = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace};
            for (int i = 0; i < 10; ++i) k.push_back(kKeySpace);
            scenarios.push_back({"victory_carpenter", 0x12345678u, k, gr});
        }
    }
    // Columbia River raft mini-game: complete successful landing (raw
    // frame-timed steering script, every rendered raft frame captured) and
    // failure with no steering (shore/rock collisions drown the whole party).
    {
        auto gr = makeSave(16, 17, kLandmarks[16].distance);
        std::vector<int> base = {'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                 '1', kKeyEnter, '1', kKeyEnter,
                                 kKeySpace, kKeySpace};
        // Schedule from exhaustive state-space search on identical state/seed.
        // Keys are written as original frame f4 = search_step + 1.
        static const int kSuccessKeys[][2] = {
            {4,203},{33,205},{39,203},{44,205},{49,203},{58,205},
            {66,203},{72,205},{73,205},{80,203},{85,203},{92,205},
            {93,205},{94,205},{100,205},{101,203},{108,205},{111,205},
            {112,203},{116,205},{122,205},{124,203},{125,203},{126,205},
            {134,205},{136,203},{137,203},{144,205},{145,205},{149,205},
            {155,205},{159,205},{166,203},{167,203},{168,205},{169,203},
            {170,203},{175,203},{180,203},{187,205},{188,205},{189,203},
            {190,203},{191,205},{194,205},{199,203},{203,205},{210,203},
            {211,203},{214,205},{215,205},{216,203},{218,205},{219,203},
            {220,203},{221,203},{224,205},{225,205},{226,203},{229,203},
            {235,203},{237,203},{246,205},{247,205},{248,205},{254,203},
            {255,205},{259,203},{263,205},{264,205},{270,203},{271,205},
            {272,205},{279,203},{280,203},{283,203},{287,205},{291,203},
            {297,203},{299,205},{302,205},{304,203},{305,203},{307,205},
            {308,203},{315,205},{316,205},{317,203},{318,205},{323,203},
            {324,203},{325,205},{328,205},{333,203},{337,205},{343,205},
            {350,203},{351,203},{353,203},{359,203},{364,205},{367,205},
            {368,203},{372,205},{373,203},{374,203},{377,203},{384,205},
            {385,205},{389,205},{393,203},{396,203},{397,205},{398,205},
            {399,205},{404,203},{405,203},{406,205},{408,205},{415,203},
            {416,203},{419,203},{423,205},{427,205},{428,203},{432,205},
            {433,203},{434,203},{438,203},{445,205},{446,205},{447,203},
            {448,205},{454,203},{456,203},{457,205},{463,205},{470,203},
            {471,203},{472,203},{474,203},{479,205},{480,205},{481,203},
            {483,205},{484,203},{488,205},{489,203},{490,203},{492,203},
            {494,203},{501,205},{502,205},{508,203},{512,205},{517,203},
            {524,205},{527,203},{532,205},{537,205},{542,203},{547,203},
            {554,205},{555,203},{556,205},{557,205},{559,205},{562,205},
            {569,203},{570,203},{571,203},{577,203},{578,205},{579,205},
            {580,203},{583,203},{592,205},{593,205},{594,205},{601,203},
            {602,203},{607,203},{613,203},{617,205},{621,205},{622,203},
            {623,203},{626,203},{633,205},{634,205},{635,205},{641,205},
            {645,205},{647,205},{652,203},{656,205},{657,205},{662,205},
            {669,203},{670,203},{671,203},{674,203},{679,203},{685,203},
            {689,205},{690,203},{695,205},{696,203},{697,205},{702,203},
            {704,203},{706,205},{707,205},{708,203},{711,203},{718,205},
            {719,205},{720,203},{721,205},{722,205},{727,205},{731,203},
            {735,205},{737,205},{744,203},{745,203},{747,205},{752,203},
            {755,205},{756,203},{759,203},{768,205},{771,205},{772,205},
            {776,205},{782,203},{784,203},{785,205},{786,205},{793,203},
            {794,203},{795,203},{801,203},{812,205},{813,205},{815,205},
            {822,203},{823,203},{826,205},{829,205},{830,203},{835,203},
            {840,205},{845,203},{846,203},{850,203},{855,205},{856,205},
            {857,203},{859,205},{860,203},{861,203},{862,203},{865,203},
            {872,205},{873,205},{876,203},{883,205},{893,203},{896,203},
            {897,203},{901,203},{905,203},{911,203},{914,203},{920,203},
            {925,203},{932,205},{933,205},{934,205},{946,203},{947,205},
            {948,203},{954,205},{957,203},{963,205},{968,203},{969,205},
            {970,203},{971,205},{972,203},{973,203},{980,205},{981,205},
            {982,205},{988,205},{993,203},{994,205},{995,205},{1001,203},
            {1002,205},{1003,205},{1008,205},{1014,203},{1015,205},{1018,205},
            {1023,205},{1029,203},{1030,205},{1032,205},{1042,203},{1043,205},
            {1044,203},{1045,203},{1051,203},{1053,203},{1059,203},{1065,203},
            {1068,203},{1071,203},{1074,203},{1081,205},{1082,205},{1094,203},
            {1095,203},{1098,203},{1104,203},{1108,203},{1109,203},{1114,203},
            {1121,205},{1122,205},{1123,205},{1129,203},{1130,205},{1136,203},
            {1137,205},{1138,205},{1144,203},{1145,205},{1147,205},{1157,203},
            {1158,205},{1159,203},{1160,203},{1166,203},{1168,205},{1169,203},
            {1170,203},{1176,203},{1182,203},{1184,203},{1190,203},{1192,203},
            {1198,203},{1201,203},{1203,203},{1209,203},{1212,203},{1217,203},
            {1223,203},{1226,203},{1233,205},{1234,205},{1236,205},{1247,203},
            {1248,203},{1250,203},{1257,205},{1258,205},{1264,203},{1265,205},
            {1266,205},{1271,205},{1278,203},{1279,203},{1285,203},{1286,205},
            {1287,203},{1290,203},{1299,205},{1300,203},{1301,205},{1303,205},
            {1314,203},{1315,203},{1321,203},{1322,205},{1325,205},{1326,203},
            {1329,205},{1331,203},{1332,203},{1333,203},{1334,203},{1341,205},
            {1342,205},{1345,205},{1352,203},{1353,203},{1359,203},{1360,203},
            {1368,205},{1369,205},{1372,205},{1374,205},{1379,203},{1381,205},
            {1384,203},{1388,203},{1394,205},{1395,205},{1398,205},{1402,205},
            {1405,205},{1411,203},{1412,205},{1418,205},{1424,203},{1425,205},
            {1431,203},{1432,205},{1435,205},{1442,203},{1443,203},{1449,203},
            {1452,203},{1454,203},{1460,203},{1466,203},{1467,203},{1470,203},
            {1476,203},{1479,203},{1482,203},{1486,203},{1492,203},{1493,203},
            {1503,205},{1504,203},{1506,205},{1507,205},{1508,205},{1515,203},
            {1516,203},{1520,203},{1527,205},{1528,205},{1529,205},{1530,205},
            {1537,203},{1538,203},{1540,203},{1546,203},{1549,205},{1550,203},
            {1555,203},{1561,203},{1562,203},{1565,203},{1571,203},{1574,203},
            {1580,203},{1581,203},{1587,203},{1588,203},{1598,205},{1599,203},
            {1603,205},{1604,205},{1614,203},{1620,205},{1626,203},{1629,205},
            {1637,203},{1638,203},{1640,205},{1646,205},{1655,203},{1656,203},
            {1663,205},{1664,205},{1666,203},{1667,203},{1668,205},{1676,203},
            {1678,205},{1679,205},{1682,203},{1687,205},{1689,203},{1690,203},
            {1693,205},{1726,203},{1728,205},{1729,205},{1732,205},{1733,203},
            {1739,203},{1740,205},{1768,203},{1769,205},{1777,205},{1779,203},
            {1780,203},{1783,205},{1797,205},{1798,205},{1799,203},{1803,203},
            {1804,205},{1817,205},{1819,203},{1820,203},{1823,205},{1829,203},
            {1830,205},{1881,203},{1882,205},{1887,203},{1888,205},{1893,203},
            {1895,205},{1896,205},{1898,205},{1899,203},{1912,205},{1914,203},
            {1915,203},{1921,205},{1922,205},{1926,205},{1927,203},{1928,205},
            {1930,203},{1931,203},{1934,203},{1935,205},{1938,203},{1940,205},
            {1941,205},{1944,203},{1948,203},{1949,205},{1967,203},{1969,205},
            {1970,205},{1973,203},{1977,205},{1979,205},{1984,203},{1985,205},
            {1988,203},{1991,203},{1992,205},{2001,203},{2002,205},{2008,203},
            {2010,205},{2011,205}
        };
        Scenario success;
        success.name = "raft_success";
        success.seed = 0x12345678u;
        success.keys = base;
        success.keys.push_back(kKeySpace); // keeps key-poll loop live until raft end
        success.raftStopAtEnd = true;
        success.gamesRec = gr;
        for (auto& kv : kSuccessKeys) {
            success.raftKeys[kv[0]] = kv[1];
            success.raftCaptures.insert(kv[0]);
        }
        for (int f = 1; f <= 2019; ++f) success.raftCaptures.insert(f);
        scenarios.push_back(std::move(success));

        Scenario failure;
        failure.name = "raft_failure";
        failure.seed = 0x12345678u;
        failure.keys = base;
        // 8 collision popups (last one is the all-dead pair) plus the first
        // game-over prompt.
        for (int i = 0; i < 9; ++i) failure.keys.push_back(kKeySpace);
        failure.gamesRec = gr;
        failure.raftStopAtEnd = true;
        for (int f = 1; f <= 200; ++f) failure.raftCaptures.insert(f);
        // Original UARRIVAL 0x07CE0:0x3C1F/0x3C2D FillPoly(3, ...) draws the
        // two river-bank triangles; first raft frame is frame 11.
        failure.polygonChecks.push_back({"raft_left_bank_fillpoly", 11,
                                         0, 0, 190, 95, 199, 3000});
        failure.polygonChecks.push_back({"raft_right_bank_fillpoly", 11,
                                         98, 89, 319, 199, 199, 3000});
        scenarios.push_back(std::move(failure));

        // Same all-dead raft failure without stopping at raft end, then the
        // 0x7ce0:0xf37 death/tombstone/epitaph flow (N branch).
        Scenario deathNo;
        deathNo.name = "death_raft_no_epitaph";
        deathNo.seed = 0x12345678u;
        deathNo.keys = base;
        for (int i = 0; i < 9; ++i) deathNo.keys.push_back(kKeySpace);
        deathNo.keys.push_back(kKeySpace); // initial tombstone SPACE
        deathNo.keys.push_back('N'); deathNo.keys.push_back(kKeyEnter);
        deathNo.keys.push_back(kKeySpace); // all-died SPACE
        deathNo.gamesRec = gr;
        for (int f = 1; f <= 200; ++f) deathNo.raftCaptures.insert(f);
        scenarios.push_back(std::move(deathNo));

        Scenario deathYes;
        deathYes.name = "death_raft_epitaph";
        deathYes.seed = 0x12345678u;
        deathYes.keys = base;
        for (int i = 0; i < 9; ++i) deathYes.keys.push_back(kKeySpace);
        deathYes.keys.push_back(kKeySpace);
        deathYes.keys.push_back('Y'); deathYes.keys.push_back(kKeyEnter);
        for (unsigned char c : std::string("RIP")) deathYes.keys.push_back((int)c);
        deathYes.keys.push_back(kKeyEnter);
        deathYes.keys.push_back('N'); deathYes.keys.push_back(kKeyEnter);
        deathYes.keys.push_back(kKeySpace);
        deathYes.gamesRec = gr;
        for (int f = 1; f <= 200; ++f) deathYes.raftCaptures.insert(f);
        scenarios.push_back(std::move(deathYes));
        Scenario deathChange;
        deathChange.name = "death_raft_epitaph_change";
        deathChange.seed = 0x12345678u;
        deathChange.keys = base;
        for (int i = 0; i < 9; ++i) deathChange.keys.push_back(kKeySpace);
        deathChange.keys.push_back(kKeySpace);
        deathChange.keys.push_back('Y'); deathChange.keys.push_back(kKeyEnter);
        for (unsigned char c : std::string("RIP")) deathChange.keys.push_back((int)c);
        deathChange.keys.push_back(kKeyEnter);
        deathChange.keys.push_back('Y'); deathChange.keys.push_back(kKeyEnter);
        for (unsigned char c : std::string("OK")) deathChange.keys.push_back((int)c);
        deathChange.keys.push_back(kKeyEnter);
        deathChange.keys.push_back('N'); deathChange.keys.push_back(kKeyEnter);
        deathChange.keys.push_back(kKeySpace);
        deathChange.gamesRec = gr;
        for (int f = 1; f <= 200; ++f) deathChange.raftCaptures.insert(f);
        scenarios.push_back(std::move(deathChange));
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
            if (std::string(pr.first) == "ford")
                scenarios.back().checkRiverAnimation = true;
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
    // Full river crossing option/outcome matrix, validating both the
    // immediate choices and the multi-frame PlayCrossingAnimation sequence.
    {
        auto riverSave = [&](int lm, double rv) {
            auto gr = makeSave(lm, kLandmarks[lm].next, kLandmarks[lm].distance);
            real48ToBytes(Real48::fromDouble(rv), &gr[0x64]);
            real48ToBytes(Real48::fromDouble(rv), &gr[0x6a]);
            return gr;
        };
        auto riverBase = []() {
            return std::vector<int>{'1', kKeyEnter, 'Y', kKeyEnter, kKeySpace,
                                    '1', kKeyEnter, kKeySpace};
        };
        auto addRiver = [&](const char* name, int lm, double rv, uint32_t seed,
                            const std::vector<int>& extra, bool animation) {
            auto gr = riverSave(lm, rv);
            auto keys = riverBase();
            keys.insert(keys.end(), extra.begin(), extra.end());
            scenarios.push_back({name, seed, keys, gr});
            scenarios.back().checkRiverAnimation = animation;
        };

        // Ford: wet supplies (2.5 <= depth < 3), shallow success is covered
        // by shallow_kansas_ford and deep loss/drowning by
        // party_member_death_river_drown.  Big Blue hazard 1 (stuck/not
        // stuck) and Snake hazard 2 (overturn/no overturn) complete ford.
        addRiver("river_ford_wet_supplies", 1, 0.75, 0x12345678u, {'1', kKeyEnter}, true);
        addRiver("river_ford_bigblue_stuck", 2, 0.0, 0x12345679u, {'1', kKeyEnter}, true);
        addRiver("river_ford_bigblue_nostuck", 2, 0.0, 0x12345678u, {'1', kKeyEnter}, true);
        addRiver("river_ford_snake_rough", 12, -2.0, 0x12345678u, {'1', kKeyEnter}, true);
        addRiver("river_ford_snake_overturn_loss", 12, -2.0, 0x1234567au, {'1', kKeyEnter}, true);
        addRiver("river_ford_snake_overturn_noloss", 12, -2.0, 0x1234568cu, {'1', kKeyEnter}, true);

        // Caulk/float: too-shallow rejection is covered by
        // shallow_kansas_caulk; exercise safe float and tipped-over loss.
        addRiver("river_float_success", 9, 0.0, 0x12345678u, {'2', kKeyEnter}, true);
        addRiver("river_float_tipped", 9, 0.0, 0x1234567cu, {'2', kKeyEnter}, true);

        // Ferry: shallow rejection and insufficient cash are covered by
        // shallow_kansas_ferry / ferry_no_cash; exercise safe and broke-loose.
        addRiver("river_ferry_success", 9, 0.0, 0x12345678u,
                 {'3', kKeyEnter, 'Y', kKeyEnter}, true);
        addRiver("river_ferry_broke_loose", 9, 6.0, 0x1234567fu,
                 {'3', kKeyEnter, 'Y', kKeyEnter}, true);

        // Guide: no-clothing/decline are covered by guide_no_clothing and
        // continue_lm_12_guide_no; add accepted shallow ford and deep float.
        addRiver("river_guide_accept_ford", 12, -2.0, 0x12345678u,
                 {'3', kKeyEnter, 'Y', kKeyEnter, kKeySpace}, true);
        addRiver("river_guide_accept_float", 12, 1.0, 0x12345678u,
                 {'3', kKeyEnter, 'Y', kKeyEnter, kKeySpace}, true);

        // Wait/camp option completion and all three information pages.
        addRiver("river_wait_complete", 1, 0.0, 0x12345678u,
                 {'4', kKeyEnter, kKeySpace}, false);
        addRiver("river_info_pages", 1, 0.0, 0x12345678u,
                 {'5', kKeyEnter, kKeySpace, kKeySpace, kKeySpace}, false);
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
        scenarios.back().checkMapDisplay = true;
        gr[0x70] = 0; gr[0x71] = 0; gr[0x72] = 0; gr[0x82] = 0;
        gr[0x85] = 0; gr[0x86] = 0; gr[0x87] = 83; gr[0x88] = 2;
        scenarios.push_back({"map_blank_route", 0x12345678u, k, gr});
        scenarios.back().checkMapDisplay = true;
    }

    {
        static const char* kTransitionScenarios[] = {
            "main_menu_learn_sound", "top_ten_screen", "top_ten_points_pages",
            "management_options", "management_erase_topten",
            "management_erase_tombstones", "management_erase_savedgames_none",
            "management_erase_savedgames_all", "calibration_no_joystick",
            "new_game_banker_setup", "occupation_advice", "month_advice",
            "travel_supplies", "travel_pace", "travel_rations", "travel_rest",
            "travel_store", "travel_store_buy_food", "travel_map", "travel_talk",
            "travel_trade", "travel_menu_all_at_store_landmark",
            "travel_menu_all_between_landmarks", "arrival_lm01_yes",
            "victory_carpenter", "victory_from_save_lm17",
            "death_raft_no_epitaph", "death_raft_epitaph", "raft_success",
            "dalles_barlow_prompt", "continue_lm_01_rivermenu",
            "river_info_pages", "shallow_kansas_ford", "branch_lm07_choice1",
            "branch_lm07_map", "event_gravesite_yes", "event_badwater",
            "map_history_route"
        };
        for (auto& sc : scenarios) {
            for (const char* name : kTransitionScenarios) {
                if (sc.name == name) {
                    sc.checkTransitions = true;
                    break;
                }
            }
        }
    }

    if (const char* listEnv = std::getenv("OT_LIST_SCENARIOS")) {
        (void)listEnv;
        for (const auto& sc : scenarios)
            std::printf("%s\n", sc.name.c_str());
        return 0;
    }
    std::vector<const Scenario*> selected;
    const char* filter = std::getenv("OT_SCENARIO");
    if (filter && *filter) {
        std::vector<std::string> tokens;
        std::stringstream ss(filter);
        std::string tok;
        while (std::getline(ss, tok, ','))
            if (!tok.empty()) tokens.push_back(tok);
        for (const auto& sc : scenarios) {
            for (const auto& t : tokens) {
                if (scenarioMatches(sc.name, t)) {
                    selected.push_back(&sc);
                    break;
                }
            }
        }
        if (selected.empty()) {
            std::fprintf(stderr, "OT_SCENARIO=%s matched no scenarios\n", filter);
            return 2;
        }
    } else {
        for (const auto& sc : scenarios)
            selected.push_back(&sc);
    }

    int jobs = 1;
#ifndef _WIN32
    jobs = (int)std::thread::hardware_concurrency();
    if (jobs < 1) jobs = 1;
    if (jobs > 8) jobs = 8;
    if (const char* j = std::getenv("OT_JOBS")) {
        jobs = std::atoi(j);
        if (jobs < 1) jobs = 1;
    }
    if (selected.size() == 1) jobs = 1;
#else
    (void)sourceDir;
    (void)unpacked;
#endif
    auto tStart = std::chrono::steady_clock::now();
    std::vector<std::string> failed;
#ifndef _WIN32
    if (jobs > 1 && selected.size() > 1) {
        std::fprintf(stderr, "Running %zu scenarios with %d parallel workers\n",
                     selected.size(), jobs);
        std::map<pid_t, size_t> active;
        size_t next = 0;
        while (next < selected.size() || !active.empty()) {
            while (next < selected.size() && active.size() < (size_t)jobs) {
                pid_t pid = fork();
                if (pid == 0) {
                    setvbuf(stdout, nullptr, _IOLBF, 0);
                    setvbuf(stderr, nullptr, _IOLBF, 0);
                    bool ok = runScenario(*selected[next], sourceDir, unpacked, pal);
                    std::fflush(stdout);
                    std::fflush(stderr);
                    _exit(ok ? 0 : 1);
                } else if (pid < 0) {
                    std::fprintf(stderr, "fork failed; running %s in-process\n",
                                 selected[next]->name.c_str());
                    if (!runScenario(*selected[next], sourceDir, unpacked, pal))
                        failed.push_back(selected[next]->name);
                    ++next;
                } else {
                    active[pid] = next;
                    ++next;
                }
            }
            if (!active.empty()) {
                int status = 0;
                pid_t done = waitpid(-1, &status, 0);
                if (done <= 0)
                    break;
                auto it = active.find(done);
                if (it != active.end()) {
                    bool passed = WIFEXITED(status) && WEXITSTATUS(status) == 0;
                    if (!passed)
                        failed.push_back(selected[it->second]->name);
                    active.erase(it);
                }
            }
        }
    } else
#endif
    {
        for (const Scenario* sc : selected) {
            if (!runScenario(*sc, sourceDir, unpacked, pal))
                failed.push_back(sc->name);
        }
    }
    double elapsedSec = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - tStart).count();
    if (!failed.empty()) {
        std::fprintf(stderr, "playthrough validation failed: %zu/%zu scenarios failed (%.1fs):",
                     failed.size(), selected.size(), elapsedSec);
        for (const auto& n : failed)
            std::fprintf(stderr, " %s", n.c_str());
        std::fprintf(stderr, "\n");
        return 1;
    }
    std::printf("all playthroughs pixel-perfect (%zu scenarios, %.1fs)\n",
                selected.size(), elapsedSec);
    return 0;
}
