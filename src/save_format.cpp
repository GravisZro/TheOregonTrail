#include "save_format.h"
#include "real48.h"
#include "game_data.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>

namespace savefmt {

static uint16_t get16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static void put16(uint8_t* p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void putReal(uint8_t* p, const Real48& r) { real48ToBytes(r, p); }
static Real48 getReal(const uint8_t* p) { return real48FromBytes(p); }

std::vector<GameRecord> readGameRecords(const std::string& path) {
    std::vector<GameRecord> recs(kGameSlots);
    for (auto& r : recs) r.fill(0);
    std::ifstream f(path, std::ios::binary);
    if (!f) return recs;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
    for (int i = 0; i < kGameSlots; ++i) {
        size_t off = (size_t)i * kGameRecordSize;
        if (off + kGameRecordSize > data.size()) break;
        std::memcpy(recs[i].data(), data.data() + off, kGameRecordSize);
    }
    return recs;
}

bool writeGameRecords(const std::vector<GameRecord>& recs, const std::string& path) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    for (int i = 0; i < kGameSlots; ++i) {
        if (i < (int)recs.size()) f.write((const char*)recs[i].data(), kGameRecordSize);
        else {
            std::vector<char> z(kGameRecordSize, 0);
            f.write(z.data(), z.size());
        }
    }
    return (bool)f;
}

std::vector<HighScore> readHighScores(const std::vector<HighScore>& defaults,
                                      const std::string& path) {
    std::vector<HighScore> out;
    std::ifstream f(path, std::ios::binary);
    if (f) {
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                                  std::istreambuf_iterator<char>());
        if (data.size() >= (size_t)kHighScoreCount * kHighScoreRecordSize) {
            for (int i = 0; i < kHighScoreCount; ++i) {
                const uint8_t* r = data.data() + i * kHighScoreRecordSize;
                int L = r[0];
                if (L > 15) L = 15;
                HighScore hs;
                hs.name.assign((const char*)r + 1, L);
                hs.score = get16(r + 16);
                out.push_back(std::move(hs));
            }
        }
    }
    if (out.empty()) out = defaults;
    return out;
}

bool writeHighScores(const std::vector<HighScore>& scores, const std::string& path) {
    std::vector<uint8_t> data((size_t)kHighScoreCount * kHighScoreRecordSize, 0);
    for (int i = 0; i < kHighScoreCount && i < (int)scores.size(); ++i) {
        uint8_t* r = data.data() + i * kHighScoreRecordSize;
        int L = (int)scores[i].name.size();
        if (L > 15) L = 15;
        r[0] = (uint8_t)L;
        if (L) std::memcpy(r + 1, scores[i].name.data(), L);
        put16(r + 16, scores[i].score);
    }
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write((const char*)data.data(), data.size());
    return (bool)f;
}

void zeroHighScores(const std::string& path) {
    std::vector<uint8_t> data((size_t)kHighScoreCount * kHighScoreRecordSize, 0);
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (f) f.write((const char*)data.data(), data.size());
}

std::array<TombstoneRecord, 2> readTombstoneRecords(const std::string& path) {
    std::array<TombstoneRecord, 2> recs;
    for (auto& r : recs) r.fill(0);
    std::ifstream f(path, std::ios::binary);
    if (!f) return recs;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
    for (int i = 0; i < 2; ++i) {
        size_t off = (size_t)i * kTombstoneRecordSize;
        if (off + kTombstoneRecordSize > data.size()) break;
        std::memcpy(recs[i].data(), data.data() + off, kTombstoneRecordSize);
    }
    return recs;
}

bool writeTombstoneRecords(const std::array<TombstoneRecord, 2>& recs,
                           const std::string& path) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    for (int i = 0; i < 2; ++i) f.write((const char*)recs[i].data(), kTombstoneRecordSize);
    return (bool)f;
}

