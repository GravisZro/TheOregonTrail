#pragma once

// Direct C++ translation of pascal/v2.0/OREGON.PAS (main program/module
// 0x00000).  The begin/end body becomes oregon::main(); the unit keeps the
// Pascal uses order and the shared data-segment aliases.

#include "pascal/bridge.h"
#include "pascal/uui.h"
#include "pascal/uimage.h"

namespace oregon
{
using namespace pascal;

// --- Pascal constants ---------------------------------------------------
inline const char* MainMenuText =
    "You may:\\\\  1. Travel the trail\\  2. Learn about the trail\\"
    "  3. See the Oregon Top Ten\\  4. Turn sound ";
inline const char* SoundOffText = "off";
inline const char* SoundOnText = "on";
inline const char* MenuFooter = "  5. Choose Management Options\\  6. End\\\\";
inline const char* ChoiceChars = "1-6";
inline const char* TurnedOnText = "on.";
inline const char* TurnedOffText = "off.";
inline const char* SoundPrefix = "The sound is now turned ";
inline const char* SoundHelp =
    "You may turn the sound on or\\off during the program by\\"
    "pressing Control-S.";

// --- Shared data-segment state used by this module ----------------------
inline string& LocationPrompt = reinterpret_cast<string&>(upcx::G_0684[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Boolean& SoundEnabled = reinterpret_cast<Boolean&>(uglobals::G_1410[0]);
inline Word& EscapeCount = reinterpret_cast<Word&>(uglobals::G_1412[0]);
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Byte& QuitRequested = uglobals::G_1520[0];
inline Word& Choice = reinterpret_cast<Word&>(uglobals::G_1554[0]);
inline String<12>& StatusText = reinterpret_cast<String<12>&>(uglobals::G_1558[0]);
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& EndCursorX = reinterpret_cast<Word&>(uglobals::G_157E[0]);
inline Word& EndCursorY = reinterpret_cast<Word&>(uglobals::G_1580[0]);
inline Byte& WaitAbortFlag = uglobals::G_1586[0];
inline Byte& Flag1587 = uglobals::G_1587[0];

// { 0x00000:0x010a }
void main();

} // namespace oregon
