#pragma once

// Direct C++ translation of pascal/v2.0/USETUP.PAS (image 0x0d080).
// New game setup: occupation/family/month selection, Matt's General Store,
// and the Travel-the-trail entry point including saved-game continuation.
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "pascal/bridge.h"
#include "pascal/uimage.h"
#include "pascal/uui.h"

namespace usetup
{
using namespace pascal;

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

// --- Shared UGlobals aliases -------------------------------------------
inline uui::TSaveRecord& CurrentSaveRecord = reinterpret_cast<uui::TSaveRecord&>(uglobals::G_1588[0]);
// { Shared data-segment state. }
inline String<10> (&FamilyNames)[5] = reinterpret_cast<String<10>(&)[5]>(uglobals::G_1589[0]);
inline Real (&Thresholds)[15] = reinterpret_cast<Real(&)[15]>(uglobals::G_161A[0]);
inline Word& KeyState = reinterpret_cast<Word&>(uglobals::G_1416[0]);
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Byte& QuitRequested = uglobals::G_1520[0];
inline Byte& SetupStarted = uglobals::G_1552[0];
inline Integer& MenuChoice = reinterpret_cast<Integer&>(uglobals::G_1570[0]);
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& EndCursorX = reinterpret_cast<Word&>(uglobals::G_157E[0]);
inline Word& EndCursorY = reinterpret_cast<Word&>(uglobals::G_1580[0]);
inline Word& BaseY = reinterpret_cast<Word&>(uglobals::G_1582[0]);
inline Byte& WaitAbortFlag = uglobals::G_1586[0];
inline Byte& Flag1587 = uglobals::G_1587[0];
inline Byte& Occupation = uglobals::G_1588[0];
inline Byte& CurrentDay = uglobals::G_15C0[0];
inline Byte& StartingMonth = uglobals::G_15C1[0];
inline Word& StartYear = reinterpret_cast<Word&>(uglobals::G_15C2[0]);
inline Real& OxenCount = reinterpret_cast<Real&>(uglobals::G_15C4[0]);
inline Word& FoodPounds = reinterpret_cast<Word&>(uglobals::G_15CA[0]);
inline Byte& ClothingCount = uglobals::G_15CC[0];
inline Word& Ammunition = reinterpret_cast<Word&>(uglobals::G_15CD[0]);
inline Byte& WheelParts = uglobals::G_15CF[0];
inline Byte& AxleParts = uglobals::G_15D0[0];
inline Byte& TongueParts = uglobals::G_15D1[0];
inline Real& Money = reinterpret_cast<Real&>(uglobals::G_15D2[0]);
inline Real& Real15D8 = reinterpret_cast<Real&>(uglobals::G_15D8[0]);
inline Byte (&Byte15DE)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15DE[0]);
inline Byte (&Byte15E3)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15E3[0]);
inline Byte& Byte15E8 = uglobals::G_15E8[0];
inline Byte& Byte15E9 = uglobals::G_15E9[0];
inline Word& CurrentLandmark = reinterpret_cast<Word&>(uglobals::G_15EA[0]);
inline Real& RiverVariation = reinterpret_cast<Real&>(uglobals::G_15EC[0]);
inline Real& RiverSeasonBase = reinterpret_cast<Real&>(uglobals::G_15F2[0]);
inline Byte (&Byte15F8)[18] = reinterpret_cast<Byte(&)[18]>(uglobals::G_15F8[0]);
inline Byte& Byte160A = uglobals::G_160A[0];
inline Word& Word160B = reinterpret_cast<Word&>(uglobals::G_160B[0]);
inline Word& TravelProgressFlag = reinterpret_cast<Word&>(uglobals::G_160D[0]);
inline Byte& Byte1610 = uglobals::G_1610[0];
inline Real& Real1611 = reinterpret_cast<Real&>(uglobals::G_1611[0]);
inline Byte& InputChar = uglobals::G_1796[0];
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];

void StartNewTravel();

} // namespace usetup