TombstoneRecord makeTombstoneRecord(const Game& g, const std::string& name,
                                    const std::string& epitaph) {
    TombstoneRecord r;
    r.fill(0);
    r[0] = (uint8_t)g.currentLandmark;
    r[1] = (uint8_t)g.nextLandmark;
    r[2] = (uint8_t)std::max(0, std::min(255, g.distanceRemaining));
    int nl = std::min<int>(10, (int)name.size());
    r[3] = (uint8_t)nl;
    if (nl) std::memcpy(r.data() + 4, name.data(), nl);
    int el = std::min<int>(40, (int)epitaph.size());
    r[14] = (uint8_t)el;
    if (el) std::memcpy(r.data() + 15, epitaph.data(), el);
    return r;
}

void decodeTombstoneRecord(const TombstoneRecord& r, Tombstone& out) {
    int nl = std::min<int>(10, r[3]);
    out.name.assign((const char*)r.data() + 4, nl);
    int el = std::min<int>(40, r[14]);
    out.epitaph.assign((const char*)r.data() + 15, el);
}

void zeroTombstoneRecords(const std::string& path) {
    std::array<TombstoneRecord, 2> recs;
    for (auto& r : recs) r.fill(0);
    writeTombstoneRecords(recs, path);
}

std::array<uint8_t, 9> readJoycal(const std::string& path) {
    std::array<uint8_t, 9> out = {200, 0, 200, 0, 200, 0, 200, 0, 1};
    std::ifstream f(path, std::ios::binary);
    if (!f) return out;
    f.read((char*)out.data(), out.size());
    return out;
}
bool writeJoycal(const std::array<uint8_t, 9>& data, const std::string& path) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write((const char*)data.data(), data.size());
    return (bool)f;
}

} // namespace savefmt

using namespace savefmt;

