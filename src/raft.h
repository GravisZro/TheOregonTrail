#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "real48.h"

struct Game;

namespace raft {

struct FloatRect { int x = 0, y = 0, w = 0, h = 0; };

// Tables from FLOAT.PCC / DS:0x522 and DS:0x592.
bool mainRect(int index, FloatRect& out);   // 0..13 (0..9 raft/waves, 10..11 obstacles, 12..13 signs/trail)
bool splashRect(int index, FloatRect& out); // 0..4
bool waveOffset(int index, int& ox, int& oy); // 0..9, DS:0x5ba/0x5ce

struct Obj {
    int x = 0;      // left
    int yb = 0;     // bottom (larger y)
    int xr = 0;     // right
    int yt = 0;     // top (smaller y)
    int frame = 0;  // +8
    uint8_t active = 0; // +10
};

struct Damage {
    int code = 0;
    std::string mainText;
    std::vector<std::string> lossLines;
    // Concatenated loss lines using the original '\\' line separator. The
    // original also uses the single byte "\\" for empty / destroyed lists.
    std::string lossList;
    bool allDead = false;
    bool destroyed = false;
};

// 0x10490:0x3244 resource label formatting (idx 0..6; "N label" without '\\').
std::string resourceLossLine(int idx, int count);

struct Op {
    enum Type { FillRect, Line, Sprite, Delay, DamageOp, Beep };
    Type type = FillRect;
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    int color = 0;
    int sx = 0, sy = 0, sw = 0, sh = 0;
    int dx = 0, dy = 0;
    int keyColor = -1;
    int ms = 0;
    int freq = 0;
    Damage damage;
};

// Faithful C++ port of the Columbia River raft game (image module 0x7ce0
// functions 0x2a83..0x412e).
class Simulation {
public:
    using Rng = std::function<int(int)>;
    using RngReal = std::function<Real48()>;

    void start(Game& game, Rng rng, RngReal rngReal = {});
    void queueKey(int keyCode);
    void frameStep();

    bool finished() const { return done_ || allDead_; }
    bool allDead() const { return allDead_; }
    bool landed() const { return landed_; }
    int frameNumber() const { return f4_; }
    int lostCount() const { return lostCount_; }
    int currentSteer() const { return curSteer_; }
    int targetSteer() const { return targetSteer_; }
    int steeringTimer() const { return f6_; }
    const Obj& object(int index) const { return objs_[index]; }

    std::vector<Op> takeOps() { return std::move(ops_); }
    // Test helper: apply a raft damage outcome with lost counter reset.
    Damage debugDamage(int code) { lostCount_ = 0; return buildDamage(code); }

private:
    void emitFill(int x1, int y1, int x2, int y2, int color);
    void emitLine(int x1, int y1, int x2, int y2, int color);
    void emitSprite(const FloatRect& r, int dx, int dy, int keyColor = -1, bool expand = true);
    void drawScene();
    void moveRaft(int delta);
    bool rectsOverlap(const Obj& a, const Obj& b) const;
    void removeObstacle(int idx);
    void updateObstacles();
    void collision(int idx, int& outFront, int& outState) const;
    void updateSpecial(int idx);
    void updateSpecials();
    void handleKey(int key);
    Damage buildDamage(int code);
    void drownParty(const Real48& threshold);
    void loseOxen(const Real48& threshold);
    void loseSupplies(const Real48& threshold);
    void killAllParty();
    void removePartySlot(int idx);

    Game* game_ = nullptr;
    Rng rng_;
    RngReal rngReal_;
    std::vector<int> aliveOrder_;
    std::vector<int> keyQueue_;
    std::vector<Op> ops_;
    std::vector<std::string> pendingLines_;

    Obj objs_[9];
    bool vga_ = true;
    int bgColor_ = 133;
    int lineColor_ = 199;
    int p66_ = 100;
    int p68_ = 89;
    int p6a_ = 190;
    int p6c_ = 95;
    int curSteer_ = 0;    // P-0x6e
    int targetSteer_ = -1; // P-0x70
    int f6_ = -12;        // P-0xf6
    int f4_ = 1;          // P-0xf4
    bool fd_ = false;     // P-0xfd finished
    bool fe_ = false;     // P-0xfe landing window (frame 2015)
    bool landingFlag_ = false; // P-2 trail object active (frame 2000)
    bool fb_ = false;     // raft bottom > 130
    bool fc_ = false;     // raft top + 14 < 50
    bool done_ = false;
    bool landed_ = false;
    bool allDead_ = false;
    int lostCount_ = 0;   // DS:0x177a
};

// Direct mapping of DS:0x3399 collision geometry (also parity-testable).
bool collisionGeometry(const Obj& raftObj, const Obj& obst, int& outFront, int& outState);

} // namespace raft
