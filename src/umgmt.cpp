#include "umgmt.h"
#include <algorithm>
#include "uui.h"
#include "app.h"

    void showTopTen(bool original, bool fromMain) {
        // Exact port of 0x10490:0x2a47 and 0x0c000:0x433.
        static const HighScore kOriginalTopTen[10] = {
            {"Stephen Meek", 7650}, {"Celinda Hines", 5694}, {"Andrew Sublette", 4138},
            {"David Hastings", 2945}, {"Ezra Meeker", 2052}, {"William Vaughn", 1401},
            {"Mary Bartlett", 937}, {"William Wiggins", 615}, {"Charles Hopper", 396},
            {"Elijah White", 250}
        };
        std::vector<HighScore> list;
        if (original) list.assign(std::begin(kOriginalTopTen), std::end(kOriginalTopTen));
        else list = game.highScores;
        if (!original)
            std::sort(list.begin(), list.end(), [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        renderer::clear(0);
        int startY;
        if (fromMain) {
            // 0x1ceb0:0x16a1 horizontal frame lines at y=0 and y=20.
            renderer::fillRect(0, 0, SCR_W, 1, 1);
            renderer::fillRect(0, 20, SCR_W, 1, 1);
            centeredText(7, "The Oregon Top Ten", 15);
            startY = 48; // 2a47 arg 9: 58-9-1
        } else {
            centeredText(8, original ? "Original Top Ten list" : "Current Top Ten list", 15);
            startY = 52; // 2a47 arg 5: 58-5-1
        }
        // Header printed by 2a47 at X=0,Y=31.
        renderer::pascalText(0, 31, "  Name            Points    Rating\\\\", 15);
        for (int i = 0; i < 10; ++i) {
            int y = startY + i * 9;
            if (i < (int)list.size()) renderer::text(8, y, list[i].name, 15);
        }
        for (int i = 0; i < 10; ++i) {
            int y = startY + i * 9;
            if (i >= (int)list.size()) continue;
            int sc = (int)list[i].score;
            std::string line;
            if (sc < 0x7fff) {
                char scoreBuf[32];
                snprintf(scoreBuf, sizeof(scoreBuf), "%5d", sc);
                line = scoreBuf;
            }
            if (sc >= 0 && sc <= 0xbb7) line += "   Greenhorn";
            else if (sc >= 0xbb8 && sc <= 0x176f) line += "   Adventurer";
            else if (sc >= 0x1770 && sc <= 0x7530) line += "   Trail guide";
            renderer::text(144, y, line, 15);
        }
        if (!fromMain) {
            waitSpacePrompt();
            return;
        }
        // 0x0c000:0x49a..0x4b3: 1c5f bevel box (29,153)-(253,180), text
        // cursor left at (41,159), then the yes/no question.
        for (int i = 0; i < 3; ++i) {
            int x1 = 31 - i, x2 = 251 + i, y1 = 153 + i, y2 = 180 - i;
            renderer::fillRect(x1, y1, x2 - x1 + 1, 1, 3);
            renderer::fillRect(x1, y2, x2 - x1 + 1, 1, 3);
            renderer::fillRect(x1, y1, 1, y2 - y1 + 1, 3);
            renderer::fillRect(x2, y1, 1, y2 - y1 + 1, 3);
        }
        renderer::fillRect(32, 153, 1, 28, 3);
        renderer::fillRect(250, 153, 1, 28, 3);
        int ex = 0, ey = 0;
        renderer::pascalTextEx(41, 159, "Would you like to see how\\points are earned? ", 15, &ex, &ey);
        renderer::present();
        if (readYesNo(ex, ey) != 'Y') return;
        // Page 1: On Arriving in Oregon (0x0c000:0x4f8..0x5ad)
        auto drawHeading = [&](const std::string& s1, const std::string& s2,
                               int x, int y) {
            int half = (int)s1.size() * 8 / 2 + 4;
            renderer::fillRect(x - half, y - 2, 2 * half + 1, 22, 15);
            renderer::pascalText(x - (int)s1.size() * 4, y, s1, 0, 3);
            renderer::pascalText(x - (int)s2.size() * 4, y + 9, s2, 0, 3);
        };
        renderer::clear(0);
        renderer::fillRect(0, 0, SCR_W, 1, 1);
        renderer::fillRect(0, 20, SCR_W, 1, 1);
        centeredText(7, "On Arriving in Oregon", 15);
        int py = renderer::pascalText(20, 30,
            "Your most important resource is the\\people you have with you.  You\\"
            "receive points for each member of\\your party who arrives safely; you\\"
            "receive more points if they arrive\\in good health!\\", 15);
        int colY = py + 4;
        drawHeading("Health of", "Party", 76, colY);
        drawHeading("Points per", "Person", 210, colY);
        renderer::pascalText(40, colY + 30, "good\\fair\\poor\\very poor", 15);
        renderer::pascalText(198, colY + 30, "500\\400\\300\\200", 15);
        renderer::present();
        waitSpacePrompt();
        if (renderer::quit) return;
        // Page 2: resources points (0x0c000:0x5d0..0x63f)
        renderer::fillRect(0, 29, SCR_W, SCR_H - 29, 0);
        py = renderer::pascalText(20, 30,
            "The resources you arrive with will\\help you get started in the new\\"
            "land.  You receive points for each\\item you bring safely to Oregon.\\", 15);
        colY = py + 4;
        drawHeading("Resources of", "Party", 78, colY);
        drawHeading("Points per", "Item", 230, colY);
        renderer::pascalText(28, colY + 30,
            "wagon\\ox\\spare wagon part\\set of clothing\\bullets (each 50)\\"
            "food (each 25 pounds)\\cash (each 5 dollars)", 15);
        renderer::pascalText(222, colY + 30, "50\\ 4\\ 2\\ 2\\ 1\\ 1\\ 1", 15);
        renderer::present();
        waitSpacePrompt();
        if (renderer::quit) return;
        // Page 3: occupation multiplier (0x0c000:0x661..0x698)
        renderer::fillRect(0, 19, SCR_W, SCR_H - 19, 0);
        renderer::fillRect(0, 0, SCR_W, 1, 0);
        ornamentFrame(24, 164);
        renderer::pascalText(36, 64,
            "You receive points for your\\occupation in the new land.\\"
            "Because more farmers and\\carpenters were needed than\\bankers, you receive double\\"
            "points upon arriving in Oregon\\as a carpenter, and triple\\"
            "points for arriving as a farmer.\\", 15);
        renderer::present();
        waitSpacePrompt();
        if (renderer::quit) return;
    }

