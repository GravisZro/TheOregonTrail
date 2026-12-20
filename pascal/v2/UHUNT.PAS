{$S-}
unit UHunt;

{ Reconstructed from image module 0x06060 (0x06060..0x07cdf).
  Hunting mini-game: target placement, aiming, walking, firing, animal
  animation/spawning and the post-hunt meat result. }

interface
procedure HuntForFood;

implementation

uses Crt, Graph, UUI, UImage, UMem, UGlobals;

type
  TPosition = record
    Kind: Byte;
    X, Y, W, H: Integer;
  end;

  TTarget = record
    PosIndex: Byte;
    FrameBase: Integer;
    FrameOff: Byte;
    Direction: ShortInt;
    VX, VY: Integer;
    Value: Integer;
  end;

  TVelocity = record
    DX, DY: Integer;
  end;

  TFrameRect = UImage.TFrameRect;

  TPoint = record
    X, Y: Integer;
  end;

  TSpawnRec = record
    A: Byte;
    B: Byte;
    C: Integer;
    D: Integer;
  end;

const
  NoBulletsText = 'You cannot go hunting because\you have no bullets.';

  HunterFrames: array[-12..11] of TFrameRect = (
    (X: 8; Y: 11; W: 24; H: 26),
    (X: 52; Y: 11; W: 24; H: 26),
    (X: 96; Y: 11; W: 24; H: 26),
    (X: 8; Y: 50; W: 24; H: 26),
    (X: 52; Y: 50; W: 24; H: 26),
    (X: 96; Y: 50; W: 24; H: 26),
    (X: 8; Y: 88; W: 24; H: 26),
    (X: 52; Y: 88; W: 24; H: 26),
    (X: 96; Y: 88; W: 24; H: 26),
    (X: 8; Y: 125; W: 24; H: 26),
    (X: 52; Y: 125; W: 24; H: 26),
    (X: 96; Y: 125; W: 24; H: 26),
    (X: 144; Y: 125; W: 24; H: 26),
    (X: 188; Y: 125; W: 24; H: 26),
    (X: 232; Y: 125; W: 24; H: 26),
    (X: 232; Y: 88; W: 24; H: 26),
    (X: 188; Y: 88; W: 24; H: 26),
    (X: 144; Y: 88; W: 24; H: 26),
    (X: 232; Y: 50; W: 24; H: 26),
    (X: 188; Y: 50; W: 24; H: 26),
    (X: 144; Y: 50; W: 24; H: 26),
    (X: 232; Y: 11; W: 24; H: 26),
    (X: 188; Y: 11; W: 24; H: 26),
    (X: 144; Y: 11; W: 24; H: 26)
  );

  AnimalInitial: array[0..16] of TFrameRect = (
    (X: 0; Y: 0; W: 36; H: 41),
    (X: 0; Y: 48; W: 36; H: 39),
    (X: 92; Y: 47; W: 36; H: 40),
    (X: 48; Y: 48; W: 32; H: 40),
    (X: 44; Y: 1; W: 36; H: 42),
    (X: 96; Y: 8; W: 40; H: 34),
    (X: 208; Y: 4; W: 48; H: 13),
    (X: 268; Y: 9; W: 44; H: 9),
    (X: 272; Y: 54; W: 46; H: 13),
    (X: 252; Y: 26; W: 28; H: 25),
    (X: 296; Y: 27; W: 24; H: 21),
    (X: 212; Y: 28; W: 24; H: 19),
    (X: 192; Y: 56; W: 36; H: 15),
    (X: 236; Y: 56; W: 32; H: 14),
    (X: 236; Y: 56; W: 32; H: 14),
    (X: 144; Y: 1; W: 56; H: 48),
    (X: 144; Y: 63; W: 36; H: 14)
  );

  AnimalFrames: array[0..47] of TFrameRect = (
    (X: 36; Y: 44; W: 28; H: 21),
    (X: 80; Y: 45; W: 28; H: 21),
    (X: 120; Y: 46; W: 28; H: 21),
    (X: 4; Y: 45; W: 28; H: 21),
    (X: 36; Y: 24; W: 32; H: 14),
    (X: 80; Y: 25; W: 32; H: 14),
    (X: 116; Y: 25; W: 32; H: 14),
    (X: 4; Y: 25; W: 32; H: 14),
    (X: 40; Y: 3; W: 28; H: 17),
    (X: 80; Y: 3; W: 28; H: 17),
    (X: 120; Y: 3; W: 28; H: 17),
    (X: 4; Y: 2; W: 28; H: 17),
    (X: 40; Y: 71; W: 32; H: 21),
    (X: 76; Y: 71; W: 32; H: 21),
    (X: 112; Y: 71; W: 32; H: 21),
    (X: 4; Y: 73; W: 32; H: 21),
    (X: 32; Y: 98; W: 16; H: 10),
    (X: 64; Y: 100; W: 16; H: 10),
    (X: 92; Y: 100; W: 16; H: 10),
    (X: 4; Y: 99; W: 16; H: 10),
    (X: 4; Y: 114; W: 28; H: 8),
    (X: 32; Y: 116; W: 28; H: 8),
    (X: 72; Y: 117; W: 28; H: 8),
    (X: 112; Y: 119; W: 28; H: 8),
    (X: 156; Y: 46; W: 28; H: 21),
    (X: 196; Y: 45; W: 28; H: 21),
    (X: 236; Y: 44; W: 28; H: 21),
    (X: 268; Y: 45; W: 28; H: 21),
    (X: 156; Y: 25; W: 32; H: 14),
    (X: 192; Y: 25; W: 32; H: 14),
    (X: 232; Y: 24; W: 32; H: 14),
    (X: 268; Y: 25; W: 32; H: 14),
    (X: 152; Y: 3; W: 28; H: 17),
    (X: 192; Y: 3; W: 28; H: 17),
    (X: 232; Y: 3; W: 28; H: 17),
    (X: 268; Y: 2; W: 28; H: 17),
    (X: 156; Y: 71; W: 32; H: 21),
    (X: 192; Y: 71; W: 32; H: 21),
    (X: 228; Y: 71; W: 32; H: 21),
    (X: 264; Y: 73; W: 32; H: 21),
    (X: 116; Y: 99; W: 16; H: 10),
    (X: 144; Y: 99; W: 16; H: 10),
    (X: 172; Y: 97; W: 16; H: 10),
    (X: 280; Y: 100; W: 16; H: 10),
    (X: 216; Y: 115; W: 28; H: 8),
    (X: 184; Y: 116; W: 28; H: 8),
    (X: 148; Y: 118; W: 28; H: 8),
    (X: 270; Y: 116; W: 28; H: 8)
  );

  FacingLeft: Byte = 0;
  FacingRight: Byte = 1;

  DirectionVelocity: array[-4..3] of TVelocity = (
    (DX: 0; DY: -4),
    (DX: -4; DY: -2),
    (DX: -4; DY: 0),
    (DX: -4; DY: 2),
    (DX: 0; DY: 4),
    (DX: 4; DY: 2),
    (DX: 4; DY: 0),
    (DX: 4; DY: -2)
  );

  RegionChoices: array[0..4] of array[0..5] of Byte = (
    (0, 1, 2, 6, 7, 8),
    (6, 7, 8, 6, 7, 8),
    (3, 4, 5, 12, 13, 14),
    (9, 10, 11, 12, 13, 14),
    (3, 4, 5, 3, 4, 5)
  );

  BulletOffsets: array[-4..3] of TPoint = (
    (X: 16; Y: -1),
    (X: 0; Y: -1),
    (X: 0; Y: 6),
    (X: 0; Y: 11),
    (X: 5; Y: 26),
    (X: 22; Y: 12),
    (X: 22; Y: 7),
    (X: 23; Y: 0)
  );

  SpawnTable: array[0..5] of TSpawnRec = (
    (A: 8; B: 4; C: 100; D: 40),
    (A: 8; B: 10; C: 200; D: 200),
    (A: 10; B: 4; C: 1700; D: 300),
    (A: 6; B: 4; C: 120; D: 30),
    (A: 4; B: 4; C: 2; D: 8),
    (A: 4; B: 4; C: 3; D: 4)
  );


  PressSpaceText = 'Press SPACE BAR to continue';

