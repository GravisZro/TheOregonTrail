#include "raft.h"
#include "game.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <cstring>

namespace raft {

namespace {
const FloatRect kMainRects[14] = {
    {148, 85, 20, 1}, {140, 83, 32, 1}, {140, 81, 36, 1}, {140, 79, 40, 1},
    {144, 77, 40, 1}, {148, 75, 36, 1}, {148, 73, 36, 1}, {148, 66, 32, 6},
    {148, 64, 32, 1}, {152, 60, 24, 3},
    {188, 59, 20, 9}, {188, 70, 20, 9}, {80, 68, 24, 23}, {108, 67, 28, 31},
};
const FloatRect kSplashRects[5] = {
    {188, 83, 12, 5}, {188, 83, 16, 9}, {188, 83, 20, 13},
    {188, 83, 20, 17}, {180, 83, 28, 22},
};
const int kXOffsets[10] = {8, 0, 0, 0, 4, 8, 8, 8, 8, 12};
const int kYOffsets[10] = {23, 21, 19, 17, 15, 13, 11, 9, 2, 0};

inline int halfTrunc(int v) { return v / 2; }
// Round((v) * 0.5) as done by real multiply 0x80 then 0xb20.
inline int roundHalfPos(int v) { return (v >= 0) ? ((v + 1) / 2) : -(((-v) + 1) / 2); }

const char* kPluralLabels[7] = {
    "oxen", "sets of clothing", "bullets", "wagon wheels", "wagon axles",
    "wagon tongues", "pounds of food"
};
const char* kSingularLabels[7] = {
    "ox", "set of clothing", "bullet", "wagon wheel", "wagon axle",
    "wagon tongue", "pound of food"
};
} // namespace

bool mainRect(int index, FloatRect& out) {
    if (index < 0 || index >= 14) return false;
    out = kMainRects[index];
    return true;
}
bool splashRect(int index, FloatRect& out) {
    if (index < 0 || index >= 5) return false;
    out = kSplashRects[index];
    return true;
}
bool waveOffset(int index, int& ox, int& oy) {
    if (index < 0 || index >= 10) return false;
    ox = kXOffsets[index]; oy = kYOffsets[index];
    return true;
}

std::string resourceLossLine(int idx, int count) {
    if (idx < 0 || idx > 6) return "";
    const char* label = (count == 1) ? kSingularLabels[idx] : kPluralLabels[idx];
    return std::to_string(count) + " " + label;
}

bool collisionGeometry(const Obj& raftObj, const Obj& obst, int& outFront, int& outState) {
    outFront = 0;
    outState = 0;
    int u = obst.x + 0x13 - raftObj.x;
    int v = raftObj.yb - obst.yb + 8;
    if (u < 0 || u > 0x32) return false;
    if (v < 0 || v > 0x24) return false;
    outState = 1;
    bool c1 = (v + 5) > halfTrunc(u - 0x13);
    bool c2 = (2 * v + u) > 0x0b;
    bool c3 = (v - 0x0b) < halfTrunc(u);
    bool c4 = (v - 0x0a) < (0x10 - halfTrunc(u - 0x1b));
    if (!(c1 && c2 && c3 && c4)) return false;
    outState = 2;
    // Compare Real(v) against Real(u)/2 (0x351b..0x3549).
    if (2 * v <= u) outFront = 1;
    return true;
}

void Simulation::emitFill(int x1, int y1, int x2, int y2, int color) {
    Op op; op.type = Op::FillRect;
    op.x1 = std::min(x1, x2); op.x2 = std::max(x1, x2);
    op.y1 = std::min(y1, y2); op.y2 = std::max(y1, y2);
    op.color = color;
    ops_.push_back(op);
}
void Simulation::emitLine(int x1, int y1, int x2, int y2, int color) {
    Op op; op.type = Op::Line;
    op.x1 = x1; op.y1 = y1; op.x2 = x2; op.y2 = y2; op.color = color;
    ops_.push_back(op);
}
void Simulation::emitSprite(const FloatRect& r, int dx, int dy, int keyColor, bool expand) {
    Op op; op.type = Op::Sprite;
    op.sx = r.x; op.sy = r.y;
    // 0x24d6:0x3ea passes destX+rect.w / destY+rect.h to the blit and treats
    // the rectangle corners as inclusive, so directly-blitted wave sprites are
    // one pixel wider and taller than the stored table extents.  The four
    // pre-extracted special sprites keep the stored extents.
    op.sw = r.w + (expand ? 1 : 0); op.sh = r.h + 1;
    op.dx = dx; op.dy = dy;
    op.keyColor = keyColor;
    ops_.push_back(op);
}

void Simulation::start(Game& game, Rng rng, RngReal rngReal) {
    game_ = &game;
    rng_ = std::move(rng);
    if (rngReal) rngReal_ = std::move(rngReal);
    else rngReal_ = []() { return Real48::fromInt(1); };
    ops_.clear();
    keyQueue_.clear();
    for (int i = 0; i < 9; ++i) objs_[i] = Obj{};
    aliveOrder_.clear();
    for (int i = 0; i < (int)game.party.size(); ++i)
        if (game.party[i].alive) aliveOrder_.push_back(i);

    // 0x412e color setup using VGA mode (DS:0x179a = 1).
    vga_ = true;
    bgColor_ = vga_ ? 0x85 : 1;
    lineColor_ = vga_ ? 0xc7 : 0;

    // 0x3b21 initialization.
    emitFill(0, 0, 319, 199, bgColor_);
    // 0x7ce0:0x3c16/0x3c24 fill the two river-bank triangles with lineColor
    // using the 3-point arrays at DS:0x5ee and DS:0x5e2.
    for (int y = 0; y <= 95; ++y) {
        int xr = 190 - 2 * y;
        if (xr < 0) xr = 0;
        emitFill(0, y, xr, y, lineColor_);
    }
    for (int y = 89; y <= 199; ++y) {
        int xl = (y <= 198) ? (318 - 2 * (y - 89)) : 99;
        emitFill(xl, y, 319, y, lineColor_);
    }
    for (int i = 2; i <= 5; ++i) objs_[i] = Obj{};
    p66_ = 0x64;
    p68_ = 0x59;
    p6a_ = 0xbe;
    p6c_ = 0x5f;

    // Raft (object 0).
    objs_[0].frame = 0;
    objs_[0].x = 0xbe;
    objs_[0].yb = 0x73;
    objs_[0].xr = 0xe1;
    objs_[0].yt = 0x59;

    // Object 8 (trail / landing, frame 13).
    objs_[8].frame = 13;
    objs_[8].x = p66_ + 0x3e;
    objs_[8].yb = 0xc7;
    objs_[8].xr = objs_[8].x + 0x21;
    objs_[8].yt = 0xc7 - 0x1f;
    objs_[8].active = 0;

    // Object 7 (direction sign, frame 12).
    objs_[7].frame = 12;
    objs_[7].x = p66_ + 0x2e;
    objs_[7].yb = 0xc7;
    objs_[7].xr = objs_[7].x + 0x19;
    objs_[7].yt = 0xc7 - 0x16;
    objs_[7].active = 0;

    curSteer_ = 0;
    targetSteer_ = -1;
    f6_ = -12;
    f4_ = 1;
    fd_ = false;
    fe_ = false;
    landingFlag_ = false;
    fb_ = fc_ = false;
    done_ = landed_ = allDead_ = false;
    lostCount_ = 0;

    drawScene();
}

void Simulation::queueKey(int keyCode) { keyQueue_.push_back(keyCode); }

void Simulation::drawScene() {
    int lastX = 0, lastY = 0;
    const Obj& raftObj = objs_[0];
    for (int i = 0; i <= 9; ++i) {
        FloatRect r = kMainRects[i];
        int x = raftObj.x + kXOffsets[i] - 2;
        int y = raftObj.yb - 0x1a + kYOffsets[i] - r.h;
        emitSprite(r, x, y);
        lastX = x; lastY = y;
    }
    if (lastY < 0x32) {
        int count = 0x35 - lastY;
        if (count >= 0) {
            for (int k = count; ; --k) {
                int x1 = raftObj.x - 4;
                int y1 = p6c_ - halfTrunc(x1) - k;
                int x2 = raftObj.xr;
                int y2 = p6c_ - halfTrunc(x2) - k - 1;
                emitLine(x1, y1, x2, y2, lineColor_);
                if (k == 0) break;
            }
        }
        if (lastY < 0x26) {
            int cnt = roundHalfPos(0x26 - lastY);
            if (vga_) ++lastY;
            if (cnt >= 1) {
                FloatRect r;
                int idx = std::max(0, std::min(4, cnt));
                if (splashRect(idx, r)) {
                    for (int n = 0; n < cnt; ++n) emitSprite(r, lastX, lastY);
                }
            }
        }
    }
    if (raftObj.yb + 9 > 0x84) {
        int count = raftObj.yb + 9 - 0x84;
        if (count >= 0) {
            for (int k = count; ; --k) {
                int x1 = raftObj.x - 0x0c;
                int y1 = k + 0xc7 - halfTrunc(x1 - p66_);
                int x2 = raftObj.xr + 8;
                int y2 = k + 0xc7 - halfTrunc(x2 - p66_);
                emitLine(x1, y1, x2, y2, lineColor_);
                if (k == 0) break;
            }
        }
        int x1 = raftObj.x - 0x0a;
        int y1 = 0xc7 - halfTrunc(raftObj.x - 0x0c - p66_);
        int x2 = raftObj.xr + 6;
        int y2 = 0xc7 - halfTrunc(raftObj.xr + 8 - p66_);
        emitLine(x1, y1, x2, y2, lineColor_);
    }
}

void Simulation::moveRaft(int delta) {
    if (std::abs(delta) > 1) delta = delta / 2; // C truncation toward zero
    objs_[0].yb += delta;
    objs_[0].yt += delta;
    objs_[0].x += 2 * delta;
    objs_[0].xr += 2 * delta;
    if (delta != 0) {
        drawScene();
    } else {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    }
}

void Simulation::handleKey(int key) {
    if (key == 0) return;
    bool left = false, right = false;
    // 0x3d89: left group 0xc8/0x38, 0xc7/0x37, 0xcb/0x34, 0x3c/0x2c
    if (key == 0xc8 || key == 0x38 || key == 0xc7 || key == 0x37 ||
        key == 0xcb || key == 0x34 || key == 0x3c || key == 0x2c) left = true;
    if (key == 0xd0 || key == 0x32 || key == 0xd1 || key == 0x33 ||
        key == 0xcd || key == 0x36 || key == 0x3e || key == 0x2e) right = true;
    if (!left && !right) return;
    int oldTarget = targetSteer_;
    if (left) --targetSteer_;
    else ++targetSteer_;
    if (targetSteer_ < -1) targetSteer_ = -1;
    if (targetSteer_ > 1) targetSteer_ = 1;
    if (targetSteer_ != curSteer_) f6_ = 0;
    (void)oldTarget;
}

bool Simulation::rectsOverlap(const Obj& a, const Obj& b) const {
    // Original 0x7ce0:0x2a16 with Obj words [left,bottom,right,top].
    if (b.x > a.xr) return false;
    if (b.yt > a.yb) return false;
    if (a.x > b.xr) return false;
    if (a.yt > b.yb) return false;
    return true;
}

void Simulation::removeObstacle(int idx) {
    Obj& o = objs_[idx];
    int x2 = std::min(o.xr, 0x13f);
    int yt = std::max(o.yt, 0);
    if (x2 != o.xr || yt != o.yt) {
        emitFill(o.x, yt, x2, o.yb, bgColor_);
    } else {
        // 0x3554 passes bar(obj.x, obj.yt, obj.xr, obj.yb)
        emitFill(o.x, yt, x2, o.yb, bgColor_);
    }
    o.xr = o.x = o.yb = o.yt = 0; // zeros field4, field0, field6, field2
}

void Simulation::collision(int idx, int& outFront, int& outState) const {
    collisionGeometry(objs_[0], objs_[idx], outFront, outState);
}

void Simulation::updateObstacles() {
    int freeSlot = 0;
    for (int i = 2; i <= 5; ++i) {
        if (objs_[i].xr == 0) freeSlot = i;
    }
    static const uint8_t kRaw004[6] = {0x7c,0x71,0x3d,0x0a,0xd7,0x23};
    Real48 gate = rngReal_();
    Real48 c04; std::memcpy(c04.b, kRaw004, 6);
    if (Real48::compare(gate, c04) < 0 && freeSlot > 0) {
        while (true) {
            int frame = rng_(2) + 10;
            int type = rng_(2);
            Obj& o = objs_[freeSlot];
            o.frame = frame;
            if (type == 0) {
                o.x = 0;
                o.xr = 0x14;
                int y = rng_(0xb4 - p6c_) + p6c_ + 0x14;
                o.yb = y;
                o.yt = y - 0x13;
            } else if (type == 1) {
                o.x = rng_(p66_ - 0x14);
                o.xr = o.x + 0x14;
                o.yb = 0xc7;
                o.yt = 0xc7 - 0x13;
            }
            bool ok = true;
            for (int j = 2; j <= 5; ++j) {
                if (j == freeSlot) continue;
                if (objs_[j].xr == 0) continue;
                if (rectsOverlap(o, objs_[j])) { ok = false; break; }
            }
            if (ok) break;
        }
    }
    lostCount_ = 0; // DS:0x177a reset at 0x3781
    for (int i = 2; i <= 5; ++i) {
        Obj& o = objs_[i];
        if (o.xr == 0) continue;
        o.x += 2;
        o.xr += 2;
        o.yb -= 1;
        o.yt -= 1;
        if (o.xr > 0x13f || o.yt < 0) {
            removeObstacle(i);
            continue;
        }
        int outFront = 0, outState = 0;
        collision(i, outFront, outState);
        FloatRect r2;
        int frame = (o.frame == 10) ? 10 : 11;
        if (mainRect(frame, r2)) emitSprite(r2, o.x, o.yb - r2.h, -1, false);
        if (outState > 0 && outFront == 0) drawScene();
        if (outState == 2) {
            Damage d = buildDamage(i);
            Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
            if (allDead_ || game_->gameOver) return;
            removeObstacle(i);
            drawScene();
        }
    }
}

void Simulation::updateSpecial(int idx) {
    Obj& o = objs_[idx];
    if (o.xr > 0x13d) {
        o.active = 0;
        emitFill(o.x, o.yt, 0x13f, o.yb, lineColor_);
        return;
    }
    FloatRect r;
    if (mainRect(o.frame, r)) emitSprite(r, o.x, o.yb - r.h, -1, false);
    o.x += 2;
    o.xr += 2;
    o.yt -= 1;
    o.yb -= 1;
}

void Simulation::updateSpecials() {
    Obj& sign = objs_[7];
    if (sign.active == 0) {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    } else {
        updateSpecial(7);
        if (sign.active == 0) {
            sign.x = p66_ + 0x2e;
            sign.yb = 0xc7;
            sign.xr = sign.x + 0x17; // 0x32fa reset uses 0x17 (setup used 0x19)
            sign.yt = 0xc7 - 0x16;
        }
    }
    if (landingFlag_) {
        updateSpecial(8);
    } else {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    }
}

void Simulation::killAllParty() {
    for (int i = 0; i < (int)game_->party.size(); ++i) {
        game_->party[i].alive = false;
        game_->party[i].health = 0;
    }
    allDead_ = true;
}

void Simulation::removePartySlot(int idx) {
    // 0x10490:0x2fcb: drowning the leader sets the all-dead flag; otherwise
    // move the last active party member into the vacated slot and mark the
    // trailing slot dead.
    if (idx == 0 && game_->aliveCount() <= 1) {
        if (!game_->party.empty()) {
            game_->party[0].alive = false;
            game_->party[0].health = 0;
        }
        allDead_ = true;
        game_->gameOver = true;
        game_->won = false;
        game_->deathMessage = "Everyone in the party\\has died.";
        return;
    }
    int last = -1;
    for (int i = (int)game_->party.size() - 1; i >= 0; --i)
        if (game_->party[i].alive) { last = i; break; }
    if (last < 0) return;
    if (idx == 0) { allDead_ = true; }
    if (idx == last) {
        game_->party[last].alive = false;
        game_->party[last].health = 0;
        return;
    }
    Person moved = game_->party[last];
    moved.alive = true;
    game_->party[idx] = moved;
    game_->party[last].alive = false;
    game_->party[last].health = 0;
}

void Simulation::drownParty(const Real48& threshold) {
    static const uint8_t zeroBytes[6] = {0,0,0,0,0,0};
    Real48 zero; std::memcpy(zero.b, zeroBytes, 6);
    int n = game_->aliveCount();
    if (n <= 0) return;
    int start = (n > 1) ? 1 : 0;
    Real48 th = threshold;
    for (int idx = n - 1; idx >= start; --idx) {
        // 0x10490:0x3325 compares random_real() against the loss probability
        // for each party slot from the last active slot down to slot 1 (or
        // slot 0 when only the leader remains).
        Real48 rv = rngReal_();
        if (Real48::compare(rv, th) < 0) {
            std::string name;
            if (idx >= 0 && idx < (int)game_->party.size())
                name = game_->party[idx].name;
            pendingLines_.push_back(name + " (drowned)\\");
            removePartySlot(idx);
            ++lostCount_;
            if (lostCount_ > 9) {
                th = zero;
            }
        }
    }
}

void Simulation::loseOxen(const Real48& threshold) {
    // 0x10490:0x3426: round current oxen, roll once per ox, lose one per hit.
    int n = game_->oxen;
    int lost = 0;
    for (int i = 1; i <= n; ++i) {
        Real48 rv = rngReal_();
        if (Real48::compare(rv, threshold) < 0) ++lost;
    }
    if (lost > 0) {
        if (lost == 1) pendingLines_.push_back("1 ox\\");
        else if (lost >= 2 && lost <= 20)
            pendingLines_.push_back(std::to_string(lost) + " oxen\\");
        ++lostCount_;
        game_->oxen = std::max(0, game_->oxen - lost);
    }
}

void Simulation::loseSupplies(const Real48& threshold) {
    int* fields[7] = {
        &game_->oxen, &game_->clothing, &game_->bullets, &game_->wheels,
        &game_->axles, &game_->tongues, &game_->food
    };
    // 0x10490:0x358f loops supply items 1..6 (clothing..food), rolling one
    // random_real for each non-zero item and one random_int for the amount.
    for (int idx = 1; idx <= 6; ++idx) {
        int val = *fields[idx];
        if (val <= 0) continue;
        Real48 rv = rngReal_();
        if (Real48::compare(rv, threshold) < 0) {
            int lost = rng_(val) + 1;
            *fields[idx] = val - lost;
            pendingLines_.push_back(resourceLossLine(idx, lost) + "\\");
            ++lostCount_;
        }
    }
}

Damage Simulation::buildDamage(int code) {
    Damage d;
    d.code = code;
    pendingLines_.clear();
    auto rb = [](uint8_t a, uint8_t b, uint8_t c, uint8_t d0,
                 uint8_t e, uint8_t f) {
        Real48 r; r.b[0]=a; r.b[1]=b; r.b[2]=c; r.b[3]=d0; r.b[4]=e; r.b[5]=f;
        return r;
    };
    // 0x7ce0:0x2f03 calls 0x10490:0x2f2d for every outcome except missed
    // landing (crash animation/sound, or a 500 ms pause when sound is off).
    if (code != 8) {
        if (!game_->soundOn) {
            Op delay; delay.type = Op::Delay; delay.ms = 500; ops_.push_back(delay);
        } else {
            // 0x10490:0x2f2d plays three crash-sound bursts through
            // 0x10490:0x1161.  Each burst makes 4 random_int calls per outer
            // loop iteration (n = |freq2 - freq1|); those calls advance the
            // shared game PRNG even though only sound timing is affected.
            auto burst = [&](int outer, int n) {
                for (int i = 0; i <= outer; ++i)
                    for (int j = 0; j < 4; ++j) (void)rng_(n);
            };
            burst(0x2bc, 0x898 - 0xc8);
            burst(0x7d0, 0x2710 - 0x7d0);
            burst(0x3e8, 0x4e20 - 0xbb8);
            Op b1; b1.type = Op::Beep; b1.freq = 700; b1.ms = 60; ops_.push_back(b1);
            Op b2; b2.type = Op::Beep; b2.freq = 4000; b2.ms = 60; ops_.push_back(b2);
            Op b3; b3.type = Op::Beep; b3.freq = 8000; b3.ms = 60; ops_.push_back(b3);
        }
    }
    if (code >= 2 && code <= 5) {
        // 0.6 / 0.6 / 0.7 Real48 thresholds.
        drownParty(rb(0x80,0x9a,0x99,0x99,0x99,0x19));
        loseOxen(rb(0x80,0x9a,0x99,0x99,0x99,0x19));
        loseSupplies(rb(0x80,0x33,0x33,0x33,0x33,0x33));
    } else if (code == 9) {
        // 0.15 / 0.30 / 0.5 from 0x2fbb..0x2fee.
        drownParty(rb(0x7e,0x9a,0x99,0x99,0x99,0x19));
        loseOxen(rb(0x7f,0x9a,0x99,0x99,0x99,0x19));
        loseSupplies(rb(0x80,0x00,0x00,0x00,0x00,0x00));
    } else if (code == 8) {
        loseSupplies(rb(0x80,0x00,0x00,0x00,0x00,0x00));
    }

    std::string intro;
    if (code >= 2 && code <= 5) intro = "The raft has hit a rock.";
    else if (code == 9) intro = "The raft has hit the shore.";
    else if (code == 8) intro = "The raft has missed the landing.";

    d.lossLines = pendingLines_;
    for (const auto& ln : d.lossLines) d.lossList += ln;

    if (lostCount_ > 9) {
        d.destroyed = true;
        d.allDead = true;
        d.mainText = intro + "  The raft is destroyed; everything has been lost.";
        d.lossLines.clear();
        d.lossList = "\\"; // 0x2e9c single separator byte
        killAllParty();
        allDead_ = true;
        game_->gameOver = true;
        game_->won = false;
        game_->deathMessage = "Everyone in the party\\has died.";
    } else {
        if (code == 8 && d.lossList.empty()) {
            d.lossList = "\\";
            d.lossLines.push_back("");
        }
        if (!d.lossList.empty()) d.mainText = intro + "  You have lost:\\";
        else d.mainText = intro;
        d.allDead = allDead_;
        if (allDead_) {
            game_->gameOver = true;
            game_->won = false;
            game_->deathMessage = "Everyone in the party\\has died.";
        }
    }
    return d;
}

void Simulation::frameStep() {
    if (done_ || allDead_) return;
    int key = 0;
    if (!keyQueue_.empty()) {
        key = keyQueue_.front();
        keyQueue_.erase(keyQueue_.begin());
    }
    handleKey(key);

    if ((f6_ & 1) != 0 || f6_ > 6) {
        int delta = curSteer_ + targetSteer_;
        moveRaft(delta);
        fb_ = (objs_[0].yb > 0x82);
        fc_ = (objs_[0].yt + 0x0e < 0x32);
        if (fc_ || (fb_ && !fe_)) {
            Damage d = buildDamage(9);
            Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
            curSteer_ = -curSteer_;
            if (fb_) targetSteer_ = -1;
            else targetSteer_ = 1;
        }
        if (fb_ && fe_) {
            fd_ = true;
            landed_ = true;
        }
    }

    updateObstacles();
    if (allDead_ || game_->gameOver) {
        done_ = true;
        return;
    }
    if (game_->gameOver) { done_ = true; return; }
    updateSpecials();

    if (f6_ == 6) curSteer_ = targetSteer_;

    if (f4_ % 600 == 0) objs_[7].active = 1;
    if (f4_ == 0x7d0) landingFlag_ = true;
    if (f4_ == 0x7df) fe_ = true;
    if (f4_ == 0x834) {
        Damage d = buildDamage(8);
        Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
        fd_ = true;
        if (allDead_) done_ = true;
    }

    ++f6_;
    ++f4_;
    if (fd_) done_ = true;
    if (allDead_) done_ = true;
}

} // namespace raft
