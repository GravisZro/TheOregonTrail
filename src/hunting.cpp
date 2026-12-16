#include "hunting.h"
#include <algorithm>

namespace hunting {

namespace {
struct IRect { int x, y, w, h; };

// DS:0xda frame table, stored from frame -12 (index 0) through frame 11.
const HuntRect kHunterRects[24] = {
    {8, 11, 24, 26},   // -12
    {52, 11, 24, 26},  // -11
    {96, 11, 24, 26},  // -10
    {8, 50, 24, 26},   // -9
    {52, 50, 24, 26},  // -8
    {96, 50, 24, 26},  // -7
    {8, 88, 24, 26},   // -6
    {52, 88, 24, 26},  // -5
    {96, 88, 24, 26},  // -4
    {8, 125, 24, 26},  // -3
    {52, 125, 24, 26}, // -2
    {96, 125, 24, 26}, // -1
    {144, 125, 24, 26},// 0
    {188, 125, 24, 26},// 1
    {232, 125, 24, 26},// 2
    {232, 88, 24, 26}, // 3
    {188, 88, 24, 26}, // 4
    {144, 88, 24, 26}, // 5
    {232, 50, 24, 26}, // 6
    {188, 50, 24, 26}, // 7
    {144, 50, 24, 26}, // 8
    {232, 11, 24, 26}, // 9
    {188, 11, 24, 26}, // 10
    {144, 11, 24, 26}, // 11
};

// DS:0x1c2, 48 entries (24 frames facing right, 24 facing left).
const HuntRect kAnimalRects[48] = {
    {36, 44, 28, 21}, {80, 45, 28, 21}, {120, 46, 28, 21}, {4, 45, 28, 21},
    {36, 24, 32, 14}, {80, 25, 32, 14}, {116, 25, 32, 14}, {4, 25, 32, 14},
    {40, 3, 28, 17}, {80, 3, 28, 17}, {120, 3, 28, 17}, {4, 2, 28, 17},
    {40, 71, 32, 21}, {76, 71, 32, 21}, {112, 71, 32, 21}, {4, 73, 32, 21},
    {32, 98, 16, 10}, {64, 100, 16, 10}, {92, 100, 16, 10}, {4, 99, 16, 10},
    {4, 114, 28, 8}, {32, 116, 28, 8}, {72, 117, 28, 8}, {112, 119, 28, 8},
    {156, 46, 28, 21}, {196, 45, 28, 21}, {236, 44, 28, 21}, {268, 45, 28, 21},
    {156, 25, 32, 14}, {192, 25, 32, 14}, {232, 24, 32, 14}, {268, 25, 32, 14},
    {152, 3, 28, 17}, {192, 3, 28, 17}, {232, 3, 28, 17}, {268, 2, 28, 17},
    {156, 71, 32, 21}, {192, 71, 32, 21}, {228, 71, 32, 21}, {264, 73, 32, 21},
    {116, 99, 16, 10}, {144, 99, 16, 10}, {172, 97, 16, 10}, {280, 100, 16, 10},
    {216, 115, 28, 8}, {184, 116, 28, 8}, {148, 118, 28, 8}, {270, 116, 28, 8},
};

// DS:0x13a terrain object rect table (15 entries).
const HuntRect kTerrainRects[15] = {
    {0, 0, 36, 41}, {0, 48, 36, 39}, {92, 47, 36, 40}, {48, 48, 32, 40},
    {44, 1, 36, 42}, {96, 8, 40, 34}, {208, 4, 48, 13}, {268, 9, 44, 9},
    {272, 54, 46, 13}, {252, 26, 28, 25}, {296, 27, 24, 21}, {212, 28, 24, 19},
    {192, 56, 36, 15}, {236, 56, 32, 14}, {236, 56, 32, 14},
};

// DS:0x344, indexed by angle + 4 (-4..3).
const int kAngleVelocity[8][2] = {
    {0, -4}, {-4, -2}, {-4, 0}, {-4, 2 },
    {0, 4},  {4, 2},   {4, 0},  {4, -2},
};

// DS:0x382..0x3a1, indexed by angle + 4 (-4..3).
const int kMuzzleOffsets[8][2] = {
    {16, -1}, {0, -1}, {0, 6}, {0, 11},
    {5, 26},  {22, 12}, {22, 7}, {23, 0},
};

// DS:0x3a2, six 6-byte records.
struct SpawnRecord { int delayBase, delayRange, meatBase, meatRange; };
const SpawnRecord kSpawnTable[6] = {
    {8, 4, 100, 40},
    {8, 10, 200, 200},
    {10, 4, 1700, 300},
    {6, 4, 120, 30},
    {4, 4, 2, 8},
    {4, 4, 3, 4},
};

// DS:0x364, five terrain type lists of six animal/scenery type IDs.
const uint8_t kTerrainTypeLists[5][6] = {
    {0, 1, 2, 6, 7, 8},
    {6, 7, 8, 6, 7, 8},
    {6, 7, 8, 3, 4, 5},
    {12, 13, 14, 9, 10, 11},
    {12, 13, 14, 3, 4, 5},
};
} // namespace

bool hunterFrameRect(int frame, HuntRect& out) {
    if (frame < -12 || frame > 11) return false;
    out = kHunterRects[frame + 12];
    return true;
}
bool animalFrameRect(int frame, HuntRect& out) {
    if (frame < 0 || frame >= 48) return false;
    out = kAnimalRects[frame];
    return true;
}
bool terrainObjectRect(int type, HuntRect& out) {
    if (type < 0 || type >= 15) return false;
    out = kTerrainRects[type];
    return true;
}
void angleVelocity(int angle, int& dx, int& dy) {
    if (angle < -4 || angle > 3) { dx = dy = 0; return; }
    dx = kAngleVelocity[angle + 4][0];
    dy = kAngleVelocity[angle + 4][1];
}
void muzzleOffset(int angle, int& dx, int& dy) {
    if (angle < -4 || angle > 3) { dx = dy = 0; return; }
    dx = kMuzzleOffsets[angle + 4][0];
    dy = kMuzzleOffsets[angle + 4][1];
}
bool spawnInfo(int type, int& delayBase, int& delayRange,
               int& meatBase, int& meatRange) {
    if (type < 0 || type >= 6) return false;
    delayBase = kSpawnTable[type].delayBase;
    delayRange = kSpawnTable[type].delayRange;
    meatBase = kSpawnTable[type].meatBase;
    meatRange = kSpawnTable[type].meatRange;
    return true;
}
int terrainForLandmark(int landmarkIndex) {
    if (landmarkIndex >= 0 && landmarkIndex <= 2) return 0;
    if (landmarkIndex >= 3 && landmarkIndex <= 5) return 1;
    if (landmarkIndex >= 6 && landmarkIndex <= 10) return 2;
    if (landmarkIndex >= 11 && landmarkIndex <= 13) return 3;
    if (landmarkIndex >= 14 && landmarkIndex <= 17) return 4;
    return 0;
}

void Simulation::start(Rng rng, int landmarkIndex, int* bullets) {
    rng_ = std::move(rng);
    landmarkIndex_ = landmarkIndex;
    bullets_ = bullets;
    ops_.clear();
    keyQueue_.clear();

    for (int i = 0; i < 18; ++i) entities_[i] = Entity{};
    hunter_ = Target{};
    targets_[0] = targets_[1] = targets_[2] = Target{};

    emit(RenderOp::ClearScreen);

    // 0x6060:0x5ae initialization.
    terrainFlags_[0] = (landmarkIndex > 3 && landmarkIndex < 13) ? 1 : 0;
    terrainFlags_[1] = (landmarkIndex > 6) ? 1 : 0;
    terrainFlags_[2] = (landmarkIndex < 7) ? 1 : 0;

    int terrain = terrainForLandmark(landmarkIndex);
    uint8_t typeList[6];
    for (int i = 0; i < 6; ++i) typeList[i] = kTerrainTypeLists[terrain][i];

    // Loop in 0x5ae fills P-8 and P-7 with 1 (DS:0x343); spawn also writes
    // the lane's flag entry to 1 before using it.
    flags_[0] = 1;
    flags_[1] = 1;
    flags_[2] = 0;

    int count = rng_(4) + 5;
    for (int i = 1; i <= count; ++i) {
        int r = rng_(6);
        int type = typeList[r & 5];
        int slot = i + 2;
        entities_[slot].state = 2;
        placeEntity(slot, 0, type, true);
    }

    // Hunter aiming descriptor at P-0x24.
    hunter_.entity = 0;
    hunter_.facing = (int8_t)(rng_(8) - 4);
    hunter_.frameBase = (int16_t)(hunter_.facing * 3);
    hunter_.subframe = 0;
    updateVelocity();

    walking_ = 0;
    bulletActive_ = 0;
    bulletW_ = 2;
    bulletH_ = 2;
    period_[0] = 9;
    period_[1] = 6;
    period_[2] = 6;
    bulletPeriod_ = 4;
    killCount_ = 0;
    meat_ = 0;
    noviceFlag_ = 0;

    // Slot 0 is the hunter; 0x44c passes this frame index directly.
    entities_[0].state = 1;
    placeEntity(0, 1, hunter_.frameBase, true);

    // 0x1480 prologue.
    pollCounter_ = 5;
    moveCounter_ = period_[0];
    for (int lane = 1; lane <= 2; ++lane) {
        countdown_[lane] = period_[lane];
        active_[lane] = 0;
    }
    turnRemaining_ = 0;
    turnDir_ = 0;
    bulletTimer_ = 0;
    bulletVx_ = bulletVy_ = 0;
    bulletX_ = bulletY_ = 0;
    frameCounter_ = 0;
    elapsedTicks_ = 0;
    syncDue_ = false;
    bulletResult_ = 0;
    bulletHitIndex_ = 0;
}

void Simulation::queueKey(int keyCode) { keyQueue_.push_back(keyCode); }

void Simulation::addTimerTicks(int ticks) { elapsedTicks_ += ticks; }

void Simulation::emitFillBlack(int x1, int y1, int x2, int y2) {
    emit(RenderOp::FillBlack, x1, y1, x2, y2);
}
void Simulation::emitLine(int x1, int y1, int x2, int y2, int color) {
    emit(RenderOp::Line, x1, y1, x2, y2, color);
}
void Simulation::emitPixel(int x, int y, int color) {
    emit(RenderOp::PutPixel, x, y, color);
}
void Simulation::emitSpriteFrame(int entityIndex, int frame, int x, int y) {
    // The descriptor's entity field selects the image; entity 0 is hunter.
    if (entities_[entityIndex].state == 1 || entityIndex == 0) {
        emit(RenderOp::DrawHunter, frame, x, y);
    } else {
        emit(RenderOp::DrawAnimal, frame, x, y);
    }
}

void Simulation::updateVelocity() {
    int dx = 0, dy = 0;
    angleVelocity(hunter_.facing, dx, dy);
    hunter_.vx = (int16_t)dx;
    hunter_.vy = (int16_t)dy;
}

bool huntOverlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return !(ax + aw < bx || bx + bw < ax || ay + ah < by || by + bh < ay);
}