var
  { Shared data-segment variables used by this unit. }
  ScreenMargin: Word absolute UGlobals.G_06A0;
  Answer: string absolute UGlobals.G_158C;
  SoundFlag: Byte absolute UGlobals.G_1582;
  QuitRequested: Byte absolute UGlobals.G_1693;
  CurrentLandmark: Integer absolute UGlobals.G_185F;
  Region: Byte absolute UGlobals.G_19A0;
  FoodTotal: Integer absolute UGlobals.G_183F;
  Ammo: Integer absolute UGlobals.G_1842;
  TimerTicks: LongInt absolute UGlobals.G_16B2;
  SoundPtrA: Pointer absolute UGlobals.G_16AE;
  SoundPtrB: Pointer absolute UGlobals.G_16AA;
  Flag154B: Byte absolute UGlobals.G_16BF;
  Flag154C: Byte absolute UGlobals.G_16C0;
  HunterImage: Pointer absolute UGlobals.G_1572;
  TerrainImage: Pointer absolute UGlobals.G_1576;
  AnimalsImage: Pointer absolute UGlobals.G_157A;
  SuppliesImage: Pointer absolute UGlobals.G_157E;

procedure HuntForFood;
var
  FrameCounter: LongInt;                 { bp-04 }
  Facing: array[0..3] of Byte;           { bp-08 }
  Meat: Integer;                         { bp-0A }
  BulletActive: Byte;                    { bp-0B }
  Bullet: TPosition;                     { bp-14 }
  BulletDX: Integer;                     { bp-16 }
  BulletDY: Integer;                     { bp-18 }
  BulletHit: Byte;                       { bp-19 }
  Hunter: TTarget;                       { bp-24 }
  FrameTimer: Integer;                   { bp-26 }
  KeyTimer: Integer;                     { bp-28 }
  Periods: array[0..3] of Integer;       { bp-30 }
  BulletTimer: Integer;                  { bp-32 }
  Walking: Byte;                         { bp-33 }
  TurnAmount: Integer;                   { bp-36 }
  AimFacing: Byte;                       { bp-37 }
  CanHunt0, CanHunt1, CanHunt2: Boolean; { bp-38..3A }
  Targets: array[1..2] of TTarget;       { bp-50 }
  SpawnTimers: array[1..2] of Integer;   { bp-54 }
  TargetActive: array[-1..2] of Byte;    { bp-57 }
  Positions: array[0..17] of TPosition;  { bp-FA }
  PadWord: Integer;                      { bp-FC }
  MessageText: string;                   { bp-1FC }
  SuffixText: string;                    { bp-2FC }
  DebugFlag: Byte;                       { bp-2FD }
  DebugFlag2: Byte;                      { bp-2FE }

