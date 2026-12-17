#include "oregon.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include "assets_data.h"
#include "uimage.h"
#include "ulearn.h"
#include "umgmt.h"
#include "uoptions.h"
#include "usetup.h"
#include "uui.h"
#include "app.h"

    void soundToggleScreen() {
        game.soundOn = !game.soundOn;
        sound.setEnabled(game.soundOn);
        clearInner(30, 165);
        std::string msg = std::string("The sound is now turned ") +
                          (game.soundOn ? "on." : "off.");
        int y = r.pascalText(36, 80, msg, 15);
        r.pascalText(36, y + 9,
            "You may turn the sound on or\\off during the program by\\pressing Control-S.", 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) return;
        clearInner(30, 165);
    }

    void drawMainMenuScreen() {
        r.clear(0);
        if (auto* banner = assets.image("BANNER")) {
            r.drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
            ornamentFrame(30, 165);
        }
        r.pascalText(36, 63,
            "You may:\\\\  1. Travel the trail\\  2. Learn about the trail\\  3. See the Oregon Top Ten\\  4. Turn sound ",
            15);
        r.pascalText(164, 108, game.soundOn ? "off" : "on", 15);
        r.pascalText(36, 117,
            "  5. Choose Management Options\\  6. End\\\\What is your choice? ",
            15);
        r.present();
    }

    void mainMenuLoop() {
        while (!r.quit) {
            drawMainMenuScreen();
            std::string in = readMenuInput(204, 144, "123456");
            if (r.quit || in.empty()) return;
            int choice = in[0] - '0';
            switch (choice) {
                case 1: startNewTravel(); break;       // 0xd080:0x2217
                case 2: learnAboutTrail(); break;      // 0xc6b0:0x051b
                case 3: showTopTen(false, true); break;// 0x0c000:0x0433
                case 4: soundToggleScreen(); break;    // 0x00000:0x026f
                case 5: management(); break;           // 0x0f340:0x0fad
                case 6: return;                        // 0x2059:0x42fb exit
                default: break;
            }
        }
    }

    int runReplay(const std::vector<int>& keys, uint32_t seedValue, std::vector<std::vector<uint8_t>>* framesOut,
                  const ReplayRaftScript* raftScript,
                  ReplayExtras* extrasOut) {
        r.headless = true;
        r.replayKeys.assign(keys.begin(), keys.end());
        r.replayFrames.clear();
        r.replayPresentedCga.clear();
        r.trailDelayTrace.clear();
        r.replayExhausted = false;
        r.replayRaft = raftScript != nullptr;
        r.replayRaftStopAtEnd = false;
        r.replayRaftKeys.clear();
        r.replayRaftCaptures.clear();
        if (raftScript) {
            r.replayRaftKeys = raftScript->keys;
            r.replayRaftCaptures = raftScript->captures;
            r.replayRaftStopAtEnd = raftScript->stopAtRaftEnd;
        }
        if (!assets.load()) return 1;
        if (!r.init(&assets.palette(), &assets.font())) return 1;
        game.setSeed(seedValue);
        game.newGame();
        game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
        std::sort(game.highScores.begin(), game.highScores.end(),
                  [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        if (game.highScores.size() > 10) game.highScores.resize(10);
        {
            std::ifstream tf("TOMB.REC", std::ios::binary);
            if (tf.good()) tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            else {
                for (int i = 0; i < 2; ++i)
                    std::memcpy(tombRecords_[i].data(), asset_tomb_rec + i * 55, 55);
            }
            syncTombstonesFromRecords();
        }
        joystickOn = savefmt::readJoycal("JOYCAL.REC")[8] != 0;
        sound.setEnabled(false);
        mainMenuLoop();
        if (framesOut) *framesOut = r.replayFrames;
        if (extrasOut) {
            extrasOut->delays = r.trailDelayTrace;
            extrasOut->presentedCga = r.replayPresentedCga;
        }
        return 0;
    }

    int run() {
        if (!assets.load()) { fprintf(stderr, "Failed to load assets\n"); return 1; }
        if (!r.init(&assets.palette(), &assets.font())) { fprintf(stderr, "SDL init failed: %s\n", SDL_GetError()); return 1; }
        showMeccScreen();
        if (r.quit) { r.shutdown(); return 0; }
        sound.init();
        sound.setEnabled(true);
        game.newGame();
        game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
        std::sort(game.highScores.begin(), game.highScores.end(),
                  [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        if (game.highScores.size() > 10) game.highScores.resize(10);
        {
            std::ifstream tf("TOMB.REC", std::ios::binary);
            if (tf.good()) {
                tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            } else {
                for (int i = 0; i < 2; ++i)
                    std::memcpy(tombRecords_[i].data(), asset_tomb_rec + i * 55, 55);
            }
            syncTombstonesFromRecords();
        }
        joystickOn = savefmt::readJoycal("JOYCAL.REC")[8] != 0;
        mainMenuLoop();
        sound.shutdown();
        r.shutdown();
        return 0;
    }

