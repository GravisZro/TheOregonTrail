#pragma once

// Direct C++ translation of pascal/v2.0/UOPTIONS.PAS (image 0x0F340).
// Management Options: erase Top Ten, erase tombstones, erase saved games,
// joystick toggle and calibration.

#include "pascal/bridge.h"
#include "pascal/uui.h"

namespace uoptions
{
using namespace pascal;

// --- Types --------------------------------------------------------------
using TTombRecord = Byte[0x37];

struct TJoyCalRecord
{
  Word Left;
  Word Right;
  Word Up;
  Word Down;
  Boolean Enabled;
};

// --- Constants ----------------------------------------------------------
const string EraseTopTenListTitle = "Erase Top Ten list";
const string EraseTopTenText =
    "If you erase the current Top Ten\\list, the names and scores will be\\replaced by those on the "
    "original\\list.\\\\Do you want to do this? ";
const string NoAnswer = "N";
const string EraseTombstoneTitle = "Erase tombstone messages";
const string TombstoneWarning =
    "There may be one tombstone on the first half of the trail and one tombstone on the second half.  If you "
    "erase the tombstone messages, they will not be replaced until team leaders die along the trail.";
const string DoYouWantThis = "\\Do you want to do this? ";
const string YesAnswer = "Y";
const string RemovingTombstones = "Removing tombstones...";
const string TombFileName = "TOMB.REC";
const string EraseSavedGamesTitle = "Erase saved games";
const string NoSavedGamesText = "There are no saved games.";
const string EraseSavedMenu = "You may:\\\\  1. Erase a single game\\  2. Erase all saved games\\\\";
const string EraseSavedChoices = "1-2";
const string ErasePrefix = "Erase ";
const string OneMomentText = "One moment please...";
const string EraseAllText = "Are you sure you want to erase\\ALL saved games? ";
const string SavedNoAnswer = "N";
const string RemovingSavedGames = "Removing saved games...";
const string JoyCalFileName = "JOYCAL.REC";
const string CalibrateTitle = "Calibrate joystick";
const string CalibrateIntro = "You may calibrate joystick \"A\" for use with this program.";
const string DoYouWantCalibrate = "\\Do you want to do this? ";
const string CalNoAnswer = "N";
const string CantDetectJoystick = "Can't detect joystick \"A\".";
const string CalibrateExplain1 =
    "You will be asked to position the joystick, and the computer will take readings when you press the Space "
    "Bar.";
const string CalibrateExplain2 =
    "If you want more sensitivity (that is, less joystick movement for the same effect), use positions close "
    "to the center. If you want less sensitivity, use positions farther away from the center.";
const string LeftText = "left  ";
const string OkText = "OK.";
const string RightText = "right ";
const string UpText = "up    ";
const string DownText = "down  ";
const string JoystickReady = "Your joystick is ready for use.";
const string OffText = "off.";
const string IgnoreText = "ignore";
const string OnText = "on.";
const string UseText = "use";
const string JoystickNow = "The joystick is now turned ";
const string ComputerWill = "\\The computer will ";
const string InputFrom = " input from";
const string JoystickDuring = "\\your joystick during hunting and ";
const string FloatingGames = "\\floating games.";
const string OregonTrailTitle = "The Oregon Trail";
const string VersionText = "Version 2.0";
const string ManagementTitle = "Management Options";
const string ManagementMenu =
    "You may:\\\\  1. See the current Top Ten list\\  2. See the original Top Ten list\\  3. Erase the current "
    "Top Ten list\\  4. Erase the tombstone messages\\  5. Erase saved games\\  6. Turn joystick ";
const string OnWord = "on";
const string OffWord = "off";
const string ManagementFooter = "  7. Calibrate joystick\\  8. Return to the main menu\\\\";
const string ManagementChoices = "1-8";
const string CurrentTopTenTitle = "Current Top Ten list";
const string OriginalTopTenTitle = "Original Top Ten list";

// --- Shared UGlobals / UPCX aliases -------------------------------------
inline Byte& QuitRequested = uglobals::G_1520[0];
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Boolean& JoystickEnabled = reinterpret_cast<Boolean&>(uglobals::G_1411[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& TextX = reinterpret_cast<Word&>(uglobals::G_157E[0]);
inline Word& TextY = reinterpret_cast<Word&>(uglobals::G_1580[0]);
inline Word& JoyLeft = reinterpret_cast<Word&>(uglobals::G_1542[0]);
inline Word& JoyRight = reinterpret_cast<Word&>(uglobals::G_1544[0]);
inline Word& JoyUp = reinterpret_cast<Word&>(uglobals::G_1546[0]);
inline Word& JoyDown = reinterpret_cast<Word&>(uglobals::G_1548[0]);
inline uui::TScoreTable& DefaultHighScores = reinterpret_cast<uui::TScoreTable&>(upcx::G_0750[0]);
inline uui::TScoreTable& CurrentHighScores = reinterpret_cast<uui::TScoreTable&>(uglobals::G_1674[0]);
inline uui::TSaveRecord& EmptyGameRecord = reinterpret_cast<uui::TSaveRecord&>(upcx::G_0BC0[0]);
inline string& ChoicePrompt = reinterpret_cast<string&>(upcx::G_0684[0]);
inline string& PositionPrompt = reinterpret_cast<string&>(upcx::G_0638[0]);

void ManagementOptions();

} // namespace uoptions
