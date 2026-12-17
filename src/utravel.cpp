#include "utravel.h"
#include <sstream>
#include <fstream>
#include <cstring>
#include "helpers.h"
#include "uarrival.h"
#include "uhunt.h"
#include "uriver.h"
#include "usave.h"
#include "uui.h"
#include "ugdata.h"
#include "game_data.h"
// UTRAVEL module: core logic (built into ot_core with OT_CORE_ONLY)
// and UI methods (built into ot_app with OT_APP_ONLY).
#ifndef OT_APP_ONLY
// UTRAVEL.PAS — calendar/travel movement, landmark/branch handling and the
// 15-entry daily event dispatcher (daily travel, health/weather helpers).

#include <algorithm>
#include <cmath>
#include <sstream>

void Game::advanceDate(int days) {
    for (int i = 0; i < days; ++i) {
        ++day;
        if (day > daysInMonth(month, year)) {
            day = 1;
            ++month;
            if (month >= 12) { month = 0; ++year; }
        }
    }
}

// 0x320:0x51 — DailyMiles, following the reconstructed Pascal operation
// order: T := Oxen/4; clamp; ((Field0 * T) * (Pace+2)) / 2.
Real48 Game::baseMilesForDay() {
    Real48 ox = oxenValue();
    Real48 T = Real48::div(ox, Real48::fromInt(4));
    Real48 one = ug_c_1();
    if (Real48::compare(T, one) > 0) T = one;
    Real48 land = Real48::fromInt(kLandmarks[std::max(0, std::min(17, currentLandmark))].field0);
    Real48 paceR = Real48::fromInt(pace + 2);
    Real48 step = Real48::mul(Real48::mul(land, T), paceR);
    return Real48::div(step, Real48::fromInt(2));
}

// 0x320:0x38d4 — movement after the daily update.
int Game::computeTravelDayMiles() {
    const Real48 zero = Real48::zero();
    Real48 moveReal = Real48::sub(ug_c_1(),
        Real48::div(real48FromBytes(rawWeatherB), ug_c_40()));
    if (Real48::compare(moveReal, zero) < 0) moveReal = zero;

    Real48 ill = Real48::sub(ug_c_1(),
        Real48::mul(Real48::fromInt(weather172a), ug_c_0_1()));
    Real48 inner = Real48::mul(baseMilesForDay(), ill);
    Real48 m = Real48::mul(moveReal, inner);
    int miles = m.toIntTrunc();
    if (miles < 0) miles = 0;
    return miles;
}

// UUI NeededFood / AddDay food consumption.
void Game::consumeFood() {
    int needed = (3 - rations) * aliveCount();
    if (food > needed) food -= needed;
    else food = 0;
}

// Pascal performs health/weather updates inside UUI.AddDay; keep these legacy
// entry points equivalent to one Pascal daily update rather than maintaining
// the old approximate formulas.
void Game::updateHealthDaily() {
    dailyUpdate(0);
}

void Game::rollWeather() {
    // Before adding this method no Pascal unit rolls weather separately:
    // weather is updated inside UUI.AddDay (dailyUpdate).
}

int Game::paceMiles() const {
    return const_cast<Game*>(this)->computeTravelDayMiles();
}

// 0x320:0x3a6 / arrival handling.
void Game::arriveAtLandmark() {
    if (nextLandmark < 0) nextLandmark = 0;
    if (nextLandmark > 17) nextLandmark = 17;
    currentLandmark = nextLandmark;
    arrivedAtLandmark = true;
    int branch = branchChoice;
    branchChoice = -1;

    if (currentLandmark >= 17) {
        currentLandmark = 17;
        reachedOregon = true;
        won = aliveCount() > 0;
        distanceRemaining = 0;
        nextLandmark = 17;
        atFort = false;
        return;
    }

    const auto& lm = kLandmarks[currentLandmark];
    if (lm.alt_next != 0 && branch == 2) {
        nextLandmark = lm.alt_next;
        distanceRemaining = lm.alt_distance;
    } else {
        nextLandmark = lm.next;
        distanceRemaining = lm.distance;
    }
    if (nextLandmark >= 18 || nextLandmark == 99) nextLandmark = 17;
    if (distanceRemaining <= 0) distanceRemaining = lm.distance;

    riverCrossed = true;
    if (currentLandmark == 1 || currentLandmark == 2 ||
        currentLandmark == 9 || currentLandmark == 12) {
        resetRiver();
        riverCrossed = false;
    }
    // UTRAVEL.AtFort: landmark 0 or a landmark whose name contains "Fort".
    atFort = (currentLandmark == 0 || currentLandmark == 3 ||
              currentLandmark == 5 || currentLandmark == 8 ||
              currentLandmark == 11 || currentLandmark == 13 ||
              currentLandmark == 15);
}

void Game::chooseBranch(int option) {
    branchChoice = option;
    const auto& lm = kLandmarks[std::max(0, std::min(17, currentLandmark))];
    if (option == 2 && lm.alt_next != 0) {
        nextLandmark = lm.alt_next;
        distanceRemaining = lm.alt_distance;
    } else {
        nextLandmark = lm.next;
        distanceRemaining = lm.distance;
    }
    if (nextLandmark >= 18 || nextLandmark == 99) nextLandmark = 17;
    milesTraveled = 0;
    arrivedAtLandmark = false;
}

// UTRAVEL.TrailDivideMenu: option 1/2 selects the table branch, option 3 is
// the map (handled by caller).  Returns false when a branch prompt is needed.
bool Game::continueJourney() {
    if (currentLandmark < 0 || currentLandmark >= 17) return false;
    const auto& lm = kLandmarks[currentLandmark];
    if (lm.alt_next != 0 && branchChoice < 0) return false;
    if (currentLandmark == 16) {
        // The Dalles: normal path goes to the Willamette Valley (17), while
        // the caller may have selected the Barlow Road (branch 2).
        if (branchChoice == 2) {
            nextLandmark = 17;
            distanceRemaining = lm.distance > 0 ? lm.distance : 100;
            milesTraveled = 0;
            arrivedAtLandmark = false;
            branchChoice = -1;
            return true;
        }
        nextLandmark = 17;
        distanceRemaining = lm.distance;
        milesTraveled = 0;
        arrivedAtLandmark = false;
        branchChoice = -1;
        return true;
    }
    if (branchChoice == 2 && lm.alt_next != 0) {
        nextLandmark = lm.alt_next;
        distanceRemaining = lm.alt_distance;
    } else {
        nextLandmark = lm.next;
        distanceRemaining = lm.distance;
    }
    if (nextLandmark >= 18 || nextLandmark == 99) nextLandmark = 17;
    milesTraveled = 0;
    arrivedAtLandmark = false;
    branchChoice = -1;
    return true;
}

bool Game::travelOneDay() {
    if (gameOver || reachedOregon) return false;

    // 0x320:0x3812 loop: DailyUpdate (events) happens before AddDay(1).
    std::string ev = maybeEvent();
    if (!ev.empty()) addMessage(ev);
    if (gameOver || reachedOregon) return false;

    dailyUpdate(1);
    if (gameOver) return false;

    int miles = computeTravelDayMiles();
    // UTRAVEL movement clamp: if MilesToMove*1.1 > DistanceToNext then clamp;
    // then clamp to DistanceToNext.
    Real48 reach = Real48::mul(Real48::fromInt(miles), ug_c_1_1());
    if (Real48::compare(Real48::fromInt(distanceRemaining), reach) <= 0)
        miles = distanceRemaining;
    if (distanceRemaining < miles) miles = distanceRemaining;
    if (miles < 0) miles = 0;

    distanceRemaining -= miles;
    totalMiles += miles;
    milesTraveled += miles;

    if (distanceRemaining <= 0) {
        distanceRemaining = 0;
        milesTraveled = 0;
        arriveAtLandmark();
        return true;
    }
    return false;
}

void Game::restDays(int n) {
    for (int i = 0; i < n && !gameOver; ++i) {
        dailyUpdate(0);
    }
}

// UTRAVEL.LoseDays: N := RandomInt(Count)+1; advance N days.
std::string Game::loseDaysEvent(const std::string& msg, int count) {
    int n = rngInt(count) + 1;
    std::string out = msg + ".  Lose " + std::to_string(n) + " day" +
                      (n > 1 ? "s" : "") + ".";
    for (int i = 0; i < n; ++i) dailyUpdate(0);
    return out;
}

