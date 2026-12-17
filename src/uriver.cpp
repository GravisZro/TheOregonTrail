#include "uriver.h"
#include "helpers.h"
#include "uarrival.h"
#include "uui.h"
#include "ugdata.h"
#include "game_data.h"
// URIVER module: core logic (built into ot_core with OT_CORE_ONLY)
// and UI methods (built into ot_app with OT_APP_ONLY).
#ifndef OT_APP_ONLY
// URIVER.PAS — river geometry, crossings (ford/caulk/ferry/guide) and wait.

#include <algorithm>

struct UgRiverInfo {
    int depthBase;
    int widthBase;
    int riskBase;
    int fordHazard;
    int extraValue;
};

// URIVER.RiverInfo (DS:0x32 stride 10 bytes).
static const UgRiverInfo kUgRiverInfo[4] = {
    {1, 600, 3, 0, 3},    // Kansas River
    {1, 220, 2, 1, 2},    // Big Blue River
    {20, 400, 5, 2, 12},  // Green River
    {6, 1000, 7, 2, 9},   // Snake River
};

int Game::riverWeatherIndex() const {
    switch (currentLandmark) {
        case 1: return 0;
        case 2: return 1;
        case 9: return 2;
        case 12: return 3;
        default: return -1;
    }
}

// URIVER.UpdateRiverConditions (0x04420:0x0000).
void Game::updateRiverConditions() {
    int wi = riverWeatherIndex();
    if (wi < 0) return;
    const UgRiverInfo& info = kUgRiverInfo[wi];
    Real48 rv = real48FromBytes(rawWeatherA);
    Real48 depthR = Real48::add(
        Real48::fromInt(info.depthBase),
        Real48::mul(Real48::fromDouble(2.0), rv));
    depthR = Real48::mul(depthR, Real48::fromDouble(10.0));
    depthR = Real48::add(depthR, Real48::fromDouble(0.5));
    riverDepth10 = depthR.toIntTrunc();
    riverDepth = riverDepth10 / 10;
    riverDepthReal = Real48::div(Real48::fromInt(riverDepth10), Real48::fromInt(10));

    Real48 widthR = Real48::add(
        Real48::fromInt(info.widthBase),
        Real48::mul(Real48::fromDouble(15.0), rv));
    riverWidth = widthR.toIntTrunc();

    riverSpeedReal = Real48::add(Real48::fromInt(info.riskBase), rv);
    if (riverDepth10 < 0) riverDepth10 = 0;
}

void Game::resetRiver() {
    riverCrossed = false;
    riverHasFerry = (currentLandmark == 1 || currentLandmark == 9);
    riverHasGuide = (currentLandmark == 12);
    guideClothingCost = 2;
    int wi = riverWeatherIndex();
    if (wi >= 0) {
        updateRiverConditions();
    } else {
        riverWidth = 500;
        riverDepth = 3;
        riverDepth10 = 30;
        riverDepthReal = Real48::fromInt(3);
        riverSpeedReal = Real48::fromInt(1);
    }
}

void Game::startRiverIfNeeded() {
    if (currentLandmark == 1 || currentLandmark == 2 ||
        currentLandmark == 9 || currentLandmark == 12) {
        if (riverCrossed) resetRiver();
    }
}

// URIVER.WaitAtRiver (0x04420:0x1090): camp one day and reroll conditions.
void Game::waitAtRiver() {
    ++daysOnTrail;
    dailyUpdate(0);
    updateRiverConditions();
}

