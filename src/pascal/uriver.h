#pragma once

// Direct C++ translation of pascal/v2.0/URIVER.PAS (image 0x04420).
// Reconstructed from image module 0x04420.
// River crossings: the river screen and menu, fording, caulking/floating,
// the ferry, the Shoshoni guide, waiting/camping and information pages,
// plus the crossing animation shown at the end of a successful crossing.
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "pascal/bridge.h"
#include "pascal/uimage.h"
#include "pascal/uui.h"

namespace uriver
{
using namespace pascal;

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

// --- Shared UGlobals aliases --------------------------------------------
// { Shared data-segment variables used by this unit. }
inline Byte& QuitRequested = uglobals::G_1520[0];
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Word& MenuChoice = reinterpret_cast<Word&>(uglobals::G_1570[0]);
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& CurrentLandmark = reinterpret_cast<Word&>(uglobals::G_15EA[0]);
inline Real& RiverVariation = reinterpret_cast<Real&>(uglobals::G_15EC[0]);
inline Byte& WaitAbortFlag = uglobals::G_1586[0];
inline Byte& ClothingCount = uglobals::G_15CC[0];
inline Real& Money = reinterpret_cast<Real&>(uglobals::G_15D2[0]);
inline Word& DrownedCount = reinterpret_cast<Word&>(uglobals::G_177A[0]);
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];
inline Word& TravelProgressFlag = reinterpret_cast<Word&>(uglobals::G_160D[0]);
inline Byte& TravelEventFlag = uglobals::G_1729[0];

void RiverCrossing();

} // namespace uriver
