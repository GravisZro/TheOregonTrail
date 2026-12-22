#pragma once

// Direct C++ translation of pascal/v2.0/UHUNT.PAS (image 0x06060).
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "pascal/bridge.h"
#include "pascal/uimage.h"

namespace uhunt
{
using namespace pascal;

struct TPosition
{
  Byte Kind;
  Integer X, Y, W, H;
};

struct TTarget
{
  Byte PosIndex;
  Integer FrameBase;
  Byte FrameOff;
  ShortInt Direction;
  Integer VX, VY;
  Integer Value;
};

struct TVelocity
{
  Integer DX, DY;
};

struct TPoint
{
  Integer X, Y;
};

struct TSpawnRec
{
  Byte A, B;
  Integer C, D;
};

struct TRegionChoice
{
  Byte Bytes[6];
};

// --- UPCX constant aliases (DS:0x007A..) --------------------------------
inline Byte& FacingLeft = upcx::G_0342[0];
inline Byte& FacingRight = upcx::G_0343[0];
inline TVelocity* DirectionVelocity = reinterpret_cast<TVelocity*>(upcx::G_0344) + 4;
inline TFrameRect* HunterFrames = reinterpret_cast<TFrameRect*>(upcx::G_007A) + 12;
inline TFrameRect (&AnimalInitial)[17] = reinterpret_cast<TFrameRect(&)[17]>(upcx::G_013A[0]);
inline TFrameRect (&AnimalFrames)[48] = reinterpret_cast<TFrameRect(&)[48]>(upcx::G_01C2[0]);
inline TPoint* BulletOffsets = reinterpret_cast<TPoint*>(upcx::G_0382) + 4;
inline TSpawnRec (&SpawnTable)[6] = reinterpret_cast<TSpawnRec(&)[6]>(upcx::G_03A2[0]);
inline TRegionChoice (&RegionChoices)[5] = reinterpret_cast<TRegionChoice(&)[5]>(upcx::G_0364[0]);
inline TFrameRect& SuppliesRect = reinterpret_cast<TFrameRect&>(upcx::G_0DC0[0]);
inline String<27>& PressSpaceText = reinterpret_cast<String<27>&>(upcx::G_0664[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);

// --- Shared UGlobals aliases --------------------------------------------
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Byte& SoundFlag = uglobals::G_1410[0];
inline Byte& QuitRequested = uglobals::G_1520[0];
inline Integer& CurrentLandmark = reinterpret_cast<Integer&>(uglobals::G_15EA[0]);
inline Byte& Region = uglobals::G_172C[0];
inline Integer& FoodTotal = reinterpret_cast<Integer&>(uglobals::G_15CA[0]);
inline Integer& Ammo = reinterpret_cast<Integer&>(uglobals::G_15CD[0]);
inline LongInt& TimerTicks = reinterpret_cast<LongInt&>(uglobals::G_153E[0]);
inline Pointer& SoundPtrA = reinterpret_cast<Pointer&>(uglobals::G_153A[0]);
inline Pointer& SoundPtrB = reinterpret_cast<Pointer&>(uglobals::G_1536[0]);
inline Byte& Flag154B = uglobals::G_154B[0];
inline Byte& Flag154C = uglobals::G_154C[0];
inline Pointer& HunterImage = reinterpret_cast<Pointer&>(uglobals::G_1400[0]);
inline Pointer& TerrainImage = reinterpret_cast<Pointer&>(uglobals::G_1404[0]);
inline Pointer& AnimalsImage = reinterpret_cast<Pointer&>(uglobals::G_1408[0]);
inline Pointer& SuppliesImage = reinterpret_cast<Pointer&>(uglobals::G_140C[0]);

void HuntForFood();

} // namespace uhunt
