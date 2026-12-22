#pragma once

// Direct C++ translation of pascal/v2.0/UHUNT.PAS (image 0x06060).
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "bridge.h"
#include "uui.h"
#include "uimage.h"

namespace uhunt
{
using namespace pascal;
using uui::TerrainImage;
using uui::SuppliesImage;
using uui::SoundFlag;
using uui::QuitRequested;
using uui::HunterImage;
using uui::CurrentLandmark;
using uui::Answer;
using uui::AnimalsImage;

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

// --- Shared game state --------------------------------------------------
  inline Byte& Region = uui::ClimateZone;
  inline Integer& FoodTotal = uui::FoodPounds;
  inline Integer& Ammo = uui::Bullets;
  inline volatile LongInt& TimerTicks = uui::TimerCounter;
  inline Pointer& SoundPtrA = uui::TimerVector;
  inline Pointer& SoundPtrB = uui::OldTimerVector;
  inline Byte& Flag154B = uui::LastButton1;
  inline Byte& Flag154C = uui::LastButton2;

void HuntForFood();

} // namespace uhunt
