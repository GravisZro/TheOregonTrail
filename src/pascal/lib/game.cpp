// Minimal Game/PRNG backend for the self-contained Pascal translation.
// Copied from the original src/uui.cpp and src/usetup.cpp helpers.

#include "game.h"
#include "game_data.h"

#include <algorithm>
#include <cstring>

uint32_t ot_seed_advance(uint32_t s)
{
  uint16_t low = (uint16_t)(s & 0xffff);
  uint16_t high = (uint16_t)(s >> 16);
  uint32_t prod = (uint32_t)low * 0x8405u;
  uint16_t ax = (uint16_t)(prod & 0xffff);
  uint16_t dx = (uint16_t)(prod >> 16);
  uint16_t cx = (uint16_t)(low << 3);
  cx = (uint16_t)(cx + ((cx & 0xff) << 8));
  dx = (uint16_t)(dx + cx);
  dx = (uint16_t)(dx + high);
  uint16_t bx = (uint16_t)(high << 2);
  dx = (uint16_t)(dx + bx);
  auto addDhBl = [](uint16_t d, uint16_t b) -> uint16_t
  {
    uint16_t dh = (uint16_t)(((d >> 8) + (b & 0xff)) & 0xff);
    return (uint16_t)((d & 0x00ff) | (dh << 8));
  };
  dx = addDhBl(dx, bx);
  bx = (uint16_t)(bx << 5);
  dx = addDhBl(dx, bx);
  ax = (uint16_t)(ax + 1);
  if (ax == 0)
    dx = (uint16_t)(dx + 1);
  return (uint32_t)ax | ((uint32_t)dx << 16);
}

int ot_random_int(uint32_t& seed, int n)
{
  if (n <= 0)
    return 0;
  seed = ot_seed_advance(seed);
  uint16_t rem = (uint16_t)((seed >> 16) % (uint32_t)(uint16_t)n);
  if (rem > 0x7fff)
    rem = (uint16_t)(rem - 0x8000);
  return (int)rem;
}

Real48 ot_random_real(uint32_t& seed)
{
  seed = ot_seed_advance(seed);
  uint16_t bx = (uint16_t)(seed & 0xffff);
  uint16_t dx = (uint16_t)(seed >> 16);
  uint8_t al = 0x80;
  int loops = 0x20;
  while ((dx & 0x8000) == 0 && loops > 0)
  {
    uint16_t carry = bx >> 15;
    bx = (uint16_t)(bx << 1);
    dx = (uint16_t)((dx << 1) | carry);
    --al;
    --loops;
  }
  if (loops == 0)
    al = 0;
  uint8_t dh = (uint8_t)((dx >> 8) & 0x7f);
  Real48 r;
  r.b[0] = al;
  r.b[1] = 0;
  r.b[2] = (uint8_t)(bx & 0xff);
  r.b[3] = (uint8_t)(bx >> 8);
  r.b[4] = (uint8_t)(dx & 0xff);
  r.b[5] = dh;
  return r;
}

Game::Game()
{
  setSeed(0x12345678);
  newGame();
}

void Game::newGame()
{
  occupation = Occupation::Banker;
  cashCents = occupationCashCents();
  party.clear();
  leaderName.clear();

  month = 2;
  day = 1;
  year = 1848;

  oxen = food = clothing = bullets = wheels = axles = tongues = 0;
  oxenHalfWounded = false;

  currentLandmark = 0;
  nextLandmark = kLandmarks[0].next;
  distanceRemaining = kLandmarks[0].distance;
  milesTraveled = 0;
  totalMiles = 0;
  totalDistance = 2083;

  pace = 0;
  rations = 0;
  weather = 3;
  daysOnTrail = 0;
  branchChoice = -1;
  arrivedAtLandmark = true;
  riverCrossed = true;
  riverWidth = 0;
  riverDepth = 0;
  riverDepth10 = 30;
  riverDepthReal = Real48::zero();
  riverSpeedReal = Real48::zero();
  riverHasFerry = false;
  riverHasGuide = false;
  guideClothingCost = 0;
  atFort = false;
  gameOver = false;
  partyAbort = false;
  reachedOregon = false;
  won = false;
  deathMessage.clear();
  lastEventText.clear();
  pendingMessages.clear();
  roughTrail = false;
  debugTravel = false;

  std::memset(mapVisited, 0, sizeof(mapVisited));
  mapFlag160a = 0;
  std::memset(rawWeatherA, 0, sizeof(rawWeatherA));
  std::memset(rawWeatherB, 0, sizeof(rawWeatherB));
  std::memset(rawIllness, 0, sizeof(rawIllness));
  std::memset(rawIllnessDays, 0, sizeof(rawIllnessDays));
  weatherZone = 0;
  weather172a = 0;
  weather172e = 1;
  weather1730 = 1;
  weather1732 = 0;
  weather172b = 0;
  weatherAdjustA = Real48::zero();
  weatherAdjustB = Real48::zero();
  std::memset(rawHealthPenalty, 0, sizeof(rawHealthPenalty));
  std::memset(rawHealthAccum, 0, sizeof(rawHealthAccum));

  drownedCount = 0;
  noOxenFlag = false;
  missingPart.clear();
  lastLossText.clear();
  std::memset(trailTomb, 0, sizeof(trailTomb));
}