// ----- Game record encode/decode (DS:0x1588..0x1616 snapshot) -------
void Game::encodeSaveRecord(uint8_t out[143]) const {
    std::memset(out, 0, 143);
    // 0x1588: 1-based occupation (1 banker, 2 carpenter, 3 farmer).
    out[0x00] = (uint8_t)((int)occupation + 1);
    // 0x1589..0x15bf: five 11-byte Pascal name slots.
    for (int i = 0; i < 5 && i < (int)party.size(); ++i) {
        uint8_t* slot = out + 1 + i * 11;
        int L = std::min<int>(10, (int)party[i].name.size());
        slot[0] = (uint8_t)L;
        if (L) std::memcpy(slot + 1, party[i].name.data(), L);
    }
    // 0x15c0 day, 0x15c1 month (1-based), 0x15c2 year word.
    out[0x38] = (uint8_t)day;
    out[0x39] = (uint8_t)(month + 1);
    put16(out + 0x3a, (uint16_t)year);
    // 0x15c4 oxen Real48 (may carry a half-injury fraction from ox events).
    putReal(out + 0x3c, Real48::fromDouble(oxen - (oxenHalfWounded ? 0.5 : 0.0)));
    // 0x15ca food word, 0x15cc clothing, 0x15cd bullets,
    // 0x15cf wheels, 0x15d0 axles, 0x15d1 tongues.
    put16(out + 0x42, (uint16_t)std::max(0, std::min(65535, food)));
    out[0x44] = (uint8_t)std::max(0, std::min(255, clothing));
    put16(out + 0x45, (uint16_t)std::max(0, std::min(65535, bullets)));
    out[0x47] = (uint8_t)std::max(0, std::min(255, wheels));
    out[0x48] = (uint8_t)std::max(0, std::min(255, axles));
    out[0x49] = (uint8_t)std::max(0, std::min(255, tongues));
    // 0x15d2 cash Real48 (dollars).
    putReal(out + 0x4a, Real48::fromDouble(cashCents / 100.0));
    // 0x15d8 health penalty Real48: health-name index * 35.
    uint8_t hr[6];
    std::memcpy(hr, rawHealthPenalty, 6);
    bool hasRawHealth = false;
    for (int i = 0; i < 6; ++i) if (hr[i]) hasRawHealth = true;
    if (hasRawHealth) {
        std::memcpy(out + 0x50, hr, 6);
    } else {
        int idx = 3 - overallHealth();
        putReal(out + 0x50, Real48::fromInt(idx * 35));
    }
    // 0x15de health/illness flags; 0x15e3 illness countdowns.
    for (int i = 0; i < 5; ++i) {
        bool alive = i < (int)party.size() && party[i].alive;
        if (!alive) {
            out[0x56 + i] = 0xff;
            out[0x5b + i] = 0;
        } else {
            int ill = i < (int)party.size() ? party[i].illnessDays : 0;
            out[0x56 + i] = ill > 0 ? 1 : 0;
            out[0x5b + i] = (uint8_t)std::max(0, std::min(255, ill));
        }
    }
    out[0x60] = (uint8_t)std::max(0, std::min(255, pace));
    out[0x61] = (uint8_t)std::max(0, std::min(255, rations));
    put16(out + 0x62, (uint16_t)currentLandmark);
    // 0x15ec/0x15f2 weather Real48 state.
    bool anyA = false, anyB = false;
    for (int i = 0; i < 6; ++i) { anyA |= rawWeatherA[i] != 0; anyB |= rawWeatherB[i] != 0; }
    if (anyA) std::memcpy(out + 0x64, rawWeatherA, 6);
    else putReal(out + 0x64, Real48::fromInt(weather));
    if (anyB) std::memcpy(out + 0x6a, rawWeatherB, 6);
    else putReal(out + 0x6a, Real48::fromInt(weather));
    // 0x15f8..0x1609 map flags (18 bytes), 0x160a flag.
    std::memcpy(out + 0x70, mapVisited, 18);
    out[0x82] = mapFlag160a;
    // 0x160b total miles, 0x160d leg miles, 0x160f remaining, 0x1610 next.
    put16(out + 0x83, (uint16_t)std::max(0, std::min(65535, totalMiles)));
    put16(out + 0x85, (uint16_t)std::max(0, std::min(65535, milesTraveled)));
    out[0x87] = (uint8_t)std::max(0, std::min(255, distanceRemaining));
    out[0x88] = (uint8_t)std::max(0, std::min(255, nextLandmark));
    // 0x1611..0x1616 health/food accumulator Real48.
    bool anyC = false;
    for (int i = 0; i < 6; ++i) anyC |= rawHealthAccum[i] != 0;
    if (anyC) std::memcpy(out + 0x89, rawHealthAccum, 6);
    else putReal(out + 0x89, Real48::fromInt(0));
}

