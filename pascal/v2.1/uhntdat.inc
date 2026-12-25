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

  TRegionChoice = record
    Bytes: array[0..5] of Byte;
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

  RegionChoices: array[0..4] of TRegionChoice = (
    (Bytes: (0, 1, 2, 6, 7, 8)),
    (Bytes: (6, 7, 8, 6, 7, 8)),
    (Bytes: (3, 4, 5, 12, 13, 14)),
    (Bytes: (9, 10, 11, 12, 13, 14)),
    (Bytes: (3, 4, 5, 3, 4, 5))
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


var
  { Shared data-segment variables used by this unit. }
  PositionedText: UUI.TPositionedText absolute UUI.LocGlobals;
  SuppliesRect: UImage.TFrameRect absolute UImage.SuppliesRect;
  PressSpaceText: string[27] absolute UUI.PressSpace;
  Answer: string absolute UInit.Answer;
  SoundFlag: Byte absolute UInit.SoundFlag;
  QuitRequested: Byte absolute UInit.QuitRequested;
  CurrentLandmark: Integer absolute UInit.CurrentLandmark;
  Region: Byte absolute UInit.TerrainZone;
  FoodTotal: Integer absolute UInit.Food;
  Ammo: Integer absolute UInit.Ammo;
  TimerTicks: LongInt absolute UInit.TimerState;
  SoundPtrA: Pointer absolute UInit.NewTimerVector;
  SoundPtrB: Pointer absolute UInit.OldTimerVector;
  Flag154B: Byte absolute UInit.Flag154B;
  Flag154C: Byte absolute UInit.Flag154C;
  HunterImage: Pointer absolute UInit.HunterImage;
  TerrainImage: Pointer absolute UInit.TerrainImage;
  AnimalsImage: Pointer absolute UInit.AnimalsImage;
  SuppliesImage: Pointer absolute UInit.SuppliesImage;
