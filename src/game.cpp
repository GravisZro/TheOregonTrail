#include "game.h"
#include <cstring>
#include "game_data.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

int ot_min(int a, int b) { return b <= a ? b : a; }
int ot_max(int a, int b) { return b >= a ? b : a; }

bool ot_rects_intersect(const Rect& a, const Rect& b) {
    // Direct translation of the original AABB test at 0x7ce0:0x2a16.
    int16_t aw[4] = {a.x, a.y, a.w, a.h};
    int16_t bw[4] = {b.x, b.y, b.w, b.h};
    if (bw[0] > aw[2]) return false;
    if (bw[3] > aw[1]) return false;
    if (aw[0] > bw[2]) return false;
    if (aw[3] > bw[1]) return false;
    return true;
}

void ot_hunt_step(int8_t animalX, int targetX, int8_t g342, int8_t g343,
                  int8_t* outFacing, int16_t* outOffset) {
    int d = (int)animalX - targetX;
    if ((d > 0 && d < 4) || d < -4) {
        if (outFacing) *outFacing = g343;
    } else {
        if (outFacing) *outFacing = g342;
    }
    int ad = d < 0 ? -d : d;
    if (outOffset) *outOffset = (int16_t)(ad < 4 ? ad : 8 - ad);
}

int daysInMonth(int month, int year) {
    static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (month == 1) {
        bool leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
        return leap ? 29 : 28;
    }
    return dm[month];
}

Game::Game() {
    setSeed(0x12345678);
    newGame();
}

void Game::newGame() {
    occupation = Occupation::Banker;
    cashCents = occupationCashCents();
    party.clear();
    leaderName.clear();
    month = 2; day = 1; year = 1848;
    oxen = food = clothing = bullets = wheels = axles = tongues = 0;
    oxenHalfWounded = false;
    currentLandmark = 0;
    nextLandmark = kLandmarks[0].next;
    distanceRemaining = kLandmarks[0].distance;
    milesTraveled = 0;
    pace = 0; rations = 0; weather = 3; daysOnTrail = 0;
    branchChoice = -1;
    arrivedAtLandmark = true;
    riverCrossed = true;
    atFort = false;
    gameOver = false;
    reachedOregon = false;
    won = false;
    deathMessage.clear();
    lastEventText.clear();
    pendingMessages.clear();
    totalMiles = 0;
    std::memset(mapVisited, 0, sizeof(mapVisited));
    mapFlag160a = 0;
    std::memset(rawWeatherA, 0, sizeof(rawWeatherA));
    std::memset(rawWeatherB, 0, sizeof(rawWeatherB));
    std::memset(rawHealthPenalty, 0, sizeof(rawHealthPenalty));
    std::memset(rawHealthAccum, 0, sizeof(rawHealthAccum));
}

void Game::setSeed(uint32_t s) {
    seed = s ? s : 1;
}

uint32_t ot_seed_advance(uint32_t s) {
    // Exact port of runtime 0x20a40:0xb89 (17-bit? Borland-style LCG with
    // split word arithmetic and lost byte carries in dh += bl).
    uint16_t low = (uint16_t)(s & 0xffff);
    uint16_t high = (uint16_t)(s >> 16);
    uint32_t prod = (uint32_t)low * 0x8405u;
    uint16_t ax = (uint16_t)(prod & 0xffff);
    uint16_t dx = (uint16_t)(prod >> 16);
    uint16_t cx = (uint16_t)(low << 3);
    cx = (uint16_t)(cx + ((cx & 0xff) << 8)); // add ch, cl
    dx = (uint16_t)(dx + cx);
    dx = (uint16_t)(dx + high);
    uint16_t bx = (uint16_t)(high << 2);
    dx = (uint16_t)(dx + bx);
    auto addDhBl = [](uint16_t d, uint16_t b) -> uint16_t {
        uint16_t dh = (uint16_t)(((d >> 8) + (b & 0xff)) & 0xff);
        return (uint16_t)((d & 0x00ff) | (dh << 8));
    };
    dx = addDhBl(dx, bx);
    bx = (uint16_t)(bx << 5);
    dx = addDhBl(dx, bx);
    ax = (uint16_t)(ax + 1);
    if (ax == 0) dx = (uint16_t)(dx + 1); // adc dx,0
    return (uint32_t)ax | ((uint32_t)dx << 16);
}

int ot_random_int(uint32_t& seed, int n) {
    if (n <= 0) return 0;
    seed = ot_seed_advance(seed);
    uint16_t rem = (uint16_t)((seed >> 16) % (uint32_t)(uint16_t)n);
    // 0x10490:0x8c maps values >0x7fff into the signed 15-bit range.
    if (rem > 0x7fff) rem = (uint16_t)(rem - 0x8000);
    return (int)rem;
}