void Game::setSeed(uint32_t s)
{
  seed = s ? s : 1;
}

int Game::rngInt(int n)
{
  if (n <= 0)
    return 0;
  return ot_random_int(seed, n);
}

Real48 Game::rngReal()
{
  return ot_random_real(seed);
}

int Game::occupationCashCents() const
{
  switch (occupation)
  {
    case Occupation::Banker:
      return 160000;
    case Occupation::Carpenter:
      return 80000;
    default:
      return 40000;
  }
}

int Game::overallHealth() const
{
  int sum = 0, n = 0;
  for (const auto& p : party)
    if (p.alive)
    {
      sum += p.health;
      ++n;
    }
  if (n == 0)
    return 0;
  int v = sum / n;
  return std::max(0, std::min(3, v));
}

struct UgRiverInfo
{
  int depthBase;
  int widthBase;
  int riskBase;
  int fordHazard;
  int extraValue;
};

static const UgRiverInfo kUgRiverInfo[4] = {
  { 1, 600, 3, 0, 3 },
  { 1, 220, 2, 1, 2 },
  { 20, 400, 5, 2, 12 },
  { 6, 1000, 7, 2, 9 },
};

int Game::riverWeatherIndex() const
{
  switch (currentLandmark)
  {
    case 1:
      return 0;
    case 2:
      return 1;
    case 9:
      return 2;
    case 12:
      return 3;
    default:
      return -1;
  }
}

void Game::updateRiverConditions()
{
  int wi = riverWeatherIndex();
  if (wi < 0)
    return;
  const UgRiverInfo& info = kUgRiverInfo[wi];
  Real48 rv = real48FromBytes(rawWeatherA);
  Real48 depthR = Real48::add(Real48::fromInt(info.depthBase), Real48::mul(Real48::fromDouble(2.0), rv));
  depthR = Real48::mul(depthR, Real48::fromDouble(10.0));
  depthR = Real48::add(depthR, Real48::fromDouble(0.5));
  riverDepth10 = depthR.toIntTrunc();
  riverDepth = riverDepth10 / 10;
  riverDepthReal = Real48::div(Real48::fromInt(riverDepth10), Real48::fromInt(10));

  Real48 widthR = Real48::add(Real48::fromInt(info.widthBase), Real48::mul(Real48::fromDouble(15.0), rv));
  riverWidth = widthR.toIntTrunc();

  riverSpeedReal = Real48::add(Real48::fromInt(info.riskBase), rv);
}

void Game::resetRiver()
{
  riverCrossed = false;
  riverHasFerry = (currentLandmark == 1 || currentLandmark == 9);
  riverHasGuide = (currentLandmark == 12);
  guideClothingCost = 2;
  int wi = riverWeatherIndex();
  if (wi >= 0)
  {
    updateRiverConditions();
  }
  else
  {
    riverWidth = 500;
    riverDepth = 3;
    riverDepth10 = 30;
    riverDepthReal = Real48::fromInt(3);
    riverSpeedReal = Real48::fromInt(1);
  }
}

int daysInMonth(int month, int year)
{
  (void)year;
  static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (month < 0)
    month = 0;
  if (month > 11)
    month = 11;
  return dm[month];
}
