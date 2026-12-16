#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "game.h"
#include "game_data.h"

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
