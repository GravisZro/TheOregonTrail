#include "uhunt.h"
#include "render.h"
#include "helpers.h"
// UHUNT module: UI methods (when built with SDL/globals.h) and the
#include "uui.h"
// exact UHUNT.PAS hunting simulation.
#ifndef OT_CORE_ONLY
#  include "globals.h"

int mapHuntingKey(SDL_Keycode k)
{
  switch (k)
  {
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      return 0x0d;
    case SDLK_SPACE:
      return 0x20;
    case SDLK_COMMA:
      return 0x2c;
    case SDLK_PERIOD:
      return 0x2e;
    case SDLK_UP:
      return 0xc8;
    case SDLK_HOME:
      return 0xc7;
    case SDLK_PAGEUP:
      return 0xc9;
    case SDLK_LEFT:
      return 0xcb;
    case SDLK_RIGHT:
      return 0xcd;
    case SDLK_END:
      return 0xcf;
    case SDLK_DOWN:
      return 0xd0;
    case SDLK_PAGEDOWN:
      return 0xd1;
    case SDLK_KP_1:
      return '1';
    case SDLK_KP_2:
      return '2';
    case SDLK_KP_3:
      return '3';
    case SDLK_KP_4:
      return '4';
    case SDLK_p:
      return 0x10;
    case SDLK_KP_5:
      return '5';
    case SDLK_KP_6:
      return '6';
    case SDLK_KP_7:
      return '7';
    case SDLK_KP_8:
      return '8';
    case SDLK_KP_9:
      return '9';
    default:
      if (k >= '1' && k <= '9')
        return (int)k;
      return 0;
  }
}

void applyHuntingOps(const std::vector<hunting::RenderOp>& ops)
{
  for (const auto& op : ops)
  {
    switch (op.type)
    {
      case hunting::RenderOp::ClearScreen:
        render::clear(0);
        break;
      case hunting::RenderOp::FillBlack:
      {
        int x1 = std::min(op.a, op.c), x2 = std::max(op.a, op.c);
        int y1 = std::min(op.b, op.d), y2 = std::max(op.b, op.d);
        render::fillRect(x1, y1, x2 - x1 + 1, y2 - y1 + 1, 0);
        break;
      }
      case hunting::RenderOp::Line:
        render::line(op.a, op.b, op.c, op.d, op.e);
        break;
      case hunting::RenderOp::PutPixel:
        render::pixel(op.a, op.b, op.c);
        break;
      case hunting::RenderOp::DrawTerrain:
        if (auto* img = assets.image("TERRAIN"))
        {
          hunting::HuntRect rc;
          if (hunting::terrainObjectRect(op.a, rc))
            render::drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
        }
        break;
      case hunting::RenderOp::DrawHunter:
        if (auto* img = assets.image("HUNTER"))
        {
          hunting::HuntRect rc;
          if (hunting::hunterFrameRect(op.a, rc))
            render::drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
        }
        break;
      case hunting::RenderOp::DrawAnimal:
        if (auto* img = assets.image("ANIMALS"))
        {
          hunting::HuntRect rc;
          if (hunting::animalFrameRect(op.a, rc))
            render::drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
        }
        break;
      case hunting::RenderOp::Beep:
        if (game.soundOn)
          sound.playTone(op.a, op.b);
        break;
    }
  }
}

int runHuntingGame()
{
  // Original 0x6060:0x1968 game loop.  Flush pending key input first.
  SDL_Event e;
  while (SDL_PollEvent(&e))
  {
    if (e.type == SDL_QUIT)
    {
      render::quit = true;
      return 0;
    }
    if (e.type == SDL_WINDOWEVENT)
      render::handleWindowEvent(e);
  }
  hunting::Simulation sim;
  sim.start(
      [](int n)
      {
        return game.rngInt(n);
      },
      game.currentLandmark, &game.bullets);
  applyHuntingOps(sim.takeOps());
  render::present();
  if (render::headless)
  {
    // Deterministic replay: match the original timer-loop hook where
    // the 7-frame timer sync advances one tick per iteration, with no
    // scripted input consumed during the hunt.
    // Original 0x6060:0x183b exits when elapsed ticks > 565.
    while (!sim.timeUp() && !render::quit)
    {
      sim.frameStep();
      auto ops = sim.takeOps();
      if (!ops.empty())
        applyHuntingOps(ops);
      if (sim.timerSyncDue())
        sim.addTimerTicks(1);
    }
    return sim.finalMeat();
  }
  uint64_t nextTick = SDL_GetTicks() + 55;
  auto pump = [&]()
  {
    SDL_Event ev;
    while (SDL_PollEvent(&ev))
    {
      if (ev.type == SDL_QUIT)
      {
        render::quit = true;
        break;
      }
      if (ev.type == SDL_WINDOWEVENT)
      {
        render::handleWindowEvent(ev);
        continue;
      }
      if (ev.type == SDL_KEYDOWN)
      {
        int code = mapHuntingKey(ev.key.keysym.sym);
        if (code)
          sim.queueKey(code);
      }
    }
    int joy = render::joystickPollKey(joystickOn);
    if (joy)
      sim.queueKey(joy);
  };
  while (!sim.timeUp() && !render::quit)
  {
    pump();
    if (render::quit)
      break;
    sim.frameStep();
    auto ops = sim.takeOps();
    if (!ops.empty())
    {
      applyHuntingOps(ops);
      render::present();
    }
    if (sim.timerSyncDue())
    {
      while (!render::quit && SDL_GetTicks() < nextTick)
      {
        pump();
        SDL_Delay(1);
      }
      if (render::quit)
        break;
      uint64_t now = SDL_GetTicks();
      int ticks = 1;
      nextTick += 55;
      while (now >= nextTick)
      {
        ++ticks;
        nextTick += 55;
      }
      sim.addTimerTicks(ticks);
    }
  }
  return sim.finalMeat();
}