// UTRAVEL.DailyUpdate (0x320:0x27f3) — threshold construction and 15-event
// dispatch.  The return string contains the UI messages for events triggered
// in this day (main.cpp drives the same events through its own screens).
std::string Game::maybeEvent() {
    const Real48 zero = Real48::zero();
    const Real48 one = ug_c_1();
    Real48 th[15];
    for (int i = 0; i < 15; ++i) th[i] = zero;

    // ConditionFactor / RiverLevel (DS:0x15f2) > 30 => Snow bound always.
    th[0] = (Real48::compare(real48FromBytes(rawWeatherB), ug_c_30()) > 0) ? one : zero;
    th[1] = ug_c_0_007(); // Snakebite
    th[2] = zero;
    {
        Real48 hp = real48FromBytes(rawHealthPenalty);
        Real48 div = Real48::div(hp, ug_c_1500());
        th[3] = Real48::add(div, ug_c_0_01()); // RandomIllness
    }
    {
        bool passedThreshold = trailTomb[0] == (uint8_t)currentLandmark &&
            trailTomb[1] == (uint8_t)nextLandmark &&
            trailTomb[2] > (uint8_t)std::max(0, std::min(255, distanceRemaining));
        bool atLandmark = trailTomb[0] == trailTomb[1] &&
            trailTomb[0] == (uint8_t)currentLandmark && arrivedAtLandmark;
        th[4] = ((passedThreshold || atLandmark) && trailTomb[3] > 0) ? one : zero;
    }
    th[5] = (food == 0) ? ug_c_0_05() : zero;
    th[6] = zero;
    if (weather172e > 7) th[6] = one;
    else if (weather1730 < 2) th[6] = ug_c_0_15();
    th[7] = ug_c_0_06();
    th[8] = (weatherZone > 2) ? ug_c_0_07() : ug_c_0_04();
    th[9] = ug_c_0_02();
    th[10] = (weatherZone > 2) ? ug_c_0_05() : zero;
    {
        int m1 = month + 1;
        th[11] = (m1 > 4 && m1 < 10) ? ug_c_0_04() : zero;
    }
    th[12] = ug_c_0_01();
    th[13] = ug_c_0_02();
    th[14] = (Real48::compare(real48FromBytes(rawWeatherA), ug_c_0_1()) < 0)
                 ? ug_c_half() : zero;

    std::string out;
    auto append = [&](const std::string& s) {
        if (s.empty()) return;
        if (!out.empty()) out += "\n";
        out += s;
    };

    for (int idx = 0; idx < 15; ++idx) {
        Real48 rv = rngReal();
        if (Real48::compare(rv, th[idx]) >= 0) continue;

        switch (idx) {
            case 0: // SnowBoundEvent
                append(loseDaysEvent("Snow bound", 10));
                break;
            case 1: // SnakebiteEvent
                if (weather1730 > 2) {
                    int person = selectRandomPerson();
                    if (person >= 0 && person < 5) {
                        rawIllness[person] = 2;
                        rawIllnessDays[person] = 10;
                    }
                    if (person >= 0 && person < (int)party.size()) {
                        party[person].illnessDays = 10;
                        append(party[person].name + " has a snakebite.");
                    }
                }
                break;
            case 2:
                break;
            case 3: // UUI.RandomIllness
                append(randomIllness());
                break;
            case 4: // GravesiteEvent
                trailTomb[2] = 0;
                append("You pass a gravesite.  Would you like to look closer? ");
                break;
            case 5: // IndiansFoodEvent
                food += 30;
                append("Indians help find food.");
                break;
            case 6: { // SevereStormEvent
                if (weather1730 == 2 || weather1730 == 3) break;
                std::string text;
                if (weather1730 < 2) {
                    text = "Severe blizzard";
                    Real48 wb = real48FromBytes(rawWeatherB);
                    wb = Real48::add(wb, ug_c_8());
                    real48ToBytes(wb, rawWeatherB);
                } else {
                    text = "Severe thunderstorm";
                    Real48 wa = real48FromBytes(rawWeatherA);
                    wa = Real48::add(wa, ug_c_1());
                    real48ToBytes(wa, rawWeatherA);
                    if (soundOn) {
                        for (int i = 0; i < 4; ++i) {
                            (void)rngInt(0x8C);
                            (void)rngInt(0x8C);
                        }
                        for (int i = 0; i < 0x50; ++i) (void)rngInt(0x82);
                    }
                }
                append(loseDaysEvent(text, 1));
                break;
            }
            case 7: { // FogHailEvent
                if (currentLandmark > 11 && weather1730 < 5) {
                    if (Real48::compare(rngReal(), ug_c_half()) > 0)
                        append(loseDaysEvent("Heavy fog", 1));
                    else
                        append("Heavy fog");
                }
                if (currentLandmark < 11 && weather1730 > 4) {
                    append("Hail storm");
                }
                break;
            }
            case 8: { // InjuryEvent
                if (Real48::compare(rngReal(), ug_c_0_33()) < 0) {
                    // BrokenWagonEvent
                    int choice = rngInt(3);
                    const char* part = choice == 0 ? "wheel" : (choice == 1 ? "axle" : "tongue");
                    bool success = Real48::compare(rngReal(), ug_c_half()) < 0;
                    bool answerYes = true; // non-interactive core assumes attempt
                    if (answerYes && success) {
                        append(std::string("You were able to repair the wagon ") + part + ".");
                    } else {
                        std::string msg = std::string("You ") +
                            (success ? "did not" : "were unable to") +
                            " repair the broken wagon " + part +
                            ".  You must replace it with a spare part.";
                        noOxenFlag = false;
                        missingPart.clear();
                        if (choice == 0) {
                            if (wheels > 0) --wheels;
                            else { missingPart = "a wheel"; noOxenFlag = true; }
                        } else if (choice == 1) {
                            if (axles > 0) --axles;
                            else { missingPart = "an axle"; noOxenFlag = true; }
                        } else {
                            if (tongues > 0) --tongues;
                            else { missingPart = "a tongue"; noOxenFlag = true; }
                        }
                        if (noOxenFlag) {
                            msg += "\nSince you don't have a spare " +
                                   std::string(part) + ", you must trade for one.";
                        }
                        append(msg);
                    }
                    dailyUpdate(0); // WaitDays(1)
                } else if (Real48::compare(rngReal(), ug_c_half()) < 0) {
                    // OxDiedInjuredEvent
                    Real48 cur = oxenValue();
                    Real48 nv = Real48::sub(cur, ug_c_half());
                    int tr = nv.toIntTrunc();
                    bool integral = Real48::compare(nv, Real48::fromInt(tr)) == 0;
                    std::string msg = "One of the oxen ";
                    if (integral) {
                        oxen = std::max(0, tr);
                        oxenHalfWounded = false;
                        msg += "has died.";
                    } else {
                        double dv = nv.toDouble();
                        if (dv <= 0.0) {
                            oxen = 0;
                            oxenHalfWounded = false;
                        } else {
                            int whole = (int)std::floor(dv);
                            oxen = whole + 1;
                            oxenHalfWounded = true;
                        }
                        msg += "is injured.";
                    }
                    if (Real48::compare(oxenValue(), zero) <= 0) {
                        noOxenFlag = true;
                        missingPart = "an ox";
                    }
                    append(msg);
                } else {
                    // BrokenLimbEvent
                    int limb = rngInt(2);
                    int person = selectRandomPerson();
                    if (person >= 0 && person < 5) {
                        rawIllness[person] = (uint8_t)limb;
                        rawIllnessDays[person] = 30;
                    }
                    if (person >= 0 && person < (int)party.size()) {
                        party[person].illnessDays = 30;
                        append(party[person].name + " has a broken " +
                               (limb == 0 ? "arm." : "leg."));
                    }
                }
                break;
            }
            case 9: // LostTrailEvent
                if (Real48::compare(rngReal(), ug_c_half()) < 0)
                    append(loseDaysEvent("Lose trail", 5));
                else
                    append(loseDaysEvent("Wrong trail", 5));
                break;
            case 10: // RoughTrailEvent
                if (Real48::compare(rngReal(), ug_c_half()) < 0) {
                    weather172b = 10;
                    roughTrail = true;
                    append("Rough trail");
                } else {
                    append(loseDaysEvent("Impassable trail", 10));
                }
                break;
            case 11: // WildFruitEvent
                if (food < 1980) food += 20;
                else food = 2000;
                append("Find wild fruit.");
                break;
            case 12: { // LoseOxEvent
                int choice = rngInt(3);
                if (choice == 0) {
                    // FireInWagonEvent: supplies 1..6 (clothing..food).
                    std::string msg = "A fire in the wagon results\\in the loss of:";
                    int lostCount = 2;
                    int* ptrs[6] = {&clothing, &bullets, &wheels,
                                    &axles, &tongues, &food};
                    for (int i = 1; i <= 6; ++i) {
                        int* pv = ptrs[i - 1];
                        if (*pv <= 0) continue;
                        if (Real48::compare(rngReal(), ug_c_half()) < 0) {
                            int amount = rngInt(*pv) + 1;
                            *pv = std::max(0, *pv - amount);
                            msg += "\\   " + uuiSupplyText(i, amount);
                            ++lostCount;
                        }
                    }
                    if (lostCount > 2) append(msg);
                } else if (choice == 1) {
                    append(loseDaysEvent("Ox wanders off", 3));
                } else {
                    int person = selectRandomPerson();
                    if (person >= 0 && person < (int)party.size())
                        append(loseDaysEvent(party[person].name + " is lost", 5));
                }
                break;
            }
            case 13: { // NightEvent
                if (Real48::compare(rngReal(), ug_c_half()) < 0) {
                    // AbandonedWagonEvent
                    std::string msg2 = "You find an abandoned wagon";
                    std::string msg1;
                    int itemCount = 2;
                    for (int i = 1; i <= 5; ++i) {
                        if (Real48::compare(rngReal(), ug_c_half()) >= 0) continue;
                        int amount = rngInt(3) + 1;
                        if (i == 2) amount *= 21;
                        int* pv = nullptr;
                        if (i == 1) pv = &clothing;
                        else if (i == 2) pv = &bullets;
                        else if (i == 3) pv = &wheels;
                        else if (i == 4) pv = &axles;
                        else if (i == 5) pv = &tongues;
                        if (!pv) continue;
                        if (i < 3 || (*pv + amount < 4)) {
                            *pv += amount;
                            msg1 += "\\   " + uuiSupplyText(i, amount);
                            ++itemCount;
                        }
                    }
                    if (itemCount == 2) msg2 += ",\\but it is empty." + msg1;
                    else msg2 += "\\with the following:" + msg1;
                    append(msg2);
                } else {
                    // ThiefEvent
                    std::string msg2 = "A thief comes during the night\\and steals ";
                    int kind = rngInt(4);
                    if (kind == 3) kind = 6;
                    Real48 cur = Real48::zero();
                    if (kind == 0) cur = oxenValue();
                    else if (kind == 1) cur = Real48::fromInt(clothing);
                    else if (kind == 2) cur = Real48::fromInt(bullets);
                    else cur = Real48::fromInt(food);
                    if (Real48::compare(cur, zero) <= 0) break;
                    int maxAmt;
                    if (Real48::compare(cur, Real48::fromInt(100)) > 0) maxAmt = 100;
                    else maxAmt = cur.toIntRound();
                    if (maxAmt <= 0) break;
                    int amount = rngInt(maxAmt) + 1;
                    Real48 nv = Real48::sub(cur, Real48::fromInt(amount));
                    if (Real48::compare(nv, zero) < 0) nv = zero;
                    if (kind == 0) {
                        oxen = nv.toIntRound();
                        oxenHalfWounded = false;
                    } else if (kind == 1) clothing = nv.toIntTrunc();
                    else if (kind == 2) bullets = nv.toIntTrunc();
                    else food = nv.toIntTrunc();
                    msg2 += uuiSupplyText(kind, amount) + ".";
                    append(msg2);
                }
                break;
            }
            case 14: // FoodWaterGrassEvent
                if (Real48::compare(rngReal(), ug_c_0_2()) < 0) {
                    weather172b = 20;
                    append("Bad Water");
                } else if (Real48::compare(rngReal(), ug_c_half()) < 0) {
                    weather172b = 10;
                    append("Very little water");
                } else {
                    append("Inadequate grass");
                }
                break;
            default:
                break;
        }
    }
    return out;
}

