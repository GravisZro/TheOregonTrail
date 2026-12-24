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

  TFrameRect = UImage.TClipRect;

  TLocGlobals = packed record
    X: Word;
    Y: Word;
    Prompt: string[21];
    Pad: Word;
    SecondMargin: Word;
    HeaderTop: Word;
    ScreenMargin: Word;
  end;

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

var
  FacingLeft: Byte absolute UPCX.PcxFacingLeft;
  FacingRight: Byte absolute UPCX.PcxFacingRight;
  DirectionVelocity: array[-4..3] of TVelocity absolute UPCX.PcxDirectionVelocity;
  HunterFrames: array[-12..11] of TFrameRect absolute UPCX.PcxHunterFrames;
  AnimalInitial: array[0..16] of TFrameRect absolute UPCX.PcxAnimalInitial;
  AnimalFrames: array[0..47] of TFrameRect absolute UPCX.PcxAnimalFrames;
  BulletOffsets: array[-4..3] of TPoint absolute UPCX.PcxBulletOffsets;
  SpawnTable: array[0..5] of TSpawnRec absolute UPCX.PcxSpawnTable;
  RegionChoices: array[0..4] of TRegionChoice absolute UPCX.PcxRegionChoices;
  SuppliesRect: TFrameRect absolute UPCX.PcxSuppliesRect;
  PressSpaceText: string[27] absolute UPCX.PcxPressSpace;
  { Shared data-segment variables used by this unit. }
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  ScreenMargin: Word absolute UPCX.PcxScreenMargin;
  Answer: string absolute UInit.Answer;
  SoundFlag: Byte absolute UInit.SoundFlag;
  QuitRequested: Byte absolute UInit.QuitRequested;
  CurrentLandmark: Integer absolute UInit.CurrentLandmark;
  Region: Byte absolute UInit.ClimateZone;
  FoodTotal: Integer absolute UInit.FoodPounds;
  Ammo: Integer absolute UInit.Bullets;
  TimerTicks: LongInt absolute UInit.TimerCounter;
  SoundPtrA: Pointer absolute UInit.TimerVector;
  SoundPtrB: Pointer absolute UInit.OldTimerVector;
  Flag154B: Byte absolute UInit.LastButton1;
  Flag154C: Byte absolute UInit.LastButton2;
  HunterImage: Pointer absolute UInit.HunterImage;
  TerrainImage: Pointer absolute UInit.TerrainImage;
  AnimalsImage: Pointer absolute UInit.AnimalsImage;
  SuppliesImage: Pointer absolute UInit.SuppliesImage;