void showHuntingInstructions()
{
  // Exact layout from 0x6060:0x3bf.
  render::clear(0);
  centeredText(9, "Hunting Instructions", 15);
  render::pascalText(20, 33, "Enter Key\\\\\\\\\\\\\\\\\\\\\\\\\\Space Bar", 15);
  render::pascalText(120, 33,
                     "To start or stop walking\\\\\\To point the rifle\\(novice hunters)\\\\\\\\To point the "
                     "rifle\\(expert hunters)\\\\\\\\To fire the rifle",
                     15);
  // 0x6060:0x3bf uses the loaded terrain.pcc image (DS:0x1404), not
  // HUNTER.PCC, with rects DS:0x1b2 and DS:0x1ba.
  if (auto* terrain = assets.image("TERRAIN"))
  {
    // 3ea inclusive crops: rect (144,1,56,48) / (144,63,36,14).
    render::drawSprite(terrain, 144, 1, 56 + 1, 48 + 1, 28, 89, false);
    render::drawSprite(terrain, 144, 63, 36 + 1, 14 + 1, 39, 59, false);
  }
  waitSpacePrompt(true);
}

void handleHunt()
{
  showHuntingInstructions();
  if (render::quit)
    return;
  int meat = runHuntingGame();
  if (render::quit)
    return;
  std::string msg = game.addFoodFromHunt(meat);
  // 0x6060:0x1bc0 result screen: clear, draw SUPPLIES.PCC crop
  // DS:0xdc0 (67,51,79,41) with inclusive 3ea rect at
  // (20, 180-41) = (20,139), wrap result to 240 px at X=36,Y=50,
  // print the SPACE prompt at (55,192), delay 500 ms, then wait for
  // SPACE/ENTER via 0xd95 allow-list " \r".
  render::clear(0);
  if (auto* sup = assets.image("SUPPLIES"))
    render::drawSprite(sup, 67, 51, 79 + 1, 41 + 1, 20, 139, false);
  render::pascalText(36, 50, otWrapText(msg, 240), 15);
  render::text(55, 192, "Press SPACE BAR to continue", 15);
  render::presentReveal();
  render::delay(500);
  while (true)
  {
    int k = render::waitKey();
    if (render::quit)
      return;
    if (k == SDLK_SPACE || k == SDLK_RETURN)
      break;
  }
}

#endif // OT_CORE_ONLY

#ifndef OT_APP_ONLY

#  include "uhunt.h"
#  include <algorithm>

// Exact translation of pascal/v2.0/UHUNT.PAS (original module base 0x6060).
namespace uhunt
{

  static constexpr uint8_t kFacingLeft = 0;
  static constexpr uint8_t kFacingRight = 1;

  // DS:0xda frame table, stored from frame -12 (index 0) through frame 11.
  static const HuntRect kHunterRects[24] = {
    { 8,   11,  24, 26 }, // -12
    { 52,  11,  24, 26 }, // -11
    { 96,  11,  24, 26 }, // -10
    { 8,   50,  24, 26 }, // -9
    { 52,  50,  24, 26 }, // -8
    { 96,  50,  24, 26 }, // -7
    { 8,   88,  24, 26 }, // -6
    { 52,  88,  24, 26 }, // -5
    { 96,  88,  24, 26 }, // -4
    { 8,   125, 24, 26 }, // -3
    { 52,  125, 24, 26 }, // -2
    { 96,  125, 24, 26 }, // -1
    { 144, 125, 24, 26 }, // 0
    { 188, 125, 24, 26 }, // 1
    { 232, 125, 24, 26 }, // 2
    { 232, 88,  24, 26 }, // 3
    { 188, 88,  24, 26 }, // 4
    { 144, 88,  24, 26 }, // 5
    { 232, 50,  24, 26 }, // 6
    { 188, 50,  24, 26 }, // 7
    { 144, 50,  24, 26 }, // 8
    { 232, 11,  24, 26 }, // 9
    { 188, 11,  24, 26 }, // 10
    { 144, 11,  24, 26 }, // 11
  };