bool Simulation::overlaps(const Entity& a, const Entity& b) const {
    return huntOverlap(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
}

int huntCheckCollision(const Simulation::Entity* entities, int currentIndex,
                       const Simulation::Entity& rect, int* hitIndex) {
    for (int j = 0; j <= 16; ++j) {
        if (j == currentIndex) continue;
        if (entities[j].state == 0) continue;
        if (huntOverlap(rect.x, rect.y, rect.w, rect.h,
                        entities[j].x, entities[j].y, entities[j].w, entities[j].h)) {
            if (hitIndex) *hitIndex = j;
            return entities[j].state;
        }
    }
    if (rect.y + rect.h > 199 || rect.y < 0 ||
        rect.x + rect.w > 319 || rect.x < 0) {
        return 4;
    }
    return 0;
}

void huntApplyFacing(int angle, int& frameBase, uint8_t& flag) {
    if (angle == 0 || angle == -4) return;
    bool update = false;
    if (angle < 0) {
        if (flag == 1) update = true;
    } else if (angle > 0) {
        if (flag == 0) update = true;
    }
    if (!update) return;
    if (flag == 0) frameBase -= 24;
    else frameBase += 24;
    flag = flag ? 0 : 1;
}

int finalHuntMeat(int raw) {
    if (raw >= 3) return raw / 2;
    return raw;
}

int Simulation::checkCollision(int currentIndex, const Entity& rect, int* hitIndex) const {
    return huntCheckCollision(entities_, currentIndex, rect, hitIndex);
}

bool Simulation::placeEntity(int slot, int kind, int type, bool draw) {
    HuntRect r;
    if (kind == 1) {
        if (!hunterFrameRect(type, r)) return false;
    } else {
        if (!terrainObjectRect(type, r)) return false;
    }
    Entity e;
    e.state = (kind == 1) ? 1 : 2;
    e.w = (int16_t)r.w;
    e.h = (int16_t)r.h;
    while (true) {
        int x = rng_(318 - r.w);
        if (x & 1) ++x;
        x += x % 4;
        int y = rng_(199 - r.h);
        e.x = (int16_t)x;
        e.y = (int16_t)y;
        int idx = 0;
        if (checkCollision(slot, e, &idx) == 0) break;
    }
    entities_[slot] = e;
    if (draw) {
        if (kind == 1) emit(RenderOp::DrawHunter, type, e.x, e.y);
        else emit(RenderOp::DrawTerrain, type, e.x, e.y);
    }
    return true;
}

void Simulation::handleKey(int key) {
    if (key == 0) return;
    if (key == 0x0d) {
        walking_ = walking_ ? 0 : 1;
    } else if (key == 0x3c || key == 0x2c) {
        turnRemaining_ = 1;
        turnDir_ = 0; // DS:0x342
    } else if (key == 0x3e || key == 0x2e) {
        turnRemaining_ = 1;
        turnDir_ = 1; // DS:0x343
    } else if (key == 0x20) {
        fire();
    } else if (key == 0x38 || key == 0xc8) {
        aimTo(-4);
    } else if (key == 0x37 || key == 0xc7) {
        aimTo(-3);
    } else if (key == 0x34 || key == 0xcb) {
        aimTo(-2);
    } else if (key == 0x31 || key == 0xcf) {
        aimTo(-1);
    } else if (key == 0x32 || key == 0xd0) {
        aimTo(0);
    } else if (key == 0x33 || key == 0xd1) {
        aimTo(1);
    } else if (key == 0x36 || key == 0xcd) {
        aimTo(2);
    } else if (key == 0x39 || key == 0xc9) {
        aimTo(3);
    } else if (key == 0x10) {
        noviceFlag_ = noviceFlag_ ? 0 : 1;
    }
}

void Simulation::aimTo(int target) {
    int diff = (int)hunter_.facing - target;
    if ((diff > 0 && diff < 4) || diff < -4) turnDir_ = 1;
    else turnDir_ = 0;
    int ad = diff < 0 ? -diff : diff;
    turnRemaining_ = (ad < 4) ? ad : (8 - ad);
}

void Simulation::turnStep() {
    int a = (int)hunter_.facing;
    if (turnDir_ == 0) ++a;
    else --a;
    if (a < -4) a = 3;
    if (a > 3) a = -4;
    hunter_.facing = (int8_t)a;
    hunter_.frameBase = (int16_t)(a * 3);
    hunter_.subframe = 0;
    updateVelocity();
    emit(RenderOp::DrawHunter, hunter_.frameBase + hunter_.subframe,
         entities_[0].x, entities_[0].y);
}

void Simulation::drawBullet(int color) {
    emitPixel(bulletX_, bulletY_, color);
    emitPixel(bulletX_ + 1, bulletY_, color);
    emitPixel(bulletX_, bulletY_ - 1, color);
    emitPixel(bulletX_ + 1, bulletY_ - 1, color);
}

void Simulation::fire() {
    if (bulletActive_) return;
    if (!bullets_ || *bullets_ <= 0) return;
    bulletActive_ = 1;
    bulletTimer_ = bulletPeriod_;
    --(*bullets_);
    bulletVx_ = hunter_.vx * 2;
    bulletVy_ = hunter_.vy * 2;
    int ox = 0, oy = 0;
    muzzleOffset(hunter_.facing, ox, oy);
    bulletX_ = entities_[0].x + ox;
    bulletY_ = entities_[0].y + oy;
    drawBullet(3);
    emit(RenderOp::Beep, bulletY_ + 0x32, 10);
}

void Simulation::stepBullet() {
    bulletResult_ = 0;
    bulletHitIndex_ = 0;
    drawBullet(0);
    bulletX_ += bulletVx_;
    bulletY_ += bulletVy_;
    if (bulletX_ < 0 || bulletX_ > 0x13e || bulletY_ < 1 || bulletY_ > 0xc7) {
        bulletActive_ = 0;
        return;
    }
    Entity temp;
    temp.state = 0;
    temp.x = (int16_t)bulletX_;
    temp.y = (int16_t)bulletY_;
    temp.w = (int16_t)bulletW_;
    temp.h = (int16_t)bulletH_;
    int hit = 0;
    int res = checkCollision(17, temp, &hit);
    bulletResult_ = res;
    bulletHitIndex_ = hit;
    if (res == 0) {
        drawBullet(3);
    }
}

void Simulation::applyFacing(int lane) {
    Target& t = targets_[lane];
    int fb = t.frameBase;
    huntApplyFacing((int)t.facing, fb, flags_[lane]);
    t.frameBase = (int16_t)fb;
}

int Simulation::moveEntity(int entityIndex, Target& desc, int arg) {
    if (arg > 0) applyFacing(arg);
    Entity& ent = entities_[entityIndex];
    Entity old = ent;
    int newX = (int)ent.x + (int)desc.vx;
    int newY = (int)ent.y + (int)desc.vy;
    if (arg > 0) {
        if (newX & 1) ++newX;
    }
    Entity temp = ent;
    temp.x = (int16_t)newX;
    temp.y = (int16_t)newY;
    // 0x6060:0x881 temporarily moves the entity state into scratch slot 17
    // (clearing its live slot state) so collision scanning does not test the
    // mover against its own old rectangle.
    uint8_t savedState = ent.state;
    temp.state = savedState;
    ent.state = 0;
    int hit = 0;
    int res = checkCollision(17, temp, &hit);
    ent.state = savedState;
    if (res != 0) return res;

    int old_x = old.x, old_y = old.y;
    int old_right = old.x + old.w, old_bottom = old.y + old.h;
    int new_right = newX + old.w, new_bottom = newY + old.h;

    if (old_x < newX) {
        int min_y = std::min(old_y, newY);
        int max_bottom = std::max(old_bottom, new_bottom);
        if (old_x < newX - 1 && min_y < max_bottom)
            emitFillBlack(old_x, min_y, newX - 1, max_bottom);
    }
    if (old_x > newX) {
        int min_y = std::min(old_y, newY);
        int max_bottom = std::max(old_bottom, new_bottom);
        if (new_right < old_right && min_y < max_bottom)
            emitFillBlack(new_right, min_y, old_right, max_bottom);
    }
    if (old_y < newY) {
        int min_x = std::min(old_x, newX);
        int max_right = std::max(old_right, new_right);
        if (min_x < max_right && old_y < newY)
            emitFillBlack(min_x, old_y, max_right, newY);
    }
    if (old_y > newY) {
        int min_x = std::min(old_x, newX);
        int max_right = std::max(old_right, new_right);
        if (min_x < max_right && new_bottom < old_bottom)
            emitFillBlack(min_x, new_bottom, max_right, old_bottom);
    }

    int frame = desc.frameBase + desc.subframe;
    if (desc.entity == 0)
        emit(RenderOp::DrawHunter, frame, newX, newY);
    else
        emit(RenderOp::DrawAnimal, frame, newX, newY);

    ent.x = (int16_t)newX;
    ent.y = (int16_t)newY;
    return 0;
}

void Simulation::removeTarget(int lane) {
    Entity& ent = entities_[lane];
    ent.state = 0;
    active_[lane] = 0;
    period_[lane] = 50; // P-0x30 + 2*lane
    emitFillBlack(ent.x, ent.y, ent.x + ent.w, ent.y + ent.h);
}

void Simulation::bounceTarget(int lane) {
    Target& t = targets_[lane];
    t.vx = (int16_t)(-t.vx);
    t.facing = (int8_t)(-t.facing);
    t.vy = (int16_t)(rng_(5) - 2);
}

int Simulation::targetStep(int lane) {
    Target& t = targets_[lane];
    int res = moveEntity(lane, t, lane);
    if (res == 0) {
        t.subframe = (uint8_t)((t.subframe + 1) % 3);
    } else if (res == 4) {
        removeTarget(lane);
    } else {
        bounceTarget(lane);
    }
    return res;
}

void Simulation::spawnTarget(int lane) {
    if (killCount_ >= 4) return; // 0x6060:0x11fb
    if (rng_(100) > 6) return;

    int type = 0;
    while (true) {
        int r = rng_(6);
        bool ok = true;
        if (r == 0 && !terrainFlags_[0]) ok = false;
        else if (r == 1 && !terrainFlags_[1]) ok = false;
        else if (r == 2 && !terrainFlags_[2]) ok = false;
        if (ok) { type = r; break; }
    }

    const SpawnRecord& rec = kSpawnTable[type];
    int delay = rec.delayBase + rng_(rec.delayRange);
    int reward = rec.meatBase + rng_(rec.meatRange);

    Target& t = targets_[lane];
    t.entity = (uint8_t)lane;
    t.frameBase = (int16_t)(type << 2);
    t.subframe = 0;
    t.meat = (int16_t)reward;
    flags_[lane] = 1; // DS:0x343

    HuntRect ar;
    animalFrameRect(type * 4, ar);
    Entity& ent = entities_[lane];
    ent.w = (int16_t)ar.w;
    ent.h = (int16_t)ar.h;

    period_[lane] = delay;    // P-0x30 + 2*lane
    countdown_[lane] = delay; // P-0x56 + 2*lane

    while (true) {
        if (rng_(2) == 1) {
            t.vx = -4;
            ent.x = (int16_t)(0x13c - ent.w);
            t.facing = -2;
        } else {
            t.vx = 4;
            ent.x = 0;
            t.facing = 2;
        }
        t.vy = (int16_t)(rng_(5) - 2);
        ent.y = (int16_t)rng_(0xc7 - ent.h);
        int idx = 0;
        if (checkCollision(lane, ent, &idx) == 0) break;
    }

    active_[lane] = 1;
    ent.state = 3;
    applyFacing(lane);
    emit(RenderOp::DrawAnimal, t.frameBase + t.subframe, ent.x, ent.y);
}

void Simulation::handleAnimalHit(int hitIndex) {
    int freeSlot = 6;
    do {
        ++freeSlot;
    } while (freeSlot < 17 && entities_[freeSlot].state != 0);
    if (freeSlot > 16) return;

    entities_[freeSlot] = entities_[hitIndex];
    entities_[freeSlot].state = 2;
    entities_[hitIndex].state = 0;
    active_[hitIndex] = 0;

    if (entities_[freeSlot].x & 1) {
        emitLine(entities_[freeSlot].x, entities_[freeSlot].y,
                 entities_[freeSlot].x, entities_[freeSlot].y + entities_[freeSlot].h, 0);
        ++entities_[freeSlot].x;
    }
    int frame = targets_[hitIndex].frameBase + 3;
    emit(RenderOp::DrawAnimal, frame, entities_[freeSlot].x, entities_[freeSlot].y);
    meat_ += targets_[hitIndex].meat;
    ++killCount_;
}

void Simulation::walkStep() {
    int res = moveEntity(0, hunter_, -1);
    if (res == 0) {
        hunter_.subframe = (uint8_t)((hunter_.subframe + 1) % 3);
    } else {
        walking_ = 0;
    }
}

void Simulation::frameStep() {
    syncDue_ = false;

    // Key polling every 5 loop iterations (0x1480:0x14e3..).
    --pollCounter_;
    if (pollCounter_ <= 0) {
        int key = 0;
        if (!keyQueue_.empty()) {
            key = keyQueue_.front();
            keyQueue_.erase(keyQueue_.begin());
        }
        handleKey(key);
        if (turnRemaining_ > 0) {
            turnStep();
            --turnRemaining_;
        }
        pollCounter_ = 5;
    }

    // Walking / hunter move counter (0x1480:0x1534..).
    --moveCounter_;
    if (moveCounter_ <= 0) {
        moveCounter_ = period_[0];
        if (walking_) walkStep();
    }

    // Bullet timer/update (0x1480:0x156b..).
    --bulletTimer_;
    if (bulletActive_ && bulletTimer_ <= 0) {
        bulletTimer_ = bulletPeriod_;
        stepBullet();
        if (bulletResult_ != 0) bulletActive_ = 0;
        if (bulletResult_ == 3) handleAnimalHit(bulletHitIndex_);
    }

    // Two animal lanes (0x1480:0x172c..).
    for (int lane = 1; lane <= 2; ++lane) {
        --countdown_[lane];
        if (countdown_[lane] == 0) {
            if (active_[lane] != 0) targetStep(lane);
            else spawnTarget(lane);
            if (countdown_[lane] <= 0) countdown_[lane] = period_[lane];
        }
    }

    ++frameCounter_;
    if (frameCounter_ % 7 == 0) syncDue_ = true;
}

int Simulation::finalMeat() const { return finalHuntMeat(meat_); }

} // namespace hunting