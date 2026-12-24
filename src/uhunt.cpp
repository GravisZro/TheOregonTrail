#include "uhunt.h"

#include "lib/render.h"

namespace uhunt
{

void HuntForFood()
{
  using namespace graph;
  using namespace crt;

  LongInt FrameCounter;
  Byte Facing[4];
  Integer Meat;
  Byte BulletActive;
  TPosition Bullet;
  Integer BulletDX;
  Integer BulletDY;
  Byte BulletHit;
  TTarget Hunter;
  Integer FrameTimer;
  Integer KeyTimer;
  Integer Periods[4];
  Integer BulletTimer;
  Byte Walking;
  Integer TurnAmount;
  Byte AimFacing;
  Boolean CanHunt0, CanHunt1, CanHunt2;
  TTarget Targets[3];
  Integer SpawnTimers[3];
  Byte TargetActiveArr[4];
  Byte* TargetActive = TargetActiveArr + 1;
  TPosition Positions[18];
  Integer PadWord;
  string MessageText;
  string SuffixText;
  Byte DebugFlag;

  // 0x06060:0x0131
  auto CheckCollision = [&](Integer Index, Integer& Hit) -> Byte
  {
    Byte Result = 0;
    Integer I;
    Integer R1X1, R1X2, R1Y1, R1Y2;
    Integer R2X1, R2X2, R2Y1, R2Y2;

    // 0x06060:0x0000
    auto Overlap = [&](Integer Index1, Integer Index2) -> Boolean
    {
      Boolean Separated;
      R1X1 = Positions[Index1].X;
      R1X2 = Positions[Index1].X + Positions[Index1].W;
      R1Y1 = Positions[Index1].Y;
      R1Y2 = Positions[Index1].Y + Positions[Index1].H;
      R2X1 = Positions[Index2].X;
      R2X2 = Positions[Index2].X + Positions[Index2].W;
      R2Y1 = Positions[Index2].Y;
      R2Y2 = Positions[Index2].Y + Positions[Index2].H;
      Separated = (R2X2 < R1X1) || (R1X2 < R2X1) || (R2Y2 < R1Y1) || (R1Y2 < R2Y1);
      return !Separated;
    };

    // Overlap() writes R2 from the second index; initialise it to the
    // entity under test so the screen-edge check is valid even when no
    // other sprite is occupied.
    R2X1 = Positions[Index].X;
    R2X2 = Positions[Index].X + Positions[Index].W;
    R2Y1 = Positions[Index].Y;
    R2Y2 = Positions[Index].Y + Positions[Index].H;

    for (I = 0; I <= 16; ++I)
    {
      if ((Index != I) && (Positions[I].Kind != 0) && Overlap(I, Index))
      {
        Result = Positions[I].Kind;
        Hit = I;
        return Result;
      }
    }
    if ((R2X1 < 0) || (R2X2 > 319) || (R2Y1 < 0) || (R2Y2 > 199))
      Result = 4;
    return Result;
  };

  // 0x06060:0x0201
  auto ApplyFacing = [&](TTarget& Target, Integer Slot)
  {
    Byte Dummy;
    (void)Dummy;
    if (Target.Direction == 0)
      return;
    if (Target.Direction == -4)
      return;
    if (((Target.Direction < 0) && (Facing[Slot] == FacingRight)) ||
        ((Target.Direction > 0) && (Facing[Slot] == FacingLeft)))
    {
      if (Facing[Slot] == FacingLeft)
        Target.FrameBase = Target.FrameBase - 24;
      else
        Target.FrameBase = Target.FrameBase + 24;
      Facing[Slot] = Ord(Facing[Slot] == 0);
    }
  };

  // 0x06060:0x02C9
  auto UpdateVelocity = [&]()
  {
    Byte Dummy;
    (void)Dummy;
    Hunter.VX = DirectionVelocity[Hunter.Direction].DX;
    Hunter.VY = DirectionVelocity[Hunter.Direction].DY;
  };

  // 0x06060:0x03BF
  auto ShowHuntingInstructions = [&]()
  {
    uui::CenteredText("Hunting Instructions", 0xA0, 9);
    uui::PascalText(0x14, 0x21, "Enter Key\\\\\\\\\\\\\\\\\\\\\\\\\\Space Bar");
    uui::PascalText(0x78, 0x21, "To start or stop walking\\\\\\To point the rifle\\(novice hunters)\\\\\\\\To point the rifle\\(expert hunters)\\\\\\\\To fire the rifle");
    uimage::DrawImage(TerrainImage, AnimalInitial[15], 0x1C, 0x59);
    uimage::DrawImage(TerrainImage, AnimalInitial[16], 0x27, 0x3B);
    uui::WaitSpace();
    if (QuitRequested != 0)
      return;
    ClearDevice();
  };

  // 0x06060:0x05AE
  auto StartGame = [&]()
  {
    Integer Pad1;
    Byte NumAnimals;
    TRegionChoice Choices;
    Integer Pad2, Pad3;
    Integer AnimalType;
    Integer I;
    Char Key;
    (void)Pad1;
    (void)Pad2;
    (void)Pad3;
    (void)Key;

    // 0x06060:0x044C
    auto PlaceEntity = [&](Integer PosIndex, Integer FrameIndex)
    {
      LongInt Pad;
      Integer Hit;
      (void)Pad;
      TPosition& Pos = Positions[PosIndex];
      if (PosIndex == 0)
      {
        Pos.W = HunterFrames[FrameIndex].W;
        Pos.H = HunterFrames[FrameIndex].H;
      }
      else
      {
        Pos.W = AnimalInitial[FrameIndex].W;
        Pos.H = AnimalInitial[FrameIndex].H;
      }
      do
      {
        Pos.X = static_cast<Integer>(uui::RandomInt(318 - Pos.W));
        Pos.X = Pos.X + Ord(Odd(Pos.X));
        Pos.X = Pos.X + (Pos.X % 4);
        Pos.Y = static_cast<Integer>(uui::RandomInt(199 - Pos.H));
      } while (CheckCollision(PosIndex, Hit) != 0);
      if (PosIndex == 0)
        uimage::DrawImage(HunterImage, HunterFrames[FrameIndex], Pos.X, Pos.Y);
      else
        uimage::DrawImage(TerrainImage, AnimalInitial[FrameIndex], Pos.X, Pos.Y);
    };

    NumAnimals = static_cast<Byte>(uui::RandomInt(4) + 5);
    for (I = 0; I <= 16; ++I)
      Positions[I].Kind = 0;
    Choices = RegionChoices[Region];
    CanHunt0 = (CurrentLandmark > 3) && (CurrentLandmark < 13);
    CanHunt1 = CurrentLandmark > 6;
    CanHunt2 = CurrentLandmark < 7;
    for (I = 0; I <= 1; ++I)
      Facing[I] = FacingRight;
    for (I = 1; I <= NumAnimals; ++I)
    {
      AnimalType = Choices.Bytes[uui::RandomInt(6)];
      Positions[I + 2].Kind = 2;
      PlaceEntity(I + 2, AnimalType);
    }
    uimage::FreeImage(TerrainImage);
    uimage::LoadImage("hunter.pcc", HunterImage);
    Hunter.PosIndex = 0;
    Hunter.Direction = static_cast<ShortInt>(uui::RandomInt(8) - 4);
    Hunter.FrameBase = Hunter.Direction * 3;
    Hunter.FrameOff = 0;
    Walking = 0;
    UpdateVelocity();
    Positions[0].Kind = 1;
    Positions[17].Kind = 1;
    PlaceEntity(0, Hunter.FrameBase);
    TurnAmount = 0;
    BulletActive = 0;
    Bullet.W = 2;
    Bullet.H = 2;
    Periods[0] = 9;
    Periods[1] = 6;
    Periods[2] = 6;
    Periods[3] = 4;
    TargetActive[0] = 0;
    Meat = 0;
    while (KeyPressed())
      Key = ReadKey();
    Flag154B = 0;
    Flag154C = 0;
    DebugFlag = 0;
    FrameCounter = 0;
  };

  // 0x06060:0x0881
  auto MoveEntity = [&](Integer Delta, TTarget& Entity, Byte& Collision)
  {
    Integer Hit;
    Integer NewX, NewY, NewRight, NewBottom;
    Integer OldX, OldY, OldRight, OldBottom;

    // 0x06060:0x07E8
    auto Min = [](Integer A, Integer B) -> Integer
    {
      return A <= B ? A : B;
    };
    // 0x06060:0x0815
    auto Max = [](Integer A, Integer B) -> Integer
    {
      return A >= B ? A : B;
    };
    // 0x06060:0x0842
    auto EmitFillBlack = [](Integer X1, Integer Y1, Integer X2, Integer Y2)
    {
      if ((X1 >= X2) || (Y1 >= Y2))
        return;
      SetFillStyle(1, 0);
      Bar(X1, Y1, X2, Y2);
    };

    OldX = Positions[Entity.PosIndex].X;
    OldY = Positions[Entity.PosIndex].Y;
    OldRight = OldX + Positions[Entity.PosIndex].W;
    OldBottom = OldY + Positions[Entity.PosIndex].H;
    NewX = OldX + Entity.VX;
    NewY = OldY + Entity.VY;
    if (Delta > 0)
    {
      ApplyFacing(Entity, Delta);
      NewX = NewX + Ord(Odd(NewX));
    }
    NewRight = Positions[Entity.PosIndex].W + NewX;
    NewBottom = Positions[Entity.PosIndex].H + NewY;
    Positions[17].Kind = Positions[Entity.PosIndex].Kind;
    Positions[17].X = NewX;
    Positions[17].Y = NewY;
    Positions[17].W = Positions[Entity.PosIndex].W;
    Positions[17].H = Positions[Entity.PosIndex].H;
    Positions[Entity.PosIndex].Kind = 0;
    Collision = CheckCollision(17, Hit);
    Positions[Entity.PosIndex].Kind = Positions[17].Kind;
    if (Collision != 0)
      return;
    if (OldX < NewX)
      EmitFillBlack(OldX, Min(OldY, NewY), NewX - 1, Max(OldBottom, NewBottom));
    if (OldX > NewX)
      EmitFillBlack(NewRight, Min(OldY, NewY), OldRight, Max(OldBottom, NewBottom));
    if (OldY < NewY)
      EmitFillBlack(Min(OldX, NewX), OldY, Max(OldRight, NewRight), NewY);
    if (OldY > NewY)
      EmitFillBlack(Min(OldX, NewX), NewBottom, Max(OldRight, NewRight), OldBottom);
    if (Entity.PosIndex == 0)
      uimage::DrawImage(HunterImage, HunterFrames[Entity.FrameOff + Entity.FrameBase], NewX, NewY);
    else
      uimage::DrawImage(AnimalsImage, AnimalFrames[Entity.FrameOff + Entity.FrameBase], NewX, NewY);
    Positions[Entity.PosIndex].X = NewX;
    Positions[Entity.PosIndex].Y = NewY;
  };

  // 0x06060:0x0B8C
  auto DrawBullet = [&](Integer Color)
  {
    PutPixel(Bullet.X, Bullet.Y, Color);
    PutPixel(Bullet.X + 1, Bullet.Y, Color);
    PutPixel(Bullet.X, Bullet.Y - 1, Color);
    PutPixel(Bullet.X + 1, Bullet.Y - 1, Color);
  };

  // 0x06060:0x0C0D
  auto StepBullet = [&](Byte& Collision, Integer& Hit)
  {
    Collision = 0;
    DrawBullet(0);
    Bullet.X = Bullet.X + BulletDX;
    Bullet.Y = Bullet.Y + BulletDY;
    if ((Bullet.X < 0) || (Bullet.X > 318) || (Bullet.Y < 1) || (Bullet.Y > 199))
      BulletActive = 0;
    else
    {
      Positions[17] = Bullet;
      Collision = CheckCollision(17, Hit);
      if (Collision == 0)
        DrawBullet(3);
    }
  };

  // 0x06060:0x0CCE
  auto Fire = [&]()
  {
    Byte Dummy;
    (void)Dummy;
    if ((BulletActive != 0) || (Ammo <= 0))
      return;
    BulletActive = 1;
    BulletTimer = Periods[3];
    Ammo = Ammo - 1;
    BulletDX = Hunter.VX * 2;
    BulletDY = Hunter.VY * 2;
    Bullet.X = Positions[0].X + BulletOffsets[Hunter.Direction].X;
    Bullet.Y = Positions[0].Y + BulletOffsets[Hunter.Direction].Y;
    DrawBullet(3);
    if (SoundFlag != 0)
    {
      Sound(Bullet.Y + 50);
      Delay(10);
      NoSound();
    }
  };

  // 0x06060:0x0DA4
  auto TurnStep = [&]()
  {
    Integer NewDir;
    TFrameRect Rect;
    if (AimFacing == FacingLeft)
      NewDir = Hunter.Direction + 1;
    else
      NewDir = Hunter.Direction - 1;
    if (NewDir < -4)
      NewDir = 3;
    if (NewDir > 3)
      NewDir = -4;
    Hunter.Direction = static_cast<ShortInt>(NewDir);
    Hunter.FrameBase = Hunter.Direction * 3;
    Hunter.FrameOff = 0;
    UpdateVelocity();
    Rect = HunterFrames[Hunter.FrameOff + Hunter.FrameBase];
    uimage::DrawImage(HunterImage, Rect, Positions[Hunter.PosIndex].X, Positions[Hunter.PosIndex].Y);
  };

  // 0x06060:0x0E98
  auto WalkStep = [&]()
  {
    Byte Collision;
    MoveEntity(-1, Hunter, Collision);
    if (Collision == 0)
      Hunter.FrameOff = static_cast<Byte>((Hunter.FrameOff + 1) % 3);
    else
      Walking = 0;
  };

  // 0x06060:0x0EEC
  auto AimStep = [&](Integer NewDir)
  {
    Integer Diff;
    Diff = Hunter.Direction - NewDir;
    if (((Diff > 0) && (Diff < 4)) || (Diff < -4))
      AimFacing = FacingRight;
    else
      AimFacing = FacingLeft;
    Diff = Abs(Diff);
    if (Diff < 4)
      TurnAmount = Diff;
    else
      TurnAmount = 8 - Diff;
  };

  // 0x06060:0x0F61
  auto HandleKey = [&]()
  {
    Char Key;
    uui::GetKey(Key);
    if (QuitRequested != 0)
      return;
    switch (static_cast<unsigned char>(Key))
    {
      case 13:
        Walking = Ord(Walking == 0);
        break;
      case '<':
      case ',':
        TurnAmount = 1;
        AimFacing = FacingLeft;
        break;
      case '>':
      case '.':
        TurnAmount = 1;
        AimFacing = FacingRight;
        break;
      case ' ':
        Fire();
        break;
      case 200:
      case '8':
        AimStep(-4);
        break;
      case 199:
      case '7':
        AimStep(-3);
        break;
      case 203:
      case '4':
        AimStep(-2);
        break;
      case 207:
      case '1':
        AimStep(-1);
        break;
      case 208:
      case '2':
        AimStep(0);
        break;
      case 209:
      case '3':
        AimStep(1);
        break;
      case 205:
      case '6':
        AimStep(2);
        break;
      case 201:
      case '9':
        AimStep(3);
        break;
      case 16:
        DebugFlag = Ord(DebugFlag == 0);
        break;
    }
  };

  // 0x06060:0x10B2
  auto TargetStep = [&](Byte Slot)
  {
    Byte Collision;
    MoveEntity(Slot, Targets[Slot], Collision);
    if (Collision == 0)
      Targets[Slot].FrameOff = static_cast<Byte>((Targets[Slot].FrameOff + 1) % 3);
    else if (Collision == 4)
    {
      Positions[Slot].Kind = 0;
      TargetActive[Slot] = 0;
      Periods[Slot] = 50;
      uui::ClearRegion(Positions[Slot].X, Positions[Slot].Y, Positions[Slot].X + Positions[Slot].W,
                       Positions[Slot].Y + Positions[Slot].H);
    }
    else
    {
      Targets[Slot].VX = -Targets[Slot].VX;
      Targets[Slot].Direction = -Targets[Slot].Direction;
      Targets[Slot].VY = static_cast<Integer>(uui::RandomInt(5) - 2);
    }
  };

  // 0x06060:0x11ED
  auto SpawnTarget = [&](Byte Slot)
  {
    Integer Hit;
    Integer AnimalType;
    Boolean Ok;
    if ((TargetActive[0] >= 4) || (uui::RandomInt(100) > 6))
      return;
    do
    {
      Ok = true;
      AnimalType = uui::RandomInt(6);
      switch (AnimalType)
      {
        case 0:
          if (!CanHunt0)
            Ok = false;
          break;
        case 1:
          if (!CanHunt1)
            Ok = false;
          break;
        case 2:
          if (!CanHunt2)
            Ok = false;
          break;
      }
    } while (!Ok);

    TSpawnRec& Spawn = SpawnTable[AnimalType];
    Periods[Slot] = static_cast<Integer>(uui::RandomInt(Spawn.B) + Spawn.A);
    SpawnTimers[Slot] = Periods[Slot];
    Targets[Slot].Value = static_cast<Integer>(uui::RandomInt(Spawn.D) + Spawn.C);
    Targets[Slot].PosIndex = Slot;
    Targets[Slot].FrameBase = AnimalType * 4;
    Facing[Slot] = FacingRight;
    Targets[Slot].FrameOff = 0;
    Positions[Slot].W = AnimalFrames[Targets[Slot].FrameBase].W;
    Positions[Slot].H = AnimalFrames[Targets[Slot].FrameBase].H;
    Ok = false;
    do
    {
      if (uui::RandomInt(2) == 1)
      {
        Targets[Slot].VX = -4;
        Positions[Slot].X = 316 - Positions[Slot].W;
        Targets[Slot].Direction = -2;
      }
      else
      {
        Targets[Slot].VX = 4;
        Positions[Slot].X = 0;
        Targets[Slot].Direction = 2;
      }
      Targets[Slot].VY = static_cast<Integer>(uui::RandomInt(5) - 2);
      Positions[Slot].Y = static_cast<Integer>(uui::RandomInt(199 - Positions[Slot].H));
      if (CheckCollision(Slot, Hit) == 0)
        Ok = true;
    } while (!Ok);
    TargetActive[Slot] = 1;
    Positions[Slot].Kind = 3;
    ApplyFacing(Targets[Slot], Slot);
    uimage::DrawImage(AnimalsImage, AnimalFrames[Targets[Slot].FrameBase], Positions[Slot].X, Positions[Slot].Y);
  };

  // 0x06060:0x1480
  auto FrameStep = [&]()
  {
    Integer I;
    Integer HitIndex;
    Integer Elapsed;
    TFrameRect Rect;
    Byte Dummy;
    (void)Dummy;

    FrameTimer = Periods[0];
    KeyTimer = 5;
    for (I = 1; I <= 2; ++I)
    {
      SpawnTimers[I] = Periods[I];
      TargetActive[I] = 0;
    }
    Elapsed = 0;
    do
    {
      KeyTimer = KeyTimer - 1;
      if (KeyTimer == 0)
      {
        HandleKey();
        if (QuitRequested != 0)
          return;
        if (TurnAmount > 0)
        {
          TurnStep();
          TurnAmount = TurnAmount - 1;
        }
        KeyTimer = 5;
      }
      FrameTimer = FrameTimer - 1;
      if (FrameTimer == 0)
      {
        FrameTimer = Periods[0];
        if (Walking != 0)
          WalkStep();
      }
      BulletTimer = BulletTimer - 1;
      if (BulletActive != 0)
      {
        if (BulletTimer <= 0)
        {
          BulletTimer = Periods[3];
          StepBullet(BulletHit, HitIndex);
          if (BulletHit != 0)
            BulletActive = 0;
          if (BulletHit == 3)
          {
            I = 6;
            do
            {
              I = I + 1;
            } while (Positions[I].Kind != 0);
            Positions[I] = Positions[HitIndex];
            Positions[I].Kind = 2;
            TargetActive[HitIndex] = 0;
            Positions[HitIndex].Kind = 0;
            if (Odd(Positions[I].X))
            {
              SetColor(0);
              Line(Positions[I].X, Positions[I].Y, Positions[I].X, Positions[I].Y + Positions[I].H);
              Positions[I].X = Positions[I].X + 1;
            }
            Rect = AnimalFrames[Targets[HitIndex].FrameBase + 3];
            uimage::DrawImage(AnimalsImage, Rect, Positions[I].X, Positions[I].Y);
            Meat = Meat + Targets[HitIndex].Value;
            TargetActive[0] = TargetActive[0] + 1;
          }
        }
      }
      for (I = 1; I <= 2; ++I)
      {
        SpawnTimers[I] = SpawnTimers[I] - 1;
        if (SpawnTimers[I] == 0)
        {
          if (TargetActive[I] != 0)
            TargetStep(I);
          else
            SpawnTarget(I);
        }
        if (SpawnTimers[I] <= 0)
          SpawnTimers[I] = Periods[I];
      }
      FrameCounter = FrameCounter + 1;
      if (FrameCounter % 7 == 0)
      {
        while (TimerTicks < 1)
        {
        }
        Elapsed = Elapsed + TimerTicks;
        TimerTicks = 0;
      }
    } while ((QuitRequested == 0) && (Elapsed <= 564.2));
  };

  if (QuitRequested != 0)
    return;
  ClearDevice();
  uimage::LoadImage("terrain.pcc", TerrainImage);
  ShowHuntingInstructions();
  if (QuitRequested != 0)
  {
    uimage::FreeImage(TerrainImage);
    return;
  }
  StartGame();
  TimerTicks = 0;
  uimage::LoadImage("animals.pcc", AnimalsImage);
  umem::SetInterruptVector(0x1C, SoundPtrA);
  FrameStep();
  umem::SetInterruptVector(0x1C, SoundPtrB);
  uimage::FreeImage(AnimalsImage);
  uimage::FreeImage(HunterImage);
  if (QuitRequested != 0)
    return;
  if (Meat >= 3)
    Meat = Trunc(Meat / 2.0);
  if (Meat == 0)
    MessageText = "You were unable to shoot any food.";
  else
  {
    Str(Meat, MessageText);
    if (Meat == 1)
      SuffixText = "";
    else
      SuffixText = "s";
    MessageText = string("From the animals you shot, you got ") + MessageText + " pound" + SuffixText +
                  " of meat.  ";
    if (FoodTotal >= 2000)
    {
      MessageText = MessageText + "However, your wagon is full.";
      Meat = 0;
    }
    else
    {
      if (FoodTotal + Meat > 2000)
      {
        Meat = 2000 - FoodTotal;
        if (Meat <= 100)
        {
          Str(Meat, SuffixText);
          MessageText = MessageText + "However, your wagon will only hold another " + SuffixText +
                        " pounds of food.";
        }
      }
      if (Meat > 100)
      {
        Meat = 100;
        MessageText = MessageText + "However, you were only able to carry 100 pounds back to the wagon.";
      }
    }
  }
  ClearDevice();
  uimage::LoadImage("supplies.pcc", SuppliesImage);
  uimage::DrawImage(SuppliesImage, SuppliesRect, 0x14, 0xB4 - SuppliesRect.H);
  uimage::FreeImage(SuppliesImage);
  MessageText = uui::WrapText(0xF0, MessageText);
  uui::PascalText(ScreenMargin, 0x32, MessageText);
  FoodTotal = FoodTotal + Meat;
  GotoXY(1, 0x19);
  uui::PascalTextXY(0x37, 0xC0, PressSpaceText);
  render::animationDelay(500);
  uui::ReadChoice(0, 0, string(" \r"), Answer);
}

} // namespace uhunt