  // DS:0x1c2, 48 entries (24 frames facing right, 24 facing left).
  static const HuntRect kAnimalFrames[48] = {
    { 36,  44,  28, 21 },
    { 80,  45,  28, 21 },
    { 120, 46,  28, 21 },
    { 4,   45,  28, 21 },
    { 36,  24,  32, 14 },
    { 80,  25,  32, 14 },
    { 116, 25,  32, 14 },
    { 4,   25,  32, 14 },
    { 40,  3,   28, 17 },
    { 80,  3,   28, 17 },
    { 120, 3,   28, 17 },
    { 4,   2,   28, 17 },
    { 40,  71,  32, 21 },
    { 76,  71,  32, 21 },
    { 112, 71,  32, 21 },
    { 4,   73,  32, 21 },
    { 32,  98,  16, 10 },
    { 64,  100, 16, 10 },
    { 92,  100, 16, 10 },
    { 4,   99,  16, 10 },
    { 4,   114, 28, 8  },
    { 32,  116, 28, 8  },
    { 72,  117, 28, 8  },
    { 112, 119, 28, 8  },
    { 156, 46,  28, 21 },
    { 196, 45,  28, 21 },
    { 236, 44,  28, 21 },
    { 268, 45,  28, 21 },
    { 156, 25,  32, 14 },
    { 192, 25,  32, 14 },
    { 232, 24,  32, 14 },
    { 268, 25,  32, 14 },
    { 152, 3,   28, 17 },
    { 192, 3,   28, 17 },
    { 232, 3,   28, 17 },
    { 268, 2,   28, 17 },
    { 156, 71,  32, 21 },
    { 192, 71,  32, 21 },
    { 228, 71,  32, 21 },
    { 264, 73,  32, 21 },
    { 116, 99,  16, 10 },
    { 144, 99,  16, 10 },
    { 172, 97,  16, 10 },
    { 280, 100, 16, 10 },
    { 216, 115, 28, 8  },
    { 184, 116, 28, 8  },
    { 148, 118, 28, 8  },
    { 270, 116, 28, 8  },
  };

  // DS:0x13a AnimalInitial[0..16].  Entries 15 and 16 are the two hunting
  // instruction illustrations drawn by ShowHuntingInstructions.
  static const HuntRect kAnimalInitial[17] = {
    { 0,   0,  36, 41 },
    { 0,   48, 36, 39 },
    { 92,  47, 36, 40 },
    { 48,  48, 32, 40 },
    { 44,  1,  36, 42 },
    { 96,  8,  40, 34 },
    { 208, 4,  48, 13 },
    { 268, 9,  44, 9  },
    { 272, 54, 46, 13 },
    { 252, 26, 28, 25 },
    { 296, 27, 24, 21 },
    { 212, 28, 24, 19 },
    { 192, 56, 36, 15 },
    { 236, 56, 32, 14 },
    { 236, 56, 32, 14 },
    { 144, 1,  56, 48 },
    { 144, 63, 36, 14 },
  };

  // DS:0x344, indexed by angle + 4 (-4..3).
  static const int kDirectionVelocity[8][2] = {
    { 0,  -4 },
    { -4, -2 },
    { -4, 0  },
    { -4, 2  },
    { 0,  4  },
    { 4,  2  },
    { 4,  0  },
    { 4,  -2 },
  };

  // DS:0x382..0x3a1, indexed by angle + 4 (-4..3).
  static const int kBulletOffsets[8][2] = {
    { 16, -1 },
    { 0,  -1 },
    { 0,  6  },
    { 0,  11 },
    { 5,  26 },
    { 22, 12 },
    { 22, 7  },
    { 23, 0  },
  };

  // DS:0x3a2, six 6-byte records (A, B, C, D).
  struct SpawnRecord
  {
    int a, b, c, d;
  };
  static const SpawnRecord kSpawnTable[6] = {
    { 8,  4,  100,  40  },
    { 8,  10, 200,  200 },
    { 10, 4,  1700, 300 },
    { 6,  4,  120,  30  },
    { 4,  4,  2,    8   },
    { 4,  4,  3,    4   },
  };

  // DS:0x364 RegionChoices[0..4][0..5].
  static const uint8_t kRegionChoices[5][6] = {
    { 0, 1,  2,  6,  7,  8  },
    { 6, 7,  8,  6,  7,  8  },
    { 3, 4,  5,  12, 13, 14 },
    { 9, 10, 11, 12, 13, 14 },
    { 3, 4,  5,  3,  4,  5  },
  };

  static int minInt(int a, int b)
  {
    return a <= b ? a : b;
  }
  static int maxInt(int a, int b)
  {
    return a >= b ? a : b;
  }

