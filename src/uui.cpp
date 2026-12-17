#include "ugdata.h"
#include "game_data.h"
// UUI module: core logic (built into ot_core with OT_CORE_ONLY)
// and UI methods (built into ot_app with OT_APP_ONLY).
#ifndef OT_APP_ONLY
// UUI.PAS — shared runtime helpers: original PRNG, AddDay/daily update,
// health/name lookups, party removal/selection, and resource loss helpers.

#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

// ---------------------------------------------------------------------------
// Original PRNG runtime helpers (0x20a40:0xb89 / 0xb3a / 0xb50)
// ---------------------------------------------------------------------------
uint32_t ot_seed_advance(uint32_t s) {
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
    auto addDhBl = [](uint16_t d, uint16_t b) -> uint16_t {
        uint16_t dh = (uint16_t)(((d >> 8) + (b & 0xff)) & 0xff);
        return (uint16_t)((d & 0x00ff) | (dh << 8));
    };
    dx = addDhBl(dx, bx);
    bx = (uint16_t)(bx << 5);
    dx = addDhBl(dx, bx);
    ax = (uint16_t)(ax + 1);
    if (ax == 0) dx = (uint16_t)(dx + 1);
    return (uint32_t)ax | ((uint32_t)dx << 16);
}

int ot_random_int(uint32_t& seed, int n) {
    if (n <= 0) return 0;
    seed = ot_seed_advance(seed);
    uint16_t rem = (uint16_t)((seed >> 16) % (uint32_t)(uint16_t)n);
    if (rem > 0x7fff) rem = (uint16_t)(rem - 0x8000);
    return (int)rem;
}

Real48 ot_random_real(uint32_t& seed) {
    seed = ot_seed_advance(seed);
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
    r.b[0] = al;
    r.b[1] = 0;
    r.b[2] = (uint8_t)(bx & 0xff);
    r.b[3] = (uint8_t)(bx >> 8);
    r.b[4] = (uint8_t)(dx & 0xff);
    r.b[5] = dh;
    return r;
}

int Game::rngInt(int n) {
    if (n <= 0) return 0;
    return ot_random_int(seed, n);
}

Real48 Game::rngReal() {
    return ot_random_real(seed);
}

// ---------------------------------------------------------------------------
// Name / health helpers
// ---------------------------------------------------------------------------
int Game::aliveCount() const {
    int c = 0;
    for (const auto& p : party) if (p.alive) ++c;
    return c;
}

int Game::overallHealth() const {
    int sum = 0, n = 0;
    for (const auto& p : party) if (p.alive) { sum += p.health; ++n; }
    if (n == 0) return 0;
    int v = sum / n;
    return std::max(0, std::min(3, v));
}

int Game::healthIndex() const {
    // Original 0x10490:0x2db7 divides Health by Real48 35.0.
    Real48 hp = real48FromBytes(rawHealthPenalty);
    int idx = Real48::div(hp, ug_c_35()).toIntTrunc();
    if (idx < 0) idx = 0;
    if (idx > 3) idx = 3;
    return idx;
}

std::string Game::healthName() const {
    return kUgHealthNames[healthIndex()];
}

std::string Game::weatherName(int w) {
    if (w < 0 || w > 9) w = 3;
    return kUgWeatherNames[w];
}

std::string Game::paceName(int p) {
    return kUgPaceNames[std::max(0, std::min(2, p))];
}

std::string Game::rationName(int r) {
    return kUgRationNames[std::max(0, std::min(2, r))];
}

std::string Game::monthName(int m) {
    if (m < 0 || m > 11) m = 0;
    return kMonthNames[m];
}

// ---------------------------------------------------------------------------
// Party / resource helpers
// ---------------------------------------------------------------------------
Real48 Game::oxenValue() const {
    Real48 v = Real48::fromInt(oxen);
    if (oxenHalfWounded) v = Real48::sub(v, ug_c_half());
    return v;
}

void Game::setOxenValue(double v) {
    if (v < 0.0) v = 0.0;
    long long whole = (long long)v;
    double frac = v - (double)whole;
    if (frac > 0.25) {
        oxen = (int)whole + 1;
        oxenHalfWounded = true;
    } else {
        oxen = (int)(v + 0.5);
        oxenHalfWounded = false;
    }
}

int Game::selectRandomPerson() {
    int count = aliveCount();
    if (count <= 0) return 0;
    int r = rngInt(count);
    do {
        if (r < count - 1) ++r;
        else r = 0;
    } while (!(r >= 0 && r < (int)party.size() && party[r].alive));
    if (r == 0 && count > 1) return 1;
    return r;
}

