#include "usetup.h"
#include <sstream>
#include "helpers.h"
#include "utravel.h"
#include "uui.h"
#include "ugdata.h"
#include "game_data.h"
// USETUP module: core logic (built into ot_core with OT_CORE_ONLY)
// and UI methods (built into ot_app with OT_APP_ONLY).
#ifndef OT_APP_ONLY
// USETUP.PAS — new game state, occupation selection, party creation and
// shared game-data accessors.

#include <cstring>

Game::Game() {
    setSeed(0x12345678);
    newGame();
}

void Game::newGame() {
    occupation = Occupation::Banker;
    cashCents = occupationCashCents();
    party.clear();
    leaderName.clear();

    month = 2; // March (0-based internal representation)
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

void Game::setSeed(uint32_t s) {
    seed = s ? s : 1;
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

std::string Game::occupationName(Occupation o) {
    switch (o) {
        case Occupation::Banker: return "banker from Boston";
        case Occupation::Carpenter: return "carpenter from Ohio";
        default: return "farmer from Illinois";
    }
}

void Game::setOccupation(Occupation o) {
    occupation = o;
    cashCents = occupationCashCents();
}

void Game::initParty(const std::vector<std::string>& names) {
    party.clear();
    for (int i = 0; i < 5; ++i) {
        rawIllness[i] = 0;
        rawIllnessDays[i] = 0;
    }
    for (const auto& n : names) {
        Person p;
        p.name = n;
        p.health = 3;
        p.alive = true;
        p.illnessDays = 0;
        party.push_back(p);
    }
    if (!party.empty()) leaderName = party[0].name;
    else leaderName.clear();
}

const char* Game::currentLandmarkName() const {
    if (currentLandmark < 0 || currentLandmark >= 18) return "";
    return kLandmarks[currentLandmark].name;
}

const char* Game::nextLandmarkName() const {
    int idx = nextLandmark;
    if (idx < 0 || idx >= 18) idx = currentLandmark;
    if (idx < 0 || idx >= 18) return "";
    return kLandmarks[idx].name;
}

#endif // OT_APP_ONLY

#ifndef OT_CORE_ONLY
#include "app.h"

    std::string inputOnFamily(const std::string& prompt, int promptX, int promptY,
                              int inputX, int inputY, int maxLen,
                              const std::string& initial,
                              const std::vector<std::string>& listNames) {
        std::string s = initial;
        renderer::flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (renderer::quit) { SDL_StopTextInput(); return initial; }
            renderer::clear(0);
            if (auto* img = assets.image("FAMILY")) {
                renderer::drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            }
            renderer::fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            renderer::pascalText(promptX, promptY, prompt, 15);
            if (!listNames.empty()) {
                renderer::pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
                for (size_t i = 0; i < listNames.size() && i < 5; ++i)
                    renderer::text(25, 144 + (int)i * 9, listNames[i], 15);
            }
            renderer::text(inputX, inputY, s + "_", 15);
            renderer::present();
            bool gotText = true; std::string add;
            int k = renderer::waitKey(&gotText, &add);
            if (renderer::quit) { SDL_StopTextInput(); return initial; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); return s; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return initial; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < maxLen) s.push_back(c);
                }
            }
        }
    }

    std::string inputOtherNames(const std::string& leader) {
        // Exact 0xd080:0x4d0 default-name table at DS:0x5fa (6-byte stride).
        static const char* defaultNames[10] = {
            "Zeke", "Jed", "Anna", "Mary", "Joey", "Beth", "John", "Sara", "Henry", "Emily"
        };
        bool used[10] = {};
        std::vector<std::string> names(4);
        int slot = 0;
        std::string s;
        renderer::flushInputEvents();
        SDL_StartTextInput();
        while (slot < 4) {
            if (renderer::quit) { SDL_StopTextInput(); return ""; }
            renderer::clear(0);
            if (auto* img = assets.image("FAMILY")) {
                renderer::drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            }
            renderer::fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            renderer::pascalText(0, 119,
                "What are the first names of the\\four other members in your party?\\\\", 15);
            renderer::pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
            renderer::text(25, 144, leader, 15);
            for (int i = 0; i < slot; ++i)
                renderer::text(25, 144 + 9 * (i + 1), names[i], 15);
            renderer::text(25, 144 + 9 * (slot + 1), s + "_", 15);
            const std::string hint = "(Enter names or press Enter)";
            renderer::text(160 - (int)hint.size() * 4, 190, hint, 15);
            renderer::present();
            bool gotText = true; std::string add;
            int k = renderer::waitKey(&gotText, &add);
            if (renderer::quit) { SDL_StopTextInput(); return ""; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) {
                    if (!blankName(s)) {
                        names[slot] = s;
                        s.clear();
                        ++slot;
                        continue;
                    }
                    // Empty/space-only entry triggers the original random
                    // default fill for this and all remaining slots.
                    s.clear();
                    for (int i = slot; i < 4; ++i) {
                        int idx = 0;
                        for (int tries = 0; tries < 100; ++tries) {
                            idx = game.rngInt(10);
                            if (!used[idx]) break;
                        }
                        used[idx] = true;
                        names[i] = defaultNames[idx];
                    }
                    slot = 4;
                    break;
                } else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return ""; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < 10) s.push_back(c);
                }
            }
        }
        SDL_StopTextInput();
        std::string out;
        for (int i = 0; i < 4; ++i) {
            if (i) out += ", ";
            out += names[i];
        }
        return out;
    }

    std::string readNameFieldAt(int x, int y, int maxLen) {
        std::string s;
        renderer::flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (renderer::quit) { SDL_StopTextInput(); return ""; }
            renderer::fillRect(x, y, maxLen * 8 + 9, 8, 0);
            renderer::text(x, y, s + "_", 15);
            renderer::present();
            bool gotText = true; std::string add;
            int k = renderer::waitKey(&gotText, &add);
            if (renderer::quit) { SDL_StopTextInput(); return ""; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); return s; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return ""; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < maxLen) s.push_back(c);
                }
            }
        }
    }

    bool nameConfirmation(std::vector<std::string>& names) {
        auto drawScreen = [&]() {
            renderer::clear(0);
            if (auto* img = assets.image("FAMILY"))
                renderer::drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            renderer::fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            renderer::pascalText(0, 119,
                "What are the first names of the\\four other members in your party?\\\\", 15);
            renderer::pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
            for (int i = 0; i < 5 && i < (int)names.size(); ++i)
                renderer::text(25, 144 + 9 * i, names[i], 15);
            // 155e(0,189,319,199) clears the hint strip, then ask at (0,192).
            renderer::fillRect(0, 189, SCR_W, 11, 0);
            renderer::pascalText(0, 192, "Are these names correct? ", 15);
            renderer::present();
        };
        while (true) {
            drawScreen();
            // 0x1bb3 normalizes YES/NO/Y/N to a single uppercase Y or N.
            char ans = readYesNo(200, 192);
            if (!ans) return false;
            if (ans == 'Y') {
                renderer::clear(0);
                return true;
            }
            // 0xd080:0x74e: clear bottom strip, ask "Change which name?" at
            // (0,192), accept 1-5, move cursor to that name line (X=25,
            // Y=144+9*idx), blank the old name, and read a replacement.
            renderer::fillRect(0, 189, SCR_W, 11, 0);
            renderer::pascalText(0, 192, "Change which name? ", 15);
            renderer::present();
            std::string which = readMenuInput(0 + 19 * 8, 192, "12345");
            if (renderer::quit || which.empty()) return false;
            int idx = which[0] - '1';
            if (idx < 0 || idx > 4) continue;
            int lineY = 144 + 9 * idx;
            renderer::fillRect(25, lineY, 80, 8, 0);
            renderer::present();
            std::string replacement = readNameFieldAt(25, lineY, 10);
            if (renderer::quit) return false;
            if (!replacement.empty() && !blankName(replacement))
                names[idx] = replacement;
        }
    }

    void storeBackdrop() {
        // The store screens keep Matt's portrait (SUPPLIES.PCC crop
        // DS:0xda8 = 200,0,48,109 at (0,52)) on the left; 155e clears only
        // the right-hand menu area x=75..319.
        renderer::clear(0);
        if (auto* img = assets.image("SUPPLIES")) {
            renderer::drawSprite(img, 200, 0, 48, 110, 0, 52, true);
        }
        renderer::fillRect(75, 0, SCR_W - 75, SCR_H, 0);
    }

    void storeNotice(const std::string& msg, int y) {
        storeBackdrop();
        renderer::pascalText(85, y, otWrapText(msg, 220), 15);
        waitSpacePrompt();
    }

    void storeIntro() {
        renderer::clear(0);
        ornamentFrame(20, 170);
        std::string intro1 = "Before leaving Independence you should buy equipment and supplies.  You have " +
            storeMoney(game.cashCents) + " in cash, but you don't have to spend it all now.";
        int ex = 0, ey = 0;
        renderer::pascalTextEx(30, 82, otWrapText(intro1, 260), 15, &ex, &ey);
        waitSpacePrompt();
        if (renderer::quit) return;
        clearInner(20, 170);
        renderer::pascalTextEx(24, 90, otWrapText("You can buy whatever you need at Matt's General Store.", 270), 15, &ex, &ey);
        waitSpacePrompt();
        if (renderer::quit) return;
        renderer::clear(0);
        if (auto* sup = assets.image("SUPPLIES"))
            renderer::drawSprite(sup, 200, 0, 48, 110, 0, 52, true);
        renderer::pascalText(36, 20,
            "Hello, I'm Matt.  So you're going\\to Oregon!  I can fix you up with\\what you need:", 15);
        renderer::pascalText(83, 80,
            "- a team of oxen to pull\\  your wagon\\\\- clothing for both\\  summer and winter", 15);
        waitSpacePrompt();
        if (renderer::quit) return;
        renderer::fillRect(75, 66, SCR_W - 75, 191 - 66 + 1, 0);
        renderer::pascalText(83, 64,
            "- plenty of food for the\\  trip\\\\- ammunition for your\\  rifles\\\\- spare parts for your\\  wagon", 15);
        waitSpacePrompt();
        if (renderer::quit) return;
        // 0xd080:0xe54/0xe69 clears the right/lower panel and top band
        // before entering the main store screen.
        renderer::fillRect(75, 47, SCR_W - 75, 191 - 47 + 1, 0);
        renderer::fillRect(0, 0, SCR_W, 48, 0);
    }

    void drawStoreItemBase(int billSoFarCents, const int* crop,
                           int cropX, int cropY) {
        renderer::clear(0);
        if (auto* sup = assets.image("SUPPLIES"))
            renderer::drawSprite(sup, 200, 0, 48, 110, 0, 52, true);
        renderer::fillRect(75, 0, SCR_W - 75, SCR_H, 0);
        if (crop) {
            if (auto* sup = assets.image("SUPPLIES"))
                renderer::drawSprite(sup, crop[0], crop[1], crop[2], crop[3], cropX, cropY, true);
        }
        renderer::pascalText(99, 6, "Matt's General Store\\Independence, Missouri\\", 15);
        renderer::fillRect(75, 0, SCR_W - 75, 3, 40);
        renderer::fillRect(75, 25, SCR_W - 75, 3, 40);
        renderer::text(85, 191, "Bill so far: " + storeMoney(billSoFarCents), 15);
    }

    int storeReadQuantity(int ex, int ey, const std::string& allowed, int maxLen) {
        std::string in = readMenuInput(ex, ey, allowed, false, maxLen, 1);
        if (renderer::quit || in.empty()) return -1;
        return std::atoi(in.c_str());
    }

    int storeMenu(int oxen, int food, int clothing, int bullets, int billCents,
                  const int catBills[5], const std::string& actionVerb) {
        // Exact 0xd080:0x1938 main store layout.
        storeBackdrop();
        renderer::fillRect(75, 0, SCR_W - 75, 3, 40);
        renderer::fillRect(75, 43, SCR_W - 75, 3, 40);
        renderer::fillRect(75, 98, SCR_W - 75, 3, 40);
        renderer::pascalText(99, 6, "Matt's General Store\\Independence, Missouri\\", 15);
        renderer::pascalText(175, 33, dateString() + "\\", 15);
        renderer::pascalText(85, 51,
            "1. Oxen\\2. Food\\3. Clothing\\4. Ammunition\\5. Spare parts", 15);
        for (int i = 0; i < 5; ++i)
            renderer::text(225, 51 + i * 9, storeMoney(catBills[i], true), 15);
        std::string labels = "      Total bill:" + std::string(3, '\\') + "Amount you have:";
        std::string amounts = storeMoney(billCents, true) + std::string(3, '\\') +
                              storeMoney(game.cashCents, true);
        renderer::pascalText(85, 105, labels, 15);
        renderer::pascalText(225, 105, amounts, 15);
        std::string prompt = std::string(1, '\\') + "Which item would you\\like to " +
                             actionVerb + std::string(2, '\\') +
                             "Press SPACE BAR to\\leave store";
        renderer::pascalText(93, 142, prompt, 15);
        (void)oxen; (void)food; (void)clothing; (void)bullets;
        renderer::present();
        int cursorX = (!actionVerb.empty() && actionVerb[0] == 'b') ? 197 : 221;
        std::string in = readMenuInput(cursorX, 160, "12345", true, 1, 1);
        if (renderer::quit || in.empty()) return 5;
        if (in[0] == ' ') return 5;
        return in[0] - '1';
    }

    void storeFinishMessage() {
        storeBackdrop();
        renderer::pascalText(85, 64,
            "Well then, you're ready\\to start.  Good luck!\\You have a long and\\difficult journey ahead\\of you.", 15);
        waitSpacePrompt();
    }

    void openStore(bool initial) {
        if (initial) {
            // 0xd080:0x1e78 resets the supply globals and pending bills
            // before entering the main store loop.
            game.oxen = game.food = game.clothing = game.bullets = 0;
            game.wheels = game.axles = game.tongues = 0;
        }
        struct Pending {
            int oxen = 0, food = 0, clothing = 0, bullets = 0;
            int wheels = 0, axles = 0, tongues = 0;
        };
        Pending p{game.oxen, game.food, game.clothing, game.bullets,
                  game.wheels, game.axles, game.tongues};
        const Pending start = p;
        auto catCost = [](const Pending& q, int item) -> int {
            switch (item) {
                case 0: return (q.oxen / 2) * 4000;
                case 1: return q.food * 20;
                case 2: return q.clothing * 1000;
                case 3: return (q.bullets / 20) * 200;
                case 4: return (q.wheels + q.axles + q.tongues) * 1000;
            }
            return 0;
        };
        auto deltaBill = [&]() {
            int total = 0;
            for (int i = 0; i < 5; ++i)
                total += std::max(0, catCost(p, i) - catCost(start, i));
            return total;
        };
        std::string actionVerb = "buy?";
        while (true) {
            int totalBill = deltaBill();
            int catBills[5];
            for (int i = 0; i < 5; ++i)
                catBills[i] = std::max(0, catCost(p, i) - catCost(start, i));
            int c = storeMenu(p.oxen, p.food, p.clothing, p.bullets, totalBill,
                              catBills, actionVerb);
            if (renderer::quit) return;
            if (c == 5) {
                // Checkout / validation flow from 0x1938:0x1bb9..0x1dfd.
                bool hadError = false;
                if (initial && catBills[0] == 0) {
                    renderer::fillRect(75, 130, SCR_W - 75, SCR_H - 130, 0);
                    renderer::pascalText(85, 130, "Don't forget, you'll need\\oxen to pull your wagon.", 15);
                    renderer::present();
                    waitSpacePrompt();
                    if (renderer::quit) return;
                    hadError = true;
                }
                if (totalBill > game.cashCents) {
                    actionVerb = "change?";
                    renderer::fillRect(75, 130, SCR_W - 75, SCR_H - 130, 0);
                    std::string msg = "Okay, that comes to a total\\of " +
                        storeMoney(totalBill) + ".  But I see that\\you only have " +
                        storeMoney(game.cashCents) + ".\\We'd better go over the\\list again.";
                    renderer::pascalText(85, 130, msg, 15);
                    renderer::present();
                    waitSpacePrompt();
                    if (renderer::quit) return;
                    hadError = true;
                }
                if (hadError) continue;
                game.oxen = p.oxen; game.food = p.food; game.clothing = p.clothing;
                game.bullets = p.bullets; game.wheels = p.wheels; game.axles = p.axles;
                game.tongues = p.tongues;
                game.cashCents -= std::max(0, totalBill);
                return;
            }
            int billSoFar = totalBill;
            if (c == 0) {
                // 0xd080:0xf5b oxen dialog.
                static const int crop[4] = {109, 0, 72, 50};
                while (true) {
                    drawStoreItemBase(billSoFar, crop, 163, 131);
                    int ex = 0, ey = 0;
                    renderer::pascalTextEx(85, 59,
                        "There are 2 oxen in a yoke;\\I recommend at least 3 yoke.\\I charge $40 a yoke.\\\\How many yoke do you\\want? ",
                        15, &ex, &ey);
                    renderer::present();
                    int yokes = storeReadQuantity(ex, ey, "123456789", 1);
                    if (yokes < 0) return;
                    p.oxen = yokes * 2;
                    break;
                }
            } else if (c == 1) {
                // 0xd080:0x1122 food dialog; values >2000 show the notice
                // screen and re-prompt without accepting the amount.
                static const int crop[4] = {0, 0, 54, 33};
                while (true) {
                    drawStoreItemBase(billSoFar, crop, 160, 148);
                    int ex = 0, ey = 0;
                    int y = renderer::pascalTextEx(85, 38,
                        "I recommend you take at\\least 200 pounds of food\\for each person in your\\family.  I see that you have\\5 people in all.  You'll need\\flour, sugar, bacon, and\\coffee.  My price is 20\\cents a pound.",
                        15, &ex, &ey);
                    renderer::pascalTextEx(85, y, "\\How many pounds of food do\\you want? ",
                                   15, &ex, &ey);
                    renderer::present();
                    int lbs = storeReadQuantity(ex, ey, "0123456789", 4);
                    if (lbs < 0) return;
                    if (lbs > 2000) {
                        renderer::fillRect(85, 38, SCR_W - 85, 137 - 38 + 1, 0);
                        renderer::pascalText(85, 59,
                            "Your wagon may only carry\\2000 pounds of food.", 15);
                        renderer::present();
                        waitSpacePrompt();
                        if (renderer::quit) return;
                        renderer::fillRect(85, 35, SCR_W - 85, 137 - 35 + 1, 0);
                        renderer::text(85, 191, "Bill so far: " + storeMoney(billSoFar), 15);
                        renderer::present();
                        continue;
                    }
                    p.food = lbs;
                    break;
                }
            } else if (c == 2) {
                // 0xd080:0x12f0 clothing dialog.
                static const int crop[4] = {0, 49, 61, 37};
                drawStoreItemBase(billSoFar, crop, 160, 145);
                int ex = 0, ey = 0;
                renderer::pascalTextEx(85, 41,
                    "You'll need warm clothing in\\the mountains.  I recommend\\taking at least 2 sets of\\clothes per person.  Each\\set is $10.00.\\\\How many sets of clothes do\\you want? ",
                    15, &ex, &ey);
                renderer::present();
                int sets = storeReadQuantity(ex, ey, "0123456789", 2);
                if (sets < 0) return;
                p.clothing = sets;
            } else if (c == 3) {
                // 0xd080:0x13e7 ammunition dialog.
                static const int crop[4] = {67, 51, 80, 42};
                drawStoreItemBase(billSoFar, crop, 160, 139);
                int ex = 0, ey = 0;
                renderer::pascalTextEx(85, 59,
                    "I sell ammunition in boxes\\of 20 bullets.  Each box\\costs $2.00.\\\\How many boxes do you\\want? ",
                    15, &ex, &ey);
                renderer::present();
                int boxes = storeReadQuantity(ex, ey, "0123456789", 2);
                if (boxes < 0) return;
                p.bullets = boxes * 20;
            } else if (c == 4) {
                // 0xd080:0x16ad/0x14be spare parts dialog. Price list is
                // printed with label and price columns; each part quantity
                // prompt appears at (85,112), and quantities >3 re-prompt.
                static const int crop[4] = {59, 0, 46, 45};
                drawStoreItemBase(billSoFar, crop, 160, 134);
                renderer::pascalText(85, 40,
                    "It's a good idea to have a\\few spare parts for your\\wagon.  Here are the prices:\\", 15);
                renderer::pascalText(85, 76, "  wagon wheel  ", 15);
                renderer::pascalText(85, 85, "  wagon axle\\  wagon tongue\\", 15);
                renderer::pascalText(205, 76, "- $10 each\\- $10 each\\- $10 each\\", 15);
                renderer::present();
                int* stock[3] = {&p.wheels, &p.axles, &p.tongues};
                const char* names[3] = {"wheels", "axles", "tongues"};
                for (int i = 0; i < 3; ++i) {
                    while (true) {
                        renderer::fillRect(85, 112, SCR_W - 85, 18, 0);
                        std::string prompt = std::string("How many wagon ") + names[i] + "? ";
                        int ex = 0, ey = 0;
                        renderer::pascalTextEx(85, 112, prompt, 15, &ex, &ey);
                        renderer::present();
                        int qty = storeReadQuantity(ex, ey, "0123456789", 1);
                        if (qty < 0) return;
                        if (qty > 3) {
                            renderer::fillRect(85, 112, SCR_W - 85, 18, 0);
                            renderer::pascalText(85, 112,
                                std::string("Your wagon may only carry 3\\wagon ") + names[i] + ".", 15);
                            renderer::present();
                            waitSpacePrompt();
                            if (renderer::quit) return;
                            renderer::text(85, 191, "Bill so far: " + storeMoney(billSoFar), 15);
                            renderer::fillRect(85, 112, SCR_W - 85, 18, 0);
                            renderer::present();
                            continue;
                        }
                        renderer::fillRect(85, 112, SCR_W - 85, 18, 0);
                        renderer::present();
                        *stock[i] = qty;
                        break;
                    }
                }
            }
        }
    }

    int occupationMenu() {
        // Exact port of 0xd080:0x1f2.
        const std::string mainStr =
            "Many kinds of people made the\\trip to Oregon.\\\\You may:\\\\"
            "  1. Be a banker from Boston\\  2. Be a carpenter from Ohio\\"
            "  3. Be a farmer from Illinois\\  4. ";
        const std::string diffStr =
            "Find out the differences\\between these choices\\";
        while (true) {
            renderer::clear(0);
            ornamentFrame(0, 170);
            int ex = 0, ey = 0;
            int storedY = renderer::pascalTextEx(36, 37, mainStr, 15, &ex, &ey);
            int ex2 = 0, ey2 = 0;
            storedY = renderer::pascalTextEx(ex, ey, diffStr, 15, &ex2, &ey2);
            promptAt(36, storedY);
            renderer::present();
            std::string in = readMenuInput(204, storedY, "1234");
            if (renderer::quit || in.empty()) return -1;
            {
                int c = in[0] - '0';
                if (c < 4) return c - 1;
                int x = 36, y = 34;
                int e1x, e1y;
                y = renderer::pascalTextEx(x, y,
                    "Traveling to Oregon isn't easy!\\But if you're a banker, you'll\\"
                    "have more money for supplies\\and services than a carpenter\\"
                    "or a farmer.\\", 15, &e1x, &e1y);
                renderer::pascalText(x, y,
                    "However, the harder you have\\to try, the more points you\\"
                    "deserve!  Therefore, the\\farmer earns the greatest\\"
                    "number of points and the\\banker earns the least.", 15);
                renderer::present();
                waitSpacePrompt();
                if (renderer::quit) return -1;
            }
        }
    }

    int monthMenu() {
        // Exact port of 0xd080:0xa4f (plus 0xd080:0xaee advice screen).
        const std::string monthStr =
            "It is 1848.  Your jumping off\\place for Oregon is Independence,\\"
            "Missouri.  You must decide which\\month to leave Independence.\\\\";
        const std::string listStr =
            "   1. March\\   2. April\\   3. May\\   4. June\\   5. July\\"
            "   6. Ask for advice\\\\\\";
        const std::string adviceHead =
            "You attend a public meeting held\\for \"folks with the California - \\Oregon fever.\"  You're told:\\";
        const std::string adviceBody =
            "If you leave too early, there\\won't be any grass for your\\oxen to eat.  If you leave too\\"
            "late, you may not get to Oregon\\before winter comes.  If you\\leave at just the right time,\\"
            "there will be green grass and\\the weather will still be cool.";
        while (true) {
            renderer::clear(0);
            ornamentFrame(0, 181);
            int ex = 0, ey = 0;
            int y = renderer::pascalTextEx(36, 34, monthStr, 15, &ex, &ey);
            int ex2 = 0, ey2 = 0;
            y = renderer::pascalTextEx(36, y, listStr + "What is your choice? ", 15, &ex2, &ey2);
            renderer::present();
            std::string in = readMenuInput(204, ey2, "123456");
            if (renderer::quit || in.empty()) return -1;
            {
                int c = in[0] - '0';
                if (c < 6) return c;
                renderer::clear(0);
                ornamentFrame(0, 170);
                int e1x, e1y;
                int ay = renderer::pascalTextEx(36, 37, adviceHead, 15, &e1x, &e1y);
                renderer::pascalTextEx(36, ay, adviceBody, 15, &e1x, &e1y);
                renderer::present();
                waitSpacePrompt();
                if (renderer::quit) return -1;
            }
        }
    }

    bool loadGame() {
        // 0xd080:0x214c..0x21fc: if slot 2 (index 1) is occupied show the
        // saved-game chooser, otherwise load slot 0 directly; restore the
        // DS:0x1588..0x1616 snapshot and compact/remove the used slot.
        auto recs = savefmt::readGameRecords("GAMES.REC");
        int idx = 0;
        if (recs[1][0] > 0) {
            idx = savedGamesSelect(recs, "");
            if (renderer::quit) return false;
        }
        if (idx < 0 || idx >= savefmt::kGameSlots) return false;
        if (!game.decodeSaveRecord(recs[idx].data())) return false;
        recs = savefmt::readGameRecords("GAMES.REC");
        if (idx < savefmt::kGameSlots - 1) {
            for (int i = idx; i < savefmt::kGameSlots - 1; ++i)
                recs[i] = recs[i + 1];
        }
        recs[savefmt::kGameSlots - 1].fill(0);
        savefmt::writeGameRecords(recs, "GAMES.REC");
        return true;
    }

    bool loadOrCreateGame() {
        // 0xd080:0x20ee: continue a saved game or start a new game.
        auto recs = savefmt::readGameRecords("GAMES.REC");
        if (recs[0][0] > 0) {
            renderer::clear(0);
            if (auto* banner = assets.image("BANNER"))
                renderer::drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
            ornamentFrame(30, 165);
            int ex = 0, ey = 0;
            renderer::pascalTextEx(16, 95, "Would you like to continue\\a saved game? ", 15, &ex, &ey);
            renderer::present();
            char ans = readYesNo(ex, ey);
            if (!ans) return false;
            if (ans == 'Y') {
                if (loadGame()) return true;
                if (renderer::quit) return false;
            }
            if (ans == 'N') newGameSetup();
        } else {
            newGameSetup();
        }
        return !renderer::quit;
    }

    void newGameSetup() {
        game.newGame();
        // Occupation (exact 0xd080:0x1f2 screen)
        int occ = occupationMenu();
        if (occ < 0 || renderer::quit) return;
        game.setOccupation((Occupation)occ);
        // Names (0xd080:0x4d0 FAMILY.PCC screens)
        std::string leader;
        do {
            leader = inputOnFamily(
                "What is the first name of the\\wagon leader? ",
                34, 119, 146, 128, 10, "");
            if (renderer::quit) return;
            if (blankName(leader)) leader.clear();
        } while (leader.empty());
        std::string others = inputOtherNames(leader);
        if (renderer::quit) return;
        if (others.empty()) others = "Anna, Mary, Joey, Beth";
        std::vector<std::string> names;
        names.push_back(leader);
        if (others.empty()) {
            names.push_back("Anna"); names.push_back("Mary"); names.push_back("Joey"); names.push_back("Beth");
        } else {
            std::stringstream ss(others);
            std::string tok;
            while (std::getline(ss, tok, ',') && names.size() < 5) {
                size_t a = tok.find_first_not_of(" \t");
                if (a != std::string::npos) tok = tok.substr(a);
                if (!tok.empty()) names.push_back(tok);
            }
            while (names.size() < 5) names.push_back("Traveler" + std::to_string(names.size()));
        }
        if (renderer::quit) return;
        if (!nameConfirmation(names)) { if (renderer::quit) return; }
        game.initParty(names);
        // Month (exact 0xd080:0xa4f screen)
        int monthSel = monthMenu();
        if (monthSel < 0 || renderer::quit) return;
        game.month = monthSel + 1; // 0-based Game month (March == 2)
        storeIntro();
        if (renderer::quit) return;
        openStore(true);
        if (renderer::quit) return;
        storeFinishMessage();
        if (renderer::quit) return;
        game.currentLandmark = 0;
        game.nextLandmark = kLandmarks[0].next;
        game.distanceRemaining = kLandmarks[0].distance;
        game.totalMiles = 0;
        game.milesTraveled = 0;
        game.arrivedAtLandmark = false;
        // Arrival/zone setup at the jumping-off point (0x320:0x4d4): the
        // displayed weather is derived from the departure month and zone via
        // the original DS:0xb2f table ((value-40)/20, truncated), and
        // Independence is a people/store landmark (DS:0x1729=1).
        static const uint8_t kWeatherTemps[5][24] = {
            {0,59,43,63,44,73,56,86,63,95,78,105,78,110,69,108,70,100,72,89,60,75,49,64},
            {45,53,35,58,35,66,40,79,51,89,60,99,63,105,57,103,52,93,46,81,40,67,35,57},
            {35,53,35,57,35,62,39,72,46,82,51,92,43,101,40,99,36,88,39,77,39,63,37,56},
            {35,49,35,54,37,62,42,73,53,82,55,91,43,99,38,97,35,87,41,76,44,61,38,51},
            {36,60,45,66,43,72,43,80,42,88,42,95,39,104,33,102,33,93,36,82,40,70,43,62}
        };
        int baseWeather = monthSel + 2; // DS:0x15c1 (March -> 3)
        int temp = kWeatherTemps[0][baseWeather * 2 - 1];
        game.weather = (temp - 40) / 20;
        if (game.weather < 0) game.weather = 0;
        if (game.weather > 9) game.weather = 9;
        game.weatherZone = 0;
        game.weather172a = 0;
        game.weather172e = game.weather;
        game.weather1730 = game.weather;
        game.weather1732 = 0;
        game.weather172b = 0;
        game.weatherAdjustA = Real48::zero();
        game.weatherAdjustB = Real48::zero();
        // 0xd080:0x1f7c new-game Real48 weather-state initialization.
        Real48 wB = Real48::zero();
        if (baseWeather < 4) {
            Real48 r = game.rngReal();
            Real48 c12; c12.b[0]=0x84; c12.b[1]=0; c12.b[2]=0; c12.b[3]=0; c12.b[4]=0; c12.b[5]=0x40;
            wB = Real48::mul(r, c12);
        }
        Real48 wA = Real48::add(Real48::fromInt(7 - baseWeather), game.rngReal());
        real48ToBytes(wA, game.rawWeatherA);
        real48ToBytes(wB, game.rawWeatherB);
        game.atFort = true;
        landmarkTalk = true;
    }

    void startNewTravel() {
        game.gameOver = false;
        game.reachedOregon = false;
        if (!loadOrCreateGame() || renderer::quit) return;
        travelLoop(true);
    }

    int occupationInt() { return (int)game.occupation; }


#endif // OT_CORE_ONLY