// URIVER.FordRiver / FloatRiver / FerryRiver / HireGuide.
// method: 0 = ford, 1 = caulk/float, 2 = ferry, 3 = guide, 4 = wait.
std::string Game::crossRiver(int method) {
    auto ford = [&](int factor) -> std::string {
        const Real48 zero = Real48::zero();
        const Real48 depth = riverDepthReal;
        const Real48 c25 = Real48::fromDouble(2.5);
        const Real48 c30 = Real48::fromInt(3);
        const Real48 c1 = ug_c_1();
        riverCrossed = true;
        if (Real48::compare(depth, c25) >= 0) {
            if (Real48::compare(depth, c30) < 0) {
                dailyUpdate(0);
                return "Your supplies got wet.  Lose 1 day.";
            }
            Real48 denom = Real48::mul(Real48::fromInt(factor), Real48::fromInt(10));
            std::string l1 = loseSupplies(Real48::div(depth, denom));
            std::string l2 = loseOxen(Real48::div(Real48::sub(depth, c1), denom));
            std::string l3 = drownPeople(Real48::div(Real48::sub(depth, c25), denom));
            lastLossText = l1 + l2 + l3;
            if (!lastLossText.empty())
                return "The river is too deep to ford.  You lose:";
            return "You made the crossing successfully.";
        }
        int wi = riverWeatherIndex();
        int hazard = wi >= 0 ? kUgRiverInfo[wi].fordHazard : 0;
        if (hazard == 0)
            return "You made the crossing successfully.";
        if (hazard == 1) {
            Real48 p = Real48::div(Real48::fromDouble(0.4), Real48::fromInt(factor));
            if (Real48::compare(rngReal(), p) < 0) {
                dailyUpdate(0);
                return "You become stuck in the mud.  Lose 1 day.";
            }
            return "It was a muddy crossing, but you did not get stuck.";
        }
        // hazard == 2
        std::string msg = "It was a rough crossing, but you did not overturn.";
        Real48 p = Real48::div(Real48::fromDouble(0.16), Real48::fromInt(factor));
        Real48 rr = rngReal();
        if (Real48::compare(rr, p) < 0) {
            msg = "The wagon tipped over";
            Real48 frac = Real48::add(
                Real48::mul(rngReal(), Real48::fromDouble(0.3)),
                Real48::fromDouble(0.1));
            lastLossText = loseSupplies(frac);
            if (lastLossText.empty())
                msg += " but you did not lose anything.";
            else
                msg += ".  You lose:";
        } else {
            lastLossText.clear();
        }
        (void)zero;
        return msg;
    };

    auto flt = [&](int factor) -> std::string {
        const Real48 zero = Real48::zero();
        if (Real48::compare(riverDepthReal, Real48::fromDouble(1.5)) < 0)
            return "The river is too shallow to float across.";
        dailyUpdate(0);
        riverCrossed = true;
        Real48 tip = zero;
        if (Real48::compare(riverDepthReal, Real48::fromDouble(2.5)) > 0) {
            Real48 denom = Real48::mul(Real48::fromInt(factor), Real48::fromInt(20));
            tip = Real48::div(riverSpeedReal, denom);
        }
        lastLossText.clear();
        Real48 rr = rngReal();
        if (Real48::compare(rr, tip) < 0) {
            Real48 denom1 = Real48::mul(Real48::fromInt(factor), Real48::fromInt(20));
            Real48 denom2 = Real48::mul(Real48::fromInt(factor), Real48::fromInt(15));
            std::string l1 = loseSupplies(Real48::div(
                Real48::add(Real48::fromDouble(0.4), riverSpeedReal), denom1));
            std::string l2 = drownPeople(Real48::div(
                Real48::sub(riverDepthReal, Real48::fromInt(3)), denom2));
            lastLossText = l1 + l2;
        }
        if (!lastLossText.empty())
            return "The wagon tipped over while floating.  You lose:";
        return "You had no trouble floating the wagon across.";
    };

    if (method == 0) {
        lastLossText.clear();
        return ford(1);
    }
    if (method == 1) {
        lastLossText.clear();
        return flt(1);
    }
    if (method == 2) {
        if (Real48::compare(riverDepthReal, Real48::fromDouble(2.5)) < 0)
            return "The ferry is not operating today because the river is too shallow.";
        int waitDays = rngInt(5) + 2;
        if (cashCents < 500)
            return "You do not have enough money to pay for the ferry.";
        cashCents -= 500;
        riverCrossed = true;
        for (int i = 0; i < waitDays; ++i) {
            ++daysOnTrail;
            dailyUpdate(0);
        }
        updateRiverConditions();
        Real48 risk = Real48::zero();
        if (Real48::compare(riverSpeedReal, Real48::fromInt(5)) > 0)
            risk = Real48::fromDouble(0.05);
        if (Real48::compare(riverSpeedReal, Real48::fromInt(10)) > 0)
            risk = Real48::fromDouble(0.1);
        Real48 rr = rngReal();
        if (Real48::compare(rr, risk) >= 0) {
            lastLossText.clear();
            return "The ferry got your party and wagon safely across.";
        }
        std::string l1 = loseSupplies(Real48::fromDouble(0.8));
        std::string l2 = loseOxen(Real48::fromDouble(0.5));
        std::string l3 = drownPeople(Real48::fromDouble(0.2));
        lastLossText = l1 + l2 + l3;
        if (!lastLossText.empty())
            return "The ferry broke loose from moorings.  You lose:";
        return "Some trouble in crossing but nothing was lost.";
    }
    if (method == 3) {
        int needed = rngInt(2) + 2;
        if (clothing < needed)
            return "You don't have " + std::to_string(needed) + " sets of clothing.";
        clothing -= needed;
        std::string help = "The Shoshoni guide will help you ";
        bool f = Real48::compare(riverDepthReal, Real48::fromDouble(2.5)) < 0;
        help += f ? "ford the river." : "float your wagon across.";
        lastLossText.clear();
        std::string outcome = f ? ford(5) : flt(5);
        return help + "\n" + outcome;
    }
    if (method == 4) {
        waitAtRiver();
        return "You camp near the river for a day.";
    }
    return "";
}

