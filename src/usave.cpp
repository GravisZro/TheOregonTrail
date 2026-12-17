#include "usave.h"
#include <cstring>
#include "uui.h"
#include "app.h"

    void showSaveQuestion(const char* title, const char* question, int x, int y) {
        renderer::clear(0);
        if (title && *title) centeredText(0, title, 15);
        ornamentFrame(20, 170);
        renderer::pascalText(x, y, question, 15);
    }

    void saveGame() {
        // 0x0cdb0:0x00DF -- save-game flow with GAMES.REC 40x143 record slots.
        renderer::clear(0);
        centeredText(0, "Leaving the Oregon Trail", 15);
        ornamentFrame(20, 170);
        renderer::pascalText(14, 96, "Do you want to save your game? ", 15);
        renderer::present();
        char ans = readYesNo(14 + 31 * 8, 96);
        if (renderer::quit) return;
        if (ans == 'N') return;
        if (ans != 'Y') return;
        auto recs = savefmt::readGameRecords("GAMES.REC");
        int slot = -1;
        for (int i = 0; i < savefmt::kGameSlots; ++i)
            if (savefmt::gameRecordEmpty(recs[i])) { slot = i; break; }
        if (slot < 0) {
            // NoSpaceWarning (Pascal pascal text at (ScreenMargin-4,$43) = (32,67)).
            renderer::pascalText(32, 67,
                "There is not enough space on the\\disk to save your game, unless\\"
                "another game is erased first.\\\\Do you want to erase another\\game? ", 15);
            renderer::present();
            char eraseAns = readYesNo(80, 112);
            if (renderer::quit) return;
            if (eraseAns == 'N') return;
            if (eraseAns != 'Y') return;
            int eraseIdx = savedGamesSelect(recs, "Erase ");
            if (eraseIdx < 0 || renderer::quit) return;
            recs = savefmt::readGameRecords("GAMES.REC");
            if (eraseIdx < savefmt::kGameSlots - 1) {
                for (int i = eraseIdx; i < savefmt::kGameSlots - 1; ++i)
                    recs[i] = recs[i + 1];
            }
            slot = savefmt::kGameSlots - 1;
        }
        uint8_t rec[143];
        game.encodeSaveRecord(rec);
        std::memcpy(recs[slot].data(), rec, 143);
        savefmt::writeGameRecords(recs, "GAMES.REC");
        renderer::clear(0);
        ornamentFrame(20, 170);
        centeredText(90, "Your game has been saved.", 15);
        renderer::present();
        waitSpacePrompt();
    }