  bool hunterFrameRect(int frame, HuntRect& out)
  {
    if (frame < -12 || frame > 11)
      return false;
    out = kHunterRects[frame + 12];
    return true;
  }
  bool animalFrameRect(int frame, HuntRect& out)
  {
    if (frame < 0 || frame >= 48)
      return false;
    out = kAnimalFrames[frame];
    return true;
  }
  bool terrainObjectRect(int type, HuntRect& out)
  {
    if (type < 0 || type >= 17)
      return false;
    out = kAnimalInitial[type];
    return true;
  }
  void angleVelocity(int angle, int& dx, int& dy)
  {
    if (angle < -4 || angle > 3)
    {
      dx = dy = 0;
      return;
    }
    dx = kDirectionVelocity[angle + 4][0];
    dy = kDirectionVelocity[angle + 4][1];
  }
  void muzzleOffset(int angle, int& dx, int& dy)
  {
    if (angle < -4 || angle > 3)
    {
      dx = dy = 0;
      return;
    }
    dx = kBulletOffsets[angle + 4][0];
    dy = kBulletOffsets[angle + 4][1];
  }
  bool spawnInfo(int type, int& delayBase, int& delayRange, int& meatBase, int& meatRange)
  {
    if (type < 0 || type >= 6)
      return false;
    delayBase = kSpawnTable[type].a;
    delayRange = kSpawnTable[type].b;
    meatBase = kSpawnTable[type].c;
    meatRange = kSpawnTable[type].d;
    return true;
  }
  int terrainForLandmark(int landmarkIndex)
  {
    // 0x320:0x4d4 -> DS:0x172c (Region).
    if (landmarkIndex >= 0 && landmarkIndex <= 2)
      return 0;
    if (landmarkIndex >= 3 && landmarkIndex <= 5)
      return 1;
    if (landmarkIndex >= 6 && landmarkIndex <= 10)
      return 2;
    if (landmarkIndex >= 11 && landmarkIndex <= 13)
      return 3;
    if (landmarkIndex >= 14 && landmarkIndex <= 17)
      return 4;
    return 0;
  }

  void Simulation::start(Rng rng, int landmarkIndex, int* bullets)
  {
    m_rng = std::move(rng);
    m_landmarkIndex = landmarkIndex;
    m_bullets = bullets;
    m_ops.clear();
    m_keyQueue.clear();

    for (int i = 0; i < 18; ++i)
      m_entities[i] = Entity {};
    m_hunter = Target {};
    m_targets[0] = m_targets[1] = m_targets[2] = Target {};
    for (int i = 0; i < 4; ++i)
      m_flags[i] = 0;
    m_terrainFlags[0] = m_terrainFlags[1] = m_terrainFlags[2] = 0;

    m_pollCounter = 5;
    m_moveCounter = 0;
    m_turnRemaining = 0;
    m_turnDir = 0;
    m_walking = 0;
    m_bulletTimer = 0;
    m_bulletPeriod = 4;
    m_bulletActive = 0;
    m_bulletW = 2;
    m_bulletH = 2;
    m_bulletX = m_bulletY = 0;
    m_bulletVx = m_bulletVy = 0;
    m_noviceFlag = 0;
    m_meat = 0;
    m_killCount = 0;
    m_frameCounter = 0;
    m_elapsedTicks = 0;
    m_syncDue = false;
    m_bulletResult = 0;
    m_bulletHitIndex = 0;

    // HuntForFood clears the device before StartGame (0x6060:0x1981 and
    // 0x6060:0x0449), and StartGame proceeds from a cleared screen.
    emit(RenderOp::ClearScreen);

    // 0x6060:0x05ae -- StartGame.
    int numAnimals = m_rng(4) + 5;
    for (int i = 0; i < 17; ++i)
      m_entities[i].state = 0;

    int region = terrainForLandmark(m_landmarkIndex);
    const uint8_t* choices = kRegionChoices[region];

    // CanHunt0, CanHunt1, CanHunt2 (P-0x38..P-0x3a).
    m_terrainFlags[0] = (m_landmarkIndex > 3 && m_landmarkIndex < 13) ? 1 : 0;
    m_terrainFlags[1] = (m_landmarkIndex > 6) ? 1 : 0;
    m_terrainFlags[2] = (m_landmarkIndex < 7) ? 1 : 0;

    // Facing[0..1] := FacingRight.
    m_flags[0] = kFacingRight;
    m_flags[1] = kFacingRight;

    for (int i = 1; i <= numAnimals; ++i)
    {
      int animalType = m_rng(6);
      int slot = i + 2;
      m_entities[slot].state = 2;
      placeEntity(slot, 0, choices[animalType], true);
    }

    // LoadImage('hunter.pcc', HunterImage) -- no simulation effect.
    m_hunter.entity = 0;
    m_hunter.facing = (int8_t)(m_rng(8) - 4);
    m_hunter.frameBase = (int16_t)(m_hunter.facing * 3);
    m_hunter.subframe = 0;
    m_hunter.vx = m_hunter.vy = 0;
    m_hunter.meat = 0;

    m_walking = 0;
    updateVelocity();
    m_entities[0].state = 1;
    m_entities[17].state = 1;
    placeEntity(0, 1, m_hunter.frameBase, true);

    m_turnRemaining = 0;
    m_bulletActive = 0;
    m_bulletW = 2;
    m_bulletH = 2;
    m_period[0] = 9;
    m_period[1] = 6;
    m_period[2] = 6;
    m_bulletPeriod = 4;
    m_killCount = 0;
    m_meat = 0;

    // while KeyPressed do Key := ReadKey; (input already flushed by main).
    m_noviceFlag = 0;
    m_frameCounter = 0;

    // 0x6060:0x1480 FrameStep prologue.  The main loop is split into
    // single-iteration frameStep() calls; the prologue is performed here.
    m_moveCounter = m_period[0];
    m_pollCounter = 5;
    for (int lane = 1; lane <= 2; ++lane)
    {
      m_countdown[lane] = m_period[lane];
      m_active[lane] = 0;
    }
    m_elapsedTicks = 0;
    m_syncDue = false;
    m_bulletTimer = 0;
  }

