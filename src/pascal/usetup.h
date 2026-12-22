#pragma once

// Direct C++ translation of pascal/v2.0/USETUP.PAS (image 0x0d080).
// New game setup: occupation/family/month selection, Matt's General Store,
// and the Travel-the-trail entry point including saved-game continuation.
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "bridge.h"
#include "uimage.h"
#include "uui.h"

namespace usetup
{
using namespace pascal;
using uui::SetupStarted;
using uui::RiverVariation;
using uui::QuitRequested;
using uui::OxenCount;
using uui::Money;
using uui::MenuChoice;
using uui::GraphicsColourFlag;
using uui::FoodPounds;
using uui::CursorY;
using uui::CursorX;
using uui::CurrentSaveRecord;
using uui::CurrentLandmark;
using uui::ClothingCount;
using uui::Answer;

using TClipRect = uimage::TClipRect;
using TName18 = String<18>;

// --- UPCX aliases -------------------------------------------------------
inline String<5> (&SuggestedNames)[10] = reinterpret_cast<String<5>(&)[10]>(upcx::G_05FA[0]);
inline Word& StoreX = reinterpret_cast<Word&>(upcx::G_0636[0]);
inline TClipRect (&ImageRects)[6] = reinterpret_cast<TClipRect(&)[6]>(upcx::G_0DA8[0]);
inline uui::TSaveRecord& EmptySaveRecord = reinterpret_cast<uui::TSaveRecord&>(upcx::G_0BC0[0]);
inline string& LocationPrompt = reinterpret_cast<string&>(upcx::G_0684[0]);
inline Word& FrameLeft = reinterpret_cast<Word&>(upcx::G_069C[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);

// --- Shared game state --------------------------------------------------
// { Shared data-segment state. }
  inline String<10> (&FamilyNames)[5] = uui::PartyNames;
  inline Real (&Thresholds)[15] = uui::EventThreshold;
  inline Word& KeyState = uui::InputResult;
  inline Word& EndCursorX = uui::SaveX;
  inline Word& EndCursorY = uui::SaveY;
  inline Word& BaseY = uui::TextTop;
  inline Byte& WaitAbortFlag = uui::PartyAbort;
  inline Byte& Flag1587 = uui::WinFlag;
  inline Byte& Occupation = reinterpret_cast<Byte&>(uui::CurrentSaveRecord);
  inline Byte& CurrentDay = uui::Day;
  inline Byte& StartingMonth = uui::Month;
  inline Word& StartYear = reinterpret_cast<Word&>(uui::Year);
  inline Word& Ammunition = reinterpret_cast<Word&>(uui::Bullets);
  inline Byte& WheelParts = uui::WagonWheels;
  inline Byte& AxleParts = uui::WagonAxles;
  inline Byte& TongueParts = uui::WagonTongues;
  inline Real& Real15D8 = uui::Health;
  inline Byte (&Byte15DE)[5] = uui::PartyStatus;
  inline Byte (&Byte15E3)[5] = uui::PartyDays;
  inline Byte& Byte15E8 = reinterpret_cast<Byte&>(uui::Pace);
  inline Byte& Byte15E9 = reinterpret_cast<Byte&>(uui::Rations);
  inline Real& RiverSeasonBase = uui::RiverLevel;
  inline Byte (&Byte15F8)[18] = uui::VisitedLandmarks;
  inline Byte& Byte160A = uui::VisitedCount;
  inline Word& Word160B = reinterpret_cast<Word&>(uui::TotalMiles);
  inline Word& TravelProgressFlag = reinterpret_cast<Word&>(uui::MilesSinceLandmark);
  inline Byte& Byte1610 = uui::NextLandmark;
  inline Real& Real1611 = uui::HealthTrend;
  inline Byte& InputChar = uui::SoundKey;

void StartNewTravel();

} // namespace usetup
