#include "uoptions.h"
#include "render.h"
#include "helpers.h"
#include "umgmt.h"
#include "uui.h"
#include "globals.h"

void management()
{
  while (!render::quit)
  {
    int choice = drawManagementOptions();
    render::clear(0);
    switch (choice)
    {
      case 1:
        showTopTen(false);
        break; // current Top Ten
      case 2:
        showTopTen(true);
        break; // original Top Ten
      case 3:
        eraseTopTenScreen();
        break; // 0xf340:0x009b
      case 4:
        eraseTombstonesScreen();
        break; // 0xf340:0x0264
      case 5:
        eraseSavedGamesScreen();
        break; // 0xf340:0x04b3
      case 6:
        joystickToggleScreen();
        break; // 0xf340:0x0d54
      case 7:
        calibrateJoystickScreen();
        break; // 0xf340:0x0980
      case 8:
        return;
      default:
        break;
    }
  }
}

int drawManagementOptions()
{
  render::clear(0);
  centeredText(0, "The Oregon Trail", 15);
  centeredText(10, "Version 2.0", 15);
  render::fillRect(0, 22, SCR_W, 1, 1);
  centeredText(27, "Management Options", 15);
  int y = render::pascalText(26, 53,
                             "You may:\\\\  1. See the current Top Ten list\\  2. See the original Top Ten list\\"
                             "  3. Erase the current Top Ten list\\  4. Erase the tombstone messages\\"
                             "  5. Erase saved games\\  6. Turn joystick ",
                             15);
  render::pascalText(26 + 19 * 8, 116, joystickOn ? "on" : "off", 15);
  render::pascalText(26, y, "  7. Calibrate joystick\\  8. Return to the main menu\\\\What is your choice? ", 15);
  render::presentReveal();
  std::string in = readMenuInput(26 + 21 * 8, 152, "12345678");
  if (render::quit || in.empty())
    return 8;
  return in[0] - '0';
}

void calibrateJoystickScreen()
{
  // 0xf340:0x0980 -- CalibrateJoystick using SDL joystick axes/buttons.
  render::clear(0);
  centeredText(0, "Calibrate joystick", 15);
  render::fillRect(0, 22, SCR_W, 1, 1);
  std::string q = "You may calibrate joystick \"A\" for use with this program.";
  int ex = 0, ey = 0;
  int y = render::pascalTextEx(34, 53, otWrapText(q, 248), 15, &ex, &ey);
  y = render::pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
  (void)y;
  render::presentReveal();
  char c = readYesNo(ex, ey);
  render::beginTransition();
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  if (render::quit)
    return;
  if (c != 'Y')
    return;
  if (!render::joystickPresent())
  {
    centeredText(90, "Can't detect joystick \"A\".", 15);
    waitSpacePrompt(true);
    return;
  }
  const char* explain1 =
      "You will be asked to position the joystick, and the computer will take readings when you press the Space Bar.";
  const char* explain2 =
      "If you want more sensitivity (that is, less joystick movement for the same effect), use positions close to the "
      "center. If you want less sensitivity, use positions farther away from the center.";
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  int y1 = render::pascalTextEx(34, 48, otWrapText(explain1, 248), 15, &ex, &ey);
  render::pascalTextEx(34, y1 + 9, otWrapText(explain2, 248), 15, &ex, &ey);
  waitSpacePrompt(true);
  if (render::quit)
    return;
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  int joyLeft = 0, joyRight = 0, joyUp = 0, joyDown = 0;
  auto calibrateAxis = [&](const char* pos, int promptY, int& out) -> bool
  {
    std::string line = std::string("Position your joystick: ") + pos;
    render::pascalText(34, promptY, line, 15);
    int saveX = 34 + (int)line.size() * 8;
    render::present();
    waitSpacePrompt();
    if (render::quit)
      return false;
    int x = 0, y = 0, b1 = 0, b2 = 0;
    render::joystickGetPosition(1, x, y, b1, b2);
    out = (pos[0] == 'l' || pos[0] == 'r') ? x : y;
    render::pascalText(saveX, promptY, "OK.", 15);
    render::present();
    return true;
  };
  if (!calibrateAxis("left  ", 48, joyLeft) || !calibrateAxis("right ", 60, joyRight) ||
      !calibrateAxis("up    ", 72, joyUp) || !calibrateAxis("down  ", 84, joyDown))
    return;
  render::joystickSetCalibration(joyLeft, joyRight, joyUp, joyDown);
  auto cal = savefmt::readJoycal("JOYCAL.REC");
  render::joystickStoreCalibration(cal, joystickOn);
  savefmt::writeJoycal(cal, "JOYCAL.REC");
  render::beginTransition();
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  centeredText(90, "Your joystick is ready for use.", 15);
  waitSpacePrompt(true);
}

