#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <deque>
#include <functional>
#include "game.h"
#include "game_data.h"
#include "uhunt.h"
#include "uarrival.h"
#include "real48.h"
#include "save_format.h"
#include "helpers.h"
#include "re_graphics.h"
#include "uarrival.h"
#include <fstream>

int main(int argc, char** argv) {
    if (argc >= 2 && std::strcmp(argv[1], "unit") == 0) {
        int fails = 0;
        auto check = [&](const char* name, bool ok) {
            if (!ok) { std::printf("FAIL %s\n", name); ++fails; }
        };
        check("money_format", otFormatMoneyCents(0) == "$0.00" &&
              otFormatMoneyCents(5) == "$0.05" &&
              otFormatMoneyCents(40) == "$0.40" &&
              otFormatMoneyCents(4000) == "$40.00" &&
              otFormatMoneyCents(160000) == "$1600.00" &&
              otFormatMoneyCents(123456) == "$1234.56");
        check("money_pad", otFormatMoneyCents(0, true) == "   $0.00" &&
              otFormatMoneyCents(5000, true) == "  $50.00" &&
              otFormatMoneyCents(10500, true) == " $105.00" &&
              otFormatMoneyCents(160000, true) == "$1600.00");
        {
            using namespace fortstore;
            check("fort_mult", multiplierPercent(2) == 100 && multiplierPercent(3) == 125 &&
                  multiplierPercent(4) == 125 && multiplierPercent(5) == 150 &&
                  multiplierPercent(7) == 150 && multiplierPercent(8) == 175 &&
                  multiplierPercent(10) == 175 && multiplierPercent(11) == 200 &&
                  multiplierPercent(12) == 200 && multiplierPercent(13) == 225 &&
                  multiplierPercent(14) == 250 && multiplierPercent(15) == 250 &&
                  multiplierPercent(17) == 250);
            check("fort_prices", priceCents(Oxen, 3) == 2500 &&
                  priceCents(Clothing, 5) == 1500 && priceCents(Ammunition, 11) == 400 &&
                  priceCents(Wheels, 8) == 1750 && priceCents(Food, 15) == 50 &&
                  priceCents(Oxen, 3) == 2500 && priceCents(Food, 3) == 25);
            check("fort_price_text", priceText(Oxen, 3) == "25.00 per ox" &&
                  priceText(Clothing, 5) == "15.00 per set" &&
                  priceText(Ammunition, 3) == " 2.50 per box" &&
                  priceText(Wheels, 8) == "17.50 per wheel" &&
                  priceText(Food, 3) == " 0.25 per pound" &&
                  priceText(Oxen, 15) == "50.00 per ox");
            check("fort_prompts", quantityPrompt(Oxen) == "How many oxen? " &&
                  quantityPrompt(Clothing) == "How many sets? " &&
                  quantityPrompt(Ammunition) == "How many boxes? " &&
                  quantityPrompt(Wheels) == "How many wheels? " &&
                  quantityPrompt(Axles) == "How many axles? " &&
                  quantityPrompt(Tongues) == "How many tongues? " &&
                  quantityPrompt(Food) == "How many pounds? ");
            Inventory inv;
            inv.oxen = 18; inv.food = 1990; inv.wheels = 2;
            check("fort_validate_cash",
                  validate(Oxen, 1, Inventory{}, 2400, 3, false) == "You cannot afford that." &&
                  validate(Oxen, 1, Inventory{}, 2400, 3, true) == "You cannot afford that many." &&
                  validate(Oxen, 1, Inventory{}, 2500, 3, false).empty());
            check("fort_validate_caps",
                  validate(Oxen, 3, inv, 100000, 3, true) == "You may only take 20 oxen." &&
                  validate(Oxen, 2, inv, 100000, 3, true).empty() &&
                  validate(Food, 11, inv, 100000, 3, true) ==
                      "Your wagon may only carry 2000 pounds of food." &&
                  validate(Food, 10, inv, 100000, 3, true).empty() &&
                  validate(Wheels, 2, inv, 100000, 3, true) ==
                      "Your wagon may only carry 3 wagon wheels." &&
                  validate(Wheels, 1, inv, 100000, 3, true).empty());
            Inventory bought;
            int cash = 100000;
            applyPurchase(Ammunition, 2, bought, cash, 3);
            check("fort_buy_ammo", bought.bullets == 40 && cash == 99500);
            applyPurchase(Oxen, 3, bought, cash, 3);
            applyPurchase(Food, 100, bought, cash, 3);
            check("fort_buy_other", bought.oxen == 3 && bought.food == 100 &&
                  cash == 100000 - 500 - 7500 - 2500);
        }
        check("min", ot_min(3, 5) == 3 && ot_min(5, 3) == 3 && ot_min(2, 2) == 2);
        check("max", ot_max(3, 5) == 5 && ot_max(5, 3) == 5 && ot_max(2, 2) == 2);
        Rect a{0, 5, 10, 3}, b{2, 8, 10, 5};
        check("rect", ot_rects_intersect(a, b));
        Game g;
        g.setSeed(123);
        g.setOccupation(Occupation::Carpenter);
        check("cash", g.cashCents == 80000);
        g.initParty({"A","B","C","D","E"});
        g.oxen = 6; g.food = 500; g.clothing = 4; g.bullets = 100; g.wheels = 1; g.cashCents = 30000;
        check("score", g.computeScore() > 0);
        g.month = 11; g.day = 31; g.year = 1848;
        g.advanceDate(1);
        check("date", g.month == 0 && g.day == 1 && g.year == 1849);
        AssetStore assets;
        check("assets", assets.load() && assets.image("TRAVELOX") && assets.image("P0") && assets.defaultHighScores().size() == 10);
        check("pcl_all", assets.image("FAMILY") && assets.image("HUNTER") && assets.image("EVENTS") &&
                         assets.image("FLOAT") && assets.image("SCENERY") && assets.image("MAP") &&
                         assets.image("P1") && assets.image("P7") && assets.image("P17"));
        check("records", assets.dialogues().size() == 51 && assets.tombstones().size() == 2);
        check("mecc_logo", assets.logo().size() == 320u * 200u && assets.palette().rgb[15][0] == 255);
        check("font", assets.font().valid && assets.font().glyphRow('A', 0) == 0x38 && assets.font().charWidth('A') == 8);
        check("ratings", g.ratingForScore(2999) == "Greenhorn" && g.ratingForScore(3000) == "Adventurer" &&
                        g.ratingForScore(5999) == "Adventurer" && g.ratingForScore(6000) == "Trail guide" &&
                        g.ratingForScore(30000) == "Trail guide" && g.ratingForScore(30001).empty());
        check("weather", Game::weatherName(0) == "very cold" && Game::weatherName(5) == "very hot" &&
                         Game::weatherName(9) == "very snowy");
        {
            Game dg;
            dg.setSeed(123);
            dg.initParty({"A", "B", "C", "D", "E"});
            int before = dg.aliveCount();
            dg.killPerson(2, "died");
            check("party_death_notice", dg.aliveCount() == before - 1 && !dg.gameOver &&
                  !dg.pendingMessages.empty() && dg.pendingMessages.back() == "C has died.");
        }
        {
            Game hg; hg.food = 0;
            std::string m = hg.addFoodFromHunt(150);
            check("hunt_carry", hg.food == 100 && m.find("only able to carry 100") != std::string::npos);
            hg.food = 1950;
            m = hg.addFoodFromHunt(75);
            check("hunt_room", hg.food == 2000 && m.find("only hold another 50") != std::string::npos);
            hg.food = 2000;
            m = hg.addFoodFromHunt(40);
            check("hunt_full", hg.food == 2000 && m.find("wagon is full") != std::string::npos);
            hg.food = 0;
            check("hunt_zero", hg.addFoodFromHunt(0) == "You were unable to shoot any food.");
        }
        {
            // Hunting reconstruction tables and step rules.
            check("hunt_meat_rule", hunting::finalHuntMeat(0) == 0 && hunting::finalHuntMeat(2) == 2 &&
                  hunting::finalHuntMeat(3) == 1 && hunting::finalHuntMeat(100) == 50 &&
                  hunting::finalHuntMeat(1999) == 999);
            check("hunt_terrain_map", hunting::terrainForLandmark(0) == 0 &&
                  hunting::terrainForLandmark(3) == 1 && hunting::terrainForLandmark(7) == 2 &&
                  hunting::terrainForLandmark(12) == 3 && hunting::terrainForLandmark(17) == 4);
            check("hunt_overlap_edges", hunting::huntOverlap(0, 0, 10, 10, 10, 10, 5, 5) &&
                  !hunting::huntOverlap(0, 0, 10, 10, 11, 0, 5, 5));
            hunting::HuntRect hr;
            check("hunt_tables", hunting::hunterFrameRect(-12, hr) && hr.x == 8 && hr.y == 11 &&
                  hunting::animalFrameRect(24, hr) && hr.x == 156 && hr.w == 28 &&
                  hunting::terrainObjectRect(14, hr) && hr.x == 236 && hr.h == 14);
            int dx = 0, dy = 0;
            hunting::angleVelocity(2, dx, dy);
            check("hunt_vel", dx == 4 && dy == 0);
            hunting::muzzleOffset(0, dx, dy);
            check("hunt_muzzle", dx == 5 && dy == 26);
            int db=0, dr=0, mb=0, mr=0;
            check("hunt_spawn_table", hunting::spawnInfo(2, db, dr, mb, mr) &&
                  db == 10 && dr == 4 && mb == 1700 && mr == 300);

            int bullets = 10;
            Game simGame;
            simGame.setSeed(12345);
            hunting::Simulation sim;
            sim.start([&](int n) { return simGame.rngInt(n); }, 5, &bullets);
            auto ops = sim.takeOps();
            int terrainDraws = 0, hunterDraws = 0, clears = 0;
            for (auto& op : ops) {
                if (op.type == hunting::RenderOp::DrawTerrain) ++terrainDraws;
                if (op.type == hunting::RenderOp::DrawHunter) ++hunterDraws;
                if (op.type == hunting::RenderOp::ClearScreen) ++clears;
            }
            check("hunt_init_ops", clears == 1 && terrainDraws >= 5 && terrainDraws <= 8 &&
                  hunterDraws == 1 && sim.entity(0).state == 1);
            bool sceneryOk = true;
            for (int i = 3; i < 3 + terrainDraws; ++i) {
                if (sim.entity(i).state != 2 || sim.entity(i).x < 0 || sim.entity(i).y < 0 ||
                    sim.entity(i).x + sim.entity(i).w > 319 ||
                    sim.entity(i).y + sim.entity(i).h > 199) sceneryOk = false;
            }
            check("hunt_init_scenery", sceneryOk);
            int a = sim.angle();
            check("hunt_init_angle", a >= -4 && a <= 3 && sim.hunterFrameBase() == a * 3);

            // Fire with SPACE; key poll happens every 5 frames.
            bullets = 10;
            int frameOps = 0;
            for (int i = 0; i < 5; ++i) sim.frameStep();
            sim.queueKey(0x20);
            for (int i = 0; i < 5; ++i) { sim.frameStep(); auto o = sim.takeOps(); frameOps += (int)o.size(); }
            int mx = 0, my = 0;
            hunting::muzzleOffset(a, mx, my);
            check("hunt_fire", bullets == 9 && sim.bulletActive() &&
                  sim.bulletX() == sim.entity(0).x + mx &&
                  sim.bulletY() == sim.entity(0).y + my && frameOps > 0);

            // Simulate long enough to spawn at least one moving animal.
            bool sawAnimal = false;
            for (int i = 0; i < 3000 && !sawAnimal; ++i) {
                sim.frameStep();
                auto o = sim.takeOps();
                for (auto& op : o) if (op.type == hunting::RenderOp::DrawAnimal) sawAnimal = true;
                if (sim.target(1).entity == 1 && sim.entity(1).state == 3) sawAnimal = true;
                if (sim.target(2).entity == 2 && sim.entity(2).state == 3) sawAnimal = true;
                if (i % 7 == 6) sim.addTimerTicks(1);
            }
            check("hunt_spawn", sawAnimal);
            check("hunt_time", !sim.timeUp() || sim.elapsedTicks() >= 565);
        }
        {
            // Raft reconstruction tables, scene setup, movement/steering, and
            // obstacle spawn/update/removal.
            using namespace raft;
            auto noSpawn = [](int n) { return n > 0 ? n - 1 : 0; };
            Game rg;
            rg.initParty({"A","B","C","D","E"});
            rg.soundOn = false;
            Simulation sim;
            sim.start(rg, noSpawn);
            check("raft_objs_init",
                  sim.object(0).x == 190 && sim.object(0).yb == 115 &&
                  sim.object(0).xr == 225 && sim.object(0).yt == 89 &&
                  sim.object(0).frame == 0 &&
                  sim.object(7).frame == 12 && sim.object(7).x == 146 &&
                  sim.object(7).yb == 199 && sim.object(7).xr == 171 &&
                  sim.object(7).yt == 177 &&
                  sim.object(8).frame == 13 && sim.object(8).x == 162 &&
                  sim.object(8).yb == 199 && sim.object(8).xr == 195 &&
                  sim.object(8).yt == 168);
            auto initOps = sim.takeOps();
            bool foundBg = false;
            int initSprites = 0;
            bool firstSpriteOk = false;
            for (auto& op : initOps) {
                if (op.type == Op::FillRect && op.x1 == 0 && op.y1 == 0 &&
                    op.x2 == 319 && op.y2 == 199 && op.color == 133) foundBg = true;
                if (op.type == Op::Sprite) {
                    if (initSprites == 0 && op.sw == 21 && op.sh == 2 &&
                        op.dx == 196 && op.dy == 111) firstSpriteOk = true;
                    ++initSprites;
                }
            }
            check("raft_init_ops", foundBg && initSprites == 10 && firstSpriteOk);

            // Right keys clamp requested steer at +1 and reset the transition
            // timer; the first odd timer frame moves by one step (+2x, +1y).
            // target -1 -> 0 equals current 0, so timer is not reset.
            sim.queueKey(0xcd);
            sim.frameStep();
            check("raft_steer_right1", sim.targetSteer() == 0 &&
                  sim.steeringTimer() == -11 && sim.currentSteer() == 0);
            sim.queueKey(0xcd);
            sim.frameStep();
            check("raft_steer_right2", sim.targetSteer() == 1 &&
                  sim.steeringTimer() == 1);
            sim.takeOps();
            sim.frameStep(); // steeringTimer=1 odd -> movement delta=+1
            check("raft_move_right", sim.object(0).x == 192 &&
                  sim.object(0).yb == 116 && sim.object(0).xr == 227 &&
                  sim.object(0).yt == 90);
            sim.takeOps();
            // Next frame timer=2 (even, <=6) does not move.
            sim.frameStep();
            check("raft_wait_even", sim.object(0).x == 192 && sim.object(0).yb == 116);

            // Obstacle spawn: RNG sequence 0 for 4% gate, frame 0 -> 10,
            // type 0 (left bank), y random 0 -> bottom 115; it immediately
            // advances (+2x, -1y) on the spawn frame.
            bool spawnAllowed = true;
            Game og;
            og.initParty({"A"});
            Simulation osim;
            osim.start(og, [](int) { return 0; },
                       [&]() { return Real48::fromInt(spawnAllowed ? 0 : 1); });
            osim.takeOps();
            osim.frameStep();
            const Obj& obst = osim.object(5);
            check("raft_spawn", obst.frame == 10 && obst.x == 2 && obst.xr == 22 &&
                  obst.yb == 114 && obst.yt == 95);
            bool sawObstacle = false;
            for (auto& op : osim.takeOps())
                if (op.type == Op::Sprite && op.sw == 20 && op.sh == 10 && op.dx == 2 && op.dy == 105)
                    sawObstacle = true;
            check("raft_spawn_sprite", sawObstacle);
            // Disable further spawns; obstacle advances and eventually leaves
            // through the top edge, zeroing its fields and filling bg.
            spawnAllowed = false;
            bool removed = false;
            for (int i = 0; i < 120 && !removed; ++i) {
                osim.frameStep();
                auto ops = osim.takeOps();
                if (osim.object(5).xr == 0 && osim.object(5).x == 0 &&
                    osim.object(5).yb == 0 && osim.object(5).yt == 0) {
                    for (auto& op : ops)
                        if (op.type == Op::FillRect && op.color == 133) removed = true;
                }
            }
            check("raft_obstacle_remove", removed);

            // Sign activation every 600 frames and reset width 0x17 after it
            // scrolls past x=317 (0x32fa reset, unlike initial 0x19).
            Game sg;
            sg.initParty({"A","B","C","D","E"});
            sg.soundOn = false;
            Simulation ssim;
            ssim.start(sg, noSpawn);
            ssim.takeOps();
            for (int i = 0; i < 599; ++i) {
                ssim.frameStep();
                if (i % 50 == 49) ssim.takeOps();
            }
            check("raft_sign_before600", ssim.object(7).active == 0 &&
                  ssim.object(7).x == 146);
            ssim.frameStep(); // pre-increment f4 == 600 sets active
            check("raft_sign_active600", ssim.object(7).active == 1);
            ssim.takeOps();
            bool resetSeen = false;
            for (int i = 0; i < 90; ++i) {
                ssim.frameStep();
                auto ops = ssim.takeOps();
                if (ssim.object(7).active == 0 && ssim.object(7).x == 146 &&
                    ssim.object(7).xr == 169 && ssim.object(7).yt == 177) {
                    for (auto& op : ops)
                        if (op.type == Op::FillRect && op.color == 199 && op.x2 == 319)
                            resetSeen = true;
                    break;
                }
            }
            check("raft_sign_reset", resetSeen);

            // Damage: 0x2f03 rock probabilities (0.6/0.6/0.7) using the
            // original Real48 random draws and resource mutation/messages.
            {
                Game dg;
                dg.initParty({"A","B","C","D","E"});
                dg.oxen = 10; dg.clothing = 4; dg.bullets = 50;
                dg.wheels = 2; dg.axles = 2; dg.tongues = 2; dg.food = 100;
                dg.soundOn = false;
                std::deque<double> rq = {
                    0.5, 0.7, 0.5, 0.7,                           // E, D, C, B
                    0.1, 0.1, 0.1, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, 0.7, // oxen: 3 lost
                    0.1, 0.8, 0.1, 0.8, 0.8, 0.1                 // supplies
                };
                std::deque<int> iq = {2, 1, 0}; // clothing 3, wheels 2, food 1
                Simulation dsim2;
                dsim2.start(dg,
                    [&](int n) {
                        if (iq.empty()) return n > 0 ? n - 1 : 0;
                        int v = iq.front(); iq.pop_front(); return v;
                    },
                    [&]() -> Real48 {
                        if (rq.empty()) return Real48::fromInt(1);
                        double v = rq.front(); rq.pop_front();
                        return Real48::fromDouble(v);
                    });
                dsim2.takeOps();
                Damage d = dsim2.debugDamage(2);
                check("raft_rock_state",
                      dg.oxen == 7 && dg.clothing == 1 && dg.bullets == 50 &&
                      dg.wheels == 0 && dg.axles == 2 && dg.tongues == 2 &&
                      dg.food == 99 &&
                      dg.party[1].alive && dg.party[2].alive &&
                      dg.party[2].name == "D" && !dg.party[3].alive &&
                      !dg.party[4].alive && dg.aliveCount() == 3);
                check("raft_rock_message",
                      d.mainText == "The raft has hit a rock.  You have lost:\\" &&
                      d.lossList ==
                        "E (drowned)\\C (drowned)\\3 oxen\\3 sets of clothing\\2 wagon wheels\\1 pound of food\\" &&
                      !d.allDead && !d.destroyed && dsim2.lostCount() == 6);
                auto dops = dsim2.takeOps();
                check("raft_rock_delay", dops.size() == 1 &&
                      dops[0].type == Op::Delay && dops[0].ms == 500);
            }
            {
                // Shore thresholds 0.15 / 0.30 / 0.5 and singular labels.
                Game dg;
                dg.initParty({"A","B"});
                dg.oxen = 2; dg.clothing = 1;
                dg.soundOn = false;
                std::deque<double> rq = {0.1, 0.1, 0.7, 0.1};
                std::deque<int> iq = {0};
                Simulation dsim;
                dsim.start(dg,
                    [&](int n) {
                        if (iq.empty()) return n > 0 ? n - 1 : 0;
                        int v = iq.front(); iq.pop_front(); return v;
                    },
                    [&]() -> Real48 {
                        if (rq.empty()) return Real48::fromInt(1);
                        double v = rq.front(); rq.pop_front();
                        return Real48::fromDouble(v);
                    });
                dsim.takeOps();
                Damage d = dsim.debugDamage(9);
                check("raft_shore_state",
                      dg.oxen == 1 && dg.clothing == 0 &&
                      !dg.party[1].alive && dg.aliveCount() == 1);
                check("raft_shore_message",
                      d.mainText == "The raft has hit the shore.  You have lost:\\" &&
                      d.lossList == "B (drowned)\\1 ox\\1 set of clothing\\" &&
                      !d.allDead);
            }
            {
                // Missed landing 0.5 supplies threshold, and its forced empty
                // loss list when nothing is lost.
                Game dg;
                dg.initParty({"A","B"});
                dg.bullets = 10;
                dg.soundOn = false;
                std::deque<double> rq = {0.1};
                std::deque<int> iq = {9};
                Simulation dsim;
                dsim.start(dg,
                    [&](int n) {
                        if (iq.empty()) return n > 0 ? n - 1 : 0;
                        int v = iq.front(); iq.pop_front(); return v;
                    },
                    [&]() -> Real48 {
                        if (rq.empty()) return Real48::fromInt(1);
                        double v = rq.front(); rq.pop_front();
                        return Real48::fromDouble(v);
                    });
                dsim.takeOps();
                Damage d = dsim.debugDamage(8);
                check("raft_landing_loss",
                      dg.bullets == 0 &&
                      d.mainText == "The raft has missed the landing.  You have lost:\\" &&
                      d.lossList == "10 bullets\\");
                Game dg2;
                dg2.initParty({"A","B"});
                dg2.soundOn = false;
                Simulation dsim2;
                dsim2.start(dg2, noSpawn);
                dsim2.takeOps();
                Damage d2 = dsim2.debugDamage(8);
                check("raft_landing_empty",
                      d2.mainText == "The raft has missed the landing.  You have lost:\\" &&
                      d2.lossList == "\\" && d2.lossLines.size() == 1 &&
                      d2.lossLines[0].empty());
                // No crash delay for missed landing.
                check("raft_landing_no_delay", dsim2.takeOps().empty());
            }
            {
                // Destroyed raft (>9 losses) overrides loss list, kills all.
                Game dg;
                dg.initParty({"A","B","C","D","E"});
                dg.oxen = 5; dg.clothing = 2; dg.bullets = 2; dg.wheels = 2;
                dg.axles = 2; dg.tongues = 2; dg.food = 5;
                dg.soundOn = false;
                Simulation dsim;
                dsim.start(dg, [](int) { return 0; },
                           []() { return Real48::fromInt(0); });
                dsim.takeOps();
                Damage d = dsim.debugDamage(2);
                check("raft_destroyed",
                      d.destroyed && d.allDead && dg.aliveCount() == 0 &&
                      dg.gameOver && !dg.won &&
                      d.mainText == "The raft has hit a rock.  The raft is destroyed; everything has been lost." &&
                      d.lossList == "\\" && d.lossLines.empty() &&
                      dsim.finished() && dsim.allDead());
            }
            {
                // Drowning the lone leader sets all-dead via 0x2fcb(0).
                Game dg;
                dg.initParty({"A"});
                dg.soundOn = false;
                Simulation dsim;
                dsim.start(dg, [](int) { return 0; },
                           []() { return Real48::fromDouble(0.1); });
                dsim.takeOps();
                Damage d = dsim.debugDamage(9);
                check("raft_leader_drown",
                      d.allDead && dg.aliveCount() == 0 && dg.gameOver &&
                      d.lossList == "A (drowned)\\" && d.mainText.find("You have lost") != std::string::npos);
            }
            {
                // Checkpoints: 2000 activates trail, 2015 opens landing window,
                // 2100 misses landing; steering down inside the window lands.
                Game lg;
                lg.initParty({"A","B","C","D","E"});
                lg.soundOn = false;
                Simulation lsim;
                lsim.start(lg, noSpawn);
                lsim.takeOps();
                bool landedOk = false;
                for (int i = 0; i < 2400 && !lsim.finished(); ++i) {
                    if (lsim.frameNumber() >= 2016 && lsim.object(0).yb <= 130 &&
                        lsim.targetSteer() < 1) {
                        lsim.queueKey(0xcd);
                    }
                    lsim.frameStep();
                    auto ops = lsim.takeOps();
                    (void)ops;
                    if (lsim.landed()) { landedOk = true; break; }
                }
                check("raft_landing_success", landedOk && lsim.landed() &&
                      lsim.finished() && !lsim.allDead() &&
                      lg.aliveCount() == 5);
                check("raft_land_time", lsim.frameNumber() >= 2015 &&
                      lsim.frameNumber() <= 2200);
            }
        }
        {
            // Real48 representation / arithmetic checks.
            Real48 r = Real48::fromDouble(1600.0);
            check("real48_1600", r.b[0] == 0x8b && r.b[5] == 0x48 && r.toDouble() == 1600.0);
            check("real48_frac", Real48::fromInt(-3).toIntTrunc() == -3 &&
                  Real48::fromInt(-3).toIntRound() == -3);
            Real48 half = Real48::fromDouble(0.5);
            check("real48_half", half.b[0] == 0x80 && half.b[5] == 0);
            Real48 sum = Real48::add(Real48::fromInt(2), Real48::fromInt(3));
            Real48 prod = Real48::mul(Real48::fromInt(6), Real48::fromInt(7));
            Real48 quot = Real48::div(Real48::fromInt(9), Real48::fromInt(2));
            check("real48_ops", sum.toIntTrunc() == 5 && prod.toIntTrunc() == 42 &&
                  quot.toDouble() == 4.5 && Real48::compare(sum, sum) == 0);
            // DS:0x1588..0x1616 143-byte GAMES.REC snapshot layout.
            Game sg;
            sg.initParty({"Alice", "Bob", "Cara", "Dan", "Eve"});
            sg.occupation = Occupation::Farmer;
            sg.month = 2; sg.day = 14; sg.year = 1848;
            sg.oxen = 8; sg.food = 321; sg.clothing = 3; sg.bullets = 42;
            sg.wheels = 1; sg.axles = 2; sg.tongues = 0; sg.cashCents = 12350;
            sg.pace = 1; sg.rations = 2; sg.currentLandmark = 5;
            sg.nextLandmark = 6; sg.distanceRemaining = 77;
            sg.totalMiles = 1234; sg.milesTraveled = 55;
            sg.soundOn = false;
            for (int i = 0; i < 18; ++i) sg.mapVisited[i] = (uint8_t)(i * 3);
            sg.mapFlag160a = 0x55;
            uint8_t rec[143]{};
            sg.encodeSaveRecord(rec);
            check("save_offsets",
                  rec[0] == 3 && rec[0x38] == 14 && rec[0x39] == 3 &&
                  rec[0x42] == 0x41 && rec[0x43] == 0x01 && rec[0x44] == 3 && rec[0x45] == 42 &&
                  rec[0x47] == 1 && rec[0x48] == 2 && rec[0x60] == 1 &&
                  rec[0x61] == 2 && rec[0x62] == 5 && rec[0x70] == 0 &&
                  rec[0x71] == 3 && rec[0x82] == 0x55 &&
                  rec[0x87] == 77 && rec[0x88] == 6);
            Game lg;
            check("save_decode", lg.decodeSaveRecord(rec) &&
                  lg.occupation == Occupation::Farmer && lg.month == 2 &&
                  lg.day == 14 && lg.year == 1848 && lg.oxen == 8 &&
                  lg.food == 321 && lg.clothing == 3 && lg.bullets == 42 &&
                  lg.wheels == 1 && lg.axles == 2 && lg.tongues == 0 &&
                  lg.cashCents == 12350 && lg.pace == 1 && lg.rations == 2 &&
                  lg.currentLandmark == 5 && lg.nextLandmark == 6 &&
                  lg.distanceRemaining == 77 && lg.totalMiles == 1234 &&
                  lg.milesTraveled == 55 && lg.party.size() == 5 &&
                  lg.party[0].name == "Alice" && lg.party[4].name == "Eve");
            // Slot file helpers (40 * 143 bytes, empty slots all zero).
            std::string gp = "/tmp/opencode/test_games.rec";
            std::vector<savefmt::GameRecord> recs(savefmt::kGameSlots);
            for (auto& rr : recs) rr.fill(0);
            std::memcpy(recs[3].data(), rec, 143);
            check("save_file_write", savefmt::writeGameRecords(recs, gp));
            auto rr2 = savefmt::readGameRecords(gp);
            check("save_file_read", rr2.size() == 40 &&
                  savefmt::gameRecordEmpty(rr2[0]) &&
                  !savefmt::gameRecordEmpty(rr2[3]) &&
                  rr2[3][0] == 3 && rr2[3][0x42] == 0x41 && rr2[3][0x43] == 0x01);
            std::ifstream gtest(gp, std::ios::binary | std::ios::ate);
            check("save_file_size", gtest.good() && gtest.tellg() == 40 * 143);
            // High-score file read/write.
            std::string hp = "/tmp/opencode/test_hiscores.rec";
            std::vector<HighScore> hss = {{"Ada", 4200}, {"Bob", 3100}};
            check("hiscores_write", savefmt::writeHighScores(hss, hp));
            auto hss2 = savefmt::readHighScores({}, hp);
            check("hiscores_read", hss2.size() == 10 && hss2[0].name == "Ada" &&
                  hss2[0].score == 4200 && hss2[1].name == "Bob" &&
                  hss2[1].score == 3100 && hss2[2].name.empty() &&
                  hss2[2].score == 0);
            // Tombstone record layout + file + embedded TOMB.REC parser.
            std::string tp = "/tmp/opencode/test_tomb.rec";
            Game tg; tg.currentLandmark = 11; tg.nextLandmark = 12;
            tg.distanceRemaining = 99;
            auto trec = savefmt::makeTombstoneRecord(tg, "Ed", "Rest in peace");
            check("tomb_layout", trec[0] == 11 && trec[1] == 12 && trec[2] == 99 &&
                  trec[3] == 2 && trec[4] == 'E' && trec[5] == 'd' &&
                  trec[14] == 13 && std::string((const char*)trec.data() + 15, 13) == "Rest in peace");
            std::array<savefmt::TombstoneRecord, 2> tw;
            for (auto& x : tw) x.fill(0);
            tw[1] = trec;
            check("tomb_write", savefmt::writeTombstoneRecords(tw, tp));
            auto tr2 = savefmt::readTombstoneRecords(tp);
            Tombstone decoded;
            savefmt::decodeTombstoneRecord(tr2[1], decoded);
            check("tomb_read", decoded.name == "Ed" && decoded.epitaph == "Rest in peace");
            AssetStore ta;
            check("tomb_embedded_parse", ta.load() && ta.tombstones().size() == 2 &&
                  ta.tombstones()[0].name == "Voland" &&
                  ta.tombstones()[0].epitaph == "Hey Hey Hey! Come out and play" &&
                  ta.tombstones()[1].name == "Jiffer" &&
                  ta.tombstones()[1].epitaph.empty());
            // JOYCAL.REC default calibration values.
            std::string jp = "/tmp/opencode/test_joycal.rec";
            std::remove(jp.c_str());
            auto jc = savefmt::readJoycal(jp);
            check("joycal_default", jc[0] == 200 && jc[4] == 200 && jc[8] == 1);
            jc[8] = 0;
            check("joycal_write", savefmt::writeJoycal(jc, jp) &&
                  savefmt::readJoycal(jp)[8] == 0);
        }
        {
            // River option/guide/ferry rules from 0x4420:0x18bb / 0x0e3b.
            Game rg;
            rg.currentLandmark = 1; rg.resetRiver();
            check("river_kansas_flags", rg.riverHasFerry && !rg.riverHasGuide &&
                  rg.guideClothingCost >= 2 && rg.guideClothingCost <= 3);
            rg.currentLandmark = 2; rg.resetRiver();
            check("river_bigblue_flags", !rg.riverHasFerry && !rg.riverHasGuide);
            rg.currentLandmark = 9; rg.resetRiver();
            check("river_green_flags", rg.riverHasFerry && !rg.riverHasGuide);
            rg.currentLandmark = 12; rg.resetRiver();
            check("river_snake_flags", !rg.riverHasFerry && rg.riverHasGuide &&
                  rg.guideClothingCost >= 2 && rg.guideClothingCost <= 3);
        }
        {
            // BGI polygon helpers use point-count semantics like the original
            // Graph.FillPoly / DrawPoly calls (count vertices, 2*count ints).
            re_graphics::initgraph();
            re_graphics::cleardevice();
            int tri[6] = { 10, 0, 0, 10, 10, 10 };
            re_graphics::setfillstyle(1, 7);
            re_graphics::setcolor(9);
            re_graphics::fillpoly(3, tri);
            check("bgi_fillpoly", re_graphics::getpixel(8, 8) == 7 &&
                  re_graphics::getpixel(2, 2) == 0 &&
                  re_graphics::getpixel(10, 0) == 9);
            re_graphics::cleardevice();
            int quad[8] = { 2, 2, 12, 2, 12, 12, 2, 12 };
            re_graphics::setcolor(9);
            re_graphics::drawpoly(4, quad);
            check("bgi_drawpoly", re_graphics::getpixel(2, 2) == 9 &&
                  re_graphics::getpixel(12, 2) == 9 &&
                  re_graphics::getpixel(12, 12) == 9 &&
                  re_graphics::getpixel(2, 12) == 9 &&
                  re_graphics::getpixel(7, 7) == 0);
        }
        if (fails == 0) std::printf("all unit tests passed\n");
        return fails ? 1 : 0;
    }
    if (argc >= 4 && std::strcmp(argv[1], "min") == 0) {
        std::printf("%d\n", ot_min(std::atoi(argv[2]), std::atoi(argv[3])));
        return 0;
    }
    if (argc >= 4 && std::strcmp(argv[1], "max") == 0) {
        std::printf("%d\n", ot_max(std::atoi(argv[2]), std::atoi(argv[3])));
        return 0;
    }
    if (argc >= 8 && std::strcmp(argv[1], "rect") == 0) {
        Rect a{(int16_t)std::atoi(argv[2]), (int16_t)std::atoi(argv[3]), (int16_t)std::atoi(argv[4]), (int16_t)std::atoi(argv[5])};
        Rect b{(int16_t)std::atoi(argv[6]), (int16_t)std::atoi(argv[7]), 0, 0};
        // expects 8 values for a and 4 for b passed via further args
        return 0;
    }
    if (argc >= 10 && std::strcmp(argv[1], "rect4") == 0) {
        Rect a{(int16_t)std::atoi(argv[2]), (int16_t)std::atoi(argv[3]), (int16_t)std::atoi(argv[4]), (int16_t)std::atoi(argv[5])};
        Rect b{(int16_t)std::atoi(argv[6]), (int16_t)std::atoi(argv[7]), (int16_t)std::atoi(argv[8]), (int16_t)std::atoi(argv[9])};
        std::printf("%d\n", ot_rects_intersect(a, b) ? 1 : 0);
        return 0;
    }
    if (argc >= 6 && std::strcmp(argv[1], "hunt") == 0) {
        int8_t facing = 0; int16_t offset = 0;
        ot_hunt_step((int8_t)std::atoi(argv[2]), std::atoi(argv[3]),
                     (int8_t)std::atoi(argv[4]), (int8_t)std::atoi(argv[5]),
                     &facing, &offset);
        std::printf("%d %d\n", (int)facing, (int)offset);
        return 0;
    }
    if (argc >= 2 && std::strcmp(argv[1], "landmarks") == 0) {
        for (int i = 0; i < 18; ++i) {
            const auto& l = kLandmarks[i];
            std::printf("%s|%u|%u|%u|%u|%u|%u|%u\n", l.name, l.field0, l.next, l.alt_next,
                        l.distance, l.alt_distance, l.map_x, l.map_y);
        }
        return 0;
    }
    std::fprintf(stderr, "usage: probe <unit|min|max|rect4|hunt|landmarks> ...\n");
    return 2;
}