#endif // OT_APP_ONLY

#ifndef OT_CORE_ONLY
#include "app.h"

static std::string riverDepthString(const Game& g) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d.%d", g.riverDepth10 / 10, g.riverDepth10 % 10);
    return buf;
}

    void riverIntro() {
        // 0x04420:0x0000 intro page inside the river ornament frame.
        renderer::clear(0);
        ornamentFrame(22, 170);
        centeredText(0, landmarkDisplayName(game.currentLandmark));
        centeredText(9, dateString());
        std::string desc =
            "You must cross the river in order to continue.  The river at this point is currently " +
            std::to_string(game.riverWidth) + " feet across, and " +
            riverDepthString(game) + " feet deep in the middle.";
        renderer::pascalText(36, 80, otWrapText(desc, 228), 15);
        waitSpacePrompt();
    }

    int riverMenu() {
        // 0x04420:0x18bb menu screen (0x1e43 clears the inner content).
        renderer::clear(0);
        ornamentFrame(22, 170);
        centeredText(0, landmarkDisplayName(game.currentLandmark));
        centeredText(9, dateString());
        clearInner(22, 170);
        std::string status =
            "Weather: " + Game::weatherName(game.weather) +
            "\\River width: " + std::to_string(game.riverWidth) + " feet\\" +
            "River depth: " + riverDepthString(game) + " feet\\";
        renderer::pascalText(4, 45, status, 15);
        renderer::pascalText(4, 79, "You may:", 15);
        std::vector<std::string> opts;
        opts.push_back("1. attempt to ford the river");
        opts.push_back("2. caulk the wagon and float it across");
        if (game.riverHasFerry) opts.push_back("3. take a ferry across");
        if (game.riverHasGuide) opts.push_back("3. hire an Indian to help");
        int waitNum = 3 + (game.riverHasFerry ? 1 : 0) + (game.riverHasGuide ? 1 : 0);
        opts.push_back(std::to_string(waitNum) + ". wait to see if conditions improve");
        opts.push_back(std::to_string(waitNum + 1) + ". get more information");
        for (size_t i = 0; i < opts.size(); ++i)
            renderer::pascalText(4, 95 + 9 * (int)i, opts[i], 15);
        promptAt(4, 152);
        renderer::present();
        std::string allowed;
        int maxOpt = waitNum + 1;
        for (int i = 1; i <= maxOpt; ++i) allowed.push_back((char)('0' + i));
        std::string in = readMenuInput(4 + 21 * 8, 152, allowed);
        if (renderer::quit || in.empty()) return -1;
        return in[0] - '1';
    }

    void showRiverInfo() {
        // 0x04420:0x126f: three information pages inside the river ornament frame.
        const char* pages[3] = {
            "To ford a river means to pull your wagon across a shallow part of the river, with the oxen still attached.",
            "To caulk the wagon means to seal it so that no water can get in.  The wagon can then be floated across like a boat.",
            "To use a ferry means to put your wagon on top of a flat boat that belongs to someone else.  The owner of the ferry will take your wagon across the river."
        };
        const int ys[3] = {80, 80, 75};
        for (int i = 0; i < 3; ++i) {
            renderer::clear(0);
            ornamentFrame(22, 170);
            centeredText(0, landmarkDisplayName(game.currentLandmark));
            centeredText(9, dateString());
            clearInner(22, 170);
            renderer::pascalText(36, ys[i], otWrapText(pages[i], 228), 15);
            waitSpacePrompt();
            if (renderer::quit) return;
        }
    }

    std::string riverLossSupplies(const Real48& th) {
        int q[7] = {0, game.clothing, game.bullets, game.wheels,
                    game.axles, game.tongues, game.food};
        std::string out;
        for (int idx = 1; idx <= 6; ++idx) {
            if (q[idx] <= 0) continue;
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) {
                int lost = game.rngInt(q[idx]) + 1;
                q[idx] = std::max(0, q[idx] - lost);
                out += raft::resourceLossLine(idx, lost);
                out.push_back('\\');
                ++game.drownedCount;
            }
        }
        game.clothing = q[1]; game.bullets = q[2]; game.wheels = q[3];
        game.axles = q[4]; game.tongues = q[5]; game.food = q[6];
        return out;
    }

    std::string riverLossOxen(const Real48& th) {
        int n = game.oxen;
        int lost = 0;
        for (int i = 1; i <= n; ++i) {
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) ++lost;
        }
        std::string out;
        if (lost > 0) {
            if (lost == 1) out += "1 ox\\";
            else if (lost <= 20) out += std::to_string(lost) + " oxen\\";
            game.oxen = std::max(0, game.oxen - lost);
            ++game.drownedCount;
        }
        return out;
    }

    std::string riverLossDrown(Real48 th) {
        int n = game.aliveCount();
        int lower = n > 1 ? 1 : 0;
        std::string out;
        int total = 0;
        for (int i = n - 1; i >= lower; --i) {
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) {
                if (i >= 0 && i < (int)game.party.size() && game.party[i].alive) {
                    out += game.party[i].name + " (drowned)\\";
                    game.party[i].alive = false;
                    game.party[i].health = 0;
                    ++total;
                    ++game.drownedCount;
                    if (game.drownedCount > 10) th = Real48::zero();
                }
            }
        }
        return out;
    }

    void drawBevelBorder(int A, int B, int C, int D, int borderColor) {
        for (int i = 0; i < 3; ++i) {
            int xl = A + 3 - i, xr = C - 3 + i;
            int yt = B + 1 + i, yb = D - 1 - i;
            renderer::fillRect(xl, yt, xr - xl + 1, 1, borderColor);
            renderer::fillRect(xl, yb, xr - xl + 1, 1, borderColor);
            renderer::fillRect(A + 3 - i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
            renderer::fillRect(C - 3 + i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
        }
        renderer::fillRect(A + 4, B + 1, 1, D - B - 1, borderColor);
        renderer::fillRect(C - 4, B + 1, 1, D - B - 1, borderColor);
    }

    void showRiverCrossingAnimation(int method, const std::string& msg,
                                    const std::string& lossList,
                                    bool damage) {
        renderer::clear(0);
        drawBevelBorder(80, 25, 240, 150, 3);
        renderer::fillRect(85, 29, 235 - 85 + 1, 146 - 29 + 1, 133);
        if (!damage) {
            // 0x4420:0x143a/145c/147e method sprite from FLOAT.PCC.
            static const int kRect[3][4] = {
                {92, 4, 76, 42}, {168, 4, 56, 38}, {4, 5, 80, 51}
            };
            static const int kDest[3][2] = {{126, 68}, {126, 72}, {124, 59}};
            if (method >= 0 && method < 3) {
                if (auto* fl = assets.image("FLOAT"))
                    renderer::drawSprite(fl, kRect[method][0], kRect[method][1],
                                 kRect[method][2], kRect[method][3] + 1,
                                 kDest[method][0], kDest[method][1], false);
            }
            // 0x4420:0x1530 peach bank triangle (color 199), over sprite.
            renderer::pixel(85, 29, 199);
            int x6 = 85, y8 = 29;
            for (int i = 0; i <= 57; ++i) {
                x6 += 2; y8 += 1;
                renderer::pixel(x6 - 1, 29, 199);
                renderer::line(85, y8, x6, 29, 199);
            }
        }
        // 0x4420:0x166b: wrap message at 200 px, compute popup line count.
        std::string wrapped = otWrapText(msg, 200);
        auto countLines = [](const std::string& t) {
            int n = 1;
            for (char c : t) if (c == '\\') ++n;
            if (!t.empty() && t.back() == '\\') --n;
            if (n < 1) n = 1;
            return n;
        };
        int lines = countLines(wrapped);
        if (!lossList.empty()) lines += countLines(lossList);
        int x1 = 50, y1 = 67 - lines, x2 = 270, y2 = 78 + 8 * lines;
        renderer::popupOpen(x1, y1, x2, y2, 3);
        int ex = 0, ey = 0;
        int afterY = renderer::pascalTextEx(x1 + 13, y1 + 7, wrapped, 15, &ex, &ey);
        if (!lossList.empty()) renderer::pascalText(x1 + 13 + 24, afterY, lossList, 15);
        renderer::present();
        waitSpacePrompt();
        if (renderer::quit) { renderer::popupClose(); return; }
        renderer::popupClose();
        renderer::present();
        if (!renderer::headless) SDL_Delay(900);
    }

    bool ferryCrossing(std::string& outMsg) {
        // Kept for compatibility; the main flow is handled in handleRiver.
        if (Real48::compare(game.riverDepthReal, Real48::fromDouble(2.5)) < 0) {
            clearInner(22, 170);
            renderer::pascalText(36, 80, otWrapText(
                "The ferry is not operating today because the river is too shallow.", 200), 15);
            waitSpacePrompt();
            return false;
        }
        return false;
    }

    void handleRiver() {
        // 0x04420:0x0000 RiverCrossing.
        game.startRiverIfNeeded();
        riverIntro();
        if (renderer::quit) return;

        std::string crossingMsg;
        std::string crossingLoss;
        int crossingMethod = -1;
        bool crossingDamage = false;
        bool crossingDone = false;

        auto updateRiver = [&]() {
            int wi = (game.currentLandmark == 1) ? 0 :
                     (game.currentLandmark == 2) ? 1 :
                     (game.currentLandmark == 9) ? 2 :
                     (game.currentLandmark == 12) ? 3 : -1;
            if (wi < 0) return;
            static const int depthBase[4] = {1, 1, 20, 6};
            static const int widthBase[4] = {600, 220, 400, 1000};
            static const int riskBase[4] = {3, 2, 5, 7};
            Real48 rv = real48FromBytes(game.rawWeatherA);
            Real48 depth = Real48::add(Real48::fromInt(depthBase[wi]),
                Real48::mul(Real48::fromDouble(2.0), rv));
            depth = Real48::mul(depth, Real48::fromDouble(10.0));
            depth = Real48::add(depth, Real48::fromDouble(0.5));
            game.riverDepth10 = depth.toIntTrunc();
            game.riverDepth = game.riverDepth10 / 10;
            game.riverDepthReal = Real48::div(Real48::fromInt(game.riverDepth10),
                                              Real48::fromInt(10));
            Real48 width = Real48::add(Real48::fromInt(widthBase[wi]),
                Real48::mul(Real48::fromDouble(15.0), rv));
            game.riverWidth = width.toIntTrunc();
            game.riverSpeedReal = Real48::add(Real48::fromInt(riskBase[wi]), rv);
        };

        auto ford = [&](int factor, std::string& msg, std::string& loss) {
            crossingMethod = 0;
            crossingDone = true;
            game.riverCrossed = true;
            crossingDamage = false;
            msg = "You made the crossing successfully.";
            loss.clear();
            Real48 depth = game.riverDepthReal;
            auto cmp = [](const Real48& a, double b) {
                return Real48::compare(a, Real48::fromDouble(b));
            };
            if (cmp(depth, 2.5) >= 0) {
                if (cmp(depth, 3.0) < 0) {
                    msg = "Your supplies got wet.  Lose 1 day.";
                    game.dailyUpdate(0);
                } else {
                    Real48 denom = Real48::fromInt(factor * 10);
                    std::string l1 = riverLossSupplies(Real48::div(depth, denom));
                    std::string l2 = riverLossOxen(Real48::div(
                        Real48::sub(depth, Real48::fromInt(1)), denom));
                    std::string l3 = riverLossDrown(Real48::div(
                        Real48::sub(depth, Real48::fromDouble(2.5)), denom));
                    loss = l1 + l2 + l3;
                    if (!loss.empty()) {
                        msg = "The river is too deep to ford.  You lose:";
                        crossingDamage = true;
                    }
                }
                return;
            }
            int wi = (game.currentLandmark == 1) ? 0 :
                     (game.currentLandmark == 2) ? 1 :
                     (game.currentLandmark == 9) ? 2 :
                     (game.currentLandmark == 12) ? 3 : 0;
            int hazard = wi == 1 ? 1 : (wi == 2 ? 2 : (wi == 3 ? 2 : 0));
            if (hazard == 0) return;
            if (hazard == 1) {
                if (Real48::compare(game.rngReal(),
                        Real48::div(Real48::fromDouble(0.4), Real48::fromInt(factor))) < 0) {
                    msg = "You become stuck in the mud.  Lose 1 day.";
                    game.dailyUpdate(0);
                } else {
                    msg = "It was a muddy crossing, but you did not get stuck.";
                }
                return;
            }
            msg = "It was a rough crossing, but you did not overturn.";
            if (Real48::compare(game.rngReal(),
                    Real48::div(Real48::fromDouble(0.16), Real48::fromInt(factor))) < 0) {
                msg = "The wagon tipped over";
                Real48 frac = Real48::add(
                    Real48::mul(game.rngReal(), Real48::fromDouble(0.3)),
                    Real48::fromDouble(0.1));
                loss = riverLossSupplies(frac);
                if (loss.empty()) msg += " but you did not lose anything.";
                else msg += ".  You lose:";
            }
        };

        auto flt = [&](int factor, std::string& msg, std::string& loss) {
            Real48 depth = game.riverDepthReal;
            auto cmp = [](const Real48& a, double b) {
                return Real48::compare(a, Real48::fromDouble(b));
            };
            if (cmp(depth, 1.5) < 0) return false;
            game.dailyUpdate(0);
            crossingMethod = 1;
            crossingDone = true;
            game.riverCrossed = true;
            crossingDamage = false;
            msg = "You had no trouble floating the wagon across.";
            loss.clear();
            Real48 tip = Real48::zero();
            if (cmp(depth, 2.5) > 0) {
                Real48 denom = Real48::fromInt(factor * 20);
                tip = Real48::div(game.riverSpeedReal, denom);
            }
            if (Real48::compare(game.rngReal(), tip) < 0) {
                Real48 denom1 = Real48::fromInt(factor * 20);
                Real48 denom2 = Real48::fromInt(factor * 15);
                std::string l1 = riverLossSupplies(Real48::div(
                    Real48::add(Real48::fromDouble(0.4), game.riverSpeedReal), denom1));
                std::string l2 = riverLossDrown(Real48::div(
                    Real48::sub(depth, Real48::fromInt(3)), denom2));
                loss = l1 + l2;
            }
            if (!loss.empty()) msg = "The wagon tipped over while floating.  You lose:";
            return true;
        };

        while (!crossingDone && !game.gameOver && !renderer::quit) {
            int choice = riverMenu();
            if (renderer::quit) return;
            if (choice < 0) continue;
            // 0x04420:0x18bb loop calls UUI.HideCursor after ReadChoice.
            clearInner(22, 170);
            int menu = choice + 1;
            if (menu == 1) {
                ford(1, crossingMsg, crossingLoss);
            } else if (menu == 2) {
                if (Real48::compare(game.riverDepthReal, Real48::fromDouble(1.5)) < 0) {
                    clearInner(22, 170);
                    centeredText(90, "The river is too shallow", 15);
                    centeredText(99, "to float across.", 15);
                    renderer::present();
                    waitSpacePrompt();
                    if (renderer::quit) return;
                } else {
                    flt(1, crossingMsg, crossingLoss);
                }
            } else if (menu == 3 && game.riverHasFerry) {
                // 0x04420:0x09ef FerryRiver.
                if (Real48::compare(game.riverDepthReal, Real48::fromDouble(2.5)) < 0) {
                    clearInner(22, 170);
                    renderer::pascalText(36, 80, otWrapText(
                        "The ferry is not operating today because the river is too shallow.", 200), 15);
                    waitSpacePrompt();
                    if (renderer::quit) return;
                    continue;
                }
                int days = game.rngInt(5) + 2;
                std::string msg =
                    "The ferry operator says that he will charge you $5.00 and that you will have to wait " +
                    std::to_string(days) + " days.  Are you willing to do this? ";
                clearInner(22, 170);
                int ex = 0, ey = 0;
                renderer::pascalTextEx(44, 76, otWrapText(msg, 235), 15, &ex, &ey);
                renderer::present();
                char ans = 0;
                while (true) {
                    std::string in = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
                    if (renderer::quit || in.empty()) break;
                    char c = in[0];
                    if (c == 'Y' || c == 'y') { ans = 'Y'; break; }
                    if (c == 'N' || c == 'n') { ans = 'N'; break; }
                    renderer::fillRect(ex, ey, 3 * 8 + 9, 8, 0);
                    renderer::present();
                }
                if (renderer::quit) return;
                if (ans == 'N') continue;
                if (ans != 'Y') continue;
                if (game.cashCents < 500) {
                    clearInner(22, 170);
                    renderer::pascalText(36, 70, otWrapText(
                        "You do not have enough money to pay for the ferry.", 220), 15);
                    waitSpacePrompt();
                    if (renderer::quit) return;
                    continue;
                }
                crossingDone = true;
                crossingMethod = 2;
                game.cashCents -= 500;
                for (int i = 0; i < days; ++i) {
                    if (!renderer::headless) SDL_Delay(500);
                    game.dailyUpdate(0);
                    renderer::fillRect(0, 9, SCR_W, 11, 0);
                    centeredText(9, dateString());
                    renderer::present();
                }
                updateRiver();
                Real48 risk = Real48::zero();
                if (Real48::compare(game.riverSpeedReal, Real48::fromInt(5)) > 0)
                    risk = Real48::fromDouble(0.05);
                if (Real48::compare(game.riverSpeedReal, Real48::fromInt(10)) > 0)
                    risk = Real48::fromDouble(0.1);
                if (Real48::compare(game.rngReal(), risk) >= 0) {
                    crossingMsg = "The ferry got your party and wagon safely across.";
                    crossingLoss.clear();
                } else {
                    std::string l1 = riverLossSupplies(Real48::fromDouble(0.8));
                    std::string l2 = riverLossOxen(Real48::fromDouble(0.5));
                    std::string l3 = riverLossDrown(Real48::fromDouble(0.2));
                    crossingLoss = l1 + l2 + l3;
                    if (!crossingLoss.empty())
                        crossingMsg = "The ferry broke loose from moorings.  You lose:";
                    else
                        crossingMsg = "Some trouble in crossing but nothing was lost.";
                }
                game.riverCrossed = true;
                break;
            } else if (menu == 3 && game.riverHasGuide) {
                // 0x04420:0x0e2c HireGuide.
                int cost = game.rngInt(2) + 2;
                clearInner(22, 170);
                std::string msg =
                    "A Shoshoni guide says that he will take your wagon across the river in exchange for " +
                    std::to_string(cost) + " sets of clothing.\\";
                int ex = 0, ey = 0;
                int afterY = renderer::pascalTextEx(40, 74, otWrapText(msg, 235), 15, &ex, &ey);
                if (game.clothing < cost) {
                    std::string noMsg = "You don't have " + std::to_string(cost) +
                                        " sets of clothing.";
                    renderer::pascalText(40, afterY, otWrapText(noMsg, 235), 15);
                    renderer::present();
                    waitSpacePrompt();
                    if (renderer::quit) return;
                    continue;
                }
                int ax = 0, ay = 0;
                renderer::pascalTextEx(40, afterY, "Will you accept this\\offer? ", 15, &ax, &ay);
                renderer::present();
                bool accepted = false;
                while (true) {
                    std::string in = readMenuInput(ax, ay, "YESNOyesno", false, 3, 1);
                    if (renderer::quit || in.empty()) break;
                    char c = in[0];
                    if (c == 'Y' || c == 'y') { accepted = true; break; }
                    if (c == 'N' || c == 'n') break;
                    renderer::fillRect(ax, ay, 3 * 8 + 9, 8, 0);
                    renderer::present();
                }
                if (renderer::quit) return;
                if (!accepted) continue;
                game.clothing -= cost;
                bool shallow = Real48::compare(game.riverDepthReal,
                                               Real48::fromDouble(2.5)) < 0;
                std::string help = std::string("The Shoshoni guide will help you ") +
                    (shallow ? "ford the river." : "float your wagon across.");
                clearInner(22, 170);
                renderer::pascalText(36, 70, otWrapText(help, 235), 15);
                renderer::present();
                waitSpacePrompt();
                if (renderer::quit) return;
                if (shallow) ford(5, crossingMsg, crossingLoss);
                else flt(5, crossingMsg, crossingLoss);
                break;
            } else if (menu == riverMenuOptionsWaitIndex() + 1) {
                // 0x04420:0x1090 WaitAtRiver.
                centeredText(100, "You camp near the river for a day.", 15);
                renderer::present();
                waitSpacePrompt();
                if (renderer::quit) return;
                game.dailyUpdate(0);
                renderer::fillRect(0, 9, SCR_W, 9, 0);
                centeredText(9, dateString());
                updateRiver();
                renderer::present();
            } else {
                showRiverInfo();
            }
        }
        if (game.riverCrossed && !renderer::quit && crossingMethod >= 0) {
            showRiverCrossingAnimation(crossingMethod, crossingMsg,
                                       crossingLoss, crossingDamage);
        }
    }

    int riverMenuOptionsWaitIndex() {
        int idx = 2;
        if (game.riverHasFerry) ++idx;
        if (game.riverHasGuide) ++idx;
        return idx;
    }

    bool rngOrFalse() { return false; }

#endif // OT_CORE_ONLY