void eraseTopTenScreen()
{
  // 0xf340:0x009B -- erase current Top Ten list and restore original list.
  render::clear(0);
  centeredText(0, "Erase Top Ten list", 15);
  render::fillRect(0, 22, SCR_W, 1, 1);
  int ex = 0, ey = 0;
  render::pascalTextEx(16, 67,
                       "If you erase the current Top Ten\\list, the names and scores will be\\"
                       "replaced by those on the original\\list.\\\\Do you want to do this? ",
                       15, &ex, &ey);
  render::presentReveal();
  char ans = readYesNo(ex, ey);
  if (render::quit)
    return;
  if (ans == 'N')
    return;
  if (ans == 'Y')
  {
    game.highScores = originalTopTenScores();
    persistHighScores();
  }
}

void eraseTombstonesScreen()
{
  // 0xf340:0x0264 -- erase tombstone messages.
  render::clear(0);
  centeredText(0, "Erase tombstone messages", 15);
  render::fillRect(0, 22, SCR_W, 1, 1);
  std::string body =
      "There may be one tombstone on the first half of the trail and one tombstone on the second half.  "
      "If you erase the tombstone messages, they will not be replaced until team leaders die along the trail.";
  int ex = 0, ey = 0;
  int y = render::pascalTextEx(34, 48, otWrapText(body, 248), 15, &ex, &ey);
  y = render::pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
  render::presentReveal();
  char ans = readYesNo(ex, ey);
  render::beginTransition();
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  if (render::quit)
    return;
  if (ans == 'Y')
  {
    render::text(36, 90, "Removing tombstones...", 15);
    render::presentReveal();
    for (auto& tr : tombRecords)
      tr.fill(0);
    savefmt::zeroTombstoneRecords("TOMB.REC");
    game.tombstones.clear();
  }
}

void eraseSavedGamesScreen()
{
  // 0xf340:0x04B3 -- erase one or all saved games.
  auto recs = savefmt::readGameRecords("GAMES.REC");
  render::clear(0);
  centeredText(0, "Erase saved games", 15);
  render::fillRect(0, 22, SCR_W, 1, 1);
  if (savefmt::gameRecordEmpty(recs[0]))
  {
    centeredText(90, "There are no saved games.", 15);
    waitSpacePrompt(true);
    return;
  }
  int ex = 0, ey = 0;
  render::pascalTextEx(26, 75,
                       "You may:\\\\  1. Erase a single game\\  2. Erase all saved games\\\\What is your choice? ", 15,
                       &ex, &ey);
  render::presentReveal();
  std::string in = readMenuInput(ex, ey, "12");
  if (render::quit || in.empty())
    return;
  // 0xf340:0x0510 UUI.ClearRegion(0, $17, $13F, $C7) before the branch.
  render::beginTransition();
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  if (in[0] == '2')
  {
    int pex = 0, pey = 0;
    render::pascalTextEx(32, 79, "Are you sure you want to erase\\ALL saved games? ", 15, &pex, &pey);
    render::presentReveal();
    char ans = readYesNo(pex, pey);
    if (render::quit)
      return;
    render::clear(0);
    if (ans == 'N')
      return;
    render::text(36, 90, "Removing saved games...", 15);
    render::presentReveal();
    for (auto& rec : recs)
      rec.fill(0);
    savefmt::writeGameRecords(recs, "GAMES.REC");
  }
  else if (in[0] == '1')
  {
    int idx = savedGamesSelect(recs, "Erase ");
    if (idx < 0 || render::quit)
      return;
    recs = savefmt::readGameRecords("GAMES.REC");
    if (idx < savefmt::kGameSlots - 1)
    {
      for (int i = idx; i < savefmt::kGameSlots - 1; ++i)
        recs[i] = recs[i + 1];
    }
    recs[savefmt::kGameSlots - 1].fill(0);
    render::clear(0);
    render::text(36, 90, "One moment please...", 15);
    render::presentReveal();
    savefmt::writeGameRecords(recs, "GAMES.REC");
  }
}

void joystickToggleScreen()
{
  // 0xf340:0x0D54 -- toggle joystick use, persist JOYCAL.REC, show message.
  render::beginTransition();
  joystickOn = !joystickOn;
  auto cal = savefmt::readJoycal("JOYCAL.REC");
  render::joystickStoreCalibration(cal, joystickOn);
  savefmt::writeJoycal(cal, "JOYCAL.REC");
  render::fillRect(0, 23, SCR_W, SCR_H - 23, 0);
  std::string msg = std::string("The joystick is now turned ") + (joystickOn ? "off." : "on.") +
                    "\\\\The computer will " + (joystickOn ? "ignore" : "use") +
                    " input from\\your joystick during hunting and \\floating games.";
  render::pascalText(10, 75, msg, 15);
  waitSpacePrompt(true);
}
