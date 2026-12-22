#include "oregon.h"
#include "render.h"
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
#include "globals.h"
#include "pascal/oregon.h"
#include <cstdlib>

void soundToggleScreen()
{
  render::beginTransition();
  game.soundOn = !game.soundOn;
  sound.setEnabled(game.soundOn);
  clearInner(30, 165);
  std::string msg = std::string("The sound is now turned ") + (game.soundOn ? "on." : "off.");
  int y = render::pascalText(36, 80, msg, 15);
  render::pascalText(36, y + 9, "You may turn the sound on or\\off during the program by\\pressing Control-S.", 15);
  render::presentReveal();
  waitSpacePrompt();
  if (render::quit)
    return;
  clearInner(30, 165);
}

void drawMainMenuScreen()
{
  render::clear(0);
  if (auto* banner = assets.image("BANNER"))
  {
    render::drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
    ornamentFrame(30, 165);
  }
  render::pascalText(
      36, 63,
      "You may:\\\\  1. Travel the trail\\  2. Learn about the trail\\  3. See the Oregon Top Ten\\  4. Turn sound ",
      15);
  render::pascalText(164, 108, game.soundOn ? "off" : "on", 15);
  render::pascalText(36, 117, "  5. Choose Management Options\\  6. End\\\\What is your choice? ", 15);
  render::presentReveal();
}

void mainMenuLoop()
{
  while (!render::quit)
  {
    drawMainMenuScreen();
    std::string in = readMenuInput(204, 144, "123456");
    if (render::quit)
      return;
    if (in.empty())
      continue;
    int choice = in[0] - '0';
    switch (choice)
    {
      case 1:
        startNewTravel();
        break; // 0xd080:0x2217
      case 2:
        learnAboutTrail();
        break; // 0xc6b0:0x051b
      case 3:
        showTopTen(false, true);
        break; // 0x0c000:0x0433
      case 4:
        soundToggleScreen();
        break; // 0x00000:0x026f
      case 5:
        management();
        break; // 0x0f340:0x0fad
      case 6:
        return; // 0x2059:0x42fb exit
      default:
        break;
    }
  }
}

int runReplay(const std::vector<int>& keys, uint32_t seedValue, std::vector<std::vector<uint8_t>>* framesOut,
              const ReplayRaftScript* raftScript, ReplayExtras* extrasOut)
{
  render::headless = true;
  render::replayKeys.assign(keys.begin(), keys.end());
  render::replayFrames.clear();
  render::replayPresentedCga.clear();
  render::clearAnimationFrames();
  render::trailDelayTrace.clear();
  render::trailDelayFrames.clear();
  render::replayExhausted = false;
  render::replayRaft = raftScript != nullptr;
  render::replayRaftStopAtEnd = false;
  render::replayRaftKeys.clear();
  render::replayRaftCaptures.clear();
  if (raftScript)
  {
    render::replayRaftKeys = raftScript->keys;
    render::replayRaftCaptures = raftScript->captures;
    render::replayRaftStopAtEnd = raftScript->stopAtRaftEnd;
  }
  if (!assets.load())
    return 1;
  if (!render::init(&assets.palette(), &assets.font()))
    return 1;
  game.setSeed(seedValue);
  game.newGame();
  game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
  std::sort(game.highScores.begin(), game.highScores.end(),
            [](const HighScore& a, const HighScore& b)
            {
              return a.score > b.score;
            });
  if (game.highScores.size() > 10)
    game.highScores.resize(10);
  {
    std::ifstream tf("TOMB.REC", std::ios::binary);
    if (tf.good())
      tombRecords = savefmt::readTombstoneRecords("TOMB.REC");
    else
    {
      for (int i = 0; i < 2; ++i)
        std::memcpy(tombRecords[i].data(), asset_tomb_rec + i * 55, 55);
    }
    syncTombstonesFromRecords();
  }
  {
    auto joycal = savefmt::readJoycal("JOYCAL.REC");
    joystickOn = joycal[8] != 0;
    render::joystickLoadCalibration(joycal);
  }
  sound.setEnabled(false);
  mainMenuLoop();
  if (framesOut)
    *framesOut = render::replayFrames;
  if (extrasOut)
  {
    extrasOut->delays = render::trailDelayTrace;
    extrasOut->presentedCga = render::replayPresentedCga;
    extrasOut->animationFrames = render::capturedAnimationFrames();
    extrasOut->delayFrames = render::trailDelayFrames;
    extrasOut->transitions = render::capturedTransitions();
  }
  return 0;
}

int run(bool cgaStartup)
{
  if (!assets.load())
  {
    fprintf(stderr, "Failed to load assets\n");
    return 1;
  }
  if (!render::init(&assets.palette(), &assets.font()))
  {
    fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
    return 1;
  }
  showMeccScreen(cgaStartup);
  if (render::quit)
  {
    render::shutdown();
    return 0;
  }
  sound.init();
  sound.setEnabled(true);
  game.newGame();
  game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
  std::sort(game.highScores.begin(), game.highScores.end(),
            [](const HighScore& a, const HighScore& b)
            {
              return a.score > b.score;
            });
  if (game.highScores.size() > 10)
    game.highScores.resize(10);
  {
    std::ifstream tf("TOMB.REC", std::ios::binary);
    if (tf.good())
    {
      tombRecords = savefmt::readTombstoneRecords("TOMB.REC");
    }
    else
    {
      for (int i = 0; i < 2; ++i)
        std::memcpy(tombRecords[i].data(), asset_tomb_rec + i * 55, 55);
    }
    syncTombstonesFromRecords();
  }
  {
    auto joycal = savefmt::readJoycal("JOYCAL.REC");
    joystickOn = joycal[8] != 0;
    render::joystickLoadCalibration(joycal);
  }
  if (std::getenv("OT_PASCAL") != nullptr)
  {
    // Pascal-mirroring implementation (src/pascal/oregon.cpp).
    oregon::main();
    sound.shutdown();
    render::shutdown();
    return 0;
  }
  mainMenuLoop();
  sound.shutdown();
  render::shutdown();
  return 0;
}