// 0x6060:0x1a36..0x1bc0 — hunting meat result/capacity messages.
std::string Game::addFoodFromHunt(int pounds) {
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

#endif // OT_APP_ONLY

#ifndef OT_CORE_ONLY
#include "app.h"

    int currentStatusBandColor() {
        Real48 wa = real48FromBytes(game.rawWeatherA);
        Real48 wb = real48FromBytes(game.rawWeatherB);
        Real48 one = Real48::fromInt(1);
        Real48 c02; c02.b[0]=0x7e; c02.b[1]=0xcd; c02.b[2]=0xcc;
        c02.b[3]=0xcc; c02.b[4]=0xcc; c02.b[5]=0x4c;
        if (Real48::compare(wb, one) < 0)
            return (Real48::compare(wa, c02) <= 0) ? 196 : 106;
        return 3;
    }

    void drawTravelStatus() {
        // 0x320:0xbd4 calls 0x88e (which includes the 50 ms pacing delay).
        renderer::trailDelay(50);
        renderer::clear(0);
        if (auto* sc = assets.image("SCENERY")) {
            // 0x320:0xbd4: table DS:0xdd8 (landmarks 0..4) vs DS:0xde0
            // (landmark >=5) selects the scenery strip crop (height+1 rows).
            if (game.currentLandmark < 5)
                renderer::drawSprite(sc, 0, 0, 320, 20, 0, 16, true);
            else
                renderer::drawSprite(sc, 0, 24, 320, 22, 0, 16, true);
        }
        if (auto* tx = assets.image("TRAVELOX"))
            renderer::drawSprite(tx, 88, 0, 81, 32, 212, 39, true);
        int bandColor = currentStatusBandColor();
        renderer::fillRect(0, 71, SCR_W, 114 - 71 + 1, bandColor);
        renderer::fillRect(0, 115, SCR_W, 188 - 115 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)std::strlen(labels[i]) * 8;
            renderer::text(lx, y, labels[i], 0, 3);
            renderer::text(168, y, values[i], 0, 3);
        }
    }

    void redrawTravelStatusLower() {
        // 0x320:0x88e: if a popup is still open, refresh only right-hand
        // values; otherwise refresh the weather band + status panel.
        if (renderer::popupOpenState) {
            updateTravelStatusValuesOnly();
            return;
        }
        renderer::trailDelay(50);
        int bandColor = currentStatusBandColor();
        renderer::fillRect(0, 71, SCR_W, 114 - 71 + 1, bandColor);
        renderer::fillRect(0, 128, SCR_W, 188 - 128 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)std::strlen(labels[i]) * 8;
            renderer::text(lx, y, labels[i], 0, 3);
            renderer::text(168, y, values[i], 0, 3);
        }
    }

    void updateTravelStatusValuesOnly() {
        // 0x320:0x88e popup-open branch: fills only the right-hand value
        // column white and redraws the six status values, leaving the
        // weather-colored band and left labels untouched.
        renderer::trailDelay(50);
        renderer::fillRect(168, 128, SCR_W - 168, 188 - 128 + 1, 3);
        const char* values[6] = {
            nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
        };
        std::string vs[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        (void)values;
        for (int i = 0; i < 6; ++i)
            renderer::text(168, 132 + i * 9, vs[i], 0, 3);
    }

    void drawTravelAnimation(int moved) {
        // 0x320:0x31df ox-team/landscape scroll animation.  Draw the
        // inclusive 3ea crops and consume/use the original per-step RNG.
        static const int kFirst[18] = {170,10,10,8,9,6,12,13,3,10,14,7,10,5,15,4,16,11};
        static const int kSecond[18] = {170,0,0,6,9,7,18,19,10,0,16,8,0,8,18,8,11,14};
        static const int kRegionRects[17][4] = {
            {0,0,53,32},{0,0,319,19},{0,24,319,21},{0,51,56,22},
            {60,53,48,17},{112,53,48,20},{160,53,52,19},{216,51,80,21},
            {0,82,48,19},{51,84,28,20},{84,83,64,21},{162,85,60,17},
            {0,114,40,13},{52,116,44,13},{110,110,44,15},{164,112,54,13},
            {220,108,84,20}
        };
        static const int kOxRects[3][4] = {
            {88,0,80,31},{0,0,80,31},{176,0,80,31}
        };
        int next = std::max(0, std::min(17, game.nextLandmark));
        int region = kFirst[next];
        if (region < 0 || region > 16) region = 0;
        const int* srect = kRegionRects[region];
        int panelY = 70 - kSecond[next] - srect[3];
        int phase = game.roughTrail ? 1 : 0;
        int bonus = (game.currentLandmark > 5) ? 5 : 0;
        bool dustDelayPending = false;
        for (int i = 0; i <= moved; ++i) {
            if (dustDelayPending) {
                renderer::trailDelay(50); // 0x320:0x331d
                dustDelayPending = false;
            }
            int panelX = 212 - 8 - srect[2] - 2 * game.distanceRemaining + 2 * i;
            // 0x320:3288..3480: odd/even pair alignment plus a +1 offset
            // for next-landmark code 0x0a (Kansas River leg).
            int evenFix = (panelX & 1) ? 1 : 0;
            if (kFirst[next] == 10) ++evenFix;
            panelX += evenFix;
            if (panelX >= 0) {
                if (auto* sc = assets.image("SCENERY"))
                    renderer::drawSprite(sc, srect[0], srect[1], srect[2] + 1, srect[3] + 1,
                                 panelX, panelY, false);
            }
            int frame = i % 3;
            const int* orect = kOxRects[frame];
            if (auto* tx = assets.image("TRAVELOX"))
                renderer::drawSprite(tx, orect[0], orect[1], orect[2] + 1, orect[3] + 1,
                             212, 39, false);
            renderer::line(244, 39, 292, 39, 0);
            int threshold = 1 + ((i < moved) ? (phase * 38 + bonus) : 0);
            int roll = game.rngInt(50);
            if (roll < threshold && i < moved) {
                dustDelayPending = true;
            }
            (void)renderer::pollKeyNonBlocking();
            if (renderer::quit) return;
            renderer::present();
            renderer::trailDelay(60); // 0x320:0x34be
        }
        // 0x320:0x34da: restore the static ox frame after the loop.
        if (auto* tx = assets.image("TRAVELOX"))
            renderer::drawSprite(tx, 88, 0, 81, 32, 212, 39, false);
    }

    void drawStatus() {
        // 0x320:0xbd4 status screen: scenery/background cleared, white panel
        // bar(0,115,319,188), centered labels at Y=132+9*i and values at X=168.
        renderer::clear(0);
        renderer::fillRect(0, 115, SCR_W, 188 - 115 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            kLandmarks[std::max(0, std::min(17, game.nextLandmark))].name,
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)strlen(labels[i]) * 8;
            renderer::text(lx, y, labels[i], 0, 3);
            renderer::text(168, y, values[i], 0, 3);
        }
    }

    void drawTravelScreen() {
        // Exact port of the travel status/menu screen at 0x320:0x3cb3
        // (0x10490:0x1b3c/0x1855/0x2c1e and BGI setfillstyle/bar).
        renderer::clear(0);
        bool atPeople = landmarkTalk;
        if (atPeople) {
            // 0x10490:0x1f1b hashes landmark name; strips leading "the ".
            std::string title = kLandmarks[std::max(0, std::min(17, game.currentLandmark))].name;
            if (!title.empty() && title[0] == 't' && title.size() >= 4 && title.compare(0, 4, "the ") == 0)
                title.erase(0, 4);
            if (title.size() > 27) title.resize(27);
            int x = 160 - (int)title.size() * 4;
            renderer::text(x, 0, title, 15);
        }
        // Date string from 0x10490:0x2c1e: "<Month> <day>, <year>", centered
        // at X=160 with Y=9.
        std::string date = game.monthName(game.month) + " " + std::to_string(game.day) +
                           ", " + std::to_string(game.year);
        renderer::text(160 - (int)date.size() * 4, 9, date, 15);

        // White status box: setfillstyle(1,3); bar(2,28,310,72).
        renderer::fillRect(2, 28, 310 - 2 + 1, 72 - 28 + 1, 3);

        // Status text: 0x1855 at X=14,Y=32, black (0) on white (3).
        const int statusX = 14;
        int statusY = 32;
        std::string status =
            "Weather: " + Game::weatherName(game.weather) +
            "\\Health: " + game.healthName() +
            "\\Pace: " + Game::paceName(game.pace) +
            "\\Rations: " + Game::rationName(game.rations);
        renderer::pascalText(statusX, statusY, status, 0, 3);

        // "You may:\" at (2,78); the 0x1855 trailing-newline behavior advances
        // the stored cursor to Y=96.
        int y = renderer::pascalText(2, 78, "You may:\\", 15);
        const std::string items =
            "1. Continue on trail\\2. Check supplies\\3. Look at map\\"
            "4. Change pace\\5. Change food rations\\6. Stop to rest\\7. Attempt to trade";
        y = renderer::pascalText(32, y, items, 15);
        if (atPeople) {
            y = renderer::pascalText(32, y, "8. Talk to people", 15);
            // 0x320:0x3e3c call 5(ctx): only store landmarks print option 9.
            if (landmarkHasStore(game.currentLandmark))
                y = renderer::pascalText(32, y, "9. Buy supplies", 15);
        } else {
            y = renderer::pascalText(32, y, "8. Hunt for food", 15);
        }
        (void)y;
        // Prompt from DS:0x684 at (2,192), exactly filling rows 192..199.
        renderer::pascalText(2, 192, "What is your choice? ", 15);
        renderer::pascalText(2 + 21 * 8, 192, "_", 15);
    }

    void drawSuppliesTextBlock(bool includeMoney) {
        centeredText(10, "Your Supplies", 15);
        const char* labels[8] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food", "money left"
        };
        int nLabels = includeMoney ? 8 : 7;
        for (int i = 0; i < nLabels; ++i)
            renderer::text(90, 30 + i * 9, labels[i], 15);
        int vals[7] = {
            game.oxen, game.clothing, game.bullets,
            game.wheels, game.axles, game.tongues, game.food
        };
        for (int i = 0; i < 7; ++i) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%4d", vals[i]);
            renderer::text(222, 30 + i * 9, buf, 15);
        }
        if (includeMoney) {
            std::string m = money(game.cashCents);
            if (m.size() > 8) m = m.substr(0, 8);
            renderer::text(212 + (8 - (int)m.size()) * 8, 30 + 7 * 9, m, 15);
        }
    }

    void showSupplies() {
        // Exact port of 0x320:0x3a82 and the supplies summary renderer at
        // 0x10490:0x37d5.
        renderer::clear(0);
        if (auto* sup = assets.image("SUPPLIES")) {
            struct Crop { int sx, sy, w, h, dx, dy; };
            static const Crop crops[5] = {
                {0,   0, 54, 33, 10,  28},
                {59,  0, 46, 45, 24,  76},
                {109, 0, 72, 50, 30, 131},
                {0,  49, 61, 37, 130, 114},
                {67, 51, 80, 42, 210, 129}
            };
            for (auto& c : crops)
                renderer::drawSprite(sup, c.sx, c.sy, c.w, c.h, c.dx, c.dy, true);
        }
        drawSuppliesTextBlock();
        renderer::present();
        waitSpacePrompt();
    }

    void showMap() {
        // 0x320:0x2d16/0x2ab6: initializes BGI CGAHI 640x200 2-color mode,
        // displays MAP.PCX at native 1bpp resolution, draws visited route
        // segments, then waits via the shared bottom prompt (1,190)-(318,198).
        renderer::cgaMode = true;
        renderer::cgaClear(0);
        const IndexedImage* map = assets.image("MAP");
        if (map) {
            for (int y = 0; y < 200 && y < map->height; ++y) {
                for (int x = 0; x < 640 && x < map->width; ++x) {
                    uint8_t c = map->pixels[(size_t)y * map->width + x];
                    renderer::cgaSet(x, y, c != 0);
                }
            }
        }
        // Route overlay from 0x320:0x2ab6 (BGI setcolor(0) => CGA pixel 0).
        auto mapPixelOff = [&](int x, int y) { renderer::cgaSet(x, y, 0); };
        auto mapLine = [&](int x1, int y1, int x2, int y2) {
            int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
            int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
            int err = dx + dy;
            while (true) {
                mapPixelOff(x1, y1);
                if (x1 == x2 && y1 == y2) break;
                int e2 = 2 * err;
                if (e2 >= dy) { err += dy; x1 += sx; }
                if (e2 <= dx) { err += dx; y1 += sy; }
            }
        };
        int histCount = game.mapFlag160a;
        if (histCount > 0) {
            int n = histCount - 1;
            for (int i = 1; i <= n; ++i) {
                int ia = game.mapVisited[i - 1];
                int ib = game.mapVisited[i];
                if (ia >= 18 || ib >= 18) continue;
                int x1 = kLandmarks[ia].map_x, y1 = kLandmarks[ia].map_y;
                int x2 = kLandmarks[ib].map_x, y2 = kLandmarks[ib].map_y;
                mapLine(x1, y1, x2, y2);
                mapLine(x1 - 1, y1, x2 - 1, y2);
            }
        }
        int remaining = game.distanceRemaining;
        int legMiles = game.milesTraveled;
        if (remaining + legMiles > 0) {
            Real48 frac = Real48::div(Real48::fromInt(legMiles),
                                      Real48::fromInt(remaining + legMiles));
            int curIdx = std::max(0, std::min(17, game.currentLandmark));
            int nxtIdx = std::max(0, std::min(17, game.nextLandmark));
            int cx = kLandmarks[curIdx].map_x, cy = kLandmarks[curIdx].map_y;
            int nx = kLandmarks[nxtIdx].map_x, ny = kLandmarks[nxtIdx].map_y;
            int px = Real48::add(Real48::mul(Real48::fromInt(nx - cx), frac),
                                 Real48::fromInt(cx)).toIntTrunc();
            int py = Real48::add(Real48::mul(Real48::fromInt(ny - cy), frac),
                                 Real48::fromInt(cy)).toIntTrunc();
            mapLine(cx, cy, px, py);
            mapLine(cx - 1, cy, px - 1, py);
        }
        renderer::present();
        waitSpacePrompt();
        renderer::cgaMode = false;
        renderer::present();
    }

    void showTrailStart() {
        renderer::clear(0);
        std::string img = "P" + std::to_string(game.currentLandmark);
        if (auto* p = assets.image(img)) renderer::drawImage(p, 0, 0);
        renderer::fillRect(61, 166, 259 - 61 + 1, 187 - 166 + 1, 3);
        auto whiteCentered = [&](int y, const std::string& t) {
            renderer::text(160 - (int)t.size() * 4, y, t, 0, 3);
        };
        whiteCentered(169, landmarkDisplayName(game.currentLandmark));
        whiteCentered(178, dateString());
        renderer::text(55, 192, "Press SPACE BAR to continue", 15);
        renderer::present();
        while (true) {
            int k = renderer::waitKey();
            if (renderer::quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
    }

    bool arrivalPrompt(const LandmarkDef& lm) {
        renderer::popupOpen(36, 71, 282, 109, 3);
        std::string msg = std::string("You are now at ") + lm.name +
                          ".  Would you like to look around? ";
        std::string wrapped = otWrapText(msg, 228);
        int ex = 0, ey = 0;
        renderer::pascalTextEx(49, 78, wrapped, 15, &ex, &ey, 0);
        renderer::present();
        char c = readYesNo(ex, ey);
        renderer::popupClose();
        return c == 'Y';
    }

    void distancePopup(const std::string& msg) {
        drawTravelScreen();
        renderer::popupOpen(36, 71, 282, 109, 3);
        renderer::pascalText(42, 77, otWrapText(msg, 224), 15);
        renderer::present();
        while (true) {
            int k = renderer::waitKey();
            if (renderer::quit) break;
            if (k == SDLK_SPACE || k == SDLK_RETURN || k == SDLK_ESCAPE) break;
        }
        renderer::popupClose();
        renderer::present();
    }

    int branchMenu(const LandmarkDef& lm) {
        // 0x320:0x2dbe: popup 1e64(15,67,304,150) over the current screen,
        // dynamic landmark names, prompt input 1-3.
        while (true) {
            renderer::popupOpen(15, 67, 304, 150, 3);
            std::string msg =
                "The trail divides here.  You may:\\\\ 1. head for " +
                std::string(kLandmarks[lm.next].name) + "\\ 2. head for " +
                std::string(kLandmarks[lm.alt_next].name) + "\\ 3. see the map\\\\" +
                "What is your choice? ";
            int ex = 0, ey = 0;
            renderer::pascalTextEx(28, 74, msg, 15, &ex, &ey);
            renderer::present();
            std::string in = readMenuInput(ex, ey, "123");
            if (renderer::quit) { renderer::popupClose(); return -1; }
            if (in.empty()) { renderer::popupClose(); return -1; }
            int c = in[0] - '0';
            if (c == 3) {
                renderer::popupClose();
                showMap();
                if (renderer::quit) return -1;
                drawTravelScreen();
                continue;
            }
            renderer::popupClose();
            renderer::present();
            return c - 1;
        }
    }

    void handleArrival() {
        if (game.currentLandmark >= 17) return;
        const auto& lm = kLandmarks[game.currentLandmark];
        if (arrivalPrompt(lm)) {
            // Y branch sets DS:0x1617=0 and re-enters the travel loop, which
            // displays the landmark scenery image (P<n>.PCC) with the original
            // status overlay.
            std::string img = "P" + std::to_string(game.currentLandmark);
            if (assets.image(img)) {
                renderer::clear(0);
                renderer::drawImage(assets.image(img), 0, 0);
                drawStatus();
                waitSpacePrompt();
                if (renderer::quit) return;
            }
        }
        // Branch menu at South Pass / Blue Mountains.
        if (lm.alt_next != 0) {
            int c = branchMenu(lm);
            if (c < 0) return;
            if (c == 0) { game.chooseBranch(1); }
            else if (c == 1) { game.chooseBranch(2); }
            // override branch after landmark: next default is table.next (Iceland)
            if (c == 0) {
                game.nextLandmark = lm.next;
                game.distanceRemaining = lm.distance;
                game.branchChoice = -1;
            } else if (c == 1) {
                game.nextLandmark = lm.alt_next;
                game.distanceRemaining = lm.alt_distance;
                game.branchChoice = -1;
            }
            game.arrivedAtLandmark = false;
            return;
        }
        if (game.currentLandmark == 16) {
            handleDalles();
            return;
        }
        // Show next landmark distance
        if (game.currentLandmark < 17) {
            int dist = kLandmarks[game.currentLandmark].distance;
            int nextIdx = kLandmarks[game.currentLandmark].next;
            if (nextIdx < 18) {
                std::stringstream ss;
                ss << "From " << lm.name << " it is " << dist << " miles to " << kLandmarks[nextIdx].name << ".";
                game.pendingMessages.push_back(ss.str());
            }
        }
        game.arrivedAtLandmark = false;
    }

    void drawEnterPromptBar() {
        renderer::fillRect(0, 115, SCR_W, 128 - 115, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
    }

    void eventPopupMessage(const std::string& msg, int yOffset) {
        int half = ((int)msg.size() * 8 + 30) / 2;
        int x1 = 160 - half, x2 = 160 + half;
        renderer::popupOpen(x1, 71 + yOffset, x2, 90 + yOffset, 3);
        centeredText(78 + yOffset, msg, 15);
        renderer::present();
        // 0x10490:0x36de event prompt draws at (55,192) (one pixel lower
        // than the 15a0 continuation prompt at 191).
        const int px1 = 1, py1 = 190, px2 = 318, py2 = 198;
        const int pw = px2 - px1 + 1, ph = py2 - py1 + 1;
        std::vector<uint8_t> saved((size_t)pw * ph);
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                saved[(size_t)yy * pw + xx] = renderer::fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)];
        renderer::fillRect(px1, py1, pw, ph, 0);
        renderer::text(55, 192, "Press SPACE BAR to continue", 15);
        renderer::present();
        while (true) {
            int k = renderer::waitKey();
            if (renderer::quit) { renderer::popupClose(); return; }
            if (k == SDLK_SPACE || k == SDLK_RETURN) {
                if (k == SDLK_RETURN) eventStopRequested = true;
                break;
            }
        }
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                renderer::fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)] = saved[(size_t)yy * pw + xx];
        if (renderer::quit) { renderer::popupClose(); return; }
        renderer::popupClose();
        renderer::present();
    }

    void waitEventPrompt() {
        // 0x10490:0x36de event SPACE prompt at (55,192), with the bottom
        // strip saved/cleared/restored around the blocking wait.
        const int px1 = 1, py1 = 190, px2 = 318, py2 = 198;
        const int pw = px2 - px1 + 1, ph = py2 - py1 + 1;
        std::vector<uint8_t> saved((size_t)pw * ph);
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                saved[(size_t)yy * pw + xx] = renderer::fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)];
        renderer::fillRect(px1, py1, pw, ph, 0);
        renderer::text(55, 192, "Press SPACE BAR to continue", 15);
        renderer::present();
        while (true) {
            int k = renderer::waitKey();
            if (renderer::quit) break;
            if (k == SDLK_SPACE || k == SDLK_RETURN) {
                if (k == SDLK_RETURN) eventStopRequested = true;
                break;
            }
        }
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                renderer::fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)] = saved[(size_t)yy * pw + xx];
        renderer::present();
    }

    void eventLoseDays(const std::string& msg, int maxDays) {
        // 0x320:0xd35: auto-sized centered popup "<msg>.  Lose N day[s]."
        // then ccd(P, N): 1000 ms initial wait, per-day dailyUpdate + 88e
        // (50 ms) + 650 ms pacing, then 80d/36de event prompt.
        int days = game.rngInt(maxDays) + 1;
        std::string full = msg + ".  Lose " + std::to_string(days) +
            " day" + (days > 1 ? "s" : "") + ".";
        int half = ((int)full.size() * 8 + 30) / 2;
        renderer::popupOpen(160 - half, 71, 160 + half, 90, 3);
        centeredText(78, full, 15);
        renderer::present();
        renderer::trailDelay(1000); // 0x320:0x0ced
        for (int i = 0; i < days; ++i) {
            game.dailyUpdate(0);
            // 0x320:0xccd/0x88e: while the event popup is open, 88e only
            // refreshes the right-hand status values (no band color change).
            updateTravelStatusValuesOnly(); // includes 0x88e's 50 ms delay
            renderer::trailDelay(650); // 0x320:0x0d0c
        }
        renderer::fillRect(0, 115, SCR_W, 128 - 115, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
        renderer::present();
        waitEventPrompt();
        if (renderer::quit) { renderer::popupClose(); return; }
        renderer::popupClose();
        renderer::present();
    }

    std::string eventItemName(int idx, int amt) {
        static const char* plural[7] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food"
        };
        static const char* singular[7] = {
            "ox", "set of clothing", "bullet", "wagon wheel",
            "wagon axle", "wagon tongue", "pound of food"
        };
        int i = std::max(0, std::min(6, idx));
        return std::to_string(amt) + " " + (amt == 1 ? singular[i] : plural[i]);
    }

    int pickEventPartyMember() {
        int n = game.aliveCount();
        if (n <= 0) return -1;
        int idx = game.rngInt(n);
        for (int guard = 0; guard < 10; ++guard) {
            if (idx >= n - 1) idx = 0;
            else ++idx;
            if (idx < (int)game.party.size() && game.party[idx].alive) break;
        }
        if (idx == 0 && n > 1) return 1;
        return idx;
    }

    void eventSetIllness(int idx, int kind, int days) {
        if (idx >= 0 && idx < 5) {
            game.rawIllness[idx] = (uint8_t)kind;
            game.rawIllnessDays[idx] = (uint8_t)days;
        }
        if (idx >= 0 && idx < (int)game.party.size()) {
            game.party[idx].illnessDays = days;
        }
    }

    void eventKillPartyMember(int idx) {
        // 0x10490:0x2fcb: index 0 (leader) is fatal game-over; otherwise
        // compact the last living member into the dead slot and mark the
        // last slot dead, preserving name/illness state.
        if (idx == 0) {
            if (!game.party.empty()) {
                game.party[0].alive = false;
                game.party[0].health = 0;
                game.party[0].illnessDays = 0;
            }
            game.rawIllness[0] = 0xff;
            game.rawIllnessDays[0] = 0;
            game.gameOver = true;
            return;
        }
        int n = game.aliveCount();
        if (n <= 0) { game.gameOver = true; return; }
        int last = n - 1;
        if (last == idx) {
            if (idx < 5) { game.rawIllness[idx] = 0xff; game.rawIllnessDays[idx] = 0; }
            if (idx < (int)game.party.size()) {
                game.party[idx].alive = false;
                game.party[idx].health = 0;
                game.party[idx].illnessDays = 0;
            }
            return;
        }
        if (last >= 0 && last < 5 && idx >= 0 && idx < 5) {
            game.rawIllness[idx] = game.rawIllness[last];
            game.rawIllnessDays[idx] = game.rawIllnessDays[last];
            game.rawIllness[last] = 0xff;
            game.rawIllnessDays[last] = 0;
        }
        if (last < (int)game.party.size() && idx < (int)game.party.size()) {
            Person moved = game.party[last];
            game.party[idx] = moved;
            game.party[last].alive = false;
            game.party[last].health = 0;
            game.party[last].illnessDays = 0;
            game.party[last].name.clear();
        }
    }

    void drawEventsCrop(int which, int dx, int dy) {
        // DS rect table 0xe80/0xe88/0xe90/0xe98/0xea0/0xea8 for events.pcc.
        static const int kRects[6][4] = {
            {0,0,28,18}, {80,2,36,16}, {36,0,36,16},
            {124,3,40,17}, {172,3,40,17}, {224,3,16,22}
        };
        if (which < 0 || which > 5) return;
        if (auto* ev = assets.image("EVENTS")) {
            const int* rc = kRects[which];
            renderer::drawSprite(ev, rc[0], rc[1], rc[2] + 1, rc[3] + 1, dx, dy, false);
        }
    }

    void eventFlashPopup(const std::string& msg) {
        // 0x2059:0x3910 auto-sized centered popup.  Water/grass handlers call
        // only 3910 (without the 36de/1ee3 close), so DS:0x1578 remains set
        // and the next 88e status refresh takes the popup-open branch.
        int half = ((int)msg.size() * 8 + 30) / 2;
        renderer::popupOpen(160 - half, 71, 160 + half, 90, 3);
        centeredText(78, msg, 15);
        renderer::present();
    }

    void handleBrokenWagonEvent() {
        // 0x320:0x1c72 -> 0x1711 with the original 0x320:0x1711 popup and
        // inline yes/no prompt.  This first portion covers the prompt screen;
        // answer handling follows in the same handler.
        // 0x320:0x1711 begins by calling 80d([0x663]), which clears the
        // bottom prompt bar to white, then blits the TRAVELOX broken-wagon
        // crop DS:0xe70 at (212,36) over the existing travel screen.  Do not
        // redraw the whole status screen here (preserves animation residue).
        renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
        renderer::fillRect(212, 36, 81, 35, 0);
        if (auto* tx = assets.image("TRAVELOX"))
            renderer::drawSprite(tx, 0, 35, 81, 35, 212, 36, true);
        const char* partNames[3] = {"wheel", "axle", "tongue"};
        int part = game.rngInt(3);
        std::string partName = partNames[std::max(0, std::min(2, part))];
        std::string msg = "Broken wagon " + partName +
            ".  Would you like to try to repair it? ";
        renderer::popupOpen(8, 72, 311, 110, 3);
        int ex = 21, ey = 79;
        renderer::pascalTextEx(21, 79, otWrapText(msg, 280), 15, &ex, &ey);
        renderer::present();
        char ans = readYesNo(ex, ey);
        if (!ans) { renderer::popupClose(); return; }
        bool yes = (ans == 'Y');
        bool repaired = Real48::compare(game.rngReal(), Real48::fromDouble(0.5)) < 0;
        auto refreshPopup = [&](const std::string& text) {
            renderer::fillRect(13, 76, 307 - 13, 107 - 76, 0);
            int tx = 21, ty = 79;
            renderer::pascalTextEx(21, 79, otWrapText(text, 280), 15, &tx, &ty);
            renderer::present();
        };
        if (yes && repaired) {
            refreshPopup("You were able to repair the wagon " + partName + ".");
            // 0x320:0x191f calls 0x80d with mode [0x662]: restore the black
            // ENTER-prompt strip while the popup remains open.
            renderer::fillRect(0, 115, SCR_W, 128 - 115, 0);
            centeredText(117, "Press ENTER to size up the situation", 15);
            renderer::present();
            waitEventPrompt();
            if (renderer::quit) { renderer::popupClose(); return; }
            renderer::popupClose();
            renderer::present();
            // 0x320:0x1af6 calls 0xccd(P, 1): 1000 ms wait, one day update
            // via 3be4/88e (50 ms), then 650 ms pacing.
            renderer::trailDelay(1000);
            game.dailyUpdate(0);
            redrawTravelStatusLower();
            renderer::trailDelay(650);
            // 0x320:0x1b0e..0x1b52: restore white prompt bar, clear the dust
            // strip and redraw the static ox frame.
            renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
            renderer::fillRect(212, 35, 319 - 212 + 1, 40 - 35 + 1, 0);
            if (auto* tx = assets.image("TRAVELOX"))
                renderer::drawSprite(tx, 88, 0, 81, 32, 212, 39, false);
            renderer::present();
            return;
        }
        // Non-successful repair paths: build the replacement message.
        std::string prefix = (!repaired) ? "were unable to" : "did not";
        std::string rep = "You " + prefix + " repair the broken wagon " +
            partName + ".  You must replace it with a spare part.";
        refreshPopup(rep);
        bool needTrade = false;
        eventTradeStop = false;
        game.noOxenFlag = false;
        game.missingPart.clear();
        std::string aPart = (part == 0) ? "a wheel" : (part == 1 ? "an axle" : "a tongue");
        if (part == 0) {
            if (game.wheels > 0) --game.wheels;
            else needTrade = true;
        } else if (part == 1) {
            if (game.axles > 0) --game.axles;
            else needTrade = true;
        } else {
            if (game.tongues > 0) --game.tongues;
            else needTrade = true;
        }
        if (needTrade) {
            eventTradeStop = true;
            game.noOxenFlag = true;
            game.missingPart = aPart;
        }
        if (!needTrade) {
            waitEventPrompt();
            if (renderer::quit) { renderer::popupClose(); return; }
        } else {
            waitSpacePrompt();
            if (renderer::quit) { renderer::popupClose(); return; }
            std::string tradeMsg = "Since you don't have a spare " + partName +
                ", you must trade for one.";
            refreshPopup(tradeMsg);
            waitSpacePrompt();
            if (renderer::quit) { renderer::popupClose(); return; }
        }
        renderer::popupClose();
        renderer::present();
        game.dailyUpdate(0);
        drawTravelStatus();
        renderer::present();
    }

    void processDailyEvents() {
        auto r6 = [](uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
            Real48 v; v.b[0]=a;v.b[1]=b;v.b[2]=c;v.b[3]=d;v.b[4]=e;v.b[5]=f; return v;
        };
        const Real48 one = Real48::fromInt(1);
        const Real48 zero = Real48::zero();
        Real48 th[15];
        for (int i = 0; i < 15; ++i) th[i] = zero;
        Real48 wA = real48FromBytes(game.rawWeatherA);
        Real48 wB = real48FromBytes(game.rawWeatherB);
        // 0x320:0x27f3 dynamic thresholds + 0x320:0x4d4/0xd080 constants.
        th[0] = (Real48::compare(wB, r6(0x85,0x00,0x00,0x00,0x00,0x70)) > 0) ? one : zero; // >30.0
        th[1] = r6(0x79,0x37,0x89,0x41,0x60,0x65); // 0.007
        {
            Real48 hp = real48FromBytes(game.rawHealthPenalty);
            Real48 div = Real48::div(hp, r6(0x8b,0x00,0x00,0x00,0x80,0x3b)); // /1500
            th[3] = Real48::add(div, r6(0x7a,0x71,0x3d,0x0a,0xd7,0x23)); // +0.01
        }
        {
            // 0x320:28b3..2934 gravesite threshold from active DS:1742
            // tombstone record (loaded from TOMB.REC for this trail half).
            const auto& tr = tombRecords_[activeTombSlot_];
            bool passedThreshold =
                tr[0] == (uint8_t)game.currentLandmark &&
                tr[1] == (uint8_t)game.nextLandmark &&
                tr[2] > (uint8_t)std::max(0, std::min(255, game.distanceRemaining));
            bool atLandmark =
                tr[0] == tr[1] &&
                tr[0] == (uint8_t)game.currentLandmark &&
                landmarkTalk;
            th[4] = ((passedThreshold || atLandmark) && tr[3] > 0) ? one : zero;
        }
        th[5] = (game.food == 0) ? r6(0x7c,0xcd,0xcc,0xcc,0xcc,0x4c) : zero; // 0.05
        if (game.weather172e > 7) th[6] = one;
        else if (game.weather1730 < 2) th[6] = r6(0x7e,0x9a,0x99,0x99,0x99,0x19);
        th[7] = r6(0x7c,0x29,0x5c,0x8f,0xc2,0x75); // 0.06
        int zone = game.weatherZone;
        th[8] = (zone > 2) ? r6(0x7d,0xc3,0xf5,0x28,0x5c,0x0f) // 0.07
                           : r6(0x7c,0x71,0x3d,0x0a,0xd7,0x23); // 0.04
        th[9] = r6(0x7b,0x71,0x3d,0x0a,0xd7,0x23); // 0.02
        th[10] = (zone > 2) ? r6(0x7c,0xcd,0xcc,0xcc,0xcc,0x4c) : zero; // 0.05
        int m1 = game.month + 1;
        th[11] = (m1 > 4 && m1 < 10) ? r6(0x7c,0x71,0x3d,0x0a,0xd7,0x23) : zero; // 0.04
        th[12] = r6(0x7a,0x71,0x3d,0x0a,0xd7,0x23); // 0.01
        th[13] = r6(0x7b,0x71,0x3d,0x0a,0xd7,0x23); // 0.02
        th[14] = (Real48::compare(wA, r6(0x7d,0xcd,0xcc,0xcc,0xcc,0x4c)) < 0) ? r6(0x80,0,0,0,0,0) : zero; // rawWeatherA < 0.1 -> 0.5
        for (int idx = 0; idx < 15 && !renderer::quit && !eventStopRequested; ++idx) {
            Real48 rv = game.rngReal();
            if (Real48::compare(rv, th[idx]) < 0) {
                if (idx == 0) {
                    // 0x320:0xe77 Snow bound.
                    drawEventsCrop(2, 145, 49);
                    eventLoseDays("Snow bound", 10);
                    if (renderer::quit) return;
                    renderer::fillRect(145, 49, 181 - 145 + 1, 66 - 49 + 1, 0);
                    renderer::present();
                } else if (idx == 1) {
                    // 0x320:0xf05 Snakebite (only in cold weather).
                    if (game.weather1730 > 2) {
                        int pi = pickEventPartyMember();
                        if (pi >= 0) {
                            eventSetIllness(pi, 2, 10);
                            eventPopupMessage(game.party[pi].name + " has a snakebite.");
                            if (renderer::quit) return;
                        }
                    }
                } else if (idx == 3) {
                    // 0x10490:0x3a3b illness / death.
                    game.weather172b = 20;
                    int kind = game.rngInt(6);
                    static const char* kIll[6] = {
                        "exhaustion", "typhoid", "cholera",
                        "measles", "dysentery", "a fever"
                    };
                    int pi = pickEventPartyMember();
                    if (pi >= 0) {
                        bool already = pi < 5 && game.rawIllness[pi] > 0 &&
                                       game.rawIllness[pi] < 0xff;
                        std::string msg = game.party[pi].name + " has ";
                        if (already) {
                            msg += "died.";
                            eventKillPartyMember(pi);
                        } else {
                            msg += kIll[std::max(0, std::min(5, kind))];
                            msg += ".";
                            eventSetIllness(pi, kind + 3, 10);
                        }
                        // 0x10490:0x3b73 calls 3910 with vertical offset 0x13.
                        eventPopupMessage(msg, 19);
                        if (renderer::quit) return;
                    }
                } else if (idx == 4) {
                    // 0x320:0xfca Gravesite prompt.
                    tombRecords_[activeTombSlot_][2] = 0;
                    renderer::popupOpen(20, 72, 299, 101, 3);
                    int ex = 33, ey = 79;
                    renderer::pascalTextEx(33, 79,
                        "You pass a gravesite.  Would you\\like to look closer? ",
                        15, &ex, &ey);
                    renderer::present();
                    char ans = readYesNo(ex, ey);
                    renderer::popupClose();
                    renderer::present();
                    if (!ans) return;
                    if (ans == 'Y') {
                        auto tr = tombRecords_[activeTombSlot_];
                        renderTombstone(tr);
                        renderer::present();
                        waitSpacePrompt();
                        if (renderer::quit) return;
                        drawTravelStatus();
                        drawEnterPromptBar();
                        renderer::present();
                        renderer::trailDelay(1000);
                    }
                } else if (idx == 5) {
                    // 0x320:0x1096 Indians help find food.
                    game.food += 30;
                    eventPopupMessage("Indians help find food.");
                    if (renderer::quit) return;
                    redrawTravelStatusLower();
                    renderer::present();
                } else if (idx == 6) {
                    // 0x320:0x1df8 Severe blizzard / thunderstorm.
                    if (game.weather1730 != 2 && game.weather1730 != 3) {
                        if (game.weather1730 < 2) {
                            Real48 wb = real48FromBytes(game.rawWeatherB);
                            wb = Real48::add(wb, Real48::fromInt(8));
                            real48ToBytes(wb, game.rawWeatherB);
                            // 0x320:0x1e92..0x1eb4: white weather band before
                            // the blizzard popup/ccd update.
                            renderer::fillRect(0, 71, SCR_W, 114 - 71 + 1, 3);
                            drawEventsCrop(1, 148, 0);
                            eventLoseDays("Severe blizzard", 1);
                            if (renderer::quit) return;
                            renderer::fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                            renderer::present();
                        } else {
                            Real48 wa = real48FromBytes(game.rawWeatherA);
                            wa = Real48::add(wa, Real48::fromInt(1));
                            real48ToBytes(wa, game.rawWeatherA);
                            // 0x320:0x1f1d..1ff0: four lightning flashes:
                            // draw EVENTS crop, sound roll, clear crop,
                            // 20 ms delay, redraw crop, sound roll, 20 ms
                            // delay; then 80 iterations of sound roll + 5 ms.
                            for (int i = 1; i <= 4; ++i) {
                                drawEventsCrop(4, 148, 0);
                                renderer::present();
                                if (game.soundOn) (void)game.rngInt(140);
                                renderer::fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                                renderer::present();
                                renderer::trailDelay(20);
                                drawEventsCrop(4, 148, 0);
                                renderer::present();
                                if (game.soundOn) (void)game.rngInt(140);
                                renderer::trailDelay(20);
                            }
                            for (int i = 1; i <= 0x50; ++i) {
                                if (game.soundOn) (void)game.rngInt(130);
                                renderer::trailDelay(5);
                            }
                            eventLoseDays("Severe thunderstorm", 1);
                            if (renderer::quit) return;
                            renderer::fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                            renderer::present();
                        }
                    }
                } else if (idx == 7) {
                    // 0x320:0x1cdf Heavy fog / Hail storm.
                    if (game.currentLandmark > 11 && game.weather1730 < 5) {
                        Real48 rr = game.rngReal();
                        if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) <= 0) {
                            eventPopupMessage("Heavy fog");
                        } else {
                            eventLoseDays("Heavy fog", 1);
                        }
                        if (renderer::quit) return;
                    } else if (game.currentLandmark < 11 && game.weather1730 > 4) {
                        drawEventsCrop(3, 148, 0);
                        eventPopupMessage("Hail storm");
                        if (renderer::quit) return;
                        renderer::fillRect(148, 0, 190 - 148 + 1, 17 - 0 + 1, 0);
                        renderer::present();
                    }
                } else if (idx == 8) {
                    // 0x320:0x1c72 -> broken wheel / ox / party injury.
                    Real48 rr = game.rngReal();
                    Real48 c33 = r6(0x7f,0x5c,0x8f,0xc2,0xf5,0x28);
                    if (Real48::compare(rr, c33) < 0) {
                        handleBrokenWagonEvent();
                        if (renderer::quit) return;
                    } else {
                        Real48 rr2 = game.rngReal();
                        if (Real48::compare(rr2, r6(0x80,0,0,0,0,0)) < 0) {
                            // 0x320:0x14cd: subtract 0.5 from Real48 oxen;
                            // if it became integral the ox died, otherwise it
                            // is injured (display rounds half-oxen up).
                            double cur = game.oxen - (game.oxenHalfWounded ? 0.5 : 0.0);
                            double nv = cur - 0.5;
                            bool died = (nv == std::floor(nv));
                            if (died) {
                                game.oxen = std::max(0, (int)std::floor(nv + 0.5));
                                game.oxenHalfWounded = false;
                            } else {
                                game.oxenHalfWounded = true;
                            }
                            std::string msg = "One of the oxen " +
                                std::string(died ? "has died." : "is injured.");
                            eventPopupMessage(msg);
                            if (renderer::quit) return;
                            if (game.oxen == 0) {
                                eventTradeStop = true;
                            }
                        } else {
                            // 0x320:0x1b71 party broken arm / leg.
                            int kind = game.rngInt(2);
                            int pi = pickEventPartyMember();
                            if (pi >= 0) {
                                eventSetIllness(pi, kind, 30);
                                std::string msg = game.party[pi].name +
                                    " has a broken " + (kind == 0 ? "arm." : "leg.");
                                eventPopupMessage(msg);
                                if (renderer::quit) return;
                            }
                        }
                    }
                } else if (idx == 9) {
                    // 0x320:0x1168 Lose trail / Wrong trail.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0)
                        eventLoseDays("Lose trail", 5);
                    else
                        eventLoseDays("Wrong trail", 5);
                    if (renderer::quit) return;
                } else if (idx == 10) {
                    // 0x320:0x10f6 Rough trail / Impassable trail.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0) {
                        game.weather172b = 10;
                        eventPopupMessage("Rough trail");
                        if (renderer::quit) return;
                        game.roughTrail = true;
                    } else {
                        eventLoseDays("Impassable trail", 10);
                        if (renderer::quit) return;
                    }
                } else if (idx == 11) {
                    // 0x320:0x2046 Find wild fruit.
                    if (game.food < 1980) game.food += 20;
                    else game.food = 2000;
                    // Save and restore the small icon region.
                    const int rx = 166, ry = 52, rw = 195 - 166 + 1, rh = 69 - 52 + 1;
                    std::vector<uint8_t> saved((size_t)rw * rh);
                    for (int yy = 0; yy < rh; ++yy)
                        for (int xx = 0; xx < rw; ++xx)
                            saved[(size_t)yy * rw + xx] = renderer::fb[(size_t)(ry + yy) * SCR_W + (rx + xx)];
                    drawEventsCrop(0, 166, 52);
                    eventPopupMessage("Find wild fruit.");
                    if (renderer::quit) return;
                    for (int yy = 0; yy < rh; ++yy)
                        for (int xx = 0; xx < rw; ++xx)
                            renderer::fb[(size_t)(ry + yy) * SCR_W + (rx + xx)] = saved[(size_t)yy * rw + xx];
                    redrawTravelStatusLower();
                    renderer::present();
                } else if (idx == 12) {
                    // 0x320:0x145e fire / ox wanders off / person lost.
                    int kind = game.rngInt(3);
                    if (kind == 0) {
                        // 0x320:0x11da Fire in the wagon: each of clothing,
                        // bullets, wheels, axles, tongues, food may lose
                        // rngInt(value)+1 with probability 1/2.
                        std::string msg = "A fire in the wagon results\\in the loss of:";
                        int losses = 0;
                        struct Item { int* p; const char* s1; const char* sp; };
                        Item items[6] = {
                            {&game.clothing, " set", " sets"},
                            {&game.bullets, " bullet", " bullets"},
                            {&game.wheels, "", ""},
                            {&game.axles, "", ""},
                            {&game.tongues, "", ""},
                            {&game.food, " pound", " pounds"}
                        };
                        static const char* kNames[6] = {
                            " of clothing", " bullet", " wagon wheel", " axle", " tongue", " of food"
                        };
                        (void)items;
                        int* ptrs[6] = {&game.clothing, &game.bullets, &game.wheels,
                                        &game.axles, &game.tongues, &game.food};
                        for (int i = 1; i <= 6; ++i) {
                            int* pv = ptrs[i - 1];
                            if (*pv <= 0) continue;
                            Real48 rr = game.rngReal();
                            if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) >= 0) continue;
                            int amt = game.rngInt(*pv) + 1;
                            if (amt > *pv) amt = *pv;
                            *pv -= amt;
                            msg += "\\   " + eventItemName(i, amt);
                            ++losses;
                        }
                        (void)kNames;
                        if (losses > 0) {
                            // 0x320:0x132f custom multiline popup; 80d([663])
                            // clears the ENTER prompt bar to white, then
                            // 0x1341 blits the TRAVELOX fire crop
                            // DS:0xe78 {88,37,88,31} at (212,39).
                            renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
                            std::vector<uint8_t> savedFire((size_t)89 * 32);
                            for (int yy = 0; yy < 32; ++yy)
                                for (int xx = 0; xx < 89; ++xx)
                                    savedFire[(size_t)yy * 89 + xx] =
                                        renderer::fb[(size_t)(39 + yy) * SCR_W + (212 + xx)];
                            if (auto* tx = assets.image("TRAVELOX"))
                                renderer::drawSprite(tx, 88, 37, 88 + 1, 31 + 1, 212, 39, false);
                            int y2 = 82 + 9 * (2 + losses);
                            renderer::popupOpen(30, 71, 290, y2, 3);
                            renderer::pascalText(43, 78, msg, 15, 0);
                            renderer::present();
                            waitEventPrompt();
                            if (renderer::quit) { renderer::popupClose(); return; }
                            renderer::popupClose();
                            for (int yy = 0; yy < 32; ++yy)
                                for (int xx = 0; xx < 89; ++xx)
                                    renderer::fb[(size_t)(39 + yy) * SCR_W + (212 + xx)] =
                                        savedFire[(size_t)yy * 89 + xx];
                            // 0x320:0x13bd: skip status redraw if the event
                            // prompt stop flag (DS:0x1618) was set.
                            if (!eventStopRequested) {
                                redrawTravelStatusLower();
                                renderer::present();
                            }
                        }
                    } else if (kind == 1) {
                        eventLoseDays("Ox wanders off", 3);
                        if (renderer::quit) return;
                    } else {
                        int pi = pickEventPartyMember();
                        if (pi >= 0) {
                            eventLoseDays(game.party[pi].name + " is lost", 5);
                            if (renderer::quit) return;
                        }
                    }
                } else if (idx == 13) {
                    // 0x320:0x267d abandoned wagon / thief event.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0) {
                        // 0x320:0x21a7 You find an abandoned wagon.
                        std::string lines;
                        int found = 0;
                        for (int i = 1; i <= 5; ++i) {
                            Real48 r2 = game.rngReal();
                            if (Real48::compare(r2, r6(0x80,0,0,0,0,0)) >= 0) continue;
                            int amt = game.rngInt(3) + 1;
                            if (i == 2) amt *= 21;
                            if (i == 3) {
                                if (game.wheels + amt >= 4) continue;
                                game.wheels += amt;
                            } else if (i == 4) {
                                if (game.axles + amt >= 4) continue;
                                game.axles += amt;
                            } else if (i == 5) {
                                if (game.tongues + amt >= 4) continue;
                                game.tongues += amt;
                            } else if (i == 1) {
                                game.clothing += amt;
                            } else if (i == 2) {
                                game.bullets += amt;
                            }
                            lines += "\\   " + eventItemName(i, amt);
                            ++found;
                        }
                        std::string msg = "You find an abandoned wagon";
                        if (found == 0) msg += ",\\but it is empty.";
                        else msg += "\\with the following:" + lines;
                        // 0x320:0x267d: clear ENTER bar, popup x26..294,
                        // message left-aligned at x35,y78.
                        renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
                        int y2 = 81 + 9 * (2 + found);
                        renderer::popupOpen(26, 71, 294, y2, 3);
                        renderer::pascalText(35, 78, msg, 15, 0);
                        renderer::present();
                        waitEventPrompt();
                        if (renderer::quit) { renderer::popupClose(); return; }
                        renderer::popupClose();
                        if (!eventStopRequested)
                            renderer::fillRect(293, 47, 319 - 293 + 1, 70 - 47 + 1, 0);
                        renderer::present();
                    } else {
                        // 0x320:0x23fb A thief comes during the night.
                        int choice = game.rngInt(4);
                        if (choice == 3) choice = 6;
                        int* ptrs[7] = {&game.oxen, &game.clothing, &game.bullets,
                                        &game.wheels, &game.axles, &game.tongues, &game.food};
                        // Note: original array item 0 is oxen, but thief's
                        // index 0..2 map to oxen/clothing/bullets here.
                        int* pv = ptrs[choice];
                        std::string msg = "A thief comes during the night\\and steals ";
                        if (pv && *pv > 0) {
                            // 0x320:24a8 constant 100.0 caps the steal roll.
                            int maxSteal = (*pv > 100) ? 100 : *pv;
                            int amt = game.rngInt(maxSteal) + 1;
                            if (amt > *pv) amt = *pv;
                            *pv -= amt;
                            msg += eventItemName(choice, amt) + ".";
                            // 0x320:0x23fb also draws EVENTS rect 0xea8 at
                            // (DS:2+0x56, DS:0-0x16) = (298,48); restored
                            // after the popup closes.
                            drawEventsCrop(5, 298, 48);
                            renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
                            renderer::popupOpen(26, 71, 294, 99, 3);
                            renderer::pascalText(35, 78, msg, 15, 0);
                            renderer::present();
                            waitEventPrompt();
                            if (renderer::quit) { renderer::popupClose(); return; }
                            renderer::popupClose();
                            if (!eventStopRequested)
                                renderer::fillRect(293, 47, 319 - 293 + 1, 70 - 47 + 1, 0);
                            renderer::present();
                        } else {
                            // Nothing was stolen; no popup is shown.
                        }
                    }
                } else if (idx == 14) {
                    // 0x320:0x2786 Bad Water / Very little water / Inadequate grass.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x7e,0xcd,0xcc,0xcc,0xcc,0x4c)) < 0) {
                        game.weather172b = 20;
                        eventFlashPopup("Bad Water");
                    } else {
                        Real48 rr2 = game.rngReal();
                        if (Real48::compare(rr2, r6(0x80,0,0,0,0,0)) < 0) {
                            game.weather172b = 10;
                            eventFlashPopup("Very little water");
                        } else {
                            eventFlashPopup("Inadequate grass");
                        }
                    }
                }
            }
        }
    }

    void setupLandmarkState() {
        static const uint8_t kClimate[5][24] = {
            {0, 59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64},
            {45, 53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99, 63, 105, 57, 103, 52, 93, 46, 81, 40, 67, 35, 57},
            {35, 53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92, 43, 101, 40, 99, 36, 88, 39, 77, 39, 63, 37, 56},
            {35, 49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91, 43, 99, 38, 97, 35, 87, 41, 76, 44, 61, 38, 51},
            {36, 60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95, 39, 104, 33, 102, 33, 93, 36, 82, 40, 70, 43, 62},
        };
        int lm = std::max(0, std::min(17, game.currentLandmark));
        int zone = (lm <= 2) ? 0 : (lm <= 5) ? 1 : (lm <= 10) ? 2 :
                   (lm <= 13) ? 3 : 4;
        game.weatherZone = zone;
        int month1 = std::max(1, std::min(12, game.month + 1));
        int temp = kClimate[zone][2 * month1 - 1];
        int idx = (temp - 40) / 20; // (table - 50 + 10) / 20
        if (idx < 0) idx = 0;
        if (idx > 9) idx = 9;
        game.weather172e = idx;
        game.weather1730 = idx;
        game.weather = idx;
        game.weather172a = 0;
        game.weather1732 = 0;
        game.weather172b = 0;
        game.weatherAdjustA = Real48::zero();
        game.weatherAdjustB = Real48::zero();
        landmarkTalk = true;
        talkCycle = game.rngInt(3);
        // 0x4d4 clears the local river-crossed flag for this landmark.
        if (lm == 1 || lm == 2 || lm == 9 || lm == 12) {
            game.resetRiver();
            game.riverCrossed = false;
        } else {
            game.riverCrossed = true;
        }
        game.atFort = (lm == 0 || lm == 3 || lm == 5 || lm == 8 || lm == 11 ||
                       lm == 13 || lm == 15);
    }

    void recordMapVisit() {
        if (game.mapFlag160a < 18)
            game.mapVisited[game.mapFlag160a] = (uint8_t)std::max(0, std::min(255, game.currentLandmark));
        game.mapFlag160a = (uint8_t)(game.mapFlag160a + 1);
    }

    bool runContinueSegment() {
        bool arrived = false;
        bool stopDayLoop = false;
        // 0x320:0x3633 trail-divide / landmark next-leg setup.
        if (landmarkTalk) {
            const auto& lm0 = kLandmarks[std::max(0, std::min(17, game.currentLandmark))];
            if (lm0.alt_next != 0) {
                int bc = branchMenu(lm0);
                if (renderer::quit) return false;
                if (bc >= 0) {
                    if (bc == 0) {
                        game.nextLandmark = lm0.next;
                        game.distanceRemaining = lm0.distance;
                        game.branchChoice = 1;
                    } else {
                        game.nextLandmark = lm0.alt_next;
                        game.distanceRemaining = lm0.alt_distance;
                        game.branchChoice = 2;
                    }
                    game.milesTraveled = 0;
                }
            } else {
                game.nextLandmark = lm0.next;
                game.distanceRemaining = lm0.distance;
                game.milesTraveled = 0;
            }
        }
        if (!game.riverCrossed) {
            handleRiver();
            if (renderer::quit) return false;
            if (game.gameOver) return false;
            if (game.riverCrossed) {
                if (game.distanceRemaining > 0) --game.distanceRemaining;
                ++game.totalMiles;
                game.milesTraveled = 1;
                game.nextLandmark = std::min(17, game.currentLandmark + 1);
            }
        }
        if (game.currentLandmark == 16 && game.branchChoice == -1) {
            handleDalles();
            if (renderer::quit) return false;
            if (game.gameOver || game.reachedOregon) return false;
        }
        // 0x320:0x356a no-oxen notice: sets the forced-trade stop flag.
        if (game.oxen <= 0) {
            eventTradeStop = true;
            game.noOxenFlag = true;
            game.missingPart = "an ox";
            std::string msg = "You are unable to continue your journey.  You have no oxen to pull your wagon.";
            renderer::popupOpen(36, 63, 282, 101, 3);
            int ex = 0, ey = 0;
            renderer::pascalTextEx(42, 70, otWrapText(msg, 224), 15, &ex, &ey);
            renderer::present();
            waitSpacePrompt();
            if (renderer::quit) { renderer::popupClose(); return false; }
            renderer::popupClose();
            renderer::present();
            return false;
        }
        drawTravelStatus();
        {
            const auto& fromLm = kLandmarks[std::max(0, std::min(17, game.currentLandmark))];
            const auto& toLm = kLandmarks[std::max(0, std::min(17, game.nextLandmark))];
            std::string msg = std::string("From ") + fromLm.name +
                " it is " + std::to_string(game.distanceRemaining) +
                " miles to " + toLm.name + ".";
            renderer::popupOpen(36, 71, 282, 109, 3);
            int tex = 0, tey = 0;
            renderer::pascalTextEx(49, 78, otWrapText(msg, 224), 15, &tex, &tey);
            renderer::present();
            waitSpacePrompt();
            if (renderer::quit) return false;
            renderer::popupClose();
            renderer::present();
        }
        renderer::fillRect(0, 115, SCR_W, 127 - 115 + 1, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
        renderer::present();
        if (renderer::headless && renderer::replayKeys.empty()) {
            renderer::waitKey();
            return false;
        }
        eventStopRequested = false;
        eventTradeStop = false;
        stopDayLoop = false;
        while (!game.gameOver && !game.reachedOregon && !renderer::quit) {
            renderer::trailDelay(300);
            int k = renderer::pollKeyNonBlocking();
            if (renderer::quit) return false;
            if (k == SDLK_RETURN || k == SDLK_ESCAPE) break;
            if (renderer::popupOpenState) {
                renderer::popupClose();
                renderer::present();
            }
            eventStopRequested = false;
            processDailyEvents();
            if (renderer::quit) return false;
            landmarkTalk = false;
            if (eventStopRequested || eventTradeStop || game.noOxenFlag) {
                stopDayLoop = true;
                break;
            }
            game.dailyUpdate(1);
            int moved = game.computeTravelDayMiles();
            if (moved < 0) moved = 0;
            {
                Real48 c11;
                c11.b[0] = 0x81; c11.b[1] = 0xcd; c11.b[2] = 0xcc;
                c11.b[3] = 0xcc; c11.b[4] = 0xcc; c11.b[5] = 0x0c;
                Real48 reach = Real48::mul(Real48::fromInt(moved), c11);
                if (Real48::compare(Real48::fromInt(game.distanceRemaining), reach) <= 0)
                    moved = game.distanceRemaining;
            }
            if (moved > game.distanceRemaining) moved = game.distanceRemaining;
            drawEnterPromptBar();
            drawTravelAnimation(moved);
            if (renderer::quit) return false;
            game.distanceRemaining -= moved;
            game.totalMiles += moved;
            game.milesTraveled += moved;
            redrawTravelStatusLower();
            renderer::present();
            if (!eventStopRequested) renderer::trailDelay(500);
            if (game.distanceRemaining <= 0) break;
        }
        // 0x320:0x3a52..3a6c: when the day loop exits (arrival, stop or
        // Enter), 80d([0x663=0]) paints the blank white prompt bar.
        renderer::fillRect(0, 115, SCR_W, 128 - 115, 3);
        renderer::present();
        if (!stopDayLoop && game.distanceRemaining <= 0) arrived = true;
        return arrived;
    }

    void mustTradePrompt() {
        // 0x320:0x3b68 MustTradePrompt.
        renderer::fillRect(0, 73, SCR_W, SCR_H - 73, 0);
        renderer::pascalText(36, 105,
            "You must trade for " + game.missingPart + "\\to be able to continue.", 15);
        renderer::present();
        waitSpacePrompt();
    }

    bool dispatchTravelMenuChoice(int k, bool& arrived) {
        arrived = false;
        switch (k) {
            case SDLK_ESCAPE:
                saveGame();
                return false;
            case '1': // 0x320:0x361a continue on trail
                if (game.noOxenFlag || !game.missingPart.empty()) {
                    mustTradePrompt();
                    return !renderer::quit;
                }
                arrived = runContinueSegment();
                return true;
            case '2': // 0x320:0x3a82 check supplies
                showSupplies();
                break;
            case '3': // 0x320:0x2d16 look at map
                showMap();
                break;
            case '4': // 0x7ce0:0x24bf change pace
                changePace();
                break;
            case '5': // 0x7ce0:0x27cf change food rations
                changeRations();
                break;
            case '6': // 0x7ce0:0x2950 stop to rest
                restPrompt();
                break;
            case '7': // 0x7ce0:0x11c3 attempt to trade
                doTrade();
                break;
            case '8': // 0x320:0x3f2e: DS:0x1729 selects talk vs hunt
                if (landmarkTalk) {
                    talkToPeople();
                } else {
                    handleHunt();
                    if (renderer::quit) return false;
                    // 0x320:0x3f41..3f4d: hunting spends the day.
                    game.dailyUpdate(0);
                }
                break;
            case '9': // 0x320:0x3f50: fort trading post -> 0x7ce0:0x1d3c
                if (landmarkTalk && landmarkHasStore(game.currentLandmark))
                    openFortStore();
                break;
            default:
                break;
        }
        return !renderer::quit;
    }

    void travelLoop(bool initialFromStart) {
        bool firstOuter = true;
        bool reachedOregonHandled = false;
        while (!game.gameOver && !game.reachedOregon && !renderer::quit) {
            // 0x320:0x3f93 outer landmark iteration.
            // 0x3fe9..4004: load DS:1742 tombstone record from TOMB.REC at
            // initial entry and again when entering the second trail half
            // (Fort Bridger, landmark 8).
            if ((firstOuter && initialFromStart) || game.currentLandmark == 8) {
                activeTombSlot_ = (game.currentLandmark < 8) ? 0 : 1;
                std::ifstream tf("TOMB.REC", std::ios::binary);
                if (tf.good()) tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            }
            setupLandmarkState();
            bool lookAround = true;
            if (!(firstOuter && initialFromStart)) {
                lookAround = arrivalPrompt(kLandmarks[std::max(0, std::min(17, game.currentLandmark))]);
                if (renderer::quit) return;
            }
            firstOuter = false;
            if (lookAround) {
                showTrailStart();
                if (renderer::quit) return;
            }
            recordMapVisit();
            bool runImmediate = !lookAround;
            bool arrived = false;
            while (!game.gameOver && !game.reachedOregon && !renderer::quit) {
                if (runImmediate) {
                    runImmediate = false;
                    arrived = runContinueSegment();
                    if (renderer::quit) return;
                    if (arrived) break;
                    continue;
                }
                drawTravelScreen();
                renderer::present();
                std::string travelIn = readMenuInput(170, 192,
                    (landmarkTalk && landmarkHasStore(game.currentLandmark)) ? "123456789" : "12345678");
                if (renderer::quit) return;
                int k = travelIn.empty() ? SDLK_ESCAPE : (int)travelIn[0];
                if (k == SDLK_ESCAPE) { saveGame(); return; }
                if (!dispatchTravelMenuChoice(k, arrived) || renderer::quit) return;
                if (arrived) break;
                continue;
            }
            if (game.gameOver) break;
            if (game.reachedOregon) {
                showTrailStart();
                if (!renderer::quit) handleVictory();
                reachedOregonHandled = true;
                break;
            }
            if (!arrived) break;
            // 0x320:0x409d: currentLandmark = DS:0x1610 destination.
            int prev = game.currentLandmark;
            game.currentLandmark = game.nextLandmark;
            (void)prev;
            if (game.currentLandmark >= 17) {
                game.currentLandmark = 17;
                game.reachedOregon = true;
                game.won = game.aliveCount() > 0;
                showTrailStart();
                if (!renderer::quit) handleVictory();
                reachedOregonHandled = true;
                break;
            }
            const auto& lm = kLandmarks[game.currentLandmark];
            game.nextLandmark = lm.next;
            game.distanceRemaining = lm.distance;
            game.milesTraveled = 0;
            game.arrivedAtLandmark = true;
            game.branchChoice = -1;
            if (game.currentLandmark == 1 || game.currentLandmark == 2 ||
                game.currentLandmark == 9 || game.currentLandmark == 12) {
                game.resetRiver();
                game.riverCrossed = false;
            }
            game.atFort = (game.currentLandmark == 0 || game.currentLandmark == 3 || game.currentLandmark == 5 ||
                           game.currentLandmark == 8 || game.currentLandmark == 11 ||
                           game.currentLandmark == 13 || game.currentLandmark == 15);
            landmarkTalk = true;
        }
        if (game.gameOver) handleDeath();
        else if (game.reachedOregon && !reachedOregonHandled) {
            showTrailStart();
            if (!renderer::quit) handleVictory();
        }
    }


#endif // OT_CORE_ONLY
