#pragma once

// Direct C++ translation of pascal/v2.0/URIVER.PAS (image 0x04420).
// Reconstructed from image module 0x04420.
// River crossings: the river screen and menu, fording, caulking/floating,
// the ferry, the Shoshoni guide, waiting/camping and information pages,
// plus the crossing animation shown at the end of a successful crossing.
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "bridge.h"
#include "uimage.h"
#include "uui.h"

namespace uriver
{
using namespace pascal;
using uui::RiverVariation;
using uui::QuitRequested;
using uui::Money;
using uui::MenuChoice;
using uui::GraphicsColourFlag;
using uui::DrownedCount;
using uui::CursorY;
using uui::CursorX;
using uui::CurrentLandmark;
using uui::ClothingCount;
using uui::Answer;

// TClipRect = UImage.TClipRect;
using TClipRect = uimage::TClipRect;

struct TRiverInfo
{
  Integer DepthBase;
  Integer WidthBase;
  Integer RiskBase;
  Integer ForDHazard;
  Integer ExtraValue;
};

// --- UPCX globals (DS:0x0032..) -----------------------------------------
inline TClipRect (&AnimRects)[4] = reinterpret_cast<TClipRect(&)[4]>(upcx::G_005A[0]);
inline TRiverInfo (&RiverInfo)[4] = reinterpret_cast<TRiverInfo(&)[4]>(upcx::G_0032[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);
inline string& LocationPrompt = reinterpret_cast<string&>(upcx::G_0684[0]);

// --- Shared game state --------------------------------------------------
// { Shared data-segment variables used by this unit. }
  inline Byte& WaitAbortFlag = uui::PartyAbort;
  inline Word& TravelProgressFlag = reinterpret_cast<Word&>(uui::MilesSinceLandmark);
  inline Byte& TravelEventFlag = uui::AtLandmarkFlag;

void RiverCrossing();

} // namespace uriver
