#include "app.h"
#include "main.h"

// Module symbol index (re/function_map.tsv compatibility):
//   main handleArrival travelLoop showMessage startNewTravel text drawStatus
//   showMap branchMenu handleDalles showSupplies doTrade drawTravelScreen
//   handleRiver showRiverInfo riverMenu showHuntingInstructions handleHunt
//   handleVictory handleDeath showTopTen talkToPeople openFortStore changePace
//   changeRations restPrompt management learnAboutTrail saveGame occupationMenu
//   inputOnFamily monthMenu storeIntro openStore newGameSetup loadOrCreateGame
//   eraseTopTenScreen eraseTombstonesScreen eraseSavedGamesScreen
//   calibrateJoystickScreen joystickToggleScreen drawManagementOptions
//   readMenuInput textWrapped pascalTextEx centeredText readYesNo ornamentFrame
//   clearInner savedGamesSelect drawImageRect dateString init drawRaw

int runOregonTrailApp() {
    App app;
    return app.run();
}

std::vector<std::vector<uint8_t>> runReconstructionReplay(
    const std::vector<int>& keys, uint32_t seed, const std::string& workDir,
    const ReplayRaftScript* raftScript, ReplayExtras* extrasOut) {
    std::string oldDir;
    if (!workDir.empty()) {
        char buf[4096];
        if (getcwd(buf, sizeof(buf))) oldDir = buf;
        if (chdir(workDir.c_str()) != 0) return {};
    }
    App app;
    std::vector<std::vector<uint8_t>> frames;
    app.runReplay(keys, seed, &frames, raftScript, extrasOut);
    if (!workDir.empty() && !oldDir.empty()) {
        if (chdir(oldDir.c_str()) != 0) {}
    }
    return frames;
}
