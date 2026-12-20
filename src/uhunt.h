#pragma once
#include <SDL.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Exact C++ reconstruction of the original UHUNT module at image base 0x6060.
// The implementation follows pascal/v2.0/UHUNT.PAS.
namespace uhunt
{

  struct HuntRect
  {
    int x = 0, y = 0, w = 0, h = 0;
  };

  // Tables from the original DS data segment.
  bool hunterFrameRect(int frame, HuntRect& out);  // DS:0xda, frames -12..11
  bool animalFrameRect(int frame, HuntRect& out);  // DS:0x1c2, frames 0..47
  bool terrainObjectRect(int type, HuntRect& out); // DS:0x13a, AnimalInitial 0..16
  void angleVelocity(int angle, int& dx, int& dy); // DS:0x344, angle -4..3
  void muzzleOffset(int angle, int& dx, int& dy);  // DS:0x382/0x392, angle -4..3
  bool spawnInfo(int type, int& delayBase, int& delayRange, int& meatBase, int& meatRange); // DS:0x3a2
  int terrainForLandmark(int landmarkIndex);                                                // 0x320:0x4d4 -> DS:0x172c

  struct RenderOp
  {
    enum Type
    {
      ClearScreen,
      FillBlack,
      Line,
      PutPixel,
      DrawTerrain,
      DrawHunter,
      DrawAnimal,
      Beep,
    };
    Type type = ClearScreen;
    int a = 0, b = 0, c = 0, d = 0, e = 0;
  };

  class Simulation
  {
  public:
    struct Entity
    {
      uint8_t state = 0; // 0 free, 1 hunter, 2 scenery/carcass, 3 animal
      int16_t x = 0, y = 0, w = 0, h = 0;
    };
    struct Target
    {
      uint8_t entity = 0;    // index into entity array (0, 1, 2)
      int16_t frameBase = 0; // B+1: animal frame base (type*4 or +/-24)
      uint8_t subframe = 0;  // B+3: walk animation 0..2
      int8_t facing = 0;     // B+4: -2 / +2
      int16_t vx = 0;        // B+5
      int16_t vy = 0;        // B+7
      int16_t meat = 0;      // B+9
    };

    using Rng = std::function<int(int)>;

    // Mirrors 0x6060:0x5ae + 0x1968 setup.  bullets points at the game's
    // global ammo word (DS:0x15cd).
    void start(Rng rng, int landmarkIndex, int* bullets);
    void queueKey(int keyCode); // raw codes as returned by 0x10490:0x165c
    void frameStep();           // one iteration of 0x6060:0x1480
    bool timerSyncDue() const
    {
      return m_syncDue;
    }
    void addTimerTicks(int ticks);
    bool timeUp() const
    {
      return m_elapsedTicks >= 565;
    }

    int rawMeat() const
    {
      return m_meat;
    }
    // 0x6060:0x1a13: if raw meat >= 3 it is halved (truncating).
    int finalMeat() const;

    const Entity& entity(int index) const
    {
      return m_entities[index];
    }
    const Target& target(int lane) const
    {
      return m_targets[lane];
    }
    int angle() const
    {
      return m_hunter.facing;
    }
    int hunterFrameBase() const
    {
      return m_hunter.frameBase;
    }
    int killCount() const
    {
      return m_killCount;
    }
    int bulletX() const
    {
      return m_bulletX;
    }
    int bulletY() const
    {
      return m_bulletY;
    }
    bool bulletActive() const
    {
      return m_bulletActive != 0;
    }
    bool walking() const
    {
      return m_walking != 0;
    }
    int frameCounter() const
    {
      return m_frameCounter;
    }
    int elapsedTicks() const
    {
      return m_elapsedTicks;
    }

    std::vector<RenderOp> takeOps()
    {
      return std::move(m_ops);
    }

    // Test-only accessors used by Unicorn parity tests.
    Entity& debugEntity(int i)
    {
      return m_entities[i];
    }
    Target& debugTarget(int lane)
    {
      return m_targets[lane];
    }
    void debugSetRng(Rng rng)
    {
      m_rng = std::move(rng);
    }
    uint8_t debugFlag(int lane) const
    {
      return m_flags[lane];
    }
    void debugSetFlag(int lane, uint8_t v)
    {
      m_flags[lane] = v;
    }
    int debugPeriod(int lane) const
    {
      return m_period[lane];
    }
    int debugActive(int lane) const
    {
      return m_active[lane];
    }
    int debugTargetStep(int lane)
    {
      return targetStep(lane);
    }