void Game::removePartyMember(int index) {
    if (index < 0 || party.empty()) return;
    if (index == 0) {
        // Leader loss aborts the journey.  Keep the party state coherent too.
        party[0].alive = false;
        party[0].health = 0;
        if (0 < 5) { rawIllness[0] = 0xff; rawIllnessDays[0] = 0; }
        gameOver = true;
        won = false;
        return;
    }
    int last = -1;
    for (int i = (int)party.size() - 1; i >= 0; --i)
        if (party[i].alive) { last = i; break; }
    if (index >= (int)party.size() || last < 0) return;
    // Real48 Health is clamped to 105.0 by UUI.RemovePartyMember.
    {
        Real48 hp = real48FromBytes(rawHealthPenalty);
        Real48 lim = ug_r6(0x87, 0x00, 0x00, 0x00, 0x00, 0x52); // 105.0
        if (Real48::compare(hp, lim) > 0) real48ToBytes(lim, rawHealthPenalty);
    }
    if (index < 5 && last < 5) {
        rawIllness[index] = rawIllness[last];
        rawIllness[last] = 0xff;
        rawIllnessDays[index] = rawIllnessDays[last];
        rawIllnessDays[last] = 0;
    }
    Person drowned = party[index];
    party[index] = party[last];
    party[last] = drowned;
    party[last].alive = false;
    party[last].health = 0;
    party[last].illnessDays = 0;
}

std::string Game::randomIllness() {
    weather172b = 0x14; // HealthAdj := 20
    int ill = rngInt(6) + 3; // 3..8
    int person = selectRandomPerson();
    std::string msg = (person < (int)party.size() ? party[person].name : std::string());
    msg += " has ";
    if (person < 5 && rawIllness[person] > 0) {
        msg += "died.";
        removePartyMember(person);
    } else {
        msg += std::string(kUgIllnessNames[std::max(0, std::min(5, ill - 3))]) + ".";
        if (person < 5) {
            rawIllness[person] = (uint8_t)ill;
            rawIllnessDays[person] = 10;
        }
        if (person < (int)party.size()) party[person].illnessDays = 10;
    }
    addMessage(msg);
    return msg;
}

// UUI.ResourceLossLine / SupplyText.
std::string uuiSupplyText(int index, int count) {
    std::string s = kUgResourceNames[std::max(0, std::min(6, index))];
    if (count == 1) {
        if (index == 0) {
            if (s.size() >= 4) s.erase(2, 2); // Delete(S, 3, 2): oxen -> ox
        } else if (index == 1) {
            if (s.size() >= 4) s.erase(3, 1); // Delete(S, 4, 1)
        } else {
            size_t p = s.find('s');
            if (p != std::string::npos) s.erase(p, 1);
        }
    }
    return std::to_string(count) + " " + s;
}

std::string Game::loseSupplies(const Real48& pIn) {
    Real48 p = pIn;
    std::string s;
    int r[7];
    r[0] = 0;
    r[1] = clothing;
    r[2] = bullets;
    r[3] = wheels;
    r[4] = axles;
    r[5] = tongues;
    r[6] = food;
    for (int i = 1; i <= 6; ++i) {
        if (r[i] > 0 && Real48::compare(rngReal(), p) < 0) {
            int n = rngInt(r[i]) + 1;
            r[i] -= n;
            s += uuiSupplyText(i, n) + "\\";
            ++drownedCount;
        }
    }
    clothing = std::max(0, r[1]);
    bullets = std::max(0, r[2]);
    wheels = std::max(0, r[3]);
    axles = std::max(0, r[4]);
    tongues = std::max(0, r[5]);
    food = std::max(0, r[6]);
    return s;
}

std::string Game::loseOxen(const Real48& p) {
    std::string s;
    int n = (int)Real48::add(oxenValue(), ug_c_half()).toIntTrunc();
    int lost = 0;
    if (n > 0) {
        for (int i = 1; i <= n; ++i) {
            if (Real48::compare(rngReal(), p) < 0) ++lost;
        }
    }
    if (lost == 0) s = "";
    else if (lost == 1) s = "1 ox\\";
    else if (lost >= 2 && lost <= 20) s = std::to_string(lost) + " oxen\\";
    if (lost > 0) ++drownedCount;
    int remain = n - lost;
    if (remain < 0) remain = 0;
    oxen = remain;
    oxenHalfWounded = false;
    return s;
}

