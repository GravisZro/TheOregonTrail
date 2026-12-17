#include "uoptions.h"
#include "helpers.h"
#include "umgmt.h"
#include "uui.h"
#include "app.h"

    void management() {
        while (!r.quit) {
            int choice = drawManagementOptions();
            r.clear(0);
            switch (choice) {
                case 1: showTopTen(false); break;          // current Top Ten
                case 2: showTopTen(true); break;           // original Top Ten
                case 3: eraseTopTenScreen(); break;        // 0xf340:0x009b
                case 4: eraseTombstonesScreen(); break;    // 0xf340:0x0264
                case 5: eraseSavedGamesScreen(); break;    // 0xf340:0x04b3
                case 6: joystickToggleScreen(); break;     // 0xf340:0x0d54
                case 7: calibrateJoystickScreen(); break;  // 0xf340:0x0980
                case 8: return;
                default: break;
            }
        }
    }

    int drawManagementOptions() {
        r.clear(0);
        centeredText(0, "The Oregon Trail", 15);
        centeredText(10, "Version 2.0", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        centeredText(27, "Management Options", 15);
        int y = r.pascalText(26, 53,
            "You may:\\\\  1. See the current Top Ten list\\  2. See the original Top Ten list\\"
            "  3. Erase the current Top Ten list\\  4. Erase the tombstone messages\\"
            "  5. Erase saved games\\  6. Turn joystick ",
            15);
        r.pascalText(26 + 19 * 8, 116, joystickOn ? "on" : "off", 15);
        r.pascalText(26, y,
            "  7. Calibrate joystick\\  8. Return to the main menu\\\\What is your choice? ",
            15);
        r.present();
        std::string in = readMenuInput(26 + 21 * 8, 152, "12345678");
        if (r.quit || in.empty()) return 8;
        return in[0] - '0';
    }

    void calibrateJoystickScreen() {
        // 0xf340:0x980: CalibrateJoystick (no joystick hardware in SDL port).
        r.clear(0);
        centeredText(0, "Calibrate joystick", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        std::string q =
            "You may calibrate joystick \"A\" for use with this program.";
        int ex = 0, ey = 0;
        int y = r.pascalTextEx(34, 48, otWrapText(q, 248), 15, &ex, &ey);
        y = r.pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
        (void)y;
        r.present();
        char c = readYesNo(ex, ey);
        r.fillRect(0, 23, SCR_W, SCR_H - 23, 0);
        if (r.quit) return;
        if (c != 'Y') return;
        r.clear(0);
        centeredText(90, "Can't detect joystick \"A\".", 15);
        r.present();
        waitSpacePrompt();
    }

    void eraseTopTenScreen() {
        // 0xf340:0x009B -- erase current Top Ten list and restore original list.
        r.clear(0);
        centeredText(0, "Erase Top Ten list", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        int ex = 0, ey = 0;
        r.pascalTextEx(16, 67,
            "If you erase the current Top Ten\\list, the names and scores will be\\"
            "replaced by those on the original\\list.\\\\Do you want to do this? ",
            15, &ex, &ey);
        r.present();
        char ans = readYesNo(ex, ey);
        if (r.quit) return;
        if (ans == 'N') return;
        if (ans == 'Y') {
            game.highScores = assets.defaultHighScores();
            persistHighScores();
        }
    }

    void eraseTombstonesScreen() {
        // 0xf340:0x0264 -- erase tombstone messages.
        r.clear(0);
        centeredText(0, "Erase tombstone messages", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        std::string body =
            "There may be one tombstone on the first half of the trail and one tombstone on the second half.  "
            "If you erase the tombstone messages, they will not be replaced until team leaders die along the trail.";
        int ex = 0, ey = 0;
        int y = r.pascalTextEx(34, 48, otWrapText(body, 248), 15, &ex, &ey);
        y = r.pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
        r.present();
        char ans = readYesNo(ex, ey);
        r.fillRect(0, 23, SCR_W, SCR_H - 23, 0);
        if (r.quit) return;
        if (ans == 'Y') {
            r.text(36, 90, "Removing tombstones...", 15);
            r.present();
            for (auto& tr : tombRecords_) tr.fill(0);
            savefmt::zeroTombstoneRecords("TOMB.REC");
            game.tombstones.clear();
        }
    }

    void eraseSavedGamesScreen() {
        // 0xf340:0x04B3 -- erase one or all saved games.
        auto recs = savefmt::readGameRecords("GAMES.REC");
        r.clear(0);
        centeredText(0, "Erase saved games", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        if (savefmt::gameRecordEmpty(recs[0])) {
            centeredText(90, "There are no saved games.", 15);
            r.present();
            waitSpacePrompt();
            return;
        }
        int ex = 0, ey = 0;
        r.pascalTextEx(26, 75,
            "You may:\\\\  1. Erase a single game\\  2. Erase all saved games\\\\What is your choice? ",
            15, &ex, &ey);
        r.present();
        std::string in = readMenuInput(ex, ey, "12");
        if (r.quit || in.empty()) return;
        if (in[0] == '2') {
            r.clear(0);
            int pex = 0, pey = 0;
            r.pascalTextEx(32, 79, "Are you sure you want to erase\\ALL saved games? ", 15, &pex, &pey);
            r.present();
            char ans = readYesNo(pex, pey);
            if (r.quit) return;
            if (ans == 'N') return;
            r.clear(0);
            r.text(36, 90, "Removing saved games...", 15);
            r.present();
            for (auto& rec : recs) rec.fill(0);
            savefmt::writeGameRecords(recs, "GAMES.REC");
        } else if (in[0] == '1') {
            int idx = savedGamesSelect(recs, "Erase ");
            if (idx < 0 || r.quit) return;
            recs = savefmt::readGameRecords("GAMES.REC");
            if (idx < savefmt::kGameSlots - 1) {
                for (int i = idx; i < savefmt::kGameSlots - 1; ++i)
                    recs[i] = recs[i + 1];
            }
            recs[savefmt::kGameSlots - 1].fill(0);
            r.clear(0);
            r.text(36, 90, "One moment please...", 15);
            r.present();
            savefmt::writeGameRecords(recs, "GAMES.REC");
        }
    }

    void joystickToggleScreen() {
        // 0xf340:0x0D54 -- toggle joystick use, persist JOYCAL.REC, show message.
        joystickOn = !joystickOn;
        auto cal = savefmt::readJoycal("JOYCAL.REC");
        cal[8] = joystickOn ? 1 : 0;
        savefmt::writeJoycal(cal, "JOYCAL.REC");
        r.fillRect(0, 23, SCR_W, SCR_H - 23, 0);
        std::string msg = std::string("The joystick is now turned ") +
            (joystickOn ? "off." : "on.") +
            "\\\\The computer will " + (joystickOn ? "ignore" : "use") +
            " input from\\your joystick during hunting and \\floating games.";
        r.pascalText(10, 75, msg, 15);
        r.present();
        waitSpacePrompt();
    }