  void Simulation::queueKey(int keyCode)
  {
    m_keyQueue.push_back(keyCode);
  }

  void Simulation::addTimerTicks(int ticks)
  {
    m_elapsedTicks += ticks;
  }

  void Simulation::emitFillBlack(int x1, int y1, int x2, int y2)
  {
    emit(RenderOp::FillBlack, x1, y1, x2, y2);
  }
  void Simulation::emitLine(int x1, int y1, int x2, int y2, int color)
  {
    emit(RenderOp::Line, x1, y1, x2, y2, color);
  }
  void Simulation::emitPixel(int x, int y, int color)
  {
    emit(RenderOp::PutPixel, x, y, color);
  }
  void Simulation::emitSpriteFrame(int entityIndex, int frame, int x, int y)
  {
    if (m_entities[entityIndex].state == 1 || entityIndex == 0)
    {
      emit(RenderOp::DrawHunter, frame, x, y);
    }
    else
    {
      emit(RenderOp::DrawAnimal, frame, x, y);
    }
  }

  void Simulation::updateVelocity()
  {
    int dx = 0, dy = 0;
    angleVelocity(m_hunter.facing, dx, dy);
    m_hunter.vx = (int16_t)dx;
    m_hunter.vy = (int16_t)dy;
  }

  bool huntOverlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
  {
    return !(ax + aw < bx || bx + bw < ax || ay + ah < by || by + bh < ay);
  }