std::string Game::drownPeople(const Real48& pIn) {
    Real48 p = pIn;
    std::string s;
    int alive = aliveCount();
    int first = (alive > 1) ? 1 : 0;
    int i = alive - 1;
    while (i >= first) {
        if (Real48::compare(rngReal(), p) < 0) {
            if (i >= 0 && i < (int)party.size())
                s += party[i].name + " (drowned)\\";
            removePartyMember(i);
            ++drownedCount;
            if (drownedCount > 10) p = Real48::zero();
        }
        if (i == first) break;
        --i;
    }
    return s;
}

// ---------------------------------------------------------------------------
// UUI.AddDay (0x10490:0x3be4) — calendar, weather, health, food, river state.
// Flag is 1 for a travel day and 0 for rest/event days.
// ---------------------------------------------------------------------------
void Game::dailyUpdate(int flag) {
    // Date advance using the fixed Pascal DaysInMonth table.
    ++day;
    int m1 = month + 1;
    if (day > daysInMonth(month, year)) {
        day = 1;
        ++m1;
        if (m1 == 13) { m1 = 1; ++year; }
    }
    month = m1 - 1;

    Real48 hp = real48FromBytes(rawHealthPenalty);
    const Real48 zero = Real48::zero();
    if (Real48::compare(hp, ug_c_139()) > 0) hp = ug_c_139();

    weather172a = 0;
    for (int i = 0; i < 5; ++i) {
        if (rawIllness[i] > 0 && rawIllness[i] < 0xff) {
            rawIllnessDays[i] = (uint8_t)(rawIllnessDays[i] - 1);
            ++weather172a;
            if (rawIllnessDays[i] < 1) rawIllness[i] = 0;
        }
    }

    if (Real48::compare(rngReal(), ug_c_half()) < 0) {
        int temp = ug_climateByte(weatherZone * 24 + (2 * m1 - 1)) - 50;
        weather1730 = rngInt(41) + temp;
        int evenVal = ug_climateByte(weatherZone * 24 + 2 * m1) - 30;
        Real48 tempTh = Real48::mul(Real48::fromInt(evenVal), ug_c_0_003());
        weather1732 = (Real48::compare(rngReal(), tempTh) < 0) ? 1 : 0;
        Real48 q = Real48::div(Real48::fromInt(weather1730 + 10), ug_c_20());
        int idx = q.toIntTrunc();
        weather172e = idx;
        weather1730 = idx;
    }

    weatherAdjustA = zero;
    weatherAdjustB = zero;
    if (weather1732 == 1) {
        int flagB = (Real48::compare(rngReal(), ug_c_0_3()) < 0) ? 1 : 0;
        weather172e = 6 + flagB * 2;
        weatherAdjustA = Real48::add(Real48::mul(Real48::fromInt(flagB), ug_c_0_6()),
                                     ug_c_0_2());
        if (weather1730 < 2) {
            ++weather172e;
            weatherAdjustB = Real48::mul(weatherAdjustA, ug_c_8());
            weatherAdjustA = zero;
        }
    }

    int tempFactor = (weather1730 < 3) ? (2 - weather1730) : (weather1730 - 3);
    int alive = aliveCount();
    Real48 clothingPer = (alive > 0)
        ? Real48::div(Real48::fromInt(clothing), Real48::fromInt(alive))
        : Real48::fromInt(clothing);
    // Emulated 0x10490:0x3e02..0x3e45 computes (5 - 2*WeatherValue) -
    // Clothing/Alive (the reconstructed Pascal expression has operands in the
    // opposite order, but the original binary and playthrough parity use this).
    Real48 rpart = Real48::sub(Real48::fromInt(5 - weather1730 - weather1730),
                               clothingPer);
    if (Real48::compare(rpart, zero) < 0) rpart = zero;
    bool rpartGtHalf = Real48::compare(rpart, ug_c_half()) > 0;

    Real48 rfood = (food > 0) ? Real48::fromInt(rations * 2) : ug_c_8();
    int healthFactor = ((weather172e > 7) ? 1 : 0) +
                       ((weather172e > 5) ? 1 : 0) +
                       2 * (pace + 1) * flag;

    Real48 trend = real48FromBytes(rawHealthAccum);
    if (rpartGtHalf || food == 0)
        trend = Real48::add(trend, ug_c_0_8());
    else
        trend = Real48::mul(trend, ug_c_half());
    real48ToBytes(trend, rawHealthAccum);

    hp = Real48::mul(hp, ug_c_0_9());
    hp = Real48::add(hp, Real48::fromInt(tempFactor));
    hp = Real48::add(hp, rpart);
    hp = Real48::add(hp, rfood);
    hp = Real48::add(hp, Real48::fromInt(healthFactor));
    hp = Real48::add(hp, trend);
    hp = Real48::add(hp, Real48::fromInt(weather172a)); // SickCount
    hp = Real48::add(hp, Real48::fromInt(weather172b)); // HealthAdj/TrailDelay

    int needed = (3 - rations) * aliveCount();
    if (food > needed) food -= needed;
    else food = 0;

    if (Real48::compare(hp, ug_c_139()) > 0) {
        randomIllness();
    }

    Real48 wa = real48FromBytes(rawWeatherA);
    wa = Real48::add(Real48::mul(wa, ug_c_0_9()), weatherAdjustA);
    real48ToBytes(wa, rawWeatherA);

    Real48 wb = real48FromBytes(rawWeatherB);
    wb = Real48::add(Real48::mul(wb, ug_c_0_97()), weatherAdjustB);
    real48ToBytes(wb, rawWeatherB);

    if (Real48::compare(wb, zero) > 0) {
        if (weather1730 > 2 || weather172e == 8) {
            wa = Real48::add(wa, ug_c_half());
            real48ToBytes(wa, rawWeatherA);
            if (Real48::compare(wb, ug_c_5()) > 0)
                wb = Real48::sub(wb, ug_c_5());
            else
                wb = zero;
            real48ToBytes(wb, rawWeatherB);
        }
    }

    if (Real48::compare(hp, ug_c_139()) > 0) hp = ug_c_139();
    real48ToBytes(hp, rawHealthPenalty);
    weather172b = 0;
    weather = std::max(0, std::min(9, weather172e));

    for (int i = 0; i < 5 && i < (int)party.size(); ++i) {
        party[i].alive = rawIllness[i] != 0xff;
        party[i].illnessDays = rawIllnessDays[i];
    }
    checkDeath();
}