Real48 ot_random_real(uint32_t& seed) {
    seed = ot_seed_advance(seed);
    // 0x20a40:0xb50 normalizes the new 32-bit seed into a Real48 in [0,1).
    uint16_t bx = (uint16_t)(seed & 0xffff);
    uint16_t dx = (uint16_t)(seed >> 16);
    uint8_t al = 0x80;
    int loops = 0x20;
    while ((dx & 0x8000) == 0 && loops > 0) {
        uint16_t carry = bx >> 15;
        bx = (uint16_t)(bx << 1);
        dx = (uint16_t)((dx << 1) | carry);
        --al;
        --loops;
    }
    if (loops == 0) al = 0;
    uint8_t dh = (uint8_t)((dx >> 8) & 0x7f);
    Real48 r;
    r.b[0] = al;                 // exponent
    r.b[1] = 0;                  // ah is never set by 0xb50
    r.b[2] = (uint8_t)(bx & 0xff);
    r.b[3] = (uint8_t)(bx >> 8);
    r.b[4] = (uint8_t)(dx & 0xff);
    r.b[5] = dh;
    return r;
}

static Real48 r6(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
    Real48 r;
    r.b[0] = a; r.b[1] = b; r.b[2] = c; r.b[3] = d; r.b[4] = e; r.b[5] = f;
    return r;
}

Real48 Game::baseMilesForDay() {
    // 0x320:0x0051
    // 0x320:0x0051 uses the Real48 oxen count at DS:0x15c4, including
    // any half-ox loss from the injury event (stored as oxen - 0.5).
    Real48 ox = Real48::fromDouble(oxen - (oxenHalfWounded ? 0.5 : 0.0));
    Real48 f = Real48::div(ox, Real48::fromInt(4));
    Real48 one = Real48::fromInt(1);
    if (Real48::compare(f, one) > 0) f = one;
    Real48 paceR = Real48::fromInt(pace + 2);
    Real48 land = Real48::fromInt(kLandmarks[std::max(0, std::min(17, currentLandmark))].field0);
    return Real48::div(Real48::mul(Real48::mul(paceR, land), f), Real48::fromInt(2));
}

int Game::computeTravelDayMiles() {
    // 0x320:0x38d4
    const Real48 one = Real48::fromInt(1);
    Real48 rain = Real48::sub(one, Real48::div(real48FromBytes(rawWeatherB), Real48::fromInt(40)));
    if (Real48::compare(rain, Real48::zero()) < 0) rain = Real48::zero();
    Real48 c01;
    c01.b[0]=0x7d; c01.b[1]=0xcd; c01.b[2]=0xcc; c01.b[3]=0xcc; c01.b[4]=0xcc; c01.b[5]=0x4c;
    Real48 ill = Real48::sub(one, Real48::mul(Real48::fromInt(weather172a), c01));
    Real48 m = Real48::mul(Real48::mul(baseMilesForDay(), ill), rain);
    return m.toIntTrunc();
}