{ 0x06060:0x0131 -- test one positioned sprite against all others and the
  screen edges.  Returns 0 if there is no collision, the collided sprite kind,
  or 4 for a screen-edge collision. }
  function CheckCollision(Index: Integer; var Hit: Integer): Byte;
  var
    I: Integer;
    R1X1, R1X2, R1Y1, R1Y2: Integer;
    R2X1, R2X2, R2Y1, R2Y2: Integer;

{ 0x06060:0x0000 -- build both bounding boxes and test for overlap. }
    function Overlap(Index1, Index2: Integer): Boolean;
    var
      Separated: Boolean;
    begin
      with Positions[Index1] do
      begin
        R1X1 := X;
        R1X2 := X + W;
        R1Y1 := Y;
        R1Y2 := Y + H;
      end;
      with Positions[Index2] do
      begin
        R2X1 := X;
        R2X2 := X + W;
        R2Y1 := Y;
        R2Y2 := Y + H;
      end;
      Separated := (R2X2 < R1X1) or (R1X2 < R2X1) or
                   (R2Y2 < R1Y1) or (R1Y2 < R2Y1);
      Overlap := not Separated;
    end;

  {$B+}
  begin
    CheckCollision := 0;
    for I := 0 to 16 do
    begin
      if (Index <> I) and (Positions[I].Kind <> 0) and Overlap(I, Index) then
      begin
        CheckCollision := Positions[I].Kind;
        Hit := I;
        Exit;
      end;
    end;
    if (R2X1 < 0) or (R2X2 > 319) or (R2Y1 < 0) or (R2Y2 > 199) then
      CheckCollision := 4;
  end;
  {$B-}