#include "text_layout.h"
#include <algorithm>
#include <sstream>

int otStringWidthPx(const std::string& text) {
    return (int)text.size() * 8;
}

std::string otWrapText(const std::string& input, int widthPx) {
    if (widthPx <= 0) return input;
    const int maxChars = widthPx / 8;
    std::string S = input;
    std::string out;
    while ((int)S.size() * 8 > widthPx) {
        size_t first = S.find_first_not_of(' ');
        if (first != std::string::npos && first > 0) S.erase(0, first);
        if ((int)S.size() * 8 <= widthPx) break;
        std::string line;
        while (true) {
            // Position of first space (1-based), 0 if none.
            int r = 0;
            for (size_t i = 0; i < S.size(); ++i) {
                if (S[i] == ' ') { r = (int)i + 1; break; }
            }
            if (r == 0 || maxChars + 1 < r) {
                int insPos = widthPx / 9; // original fallback: width / 9
                int idx = insPos > 0 ? insPos - 1 : 0;
                if (idx > (int)S.size()) idx = (int)S.size();
                S.insert(S.begin() + idx, ' ');
                r = insPos > 0 ? insPos : 1;
            }
            int tokenLen = r - 1;
            std::string token = S.substr(0, std::min<int>(tokenLen, (int)S.size()));
            std::string candidate = line.empty() ? token : line + " " + token;
            if ((int)candidate.size() * 8 <= widthPx) {
                line = candidate;
                S.erase(0, std::min<int>(r, (int)S.size()));
                if (S.empty()) break;
            } else {
                out += line;
                out.push_back('\\');
                line.clear();
                break;
            }
        }
    }
    out += S;
    return out;
}