void Game::dailyUpdate(int arg) {
    // Exact port of 0x10490:0x3be4 (calendar, illness, weather, food,
    // health penalty and weather Real48 state updates).
    static const uint8_t kMonthDays[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    static const uint8_t kClimate[5][24] = {
        {0, 59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64},
        {45, 53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99, 63, 105, 57, 103, 52, 93, 46, 81, 40, 67, 35, 57},
        {35, 53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92, 43, 101, 40, 99, 36, 88, 39, 77, 39, 63, 37, 56},
        {35, 49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91, 43, 99, 38, 97, 35, 87, 41, 76, 44, 61, 38, 51},
        {36, 60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95, 39, 104, 33, 102, 33, 93, 36, 82, 40, 70, 43, 62},
    };
    auto climateByte = [&](int idx) -> int {
        if (idx < 0 || idx >= 120) return 0;
        return kClimate[idx / 24][idx % 24];
    };
    const Real48 c139 = r6(0x88, 0x00, 0x00, 0x00, 0x00, 0x0b); // 139.0
    const Real48 c05  = r6(0x80, 0x00, 0x00, 0x00, 0x00, 0x00); // 0.5
    const Real48 c20  = r6(0x85, 0x00, 0x00, 0x00, 0x00, 0x20); // 20.0
    const Real48 c03  = r6(0x7f, 0x9a, 0x99, 0x99, 0x99, 0x19); // 0.3
    const Real48 cC1  = r6(0x80, 0x9a, 0x99, 0x99, 0x99, 0x19);
    const Real48 c02  = r6(0x7e, 0xcd, 0xcc, 0xcc, 0xcc, 0x4c); // 0.2
    const Real48 c8   = r6(0x84, 0x00, 0x00, 0x00, 0x00, 0x00); // 8.0
    const Real48 c08  = r6(0x80, 0xcd, 0xcc, 0xcc, 0xcc, 0x4c); // 0.8
    const Real48 c09  = r6(0x80, 0x66, 0x66, 0x66, 0x66, 0x66); // 0.9
    const Real48 c097 = r6(0x80, 0x1f, 0x85, 0xeb, 0x51, 0x78); // 0.97
    const Real48 c5   = r6(0x83, 0x00, 0x00, 0x00, 0x00, 0x20); // 5.0
    const Real48 c0003 = r6(0x78, 0x54, 0xe3, 0xa5, 0x9b, 0x44);
    const Real48 zero = Real48::zero();

    int m1 = month + 1;
    ++day;
    if (day > (int)kMonthDays[std::max(1, std::min(12, m1))]) {
        day = 1;
        ++m1;
        if (m1 == 13) { m1 = 1; ++year; }
    }
    month = m1 - 1;

    Real48 hp = real48FromBytes(rawHealthPenalty);
    if (Real48::compare(hp, c139) > 0) hp = c139;

    int activeIll = 0;
    for (int i = 0; i < 5; ++i) {
        if (rawIllness[i] > 0 && rawIllness[i] < 0xff) {
            if (rawIllnessDays[i] > 0) --rawIllnessDays[i];
            ++activeIll;
            if (rawIllnessDays[i] < 1) rawIllness[i] = 0;
        }
    }
    int activeIllCount = activeIll;
    weather172a = activeIllCount;

    Real48 r1 = rngReal();
    if (Real48::compare(r1, c05) < 0) {
        int rnd = rngInt(41);
        int base = climateByte(weatherZone * 24 + (2 * m1 - 1)) - 50;
        weather1730 = base + rnd;
        int evenVal = climateByte(weatherZone * 24 + 2 * m1) - 30;
        Real48 tempTh = Real48::mul(Real48::fromInt(evenVal), c0003);
        Real48 r2 = rngReal();
        weather1732 = (Real48::compare(r2, tempTh) < 0) ? 1 : 0;
        Real48 q = Real48::div(Real48::fromInt(weather1730 + 10), c20);
        int idx = q.toIntTrunc();
        weather172e = idx;
        weather1730 = idx;
    }
    weatherAdjustA = zero;
    weatherAdjustB = zero;
    if (weather1732 == 1) {
        Real48 r3 = rngReal();
        int f = (Real48::compare(r3, c03) < 0) ? 1 : 0;
        weather172e = 2 * f + 6;
        weatherAdjustA = Real48::add(Real48::mul(Real48::fromInt(f), cC1), c02);
        if (weather1730 < 2) {
            ++weather172e;
            weatherAdjustB = Real48::mul(weatherAdjustA, c8);
            weatherAdjustA = zero;
        }
    }

    int d8 = (weather1730 < 3) ? (2 - weather1730) : (weather1730 - 3);
    int alive = aliveCount();
    Real48 clothingPer = (alive > 0)
        ? Real48::div(Real48::fromInt(clothing), Real48::fromInt(alive))
        : Real48::fromInt(clothing);
    Real48 temp = Real48::sub(Real48::fromInt(5 - 2 * weather1730), clothingPer);
    if (Real48::compare(temp, zero) < 0) temp = zero;
    int bp2 = (Real48::compare(temp, c05) > 0) ? 1 : 0;
    (void)bp2;
    Real48 bp14 = (food > 0) ? Real48::fromInt(rations * 2) : Real48::fromInt(8);
    int bp6 = ((pace + 1) * 2) * arg +
              (weather172e > 5 ? 1 : 0) + (weather172e > 7 ? 1 : 0);

    // 0x10490:0x3ef4..0x3f64: if temp > 0.5 or starving, acc = acc + 0.8
    // (the halved local computed before the branch is discarded); otherwise
    // acc = acc * 0.5.
    Real48 acc = real48FromBytes(rawHealthAccum);
    if (Real48::compare(temp, c05) > 0 || food == 0)
        acc = Real48::add(acc, c08);
    else
        acc = Real48::mul(acc, c05);
    real48ToBytes(acc, rawHealthAccum);

    hp = Real48::mul(hp, c09);
    hp = Real48::add(hp, Real48::fromInt(d8));
    hp = Real48::add(hp, temp);
    hp = Real48::add(hp, bp14);
    hp = Real48::add(hp, Real48::fromInt(bp6));
    hp = Real48::add(hp, acc);
    hp = Real48::add(hp, Real48::fromInt(activeIllCount));
    hp = Real48::add(hp, Real48::fromInt(weather172b));

    int cons = aliveCount() * (3 - rations);
    if (cons < food) food -= cons; else food = 0;

    Real48 wa = real48FromBytes(rawWeatherA);
    wa = Real48::add(Real48::mul(wa, c09), weatherAdjustA);
    real48ToBytes(wa, rawWeatherA);
    Real48 wb = real48FromBytes(rawWeatherB);
    wb = Real48::add(Real48::mul(wb, c097), weatherAdjustB);
    real48ToBytes(wb, rawWeatherB);
    if (Real48::compare(wb, zero) > 0) {
        if (weather1730 > 2 || weather172e == 8) {
            wa = Real48::add(wa, c05);
            real48ToBytes(wa, rawWeatherA);
            if (Real48::compare(wb, c5) > 0) wb = Real48::sub(wb, c5);
            else wb = zero;
            real48ToBytes(wb, rawWeatherB);
        }
    }
    if (Real48::compare(hp, c139) > 0) hp = c139;
    real48ToBytes(hp, rawHealthPenalty);
    weather172b = 0;
    weather = std::max(0, std::min(9, weather172e));
    // Keep the higher-level party view synchronized with the original
    // DS:0x15de/0x15e3 illness/death flags used by events and save records.
    for (int i = 0; i < 5 && i < (int)party.size(); ++i) {
        party[i].alive = rawIllness[i] != 0xff;
        party[i].illnessDays = rawIllnessDays[i];
    }
}

int Game::rngInt(int n) {
    if (n <= 0) return 0;
    return ot_random_int(seed, n);
}

Real48 Game::rngReal() {
    return ot_random_real(seed);
}

int Game::aliveCount() const {
    int c = 0;
    for (auto& p : party) if (p.alive) ++c;
    return c;
}

int Game::overallHealth() const {
    int sum = 0, n = 0;
    for (auto& p : party) if (p.alive) { sum += p.health; ++n; }
    if (n == 0) return 0;
    int v = sum / n;
    return std::max(0, std::min(3, v));
}

int Game::healthIndex() const {
    // 0x10490:0x2db7: trunc(rawHealthPenalty / 35) indexes the original table
    // good/fair/poor/very poor (0..3).
    Real48 hp = real48FromBytes(rawHealthPenalty);
    int idx = Real48::div(hp, Real48::fromInt(35)).toIntTrunc();
    if (idx < 0) idx = 0;
    if (idx > 3) idx = 3;
    return idx;
}

std::string Game::healthName() const {
    static const char* names[4] = {"good", "fair", "poor", "very poor"};
    return names[healthIndex()];
}

std::string Game::weatherName(int w) {
    // Exact DS:0xc88 table, 10 entries of 11 bytes.
    static const char* names[10] = {
        "very cold", "cold", "cool", "warm", "hot",
        "very hot", "rainy", "snowy", "very rainy", "very snowy"
    };
    if (w < 0 || w > 9) w = 3;
    return names[w];
}

std::string Game::paceName(int p) {
    static const char* names[3] = {"steady", "strenuous", "grueling"};
    return names[std::max(0, std::min(2, p))];
}

std::string Game::rationName(int r) {
    static const char* names[3] = {"filling", "meager", "bare bones"};
    return names[std::max(0, std::min(2, r))];
}

std::string Game::monthName(int m) {
    if (m < 0 || m > 11) m = 0;
    return kMonthNames[m];
}

std::string Game::occupationName(Occupation o) {
    switch (o) {
        case Occupation::Banker: return "banker from Boston";
        case Occupation::Carpenter: return "carpenter from Ohio";
        default: return "farmer from Illinois";
    }
}

const char* Game::currentLandmarkName() const {
    if (currentLandmark < 0 || currentLandmark >= 18) return "";
    return kLandmarks[currentLandmark].name;
}

const char* Game::nextLandmarkName() const {
    int idx = nextLandmark;
    if (idx < 0 || idx >= 18) idx = currentLandmark;
    return kLandmarks[idx].name;
}

int Game::occupationCashCents() const {
    switch (occupation) {
        case Occupation::Banker: return 160000;   // $1600
        case Occupation::Carpenter: return 80000; // $800
        default: return 40000;                    // $400
    }
}

int Game::occupationMultiplier() const {
    switch (occupation) {
        case Occupation::Banker: return 1;
        case Occupation::Carpenter: return 2;
        default: return 3;
    }
}

void Game::setOccupation(Occupation o) {
    occupation = o;
    cashCents = occupationCashCents();
}

void Game::initParty(const std::vector<std::string>& names) {
    party.clear();
    for (auto& n : names) {
        Person p;
        p.name = n;
        p.health = 3;
        p.alive = true;
        party.push_back(p);
    }
    if (!party.empty()) leaderName = party[0].name;
}

void Game::advanceDate(int days) {
    for (int i = 0; i < days; ++i) {
        ++day;
        int dim = daysInMonth(month, year);
        if (day > dim) {
            day = 1;
            ++month;
            if (month >= 12) { month = 0; ++year; }
        }
    }
}

void Game::consumeFood() {
    int people = aliveCount();
    if (people <= 0) return;
    static const int lbs[3] = {3, 2, 1};
    int need = people * lbs[std::max(0, std::min(2, rations))];
    if (food >= need) {
        food -= need;
    } else {
        food = 0;
        for (auto& p : party) if (p.alive) {
            p.health = std::max(0, p.health - 1);
            if (rngInt(3) == 0) p.illnessDays = std::max(p.illnessDays, 2);
        }
    }
}

void Game::updateHealthDaily() {
    for (auto& p : party) {
        if (!p.alive) continue;
        if (p.illnessDays > 0) {
            --p.illnessDays;
            if (p.illnessDays == 0 && p.health < 3) p.health = std::min(3, p.health + 1);
        }
        int d = 0;
        if (rations == 0 && pace <= 1) d += 1;
        if (rations == 1 && pace >= 1) d -= 1;
        if (rations >= 2) d -= 1;
        if (pace == 2) d -= (rations == 0 ? 1 : 2);
        else if (pace == 1 && rations == 2) d -= 1;
        if (weather == 0 || weather == 8) d -= 1;
        if (p.health == 3 && p.illnessDays == 0 && rngInt(4) == 0) {
            p.health = std::min(3, p.health + 1);
        }
        if (d < 0) {
            p.health = std::max(0, p.health + (d / 2));
        } else if (d > 0 && rngInt(3) == 0) {
            p.health = std::min(3, p.health + 1);
        }
        if (p.health == 0 && rngInt(100) < 8) {
            p.alive = false;
            p.illnessDays = 0;
        }
    }
    checkDeath();
}

void Game::rollWeather() {
    // Seasonal temperature bands; weather can also change through events.
    int season = month;
    int coldChance = 0, wetChance = 0;
    if (season <= 1 || season >= 10) { coldChance = 55; wetChance = 30; }
    else if (season <= 3) { coldChance = 25; wetChance = 35; }
    else if (season <= 6) { coldChance = 0; wetChance = 20; }
    else if (season <= 9) { coldChance = 15; wetChance = 25; }
    else { coldChance = 45; wetChance = 25; }
    int r = rngInt(100);
    if (r < coldChance) {
        weather = rngInt(2) ? 0 : 1;
        if (rngInt(100) < wetChance) weather = (weather == 0) ? 8 : 6;
    } else if (r < coldChance + 55) {
        weather = rngInt(3); // 0..2? choose cool/warm/hot
        weather = rngInt(3) + 2;
        if (rngInt(100) < wetChance) weather = rngInt(2) ? 5 : 7;
    } else {
        weather = 4;
    }
}

int Game::paceMiles() const {
    static const int base[3] = {16, 24, 32};
    int m = base[std::max(0, std::min(2, pace))];
    if (weather == 5 || weather == 6) m = m * 4 / 5;
    else if (weather == 7 || weather == 8) m = m * 3 / 5;
    else if (weather == 0 || weather == 4) m = m * 9 / 10;
    int h = overallHealth();
    if (h == 0) m = m * 2 / 3;
    else if (h == 1) m = m * 4 / 5;
    if (oxen < 2) m = 0;
    if (oxen >= 2 && oxen < 4) m = m * 3 / 4;
    return std::max(0, m);
}

void Game::arriveAtLandmark() {
    currentLandmark = nextLandmark;
    if (currentLandmark >= 17) {
        currentLandmark = 17;
        reachedOregon = true;
        won = aliveCount() > 0;
        distanceRemaining = 0;
        arrivedAtLandmark = true;
        return;
    }
    const auto& lm = kLandmarks[currentLandmark];
    int alt = lm.alt_next;
    int next = (alt != 0 && (branchChoice == 2 || (branchChoice == 1 && lm.next != 0 && false))) ? alt : lm.next;
    // Branch selection defaults to the table's primary route.
    if (alt != 0 && branchChoice == 2) {
        next = alt;
        distanceRemaining = lm.alt_distance;
    } else {
        next = lm.next;
        distanceRemaining = lm.distance;
    }
    if (distanceRemaining == 0) distanceRemaining = lm.distance;
    nextLandmark = next;
    arrivedAtLandmark = true;
    branchChoice = -1;
    // Rivers
    riverCrossed = true;
    if (currentLandmark == 1 || currentLandmark == 2 ||
        currentLandmark == 9 || currentLandmark == 12) {
        resetRiver();
        riverCrossed = false;
    }
    atFort = (currentLandmark == 3 || currentLandmark == 5 ||
              currentLandmark == 8 || currentLandmark == 11 ||
              currentLandmark == 13 || currentLandmark == 15);
}

void Game::resetRiver() {
    riverCrossed = false;
    // 0x4420:0x18bb river flags: ferry on the Kansas and Green rivers
    // (river indices 0 and 2); Shoshoni guide only at the Snake River
    // (river index 3), asking rng(2)+2 sets of clothing (0x4420:0x0e3b).
    riverHasFerry = (currentLandmark == 1 || currentLandmark == 9);
    riverHasGuide = (currentLandmark == 12);
    // The actual offer cost is rolled fresh in the 0x4420:0x0e2c guide
    // handler; keep this legacy field in the valid 2..3 range.
    guideClothingCost = 2;
    // 0x4420:0x0000 computes width/depth from the weather Real48 at DS:0x15ec
    // and the four river table records at DS:0x32 (stride 10 bytes):
    //   width = trunc(15 * weatherA + field[1])
    //   depth10 = trunc((2 * weatherA + field[0]) * 10 + 0.5)
    static const uint16_t kRiverTable[4][5] = {
        {1, 600, 3, 0, 3},
        {1, 220, 2, 1, 2},
        {20, 400, 5, 2, 12},
        {6, 1000, 7, 2, 9},
    };
    int ri = 0;
    if (currentLandmark == 2) ri = 1;
    else if (currentLandmark == 9) ri = 2;
    else if (currentLandmark == 12) ri = 3;
    else if (currentLandmark != 1) ri = -1;
    if (ri >= 0) {
        Real48 weatherA = real48FromBytes(rawWeatherA);
        Real48 w = Real48::add(
            Real48::mul(Real48::fromDouble(15.0), weatherA),
            Real48::fromInt(kRiverTable[ri][1]));
        riverWidth = w.toIntTrunc();
        Real48 d = Real48::add(
            Real48::mul(Real48::fromInt(2), weatherA),
            Real48::fromInt(kRiverTable[ri][0]));
        d = Real48::mul(d, Real48::fromDouble(10.0));
        d = Real48::add(d, Real48::fromDouble(0.5));
        riverDepth10 = d.toIntTrunc();
        riverDepthReal = Real48::div(Real48::fromInt(riverDepth10),
                                     Real48::fromDouble(10.0));
        riverSpeedReal = Real48::add(
            Real48::fromInt(kRiverTable[ri][2]), weatherA);
        riverDepth = riverDepth10 / 10;
    } else {
        riverWidth = 500; riverDepth = 3; riverDepth10 = 30;
        riverDepthReal = Real48::fromInt(3);
        riverSpeedReal = Real48::fromInt(1);
    }
    if (riverDepth10 < 0) riverDepth10 = 0;
}

void Game::startRiverIfNeeded() {
    if (currentLandmark == 1 || currentLandmark == 2 || currentLandmark == 9 || currentLandmark == 12) {
        if (riverCrossed) resetRiver();
    }
}

void Game::waitAtRiver() {
    advanceDate(1);
    ++daysOnTrail;
    consumeFood();
    rollWeather();
    if (rngInt(2) == 0) riverDepth = std::max(1, riverDepth + rngRange(-1, 1));
    if (rngInt(3) == 0) riverDepth = std::max(1, riverDepth - 1);
    updateHealthDaily();
}

std::string Game::crossRiver(int method) {
    if (riverCrossed) return "The river has already been crossed.";
    if (method == 0) { // ford
        if (riverDepth > 5) {
            int lost = rngRange(1, 3);
            for (auto& p : party) if (p.alive && rngInt(4) == 0) p.health = std::max(0, p.health - 1);
            food = std::max(0, food - lost * 20);
            if (rngInt(3) == 0) oxen = std::max(0, oxen - rngRange(1, 2));
            checkDeath();
            return "The river is too deep to ford.  You lose supplies and time.";
        }
        int r = rngInt(100);
        if (r < 15 + (riverDepth > 3 ? 25 : 0) + (weather >= 5 && weather <= 8 ? 10 : 0)) {
            int lost = rngRange(1, 2);
            food = std::max(0, food - lost * 10);
            advanceDate(1); ++daysOnTrail;
            return "You become stuck in the mud.  Lose 1 day.";
        }
        if (r < 35) return "It was a muddy crossing, but you did not get stuck.";
        riverCrossed = true;
        return "You made the crossing successfully.";
    } else if (method == 1) { // caulk and float
        if (riverDepth < 2) return "The river is too shallow to float across.";
        int risk = 10 + (riverDepth > 4 ? 20 : 0) + (weather >= 7 ? 15 : 0);
        int r = rngInt(100);
        if (r < risk) {
            std::stringstream ss;
            ss << "The wagon tipped over while floating.  You lose:";
            if (rngInt(2) && food > 0) { int l = std::min(food, rngRange(20, 100)); food -= l; ss << " " << l << " pounds of food"; }
            if (rngInt(2) && clothing > 0) { --clothing; ss << " 1 set of clothing"; }
            if (rngInt(4) == 0) { int which = rngInt(3); if (which == 0 && wheels) --wheels; else if (which == 1 && axles) --axles; else if (tongues) --tongues; }
            return ss.str();
        }
        if (r < risk + 12) return "It was a rough crossing, but you did not overturn.";
        riverCrossed = true;
        return "You had no trouble floating the wagon across.";
    } else if (method == 2) { // ferry
        if (!riverHasFerry) return "There is no ferry here.";
        int wait = rngRange(1, 3);
        if (cashCents < 500) return "You do not have enough money to pay for the ferry.";
        cashCents -= 500;
        advanceDate(wait); daysOnTrail += wait;
        consumeFood();
        if (rngInt(100) < 8) return "The ferry broke loose from moorings.  You lose supplies.";
        riverCrossed = true;
        return "The ferry got your party and wagon safely across.";
    } else if (method == 3) { // Indian guide
        if (!riverHasGuide) return "No Shoshoni guide is available here.";
        if (clothing < guideClothingCost)
            return "You don't have " + std::to_string(guideClothingCost) + " sets of clothing.";
        clothing -= guideClothingCost;
        riverCrossed = true;
        if (riverDepth < 3)
            return "The Shoshoni guide will help you ford the river.";
        return "The Shoshoni guide will help you float your wagon across.";
    }
    return "";
}

bool Game::travelOneDay() {
    if (gameOver || reachedOregon) return false;
    advanceDate(1);
    ++daysOnTrail;
    rollWeather();
    consumeFood();
    updateHealthDaily();
    if (gameOver) return false;
    int miles = paceMiles() + rngRange(-3, 3);
    if (miles < 1) miles = 1;
    // Chance of daily event.
    if (rngInt(100) < 18) {
        std::string ev = maybeEvent();
        if (!ev.empty()) addMessage(ev);
    }
    milesTraveled += miles;
    totalMiles += miles;
    if (miles >= distanceRemaining) {
        int extra = miles - distanceRemaining;
        distanceRemaining = 0;
        milesTraveled = extra;
        int prev = currentLandmark;
        arriveAtLandmark();
        if (currentLandmark != prev) return true;
    } else {
        distanceRemaining -= miles;
    }
    return false;
}

void Game::restDays(int n) {
    for (int i = 0; i < n && !gameOver && !reachedOregon; ++i) {
        advanceDate(1);
        ++daysOnTrail;
        consumeFood();
        rollWeather();
        for (auto& p : party) if (p.alive && p.health < 3 && rngInt(2) == 0) p.health++;
        updateHealthDaily();
    }
}

void Game::chooseBranch(int option) {
    branchChoice = option;
    const auto& lm = kLandmarks[currentLandmark];
    if (option == 2 && lm.alt_next != 0) {
        nextLandmark = lm.alt_next;
        distanceRemaining = lm.alt_distance;
    } else {
        nextLandmark = lm.next;
        distanceRemaining = lm.distance;
    }
    arrivedAtLandmark = false;
}

bool Game::continueJourney() {
    const auto& lm = kLandmarks[currentLandmark];
    if (currentLandmark == 16) {
        // The Dalles handled by caller (Columbia River / Barlow Road).
        if (branchChoice == 2) {
            nextLandmark = 17;
            distanceRemaining = lm.distance;
            arrivedAtLandmark = false;
            branchChoice = -1;
            return true;
        }
    }
    if (lm.alt_next != 0 && branchChoice < 0) {
        return false; // caller must ask branch choice
    }
    if (branchChoice == 2 && lm.alt_next != 0) {
        nextLandmark = lm.alt_next;
        distanceRemaining = lm.alt_distance;
    } else {
        nextLandmark = lm.next;
        distanceRemaining = lm.distance;
    }
    if (nextLandmark >= 18) nextLandmark = 17;
    arrivedAtLandmark = false;
    branchChoice = -1;
    return true;
}

std::string Game::addFoodFromHunt(int pounds) {
    // Exact message/cap flow from 0x6060:0x1a36..0x1bc0.
    if (pounds <= 0) return "You were unable to shoot any food.";
    std::stringstream ss;
    ss << "From the animals you shot, you got " << pounds << " pound"
       << (pounds == 1 ? "" : "s") << " of meat.  ";
    if (food >= 2000) {
        ss << "However, your wagon is full.";
        return ss.str();
    }
    if (food + pounds > 2000) {
        pounds = 2000 - food;
        if (pounds <= 100)
            ss << "However, your wagon will only hold another " << pounds << " pounds of food.";
    }
    if (pounds > 100) {
        pounds = 100;
        ss << "However, you were only able to carry 100 pounds back to the wagon.";
    }
    food += pounds;
    return ss.str();
}

std::string Game::takeDamageOrLose(const std::string& what, int amount) {
    (void)what; (void)amount;
    return "";
}

void Game::killPerson(int index, const std::string& cause) {
    if (index < 0 || index >= (int)party.size()) return;
    if (!party[index].alive) return;
    party[index].alive = false;
    party[index].health = 0;
    addMessage(party[index].name + " has " + cause + ".");
    checkDeath();
}

void Game::checkDeath() {
    if (aliveCount() == 0 && !party.empty() && !gameOver) {
        gameOver = true;
        won = false;
        deathMessage = "All of the people in your party have died.";
    }
}

std::string Game::maybeEvent() {
    int people = aliveCount();
    if (people == 0) return "";
    int roll = rngInt(100);
    static const char* illnesses[6] = {"exhaustion", "typhoid", "cholera", "measles", "dysentery", "a fever"};
    auto randomAlive = [&]() -> int {
        std::vector<int> idx;
        for (int i = 0; i < (int)party.size(); ++i) if (party[i].alive) idx.push_back(i);
        return idx.empty() ? 0 : idx[rngInt((int)idx.size())];
    };
    if (roll < 8) { // snakebite
        int i = randomAlive();
        party[i].health = std::max(0, party[i].health - 1);
        party[i].illnessDays = 10;
        return party[i].name + " has a snakebite.";
    } else if (roll < 22) { // illness
        int i = randomAlive();
        std::string ill = illnesses[rngInt(6)];
        party[i].illnessDays = rngRange(3, 10);
        party[i].health = std::max(0, party[i].health - 1);
        return party[i].name + " has " + ill + ".";
    } else if (roll < 28) { // injury
        int i = randomAlive();
        party[i].health = std::max(0, party[i].health - 1);
        party[i].illnessDays = rngRange(4, 9);
        return party[i].name + " has a broken " + (rngInt(2) ? "arm." : "leg.");
    } else if (roll < 36) { // wagon part breaks
        if (rngInt(3) == 0) return "";
        const char* part = "wheel";
        int* stock = &wheels;
        int which = rngInt(3);
        if (which == 1) { part = "axle"; stock = &axles; }
        else if (which == 2) { part = "tongue"; stock = &tongues; }
        if (*stock > 0) {
            --*stock;
            return std::string("Broken wagon ") + part + ".  You were able to repair the wagon with a spare part.";
        }
        advanceDate(1);
        return std::string("Broken wagon ") + part + ".  You were unable to repair it.";
    } else if (roll < 44) { // weather events
        int r = rngInt(4);
        if (r == 0) { weather = 6; advanceDate(1); return "Snow bound.  You lose a day."; }
        if (r == 1) { weather = 8; advanceDate(1); return "Severe blizzard.  You lose a day."; }
        if (r == 2) { weather = 7; return "Severe thunderstorm."; }
        weather = 0; return "Heavy fog.";
    } else if (roll < 52) { // trail hazards
        int r = rngInt(4);
        if (r == 0) { advanceDate(1); return "Rough trail.  Lose 1 day."; }
        if (r == 1) { advanceDate(2); return "Impassable trail.  Lose 2 days."; }
        if (r == 2) { advanceDate(1); return "Lose trail.  Lose 1 day."; }
        advanceDate(1); return "Wrong trail.  Lose 1 day.";
    } else if (roll < 60) { // food/water
        int r = rngInt(3);
        if (r == 0) { int p = std::min(food, 20); food -= p; return "Bad Water.  You lose some food."; }
        if (r == 1) { oxen = std::max(0, oxen - (rngInt(2) ? 0 : 1)); return "Very little water.  Inadequate grass."; }
        return "Find wild fruit.  You find wild fruit.";
    } else if (roll < 68) { // abandoned wagon
        int r = rngInt(4);
        if (r == 0 && food < 2000) { int f = rngRange(50, 250); food = std::min(2000, food + f); return "You find an abandoned wagon with " + std::to_string(f) + " pounds of food."; }
        if (r == 1 && clothing < 30) { ++clothing; return "You find an abandoned wagon with 1 set of clothing."; }
        if (r == 2) { ++wheels; return "You find an abandoned wagon with a wagon wheel."; }
        return "You find an abandoned wagon, but it is empty.";
    } else if (roll < 76) { // thief
        int r = rngInt(4);
        if (r == 0 && food > 0) { int l = std::min(food, rngRange(20, 80)); food -= l; return "A thief comes during the night and steals " + std::to_string(l) + " pounds of food."; }
        if (r == 1 && clothing > 0) { --clothing; return "A thief comes during the night and steals a set of clothing."; }
        if (r == 2 && bullets > 0) { int l = std::min(bullets, 20); bullets -= l; return "A thief comes during the night and steals ammunition."; }
        if (oxen > 2) { --oxen; return "A thief comes during the night and steals an ox."; }
        return "";
    } else if (roll < 84) { // fire
        if (rngInt(3) == 0) return "";
        std::stringstream ss;
        ss << "A fire in the wagon results in the loss of:";
        if (food > 0) { int l = std::min(food, rngRange(20, 100)); food -= l; ss << " " << l << " pounds of food"; }
        if (clothing > 0 && rngInt(2)) { --clothing; ss << ", 1 set of clothing"; }
        if (wheels > 0 && rngInt(2)) { --wheels; ss << ", wagon wheel"; }
        return ss.str();
    } else if (roll < 92) { // oxen
        int r = rngInt(3);
        if (r == 0 && oxen > 0) { --oxen; return "Ox wanders off.  One of the oxen is lost."; }
        if (r == 1 && oxen > 0) { --oxen; return "One of the oxen has died."; }
        if (r == 2 && oxen > 0) return "One of the oxen is injured.";
        return "";
    } else if (roll < 96) {
        if (food < 2000) { int f = rngRange(40, 160); food = std::min(2000, food + f); return "Indians help find food.  You get " + std::to_string(f) + " pounds."; }
        return "";
    } else {
        return "You pass a gravesite.";
    }
}

int Game::computeScore() const {
    // 0x7ce0:0x49a: party health points = alive * (500 - 100*healthIdx).
    int points = aliveCount() * (500 - 100 * healthIndex());
    points += 50; // wagon
    points += oxen * 4;
    points += spareParts() * 2;
    points += clothing * 2;
    points += (bullets / 50) * 1;
    points += (food / 25) * 1;
    points += (cashCents / 100) / 5;
    points *= occupationMultiplier();
    return points;
}

std::string Game::ratingForScore(int score) const {
    // Exact thresholds from 0x10490:0x2b22..0x2bc0.
    if (score < 0) return "";
    if (score <= 2999) return "Greenhorn";
    if (score <= 5999) return "Adventurer";
    if (score <= 30000) return "Trail guide";
    return "";
}

void Game::resetTopTen(const std::vector<HighScore>& defaults) {
    highScores = defaults;
    std::sort(highScores.begin(), highScores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (highScores.size() > 10) highScores.resize(10);
}

bool Game::qualifiesForTopTen(int score) const {
    if (highScores.size() < 10) return true;
    return score > highScores.back().score;
}

void Game::insertHighScore(const std::string& name, int score) {
    if (score < 0) score = 0;
    HighScore h;
    h.name = name.substr(0, 15);
    h.score = (uint16_t)std::min(score, 65535);
    highScores.push_back(h);
    std::sort(highScores.begin(), highScores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (highScores.size() > 10) highScores.resize(10);
}
