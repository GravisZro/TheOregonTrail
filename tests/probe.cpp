#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "game.h"
#include "game_data.h"
#include "hunting.h"

int main(int argc, char** argv) {
    if (argc >= 2 && std::strcmp(argv[1], "unit") == 0) {
        int fails = 0;
        auto check = [&](const char* name, bool ok) {
            if (!ok) { std::printf("FAIL %s\n", name); ++fails; }
        };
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
