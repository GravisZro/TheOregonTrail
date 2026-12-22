#pragma once

// Direct C++ translation of pascal/v2.0/USAVE.PAS (image 0x0CDB0).
// Save-game flow: confirm saving, find a free slot (or erase another
// game), copy the current game record, and write GAMES.REC.

#include "pascal/bridge.h"
#include "pascal/uui.h"

namespace usave
{
using namespace pascal;

const string LeavingTitle = "Leaving the Oregon Trail";
const string SaveQuestion = "Do you want to save your game? ";
const string NoAnswer = "N";
const string NoSpaceWarning =
    "There is not enough space on the\\disk to save your game, unless\\another game is erased first.\\\\Do you "
    "want to erase another\\game? ";
const string ErasePrefix = "Erase ";
const string GameSaved = "Your game has been saved.";

// --- Shared UGlobals / UPCX aliases -------------------------------------
inline Byte& QuitRequested = uglobals::G_1520[0];
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);
inline uui::TSaveRecord& CurrentSaveRecord = reinterpret_cast<uui::TSaveRecord&>(uglobals::G_1588[0]);

// 0x0CDB0:0x00DF
void SaveGame();

} // namespace usave