  private:
    void emit(RenderOp::Type t, int a = 0, int b = 0, int c = 0, int d = 0, int e = 0)
    {
      m_ops.push_back(RenderOp { t, a, b, c, d, e });
    }
    void emitFillBlack(int x1, int y1, int x2, int y2);
    void emitLine(int x1, int y1, int x2, int y2, int color);
    void emitPixel(int x, int y, int color);
    void emitSpriteFrame(int entityIndex, int frame, int x, int y);
    bool placeEntity(int slot, int kind, int type, bool draw);
    int checkCollision(int currentIndex, const Entity& rect, int* hitIndex) const;
    bool overlaps(const Entity& a, const Entity& b) const;
    void updateVelocity();
    void handleKey(int key);
    void aimTo(int target);
    void turnStep();
    void fire();
    void drawBullet(int color);
    void stepBullet();
    int targetStep(int lane); // 0x10b2; returns collision result
    void removeTarget(int lane);
    void bounceTarget(int lane);
    void spawnTarget(int lane); // 0x11ed
    void applyFacing(int lane); // 0x201
    void applyFacingTo(Target& target, int slot);
    void handleAnimalHit(int hitIndex);
    void walkStep(); // 0xe98
    int moveEntity(int entityIndex, Target& desc, int arg);

    Rng m_rng;
    int* m_bullets = nullptr;
    int m_landmarkIndex = 0;

    Entity m_entities[18];
    Target m_hunter;                     // descriptor at P-0x24 (entity 0)
    Target m_targets[3];                 // lanes 1 and 2 (B[1], B[2])
    uint8_t m_flags[4] = { 0, 0, 0, 0 }; // P-8 + index (Facing array)

    uint8_t m_terrainFlags[3] = { 0, 0, 0 }; // P-0x38..0x3a (CanHunt0..2)
    int m_period[3] = { 9, 6, 6 };           // P-0x30 + 2*i (Periods[0..2])
    int m_countdown[3] = { 0, 0, 0 };        // P-0x56 + 2*i (SpawnTimers[1..2])
    int m_active[3] = { 0, 0, 0 };           // P-0x57 + i (TargetActive[1..2])
    int m_pollCounter = 5;                   // P-0x28 (KeyTimer)
    int m_moveCounter = 0;                   // P-0x26 (FrameTimer)
    int m_turnRemaining = 0;                 // P-0x36 (TurnAmount)
    int m_turnDir = 0;                       // P-0x37 (AimFacing)
    int m_walking = 0;                       // P-0x33 (Walking)
    int m_bulletTimer = 0;                   // P-0x32 (BulletTimer)
    int m_bulletPeriod = 4;                  // P-0x2a (Periods[3])
    int m_bulletActive = 0;                  // P-0xb (BulletActive)
    int m_bulletW = 2, m_bulletH = 2;         // P-0xf / P-0xd
    int m_bulletX = 0, m_bulletY = 0;         // P-0x13 / P-0x11
    int m_bulletVx = 0, m_bulletVy = 0;       // P-0x16 / P-0x18
    int m_noviceFlag = 0;                    // P-0x2fd (DebugFlag)
    int m_meat = 0;                          // P-0xa (Meat)
    int m_killCount = 0;                     // P-0x57 (TargetActive[0])
    int m_frameCounter = 0;                  // P-4 (32-bit FrameCounter)
    int m_elapsedTicks = 0;
    bool m_syncDue = false;
    int m_bulletResult = 0; // P-0x19 (BulletHit)
    int m_bulletHitIndex = 0;
    std::vector<int> m_keyQueue;
    std::vector<RenderOp> m_ops;
  };

  // Shared logic helpers (also parity-tested against the original machine code).
  bool huntOverlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh);
  void huntApplyFacing(int angle, int& frameBase, uint8_t& flag); // 0x6060:0x201
  int finalHuntMeat(int raw);                                     // 0x6060:0x1a13
  int huntCheckCollision(const Simulation::Entity* entities, int currentIndex, const Simulation::Entity& rect,
                         int* hitIndex); // 0x6060:0x131

} // namespace uhunt

namespace hunting = uhunt;

// UI/front-end entry points implemented in uhunt.cpp
int mapHuntingKey(SDL_Keycode k);
void applyHuntingOps(const std::vector<hunting::RenderOp>& ops);
int runHuntingGame();
void showHuntingInstructions();
void handleHunt();