bool Game::decodeSaveRecord(const uint8_t in[143]) {
    if (in[0] == 0) return false;
    int occ = in[0] - 1;
    if (occ < 0 || occ > 2) occ = 0;
    occupation = (Occupation)occ;
    party.clear();
    // Headline health derived from 0x15d8 health penalty index (/35).
    Real48 healthReal = getReal(in + 0x50);
    int penaltyIdx = std::max(0, std::min(3, healthReal.toIntTrunc() / 35));
    int baseHealth = 3 - penaltyIdx;
    std::memset(rawIllness, 0, sizeof(rawIllness));
    std::memset(rawIllnessDays, 0, sizeof(rawIllnessDays));
    for (int i = 0; i < 5; ++i) {
        rawIllness[i] = in[0x56 + i];
        rawIllnessDays[i] = in[0x5b + i];
        const uint8_t* slot = in + 1 + i * 11;
        int L = std::min<int>(10, slot[0]);
        if (L == 0 && in[0x56 + i] == 0 && in[0x5b + i] == 0) continue;
        Person p;
        p.name.assign((const char*)slot + 1, L);
        p.alive = in[0x56 + i] != 0xff;
        p.health = p.alive ? baseHealth : 0;
        p.illnessDays = in[0x5b + i];
        if (p.alive && p.illnessDays > 0) p.health = std::max(0, p.health - 1);
        party.push_back(p);
    }
    while (party.size() < 1) {
        Person p; p.name = "Traveler"; party.push_back(p);
    }
    leaderName = party[0].name;
    day = in[0x38];
    month = std::max(0, std::min(11, (int)in[0x39] - 1));
    year = get16(in + 0x3a);
    {
        double ov = getReal(in + 0x3c).toDouble();
        if (ov < 0) ov = 0;
        oxen = (int)std::floor(ov + 0.5);
        double frac = ov - std::floor(ov);
        oxenHalfWounded = (frac >= 0.25 && frac <= 0.75);
    }
    food = (int)get16(in + 0x42);
    clothing = in[0x44];
    bullets = (int)get16(in + 0x45);
    wheels = in[0x47];
    axles = in[0x48];
    tongues = in[0x49];
    cashCents = (int)std::llround(getReal(in + 0x4a).toDouble() * 100.0);
    pace = in[0x60];
    rations = in[0x61];
    currentLandmark = (int)get16(in + 0x62);
    std::memcpy(rawWeatherA, in + 0x64, 6);
    std::memcpy(rawWeatherB, in + 0x6a, 6);
    // 0x320:0x4d4 initializes the weather index from the month/zone
    // temperature table at DS:0xb2f (stride 0x18, entries at 2*month-1):
    // index = trunc((tableByte - 0x32 + 0x0a) / 20).
    static const uint8_t kTempTable[5][12] = {
        {59, 63, 73, 86, 95, 105, 110, 108, 100, 89, 75, 64},
        {53, 58, 66, 79, 89, 99, 105, 103, 93, 81, 67, 57},
        {53, 57, 62, 72, 82, 92, 101, 99, 88, 77, 63, 56},
        {49, 54, 62, 73, 82, 91, 99, 97, 87, 76, 61, 51},
        {60, 66, 72, 80, 88, 95, 104, 102, 93, 82, 70, 62},
    };
    int zone = (currentLandmark <= 2) ? 0 : (currentLandmark <= 5) ? 1 :
               (currentLandmark <= 10) ? 2 : (currentLandmark <= 13) ? 3 : 4;
    int tv = kTempTable[zone][std::max(0, std::min(11, month))];
    weather = (tv - 40) / 20;
    if (weather < 0) weather = 0;
    if (weather > 9) weather = 9;
    weatherZone = zone;
    weather172a = 0;
    weather172e = weather;
    weather1730 = weather;
    weather1732 = 0;
    weather172b = 0;
    weatherAdjustA = Real48::zero();
    weatherAdjustB = Real48::zero();
    std::memcpy(mapVisited, in + 0x70, 18);
    mapFlag160a = in[0x82];
    totalMiles = (int)get16(in + 0x83);
    milesTraveled = (int)get16(in + 0x85);
    distanceRemaining = (int)in[0x87];
    nextLandmark = (int)in[0x88];
    std::memcpy(rawHealthPenalty, in + 0x50, 6);
    std::memcpy(rawHealthAccum, in + 0x89, 6);
    if (nextLandmark <= currentLandmark && nextLandmark < 17)
        nextLandmark = currentLandmark + 1;
    if (nextLandmark >= 18) nextLandmark = 17;
    // Runtime/transient flags reconstructed from saved position.
    arrivedAtLandmark = false;
    gameOver = false;
    reachedOregon = false;
    won = false;
    branchChoice = -1;
    int alt = currentLandmark >= 0 && currentLandmark < 18 ? kLandmarks[currentLandmark].alt_next : 0;
    (void)alt;
    atFort = (currentLandmark == 3 || currentLandmark == 5 || currentLandmark == 8 ||
              currentLandmark == 11 || currentLandmark == 13 || currentLandmark == 15);
    riverCrossed = true;
    if (currentLandmark == 1 || currentLandmark == 2 ||
        currentLandmark == 9 || currentLandmark == 12) {
        resetRiver();
    }
    return true;
}
