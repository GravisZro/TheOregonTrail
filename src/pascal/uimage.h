#pragma once

// Direct C++ translation of pascal/v2.0/UIMAGE.PAS (image module 0x14C60).
// The unit is a namespace, the records and globals keep their Pascal names,
// and the PCX/archive entry points map onto the SDL asset/render backend.

#include "pascal/bridge.h"

namespace uimage
{
using namespace pascal;

// The Pascal TClipRect variant record is the shared TFrameRect type.
using TClipRect = TFrameRect;

// { UIMAGE.PAS implementation type }
struct TPCXHeader
{
  Byte Reserved[4];
  Word XMin, YMin, XMax, YMax;
  Byte Rest[116];
};

// --- Shared UGlobals aliases --------------------------------------------
// GraphicsColourFlag (DS:0x179A) is shared with UUI and declared there.
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];
inline Word& ImageHandle = reinterpret_cast<Word&>(uglobals::G_189C[0]);
inline string& ArchiveFileName = reinterpret_cast<string&>(uglobals::G_179C[0]);

// { 0x14C60:0x007D }
void InitialiseGraphics();
// { 0x14C60:0x021A }
void LoadAndShowImage(const string& FileName, Integer X, Integer Y);
// { 0x14C60:0x0321 -- load image, write handle/pointer into ImageData. }
void LoadImage(const string& FileName, Pointer& ImageData);
// { 0x14C60:0x03EA }
void DrawImage(Pointer ImageData, TClipRect& ClipRect, Integer X, Integer Y);
// { 0x14C60:0x043C }
void FreeImage(Pointer ImageData);

} // namespace uimage