std::vector<std::string> wrapDisplayLines(const std::string& text, int maxChars) {
    std::vector<std::string> lines;
    if (maxChars < 1) maxChars = 1;
    // Split on explicit display newlines first; also honour the original
    // backslash newline convention for strings loaded directly from the game.
    std::vector<std::string> paragraphs;
    std::string cur;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '\n' || c == '\r') {
            paragraphs.push_back(cur);
            cur.clear();
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else if (c == '\\') {
            paragraphs.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    paragraphs.push_back(cur);
    for (auto& para : paragraphs) {
        if (para.empty()) { lines.emplace_back(""); continue; }
        int widthPx = maxChars * 8;
        std::string wrapped = otWrapText(para, widthPx);
        // otWrapText inserts backslash characters as wrap markers.
        std::string line;
        for (char c : wrapped) {
            if (c == '\\') { lines.push_back(line); line.clear(); }
            else line.push_back(c);
        }
        lines.push_back(line);
    }
    // Trim a trailing empty line produced by a final newline.
    if (!lines.empty() && lines.back().empty() && !text.empty() &&
        (text.back() == '\n' || text.back() == '\\')) lines.pop_back();
    return lines;
}

std::vector<PascalTextLine> otPascalLines(const std::string& input, int x, int y,
                                          int* finalY, int* endX, int* endY) {
    std::vector<PascalTextLine> lines;
    int cy = y, lx = x, ly = y;
    std::string rem = input;
    while (true) {
        size_t pos = rem.find('\\');
        int idx = (pos == std::string::npos) ? 0 : (int)pos + 1;
        if (idx == 0) {
            if (!rem.empty()) lines.push_back({x, cy, rem});
            lx = x + (int)rem.size() * 8;
            ly = cy;
            cy += 9;
            break;
        } else if (idx > 1) {
            std::string seg = rem.substr(0, (size_t)idx - 1);
            lines.push_back({x, cy, seg});
            lx = x + (int)seg.size() * 8;
            ly = cy;
            rem.erase(0, (size_t)idx);
            cy += 9;
        } else {
            lx = x;
            ly = cy;
            rem.erase(0, 1);
            cy += 9;
        }
    }
    if (finalY) *finalY = cy;
    if (endX) *endX = lx;
    if (endY) *endY = ly;
    return lines;
}

std::string otFormatMoneyCents(int cents, bool padded) {
    // 0x10490:0x2ccc formats Real dollars with two decimals, strips leading
    // spaces and prepends "$".  Flag 1 pads the result to 8 characters.
    if (cents < 0) cents = 0;
    std::stringstream ss;
    ss << "$" << (cents / 100) << "."
       << (cents % 100 < 10 ? "0" : "") << (cents % 100);
    std::string out = ss.str();
    if (padded && out.size() < 8) out = std::string(8 - out.size(), ' ') + out;
    return out;
}

#endif // OT_APP_ONLY

#ifndef OT_CORE_ONLY
#include "app.h"

    void App::persistHighScores() { savefmt::writeHighScores(game.highScores, "HISCORES.REC"); }

    void App::syncTombstonesFromRecords() {
        game.tombstones.clear();
        for (auto& r : tombRecords_) {
            if (r[0] == 0 && r[1] == 0 && r[2] == 0 && r[3] == 0 && r[14] == 0) continue;
            Tombstone t;
            savefmt::decodeTombstoneRecord(r, t);
            game.tombstones.push_back(t);
        }
    }

    void App::storeTombstone(int slot, const std::string& name, const std::string& epitaph) {
        if (slot < 0 || slot > 1) slot = 0;
        tombRecords_[slot] = savefmt::makeTombstoneRecord(game, name, epitaph);
        savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
        syncTombstonesFromRecords();
    }

    void App::ornamentStrip(int y) {
        if (auto* banner = assets.image("BANNER"))
            r.drawSprite(banner, 0, 36, 306, 19, 8, y, true);
    }

    void App::ornamentFrame(int topY, int bottomY) {
        ornamentStrip(topY);
        ornamentStrip(bottomY);
    }

    void App::clearInner(int topY, int bottomY) {
        int y1 = topY + 19;
        if (bottomY >= y1) r.fillRect(0, y1, SCR_W, bottomY - y1 + 1, 0);
    }

    void App::centeredText(int y, const std::string& t, int color) {
        r.text(160 - (int)t.size() * 4, y, t, color);
    }

    bool App::landmarkHasStore(int idx) {
        return idx == 0 || idx == 3 || idx == 5 || idx == 8 ||
               idx == 11 || idx == 13 || idx == 15;
    }

    std::string App::landmarkDisplayName(int idx) const {
        std::string title = kLandmarks[std::max(0, std::min(17, idx))].name;
        if (title.size() >= 4 && title.compare(0, 4, "the ") == 0) title.erase(0, 4);
        if (title.size() > 27) title.resize(27);
        return title;
    }

    std::string App::dateString() const {
        return game.monthName(game.month) + " " + std::to_string(game.day) + ", " + std::to_string(game.year);
    }

    void App::promptAt(int x, int y) {
        r.pascalText(x, y, "What is your choice? ", 15);
        r.pascalText(x + 21 * 8, y, "_", 15);
    }

    void App::waitSpacePrompt() {
        // 0x10490:0x15a0 saves/clears viewport (1,190)-(318,198), prints the
        // prompt at (55,191) through 0x1521, waits SPACE/ENTER, restores.
        const char* kPrompt = "Press SPACE BAR to continue";
        const int x1 = 1, y1 = 190, x2 = 318, y2 = 198;
        const int w = x2 - x1 + 1, h = y2 - y1 + 1;
        if (r.cgaMode) {
            std::vector<uint8_t> saved((size_t)w * h, 0);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    saved[(size_t)y * w + x] = r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)];
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)] = 0;
            r.cgaText(55, 191, kPrompt, 15);
            r.present();
            while (true) {
                int k = r.waitKey();
                if (r.quit) return;
                if (k == SDLK_SPACE || k == SDLK_RETURN) break;
            }
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)] = saved[(size_t)y * w + x];
            r.present();
            return;
        }
        std::vector<uint8_t> saved((size_t)w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                saved[(size_t)y * w + x] = r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)];
        r.fillRect(x1, y1, w, h, 0);
        r.text(55, 191, kPrompt, 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            // Original 15a0 d95 allow-list is " \r": SPACE or ENTER.
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)] = saved[(size_t)y * w + x];
        r.present();
    }

    void App::waitSpacePromptDeath() {
        const char* kPrompt = "Press SPACE BAR to continue";
        const int x1 = 1, y1 = 190, x2 = 318, y2 = 198;
        const int w = x2 - x1 + 1, h = y2 - y1 + 1;
        std::vector<uint8_t> saved((size_t)w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                saved[(size_t)y * w + x] = r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)];
        r.fillRect(x1, y1, w, h, 0);
        int oldX1 = r.clipX1, oldY1 = r.clipY1, oldX2 = r.clipX2, oldY2 = r.clipY2;
        r.setClip(0, 190, SCR_W - 1, 198);
        r.text(55, 192, kPrompt, 15, 0);
        r.clipX1 = oldX1; r.clipY1 = oldY1; r.clipX2 = oldX2; r.clipY2 = oldY2;
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)] = saved[(size_t)y * w + x];
        r.present();
    }

    std::string App::readMenuInput(int cursorX, int cursorY, const std::string& allowed,
                              bool spaceLeaves, int maxLen,
                              int minLen) {
        std::string s;
        auto drawField = [&]() {
            r.fillRect(cursorX, cursorY, maxLen * 8 + 9, 8, 0);
            r.text(cursorX, cursorY, s + "_", 15);
            r.present();
        };
        drawField();
        while (true) {
            if (r.quit) return "";
            int k = r.waitKey();
            if (r.quit) return "";
            if (k == SDLK_BACKSPACE) {
                if (!s.empty()) s.pop_back();
                drawField();
                continue;
            }
            if (k == SDLK_ESCAPE) return "";
            if (k == SDLK_RETURN) {
                if ((int)s.size() >= minLen && (int)s.size() <= maxLen) {
                    // Original line input removes the trailing cursor cell
                    // when Enter commits (leaving the typed text visible).
                    r.fillRect(cursorX + (int)s.size() * 8, cursorY, 8, 8, 0);
                    r.present();
                    return s;
                }
                continue;
            }
            if (spaceLeaves && k == SDLK_SPACE) return " ";
            // SDL reports the numeric keypad as SDLK_KP_0..SDLK_KP_9 rather
            // than ASCII digits; map them to ordinary choice characters.
            switch (k) {
                case SDLK_KP_0: k = '0'; break;
                case SDLK_KP_1: k = '1'; break;
                case SDLK_KP_2: k = '2'; break;
                case SDLK_KP_3: k = '3'; break;
                case SDLK_KP_4: k = '4'; break;
                case SDLK_KP_5: k = '5'; break;
                case SDLK_KP_6: k = '6'; break;
                case SDLK_KP_7: k = '7'; break;
                case SDLK_KP_8: k = '8'; break;
                case SDLK_KP_9: k = '9'; break;
                default: break;
            }
            if (k >= 32 && k < 127) {
                char c = (char)k;
                if (allowed.find(c) != std::string::npos && (int)s.size() < maxLen) {
                    s.push_back(c);
                    drawField();
                }
            }
        }
    }

    char App::readYesNo(int x, int y) {
        while (true) {
            std::string ans = readMenuInput(x, y, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return 0;
            char c = ans[0];
            if (c == 'Y' || c == 'y') return 'Y';
            if (c == 'N' || c == 'n') return 'N';
            r.fillRect(x, y, 3 * 8 + 9, 8, 0);
            r.present();
        }
    }

    void App::showMessage(const std::string& title, const std::string& text,
                     const std::string& imgName, int clipY, int clipH) {
        (void)clipY; (void)clipH;
        const int maxChars = 38;
        auto titleLines = wrapDisplayLines(title, maxChars);
        auto lines = wrapDisplayLines(text, maxChars);
        int imgH = 0;
        if (!imgName.empty()) if (auto* img = assets.image(imgName)) imgH = img->height;
        int lineH = 9;
        auto calcHeight = [&](int lh) { return ((int)titleLines.size() + (int)lines.size()) * lh + 4; };
        int contentH = calcHeight(lineH);
        if (imgH + contentH + 4 > SCR_H) imgH = 0;
        if (contentH > SCR_H - 6) { lineH = 8; contentH = calcHeight(lineH); }
        int y0 = imgH ? imgH + 2 : 4;
        if (y0 + contentH > SCR_H - 4) y0 = std::max(2, SCR_H - contentH - 4);
        r.clear(0);
        if (!imgName.empty() && imgH > 0) {
            if (auto* img = assets.image(imgName))
                r.drawSprite(img, 0, 0, img->width, img->height, (SCR_W - img->width) / 2, 0, true);
        }
        int y = y0;
        for (auto& ln : titleLines) { r.text(12, y, ln, 15); y += lineH; }
        for (auto& ln : lines) { r.text(12, y, ln, 15); y += lineH; }
        // 0x10490:0x15a0 continuation prompt at (55,191).
        r.text(55, 191, "Press SPACE BAR to continue", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
    }

    bool App::validNameChar(char c) {
        unsigned char u = (unsigned char)c;
        return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') ||
               c == ' ' || c == '\'' || c == '.' || c == '-';
    }

    bool App::blankName(const std::string& s) {
        for (char c : s) if (c != ' ') return false;
        return true;
    }

    std::string App::money(int cents) {
        return otFormatMoneyCents(cents, false);
    }

    std::string App::storeMoney(int cents, bool padded) {
        return otFormatMoneyCents(cents, padded);
    }

    void App::renderTombstone(const savefmt::TombstoneRecord& tr) {
        static const int16_t kWhiteL[141] = {
            180,172,167,163,160,157,154,151,149,147,145,143,141,139,138,136,134,133,132,130,129,128,127,125,124,123,122,121,120,119,118,117,117,116,115,114,113,113,112,111,111,110,109,109,108,108,107,107,106,106,105,105,105,104,104,103,103,103,103,102,102,102,102,101,101,101,101,101,101,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100
        };
        static const int16_t kWhiteR[141] = {
            200,208,213,217,220,223,226,229,231,233,235,237,239,241,242,244,246,247,248,250,251,252,253,255,256,257,258,259,260,261,262,263,263,264,265,266,267,267,268,269,269,270,271,271,272,272,273,273,274,274,275,275,275,276,276,277,277,277,277,278,278,278,278,279,279,279,279,279,279,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280
        };
        static const int16_t kGrayL[141] = {
            174,166,161,157,154,151,148,145,143,141,139,137,135,133,132,130,128,127,126,124,123,122,121,119,118,117,116,115,114,113,112,111,111,110,109,108,107,107,106,105,105,104,103,103,102,102,101,101,100,100,99,99,99,98,98,97,97,97,97,96,96,96,96,95,95,95,95,95,95,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,95,96,97,97,98,99
        };
        static const int16_t kGrayR[141] = {
            179,171,166,162,159,156,153,150,148,146,144,142,140,138,137,135,133,132,131,129,128,127,126,124,123,122,121,120,119,118,117,116,116,115,114,113,112,112,111,110,110,109,108,108,107,107,106,106,105,105,104,104,104,103,103,102,102,102,102,101,101,101,101,100,100,100,100,100,100,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99
        };
        r.clear(0);
        r.fillRect(0, 98, SCR_W, 189 - 98 + 1, 106);
        for (int i = 0; i < 141; ++i) {
            int y = 24 + i;
            if (kGrayL[i] >= 0)
                r.fillRect(kGrayL[i], y, kGrayR[i] - kGrayL[i] + 1, 1, 21);
            r.fillRect(kWhiteL[i], y, kWhiteR[i] - kWhiteL[i] + 1, 1, 15);
        }
        r.fillRect(100, 165, 280 - 100 + 1, 1, 15);
        auto centeredAt188 = [&](int y, const std::string& t, int color) {
            int x = 188 - (int)t.size() * 4;
            r.text(x, y, t, color, -1);
        };
        centeredAt188(70, "Here lies", 0);
        std::string name;
        int nl = std::min<int>(10, tr[3]);
        name.assign((const char*)tr.data() + 4, nl);
        centeredAt188(81, name, 0);
        int el = std::min<int>(40, tr[14]);
        std::string epi((const char*)tr.data() + 15, el);
        if (!epi.empty()) {
            std::string wrapped = otWrapText(epi, 140);
            std::vector<std::string> lines;
            if (wrapped.find('\\') == std::string::npos) {
                // 0x10490:289b: a single unwrapped line is copied into the
                // second slot, leaving the first epitaph line blank.
                lines.push_back("");
                lines.push_back(wrapped);
            } else {
                auto split = otPascalLines(wrapped, 0, 0, nullptr, nullptr, nullptr);
                for (auto& ln : split) lines.push_back(ln.text);
            }
            for (size_t i = 0; i < lines.size() && i < 3; ++i)
                centeredAt188(105 + (int)i * 9, lines[i], 0);
        }
    }

    int App::savedGamesSelect(const std::vector<savefmt::GameRecord>& recs,
                         const std::string& headingPrefix) {
        // 0x10490:0x2110 -- SelectSavedGame: numbered GAMES.REC slot list.
        std::array<std::string, savefmt::kGameSlots> lines{};
        std::array<std::string, savefmt::kGameSlots> locs{};
        int last = 0;
        for (int i = 0; i < savefmt::kGameSlots; ++i) {
            if (recs[i][0] == 0) continue;
            last = i;
            char num[8];
            std::snprintf(num, sizeof(num), "%2d", i + 1);
            lines[i] = std::string(num) + ". ";
            Game tmp;
            tmp.decodeSaveRecord(recs[i].data());
            lines[i] += tmp.leaderName;
            std::string loc = tmp.currentLandmarkName();
            if (loc.size() >= 4 && loc.compare(0, 4, "the ") == 0)
                loc.erase(0, 4);
            locs[i] = loc.substr(0, 27);
        }
        r.clear(0);
        centeredText(0, headingPrefix + "Saved Games", 15);
        r.text(36, 18, "Leader", 15);
        r.fillRect(36, 28, 8 * 6 + 1, 1, 1);
        r.text(130, 18, "Current location", 15);
        r.fillRect(130, 28, 8 * 16 + 1, 1, 1);
        std::string rangeStr;
        if (last >= 9) rangeStr = "0123456789";
        else {
            rangeStr = "123456789";
            rangeStr = rangeStr.substr(0, last + 1);
        }
        int startIdx = 0;
        while (startIdx <= last) {
            r.fillRect(0, 35, SCR_W, SCR_H - 35, 0);
            int endIdx = (startIdx + 11 < last) ? startIdx + 11 : last;
            int cy = 35;
            for (int i = startIdx; i <= endIdx; ++i) {
                r.text(8, cy, lines[i], 15);
                cy += 9;
            }
            cy = 35;
            for (int i = startIdx; i <= endIdx; ++i) {
                r.text(130, cy, locs[i], 15);
                cy += 9;
            }
            r.present();
            startIdx = endIdx + 1;
            if (endIdx != last) {
                waitSpacePrompt();
                if (r.quit) return -1;
            }
        }
        while (true) {
            r.pascalText(8, 168, "Which game? ", 15);
            r.present();
            std::string in = readMenuInput(104, 168, rangeStr, false, 2, 1);
            if (r.quit || in.empty()) return -1;
            int n = std::atoi(in.c_str());
            int slot = n - 1;
            if (slot < 0 || slot > last) continue;
            return slot;
        }
    }

    bool App::readTextFieldAt(int x, int y, int maxLen,
                         bool (*valid)(char), std::string& out) {
        std::string s;
        r.flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (r.quit) { SDL_StopTextInput(); return false; }
            r.fillRect(x, y, maxLen * 8 + 9, 8, 0);
            r.text(x, y, s + "_", 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return false; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); out = s; return true; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); out.clear(); return true; }
            } else {
                for (char c : add)
                    if (valid(c) && (int)s.size() < maxLen) s.push_back(c);
            }
        }
    }


#endif // OT_CORE_ONLY
