#pragma once

// Direct C++ translation of pascal/v2.0/OREGON.PAS (main program/module
// 0x00000).  The begin/end body becomes oregon::main(); the unit keeps the
// Pascal uses order and the shared data-segment aliases.

#include "bridge.h"
#include "uui.h"
#include "uimage.h"

namespace oregon
{
using namespace pascal;
using uui::QuitRequested;
using uui::CursorY;
using uui::CursorX;
using uui::Choice;
using uui::Answer;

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
  inline Boolean& SoundEnabled = reinterpret_cast<Boolean&>(uui::SoundFlag);
  inline Word& EscapeCount = uui::EscCount;
  inline String<12>& StatusText = uui::SettingsName;
  inline Word& EndCursorX = uui::SaveX;
  inline Word& EndCursorY = uui::SaveY;
  inline Byte& WaitAbortFlag = uui::PartyAbort;
  inline Byte& Flag1587 = uui::WinFlag;

// { 0x00000:0x010a }
void main();

} // namespace oregon
