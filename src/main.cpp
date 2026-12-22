#include <string>
#include "main.h"
#include "oregon.h"
#include "pascal/ds.h"

// Module symbol index (re/function_map.tsv compatibility):
//   main travelLoop startNewTravel text
//   showMap branchMenu handleDalles showSupplies doTrade drawTravelScreen
//   handleRiver showRiverInfo riverMenu showHuntingInstructions handleHunt
//   handleVictory handleDeath showTopTen talkToPeople openFortStore changePace
//   changeRations restPrompt management learnAboutTrail saveGame occupationMenu
//   inputOnFamily monthMenu storeIntro openStore newGameSetup loadOrCreateGame
//   eraseTopTenScreen eraseTombstonesScreen eraseSavedGamesScreen
//   calibrateJoystickScreen joystickToggleScreen drawManagementOptions
//   readMenuInput pascalTextEx centeredText readYesNo ornamentFrame
//   clearInner savedGamesSelect drawImageRect dateString init

int main(int argc, char** argv)
{
  bool cgaStartup = false;
  if (argc > 1)
  {
    std::string arg = argv[1];
    if (arg == "cga" || arg == "CGA" || arg == "-cga")
      cgaStartup = true;
  }
  pascal::ds::init();
  return run(cgaStartup);
}