  bool Simulation::overlaps(const Entity& a, const Entity& b) const
  {
    return huntOverlap(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
  }

  int huntCheckCollision(const Simulation::Entity* entities, int currentIndex, const Simulation::Entity& rect,
                         int* hitIndex)
  {
    for (int j = 0; j <= 16; ++j)
    {
      if (j == currentIndex)
        continue;
      if (entities[j].state == 0)
        continue;
      if (huntOverlap(rect.x, rect.y, rect.w, rect.h, entities[j].x, entities[j].y, entities[j].w, entities[j].h))
      {
        if (hitIndex)
          *hitIndex = j;
        return entities[j].state;
      }
    }
    if (rect.x < 0 || rect.x + rect.w > 319 || rect.y < 0 || rect.y + rect.h > 199)
    {
      return 4;
    }
    return 0;
  }

  void huntApplyFacing(int angle, int& frameBase, uint8_t& flag)
  {
    // 0x6060:0x0201 ApplyFacing.
    if (angle == 0 || angle == -4)
      return;
    bool condition = ((angle < 0) && (flag == kFacingRight)) || ((angle > 0) && (flag == kFacingLeft));
    if (!condition)
      return;
    if (flag == kFacingLeft)
      frameBase -= 24;
    else
      frameBase += 24;
    flag = (flag == 0) ? 1 : 0;
  }

  int finalHuntMeat(int raw)
  {
    // 0x6060:0x1a13: integer result is truncated after the /2 conversion
    // for values >= 3.
    if (raw >= 3)
      return raw / 2;
    return raw;
  }

  int Simulation::checkCollision(int currentIndex, const Entity& rect, int* hitIndex) const
  {
    return huntCheckCollision(m_entities, currentIndex, rect, hitIndex);
  }

  bool Simulation::placeEntity(int slot, int kind, int type, bool draw)
  {
    // 0x6060:0x044c PlaceEntity(PosIndex, FrameIndex).
    HuntRect r;
    if (slot == 0)
    {
      if (!hunterFrameRect(type, r))
        return false;
    }
    else
    {
      if (!terrainObjectRect(type, r))
        return false;
    }
    Entity e;
    e.state = (slot == 0) ? 1 : 2;
    e.w = (int16_t)r.w;
    e.h = (int16_t)r.h;
    int hit = 0;
    do
    {
      int x = m_rng(318 - r.w);
      x = x + (x & 1 ? 1 : 0); // Ord(Odd(X))
      x = x + (x % 4);
      int y = m_rng(199 - r.h);
      e.x = (int16_t)x;
      e.y = (int16_t)y;
    }
    while (checkCollision(slot, e, &hit) != 0);
    m_entities[slot] = e;
    if (draw)
    {
      if (slot == 0)
        emit(RenderOp::DrawHunter, type, e.x, e.y);
      else
        emit(RenderOp::DrawTerrain, type, e.x, e.y);
    }
    (void)kind;
    return true;
  }

  void Simulation::handleKey(int key)
  {
    // 0x6060:0x0f61 HandleKey.
    if (key == 0)
      return;
    if (key == 0x0d)
    { // #13
      m_walking = (m_walking == 0) ? 1 : 0;
    }
    else if (key == 0x3c || key == 0x2c)
    { // '<', ','
      m_turnRemaining = 1;
      m_turnDir = kFacingLeft;
    }
    else if (key == 0x3e || key == 0x2e)
    { // '>', '.'
      m_turnRemaining = 1;
      m_turnDir = kFacingRight;
    }
    else if (key == 0x20)
    { // ' '
      fire();
    }
    else if (key == 0xc8 || key == 0x38)
    { // #200, '8'
      aimTo(-4);
    }
    else if (key == 0xc7 || key == 0x37)
    { // #199, '7'
      aimTo(-3);
    }
    else if (key == 0xcb || key == 0x34)
    { // #203, '4'
      aimTo(-2);
    }
    else if (key == 0xcf || key == 0x31)
    { // #207, '1'
      aimTo(-1);
    }
    else if (key == 0xd0 || key == 0x32)
    { // #208, '2'
      aimTo(0);
    }
    else if (key == 0xd1 || key == 0x33)
    { // #209, '3'
      aimTo(1);
    }
    else if (key == 0xcd || key == 0x36)
    { // #205, '6'
      aimTo(2);
    }
    else if (key == 0xc9 || key == 0x39)
    { // #201, '9'
      aimTo(3);
    }
    else if (key == 0x10)
    { // #16
      m_noviceFlag = (m_noviceFlag == 0) ? 1 : 0;
    }
  }

  void Simulation::aimTo(int target)
  {
    // 0x6060:0x0eec AimStep.
    int diff = (int)m_hunter.facing - target;
    if ((diff > 0 && diff < 4) || diff < -4)
      m_turnDir = kFacingRight;
    else
      m_turnDir = kFacingLeft;
    diff = diff < 0 ? -diff : diff;
    if (diff < 4)
      m_turnRemaining = diff;
    else
      m_turnRemaining = 8 - diff;
  }

  void Simulation::turnStep()
  {
    // 0x6060:0x0da4 TurnStep.
    int newDir = m_hunter.facing;
    if (m_turnDir == kFacingLeft)
      ++newDir;
    else
      --newDir;
    if (newDir < -4)
      newDir = 3;
    if (newDir > 3)
      newDir = -4;
    m_hunter.facing = (int8_t)newDir;
    m_hunter.frameBase = (int16_t)(newDir * 3);
    m_hunter.subframe = 0;
    updateVelocity();
    int posIndex = m_hunter.entity;
    emit(RenderOp::DrawHunter, m_hunter.frameBase + m_hunter.subframe, m_entities[posIndex].x, m_entities[posIndex].y);
  }

  void Simulation::drawBullet(int color)
  {
    // 0x6060:0x0b8c DrawBullet.
    emitPixel(m_bulletX, m_bulletY, color);
    emitPixel(m_bulletX + 1, m_bulletY, color);
    emitPixel(m_bulletX, m_bulletY - 1, color);
    emitPixel(m_bulletX + 1, m_bulletY - 1, color);
  }

  void Simulation::fire()
  {
    // 0x6060:0x0cce Fire.
    if (m_bulletActive != 0 || !m_bullets || *m_bullets <= 0)
      return;
    m_bulletActive = 1;
    m_bulletTimer = m_bulletPeriod;
    --(*m_bullets);
    m_bulletVx = (int)((int16_t)m_hunter.vx * 2);
    m_bulletVy = (int)((int16_t)m_hunter.vy * 2);
    int ox = 0, oy = 0;
    muzzleOffset(m_hunter.facing, ox, oy);
    m_bulletX = m_entities[0].x + ox;
    m_bulletY = m_entities[0].y + oy;
    drawBullet(3);
    // SoundFlag <> 0: Sound(Bullet.Y + 50); Delay(10); NoSound.
    emit(RenderOp::Beep, m_bulletY + 0x32, 10);
  }

  void Simulation::stepBullet()
  {
    // 0x6060:0x0c0d StepBullet.
    m_bulletResult = 0;
    m_bulletHitIndex = 0;
    drawBullet(0);
    m_bulletX += m_bulletVx;
    m_bulletY += m_bulletVy;
    if (m_bulletX < 0 || m_bulletX > 318 || m_bulletY < 1 || m_bulletY > 199)
    {
      m_bulletActive = 0;
      return;
    }
    m_entities[17].state = 0;
    m_entities[17].x = (int16_t)m_bulletX;
    m_entities[17].y = (int16_t)m_bulletY;
    m_entities[17].w = (int16_t)m_bulletW;
    m_entities[17].h = (int16_t)m_bulletH;
    int hit = 0;
    int res = checkCollision(17, m_entities[17], &hit);
    m_bulletResult = res;
    m_bulletHitIndex = hit;
    if (res == 0)
      drawBullet(3);
  }

  void Simulation::applyFacingTo(Target& target, int slot)
  {
    int frameBase = target.frameBase;
    uint8_t flag = m_flags[slot];
    huntApplyFacing((int)target.facing, frameBase, flag);
    target.frameBase = (int16_t)frameBase;
    m_flags[slot] = flag;
  }

  void Simulation::applyFacing(int lane)
  {
    // 0x6060:0x0201 ApplyFacing(Targets[Slot], Slot).
    applyFacingTo(m_targets[lane], lane);
  }

  int Simulation::moveEntity(int entityIndex, Target& desc, int arg)
  {
    // 0x6060:0x0881 MoveEntity(Delta, Entity, Collision).
    (void)entityIndex;
    int posIndex = desc.entity;
    Entity& ent = m_entities[posIndex];

    int oldX = ent.x;
    int oldY = ent.y;
    int oldRight = oldX + ent.w;
    int oldBottom = oldY + ent.h;

    int newX = oldX + desc.vx;
    int newY = oldY + desc.vy;
    if (arg > 0)
    {
      applyFacingTo(desc, arg);
      newX = newX + ((newX & 1) ? 1 : 0); // Ord(Odd(NewX))
    }
    int newRight = ent.w + newX;
    int newBottom = ent.h + newY;

    // Positions[17] := moved snapshot; temporarily hide the mover's kind.
    m_entities[17].state = ent.state;
    m_entities[17].x = (int16_t)newX;
    m_entities[17].y = (int16_t)newY;
    m_entities[17].w = ent.w;
    m_entities[17].h = ent.h;
    ent.state = 0;

    int hit = 0;
    int collision = checkCollision(17, m_entities[17], &hit);
    ent.state = m_entities[17].state;
    if (collision != 0)
      return collision;

    if (oldX < newX)
    {
      int x1 = oldX;
      int y1 = minInt(oldY, newY);
      int x2 = newX - 1;
      int y2 = maxInt(oldBottom, newBottom);
      if (x1 < x2 && y1 < y2)
        emitFillBlack(x1, y1, x2, y2);
    }
    if (oldX > newX)
    {
      int x1 = newRight;
      int y1 = minInt(oldY, newY);
      int x2 = oldRight;
      int y2 = maxInt(oldBottom, newBottom);
      if (x1 < x2 && y1 < y2)
        emitFillBlack(x1, y1, x2, y2);
    }
    if (oldY < newY)
    {
      int x1 = minInt(oldX, newX);
      int y1 = oldY;
      int x2 = maxInt(oldRight, newRight);
      int y2 = newY;
      if (x1 < x2 && y1 < y2)
        emitFillBlack(x1, y1, x2, y2);
    }
    if (oldY > newY)
    {
      int x1 = minInt(oldX, newX);
      int y1 = newBottom;
      int x2 = maxInt(oldRight, newRight);
      int y2 = oldBottom;
      if (x1 < x2 && y1 < y2)
        emitFillBlack(x1, y1, x2, y2);
    }

    int frame = desc.frameBase + desc.subframe;
    if (posIndex == 0)
      emit(RenderOp::DrawHunter, frame, newX, newY);
    else
      emit(RenderOp::DrawAnimal, frame, newX, newY);

    ent.x = (int16_t)newX;
    ent.y = (int16_t)newY;
    return 0;
  }

  void Simulation::removeTarget(int lane)
  {
    // Part of 0x6060:0x10b2 TargetStep when Collision = 4.
    Entity& ent = m_entities[lane];
    ent.state = 0;
    m_active[lane] = 0;
    m_period[lane] = 50;
    emitFillBlack(ent.x, ent.y, ent.x + ent.w, ent.y + ent.h);
  }

  void Simulation::bounceTarget(int lane)
  {
    // Part of 0x6060:0x10b2 TargetStep on animal collision.
    Target& t = m_targets[lane];
    t.vx = (int16_t)(-t.vx);
    t.facing = (int8_t)(-t.facing);
    t.vy = (int16_t)(m_rng(5) - 2);
  }

  int Simulation::targetStep(int lane)
  {
    // 0x6060:0x10b2 TargetStep.
    Target& t = m_targets[lane];
    int res = moveEntity(lane, t, lane);
    if (res == 0)
    {
      t.subframe = (uint8_t)((t.subframe + 1) % 3);
    }
    else if (res == 4)
    {
      removeTarget(lane);
    }
    else
    {
      bounceTarget(lane);
    }
    return res;
  }

  void Simulation::spawnTarget(int lane)
  {
    // 0x6060:0x11ed SpawnTarget.
    if (m_killCount >= 4)
      return; // TargetActive[0] >= 4
    if (m_rng(100) > 6)
      return;

    int animalType = 0;
    bool ok;
    do
    {
      ok = true;
      animalType = m_rng(6);
      if (animalType == 0 && m_terrainFlags[0] == 0)
        ok = false;
      if (animalType == 1 && m_terrainFlags[1] == 0)
        ok = false;
      if (animalType == 2 && m_terrainFlags[2] == 0)
        ok = false;
    }
    while (!ok);

    const SpawnRecord& rec = kSpawnTable[animalType];
    int delay = m_rng(rec.b) + rec.a;
    m_period[lane] = delay;
    m_countdown[lane] = delay;
    int value = m_rng(rec.d) + rec.c;

    Target& t = m_targets[lane];
    t.meat = (int16_t)value;
    t.entity = (uint8_t)lane;
    t.frameBase = (int16_t)(animalType * 4);
    m_flags[lane] = kFacingRight;
    t.subframe = 0;

    HuntRect ar;
    animalFrameRect(t.frameBase, ar);
    Entity& ent = m_entities[lane];
    ent.w = (int16_t)ar.w;
    ent.h = (int16_t)ar.h;

    int hit = 0;
    do
    {
      if (m_rng(2) == 1)
      {
        t.vx = -4;
        ent.x = (int16_t)(316 - ent.w);
        t.facing = -2;
      }
      else
      {
        t.vx = 4;
        ent.x = 0;
        t.facing = 2;
      }
      t.vy = (int16_t)(m_rng(5) - 2);
      ent.y = (int16_t)m_rng(199 - ent.h);
      ok = (checkCollision(lane, ent, &hit) == 0);
    }
    while (!ok);

    m_active[lane] = 1;
    ent.state = 3;
    applyFacing(lane);
    emit(RenderOp::DrawAnimal, t.frameBase + t.subframe, ent.x, ent.y);
  }

  void Simulation::handleAnimalHit(int hitIndex)
  {
    // 0x6060:0x1480 hit handling after BulletHit = 3.
    int freeSlot = 6;
    do
    {
      ++freeSlot;
    }
    while (freeSlot <= 17 && m_entities[freeSlot].state != 0);
    if (freeSlot > 17)
      return;

    m_entities[freeSlot] = m_entities[hitIndex];
    m_entities[freeSlot].state = 2;
    m_active[hitIndex] = 0;
    m_entities[hitIndex].state = 0;

    if (m_entities[freeSlot].x & 1)
    {
      emitLine(m_entities[freeSlot].x, m_entities[freeSlot].y, m_entities[freeSlot].x,
               m_entities[freeSlot].y + m_entities[freeSlot].h, 0);
      m_entities[freeSlot].x = (int16_t)(m_entities[freeSlot].x + 1);
    }
    int frame = m_targets[hitIndex].frameBase + 3;
    emit(RenderOp::DrawAnimal, frame, m_entities[freeSlot].x, m_entities[freeSlot].y);

    m_meat += m_targets[hitIndex].meat;
    ++m_killCount;
  }

  void Simulation::walkStep()
  {
    // 0x6060:0x0e98 WalkStep.
    int res = moveEntity(m_hunter.entity, m_hunter, -1);
    if (res == 0)
    {
      m_hunter.subframe = (uint8_t)((m_hunter.subframe + 1) % 3);
    }
    else
    {
      m_walking = 0;
    }
  }

  void Simulation::frameStep()
  {
    // One iteration of the 0x6060:0x1480 FrameStep repeat loop.  The loop's
    // prologue is done by start(); timer waiting is driven by timerSyncDue().
    m_syncDue = false;

    --m_pollCounter;
    if (m_pollCounter <= 0)
    {
      int key = 0;
      if (!m_keyQueue.empty())
      {
        key = m_keyQueue.front();
        m_keyQueue.erase(m_keyQueue.begin());
      }
      handleKey(key);
      if (m_turnRemaining > 0)
      {
        turnStep();
        --m_turnRemaining;
      }
      m_pollCounter = 5;
    }

    --m_moveCounter;
    if (m_moveCounter <= 0)
    {
      m_moveCounter = m_period[0];
      if (m_walking != 0)
        walkStep();
    }

    --m_bulletTimer;
    if (m_bulletActive != 0)
    {
      if (m_bulletTimer <= 0)
      {
        m_bulletTimer = m_bulletPeriod;
        stepBullet();
        if (m_bulletResult != 0)
          m_bulletActive = 0;
        if (m_bulletResult == 3)
          handleAnimalHit(m_bulletHitIndex);
      }
    }

    for (int lane = 1; lane <= 2; ++lane)
    {
      --m_countdown[lane];
      if (m_countdown[lane] == 0)
      {
        if (m_active[lane] != 0)
          targetStep(lane);
        else
          spawnTarget(lane);
      }
      if (m_countdown[lane] <= 0)
        m_countdown[lane] = m_period[lane];
    }

    ++m_frameCounter;
    if (m_frameCounter % 7 == 0)
      m_syncDue = true;
  }

  int Simulation::finalMeat() const
  {
    return finalHuntMeat(m_meat);
  }

} // namespace uhunt
#endif // OT_APP_ONLY