{ 0x06060:0x0201 -- flip a target's animation frame when it turns around. }
  procedure ApplyFacing(var Target: TTarget; Slot: Integer);
  var
    Dummy: Byte;
  begin
    with Target do
    begin
      if Direction = 0 then
        Exit;
      if Direction = -4 then
        Exit;
      if ((Direction < 0) and (Facing[Slot] = FacingRight)) or
         ((Direction > 0) and (Facing[Slot] = FacingLeft)) then
      begin
        if Facing[Slot] = FacingLeft then
          FrameBase := FrameBase - 24
        else
          FrameBase := FrameBase + 24;
        Facing[Slot] := Ord(Facing[Slot] = 0);
      end;
    end;
  end;

{ 0x06060:0x02C9 -- derive hunter velocity from his facing direction. }
  procedure UpdateVelocity;
  var
    Dummy: Byte;
  begin
    Hunter.VX := DirectionVelocity[Hunter.Direction].DX;
    Hunter.VY := DirectionVelocity[Hunter.Direction].DY;
  end;

{ 0x06060:0x03BF -- draw the hunting instructions/help screen. }
  procedure ShowHuntingInstructions;
  begin
    UUI.CenteredText('Hunting Instructions', $A0, 9);
    UUI.PascalText($14, $21, 'Enter Key\\Space Bar\\\\\\\\\\\\Escape Key');
    UUI.PascalText($78, $21,
      'To start or stop walking\\To fire the rifle\\To point the rifle\(nov' +
      'ice hunters)\\\\To point the rifle\(expert hunters)\\\\To stop hunting');
    UImage.DrawImage(TerrainImage, AnimalInitial[15], $1C, $59);
    UImage.DrawImage(TerrainImage, AnimalInitial[16], $27, $3B);
    UUI.WaitSpace;
    if DebugFlag2 <> 0 then
      Exit;
    ClearDevice;
  end;

{ 0x06060:0x05AE -- initialise the hunting field and hunter. }
  procedure StartGame;
  var
    Pad1: Integer;
    NumAnimals: Byte;                    { bp-03 }
    Choices: array[0..5] of Byte;        { bp-0A }
    Pad2, Pad3: Integer;
    AnimalType: Integer;                 { bp-10 }
    I: Integer;                          { bp-12 }
    Key: Char;                           { bp-13 }

{ 0x06060:0x044C -- place one sprite at a random free screen position. }
    procedure PlaceEntity(PosIndex, FrameIndex: Integer);
    var
      Pad: LongInt;
      Hit: Integer;
    begin
      with Positions[PosIndex] do
      begin
        if PosIndex = 0 then
        begin
          W := HunterFrames[FrameIndex].W;
          H := HunterFrames[FrameIndex].H;
        end
        else
        begin
          W := AnimalInitial[FrameIndex].W;
          H := AnimalInitial[FrameIndex].H;
        end;
        repeat
          X := UUI.RandomInt(318 - W);
          X := X + Ord(Odd(X));
          X := X + (X mod 4);
          Y := UUI.RandomInt(199 - H);
        until CheckCollision(PosIndex, Hit) = 0;
        if PosIndex = 0 then
          UImage.DrawImage(HunterImage, HunterFrames[FrameIndex], X, Y)
        else
          UImage.DrawImage(TerrainImage, AnimalInitial[FrameIndex], X, Y);
      end;
    end;

  begin
    NumAnimals := UUI.RandomInt(4) + 5;
    for I := 0 to 16 do
      Positions[I].Kind := 0;
    Move(RegionChoices[Region], Choices, 6);
    CanHunt0 := (CurrentLandmark > 3) and (CurrentLandmark < 13);
    CanHunt1 := CurrentLandmark > 6;
    CanHunt2 := CurrentLandmark < 7;
    for I := 0 to 1 do
      Facing[I] := FacingRight;
    for I := 1 to NumAnimals do
    begin
      AnimalType := Choices[UUI.RandomInt(6)];
      Positions[I + 2].Kind := 2;
      PlaceEntity(I + 2, AnimalType);
    end;
    UImage.FreeImage(TerrainImage);
    UImage.LoadImage('hunter.pcc', HunterImage);
    with Hunter do
    begin
      PosIndex := 0;
      Direction := ShortInt(UUI.RandomInt(8) - 4);
      FrameBase := Direction * 3;
      FrameOff := 0;
    end;
    Walking := 0;
    UpdateVelocity;
    Positions[0].Kind := 1;
    Positions[17].Kind := 1;
    PlaceEntity(0, Hunter.FrameBase);
    TurnAmount := 0;
    BulletActive := 0;
    Bullet.W := 2;
    Bullet.H := 2;
    Periods[0] := 9;
    Periods[1] := 6;
    Periods[2] := 6;
    Periods[3] := 4;
    TargetActive[0] := 0;
    Meat := 0;
    while KeyPressed do
      Key := ReadKey;
    Flag154B := 0;
    Flag154C := 0;
    DebugFlag := 0;
    DebugFlag2 := 0;
    FrameCounter := 0;
  end;

{ 0x06060:0x0881 -- move a sprite by its velocity, erase its old image and
  redraw it at the new position. }
  procedure MoveEntity(Delta: Integer; var Entity: TTarget; var Collision: Byte);
  var
    Hit: Integer;
    NewX, NewY, NewRight, NewBottom: Integer;
    OldX, OldY, OldRight, OldBottom: Integer;

{ 0x06060:0x07E8 -- minimum of two integers. }
    function Min(A, B: Integer): Integer;
    begin
      if A <= B then
        Min := A
      else
        Min := B;
    end;

{ 0x06060:0x0815 -- maximum of two integers. }
    function Max(A, B: Integer): Integer;
    begin
      if A >= B then
        Max := A
      else
        Max := B;
    end;

{ 0x06060:0x0842 -- fill a black rectangle if the coordinates are valid. }
    procedure EmitFillBlack(X1, Y1, X2, Y2: Integer);
    begin
      if (X1 >= X2) or (Y1 >= Y2) then
        Exit;
      SetFillStyle(1, 0);
      Bar(X1, Y1, X2, Y2);
    end;

  begin
    with Entity do
    begin
      OldX := Positions[PosIndex].X;
      OldY := Positions[PosIndex].Y;
      OldRight := OldX + Positions[PosIndex].W;
      OldBottom := OldY + Positions[PosIndex].H;
      NewX := OldX + VX;
      NewY := OldY + VY;
      if Delta > 0 then
      begin
        ApplyFacing(Entity, Delta);
        NewX := NewX + Ord(Odd(NewX));
      end;
      NewRight := Positions[PosIndex].W + NewX;
      NewBottom := Positions[PosIndex].H + NewY;
      Positions[17].Kind := Positions[PosIndex].Kind;
      Positions[17].X := NewX;
      Positions[17].Y := NewY;
      Positions[17].W := Positions[PosIndex].W;
      Positions[17].H := Positions[PosIndex].H;
      Positions[PosIndex].Kind := 0;
      Collision := CheckCollision(17, Hit);
      Positions[PosIndex].Kind := Positions[17].Kind;
      if Collision <> 0 then
        Exit;
      if OldX < NewX then
        EmitFillBlack(OldX, Min(OldY, NewY), NewX - 1, Max(OldBottom, NewBottom));
      if OldX > NewX then
        EmitFillBlack(NewRight, Min(OldY, NewY), OldRight, Max(OldBottom, NewBottom));
      if OldY < NewY then
        EmitFillBlack(Min(OldX, NewX), OldY, Max(OldRight, NewRight), NewY);
      if OldY > NewY then
        EmitFillBlack(Min(OldX, NewX), NewBottom, Max(OldRight, NewRight), OldBottom);
      if PosIndex = 0 then
        UImage.DrawImage(HunterImage,
          HunterFrames[FrameOff + FrameBase], NewX, NewY)
      else
        UImage.DrawImage(AnimalsImage,
          AnimalFrames[FrameOff + FrameBase], NewX, NewY);
      Positions[PosIndex].X := NewX;
      Positions[PosIndex].Y := NewY;
    end;
  end;

{ 0x06060:0x0B8C -- draw or erase the 2x2 bullet pixels. }
  procedure DrawBullet(Color: Integer);
  begin
    with Bullet do
    begin
      PutPixel(X, Y, Color);
      PutPixel(X + 1, Y, Color);
      PutPixel(X, Y - 1, Color);
      PutPixel(X + 1, Y - 1, Color);
    end;
  end;

{ 0x06060:0x0C0D -- advance the bullet one step and check for collisions. }
  procedure StepBullet(var Collision: Byte; var Hit: Integer);
  begin
    Collision := 0;
    DrawBullet(0);
    Bullet.X := Bullet.X + BulletDX;
    Bullet.Y := Bullet.Y + BulletDY;
    if (Bullet.X < 0) or (Bullet.X > 318) or
       (Bullet.Y < 1) or (Bullet.Y > 199) then
      BulletActive := 0
    else
    begin
      Positions[17] := Bullet;
      Collision := CheckCollision(17, Hit);
      if Collision = 0 then
        DrawBullet(3);
    end;
  end;

{ 0x06060:0x0CCE -- fire the rifle if it is ready and ammunition remains. }
  procedure Fire;
  var
    Dummy: Byte;
  begin
    if (BulletActive <> 0) or (Ammo <= 0) then
      Exit;
    BulletActive := 1;
    BulletTimer := Periods[3];
    Ammo := Ammo - 1;
    BulletDX := Hunter.VX * 2;
    BulletDY := Hunter.VY * 2;
    Bullet.X := Positions[0].X + BulletOffsets[Hunter.Direction].X;
    Bullet.Y := Positions[0].Y + BulletOffsets[Hunter.Direction].Y;
    DrawBullet(3);
    if SoundFlag <> 0 then
    begin
      Sound(Bullet.Y + 50);
      Delay(10);
      NoSound;
    end;
  end;

{ 0x06060:0x0DA4 -- turn the hunter one direction step and redraw him. }
  procedure TurnStep;
  var
    NewDir: Integer;
    Rect: TFrameRect;
  begin
    with Hunter do
    begin
      if AimFacing = FacingLeft then
        NewDir := Direction + 1
      else
        NewDir := Direction - 1;
      if NewDir < -4 then
        NewDir := 3;
      if NewDir > 3 then
        NewDir := -4;
      Direction := ShortInt(NewDir);
      FrameBase := Direction * 3;
      FrameOff := 0;
      UpdateVelocity;
      Rect := HunterFrames[FrameOff + FrameBase];
      UImage.DrawImage(HunterImage, Rect,
        Positions[PosIndex].X, Positions[PosIndex].Y);
    end;
  end;

{ 0x06060:0x0E98 -- move the walking hunter one step and animate him. }
  procedure WalkStep;
  var
    Collision: Byte;
  begin
    MoveEntity(-1, Hunter, Collision);
    if Collision = 0 then
      Hunter.FrameOff := (Hunter.FrameOff + 1) mod 3
    else
      Walking := 0;
  end;

{ 0x06060:0x0EEC -- set turn direction and amount toward a new heading. }
  procedure AimStep(NewDir: Integer);
  var
    Diff: Integer;
  begin
    Diff := Hunter.Direction - NewDir;
    if ((Diff > 0) and (Diff < 4)) or (Diff < -4) then
      AimFacing := FacingRight
    else
      AimFacing := FacingLeft;
    Diff := Abs(Diff);
    if Diff < 4 then
      TurnAmount := Diff
    else
      TurnAmount := 8 - Diff;
  end;

{ 0x06060:0x0F61 -- keyboard handling for walking, aiming and firing. }
  procedure HandleKey;
  var
    Key: Char;
  begin
    UUI.GetKey(Key);
    if Key = #27 then
    begin
      DebugFlag2 := 1;
      Exit;
    end;
    case Key of
      #13:
        Walking := Ord(Walking = 0);
      '<', ',':
        begin
          TurnAmount := 1;
          AimFacing := FacingLeft;
        end;
      '>', '.':
        begin
          TurnAmount := 1;
          AimFacing := FacingRight;
        end;
      ' ':
        Fire;
      #200, '8': AimStep(-4);
      #199, '7': AimStep(-3);
      #203, '4': AimStep(-2);
      #207, '1': AimStep(-1);
      #208, '2': AimStep(0);
      #209, '3': AimStep(1);
      #205, '6': AimStep(2);
      #201, '9': AimStep(3);
      #16:
        DebugFlag := Ord(DebugFlag = 0);
    end;
  end;

{ 0x06060:0x10B2 -- move one of the two active animals. }
  procedure TargetStep(Slot: Byte);
  var
    Collision: Byte;
  begin
    MoveEntity(Slot, Targets[Slot], Collision);
    if Collision = 0 then
      with Targets[Slot] do
        FrameOff := (FrameOff + 1) mod 3
    else if Collision = 4 then
      with Positions[Slot] do
      begin
        Kind := 0;
        TargetActive[Slot] := 0;
        Periods[Slot] := 50;
        UUI.ClearRegion(X, Y, X + W, Y + H);
      end
    else
      with Targets[Slot] do
      begin
        VX := -VX;
        Direction := -Direction;
        VY := UUI.RandomInt(5) - 2;
      end;
  end;

{ 0x06060:0x11ED -- spawn a new animal in one of the two target slots. }
  procedure SpawnTarget(Slot: Byte);
  var
    Hit: Integer;
    AnimalType: Integer;
    Ok: Boolean;
  begin
    if (TargetActive[0] >= 4) or (UUI.RandomInt(100) > 6) then
      Exit;
    repeat
      Ok := True;
      AnimalType := UUI.RandomInt(6);
      case AnimalType of
        0:
          if not CanHunt0 then
            Ok := False;
        1:
          if not CanHunt1 then
            Ok := False;
        2:
          if not CanHunt2 then
            Ok := False;
      end;
    until Ok;
    with Targets[Slot], Positions[Slot], SpawnTable[AnimalType] do
    begin
      Periods[Slot] := UUI.RandomInt(B) + A;
      SpawnTimers[Slot] := Periods[Slot];
      Value := UUI.RandomInt(D) + C;
      PosIndex := Slot;
      FrameBase := AnimalType * 4;
      Facing[Slot] := FacingRight;
      FrameOff := 0;
      W := AnimalFrames[FrameBase].W;
      H := AnimalFrames[FrameBase].H;
      Ok := False;
      repeat
        if UUI.RandomInt(2) = 1 then
        begin
          VX := -4;
          X := 316 - W;
          Direction := -2;
        end
        else
        begin
          VX := 4;
          X := 0;
          Direction := 2;
        end;
        VY := UUI.RandomInt(5) - 2;
        Y := UUI.RandomInt(199 - H);
        if CheckCollision(PosIndex, Hit) = 0 then
          Ok := True;
      until Ok;
      TargetActive[Slot] := 1;
      Kind := 3;
      ApplyFacing(Targets[Slot], Slot);
      UImage.DrawImage(AnimalsImage, AnimalFrames[FrameBase], X, Y);
    end;
  end;

{ 0x06060:0x1480 -- one frame of the hunting loop. }
  procedure FrameStep;
  var
    I: Integer;
    HitIndex: Integer;
    Elapsed: Integer;
    Rect: TFrameRect;
    Dummy: Byte;
  begin
    FrameTimer := Periods[0];
    KeyTimer := 5;
    for I := 1 to 2 do
    begin
      SpawnTimers[I] := Periods[I];
      TargetActive[I] := 0;
    end;
    Elapsed := 0;
    repeat
      KeyTimer := KeyTimer - 1;
      if KeyTimer = 0 then
      begin
        HandleKey;
        if DebugFlag2 <> 0 then
          Exit;
        if TurnAmount > 0 then
        begin
          TurnStep;
          TurnAmount := TurnAmount - 1;
        end;
        KeyTimer := 5;
      end;
      FrameTimer := FrameTimer - 1;
      if FrameTimer = 0 then
      begin
        FrameTimer := Periods[0];
        if Walking <> 0 then
          WalkStep;
      end;
      BulletTimer := BulletTimer - 1;
      if BulletActive <> 0 then
      begin
        if BulletTimer <= 0 then
        begin
          BulletTimer := Periods[3];
          StepBullet(BulletHit, HitIndex);
          if BulletHit <> 0 then
            BulletActive := 0;
          if BulletHit = 3 then
          begin
            I := 6;
            repeat
              I := I + 1;
            until Positions[I].Kind = 0;
            Positions[I] := Positions[HitIndex];
            with Positions[I] do
            begin
              Kind := 2;
              TargetActive[HitIndex] := 0;
              Positions[HitIndex].Kind := 0;
              if Odd(X) then
              begin
                SetColor(0);
                Line(X, Y, X, Y + H);
                X := X + 1;
              end;
              Rect := AnimalFrames[Targets[HitIndex].FrameBase + 3];
              UImage.DrawImage(AnimalsImage, Rect, X, Y);
            end;
            Meat := Meat + Targets[HitIndex].Value;
            TargetActive[0] := TargetActive[0] + 1;
          end;
        end;
      end;
      for I := 1 to 2 do
      begin
        SpawnTimers[I] := SpawnTimers[I] - 1;
        if SpawnTimers[I] = 0 then
        begin
          if TargetActive[I] <> 0 then
            TargetStep(I)
          else
            SpawnTarget(I);
        end;
        if SpawnTimers[I] <= 0 then
          SpawnTimers[I] := Periods[I];
      end;
      FrameCounter := FrameCounter + 1;
      if FrameCounter mod 7 = 0 then
      begin
        repeat
        until TimerTicks >= 1;
        Elapsed := Elapsed + TimerTicks;
        TimerTicks := 0;
      end;
    until (DebugFlag2 <> 0) or (Elapsed > 564.2);
  end;

{ 0x06060:0x1968 -- hunting game entry point and meat result screen. }
begin
  if Ammo = 0 then
  begin
    UUI.DrawResultPanel($20, $50, $11A, $76);
    UUI.PascalText($5A, $2A, NoBulletsText);
    UUI.ClearRegion(1, $BE, $13E, $C7);
    UUI.WaitSpace;
    UUI.RestorePalette;
    Exit;
  end;
  if DebugFlag2 <> 0 then
    Exit;
  ClearDevice;
  UImage.LoadImage('terrain.pcc', TerrainImage);
  ShowHuntingInstructions;
  if DebugFlag2 <> 0 then
  begin
    UImage.FreeImage(TerrainImage);
    Exit;
  end;
  StartGame;
  TimerTicks := 0;
  UImage.LoadImage('animals.pcc', AnimalsImage);
  UMem.SetInterruptVector($1C, SoundPtrA);
  FrameStep;
  UMem.SetInterruptVector($1C, SoundPtrB);
  UImage.FreeImage(AnimalsImage);
  UImage.FreeImage(HunterImage);
  if DebugFlag2 <> 0 then
    Exit;
  if Meat >= 3 then
    Meat := Trunc(Meat / 2.0);
  if Meat = 0 then
    MessageText := 'You were unable to shoot any food.'
  else
  begin
    Str(Meat, MessageText);
    if Meat = 1 then
      SuffixText := ''
    else
      SuffixText := 's';
    MessageText := 'From the animals you shot, you got ' + MessageText +
      ' pound' + SuffixText + ' of meat.  ';
    if FoodTotal >= 2000 then
    begin
      MessageText := MessageText + 'However, your wagon is full.';
      Meat := 0;
    end
    else
    begin
      if FoodTotal + Meat > 2000 then
      begin
        Meat := 2000 - FoodTotal;
        if Meat <= 100 then
        begin
          Str(Meat, SuffixText);
          MessageText := MessageText +
            'However, your wagon will only hold another ' +
            SuffixText + ' pounds of food.';
        end;
      end;
      if Meat > 100 then
      begin
        Meat := 100;
        MessageText := MessageText +
          'However, you were only able to carry 100 ' +
          'pounds back to the wagon.';
      end;
    end;
  end;
  ClearDevice;
  UImage.LoadImage('supplies.pcc', SuppliesImage);
  UImage.DrawImage(SuppliesImage, UImage.SuppliesRect, $14, $B4 - UImage.SuppliesRect.H);
  UImage.FreeImage(SuppliesImage);
  MessageText := UUI.WrapText($F0, MessageText);
  UUI.PascalText(ScreenMargin, $32, MessageText);
  FoodTotal := FoodTotal + Meat;
  GotoXY(1, $19);
  UUI.PascalTextXY($37, $C0, PressSpaceText);
  Delay(500);
  UUI.ReadChoice(0, 0, ' ' + #13, Answer);
end;

end.
