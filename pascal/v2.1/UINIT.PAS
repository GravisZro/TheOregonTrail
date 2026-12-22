unit UInit;

{ Shared mutable game data-segment variables for the v2.1 layout
  (semantic names; replaces UGlobals).
  Hand-migrated from the original DS image (data segment at 0x23480).
  The initialized game data now lives in UPCX.CDATA slices; this unit holds
  the mutable BSS globals only.  Declarations preserve the original
  DS:0x1572..0x1B13 order with word alignment disabled.

  UUI exports typed aliases for many of these same words.  In v2.1, units that
  use both must list UInit before UUI: the later unit wins in TP5, so UUI's
  exported aliases keep precedence over UInit's raw storage declarations. }

{$A-}

interface

type
  TStr12 = string[12];

var
  HunterImage: array[0..3] of Byte;
  TerrainImage: array[0..3] of Byte;
  AnimalsImage: array[0..3] of Byte;
  SuppliesImage: array[0..3] of Byte;
  SoundFlag: array[0..0] of Byte;
  JoystickEnabled: array[0..0] of Byte;
  EscCount: array[0..1] of Byte;
  Pad_1586: array[0..1] of Byte;
  KeyState: array[0..1] of Byte;
  Pad_158A: array[0..1] of Byte;
  Answer: array[0..255] of Byte;
  FortFlag: array[0..1] of Byte;
  SavedExitProc: array[0..3] of Byte;
  VerifyFlag: array[0..0] of Byte;
  QuitRequested: array[0..0] of Byte;
  Pad_1694: array[0..21] of Byte;
  OldTimerVector: array[0..3] of Byte;
  NewTimerVector: array[0..3] of Byte;
  TimerState: array[0..3] of Byte;
  JoyLeft: array[0..1] of Byte;
  JoyRight: array[0..1] of Byte;
  JoyUp: array[0..1] of Byte;
  JoyDown: array[0..1] of Byte;
  JoystickCalibrated: array[0..0] of Byte;
  Flag154B: array[0..0] of Byte;
  Flag154C: array[0..0] of Byte;
  Pad_16C1: array[0..0] of Byte;
  LastJoyX: array[0..1] of Byte;
  LastJoyY: array[0..1] of Byte;
  BetweenLandmarks: array[0..0] of Byte;
  Pad_16C7: array[0..0] of Byte;
  SavedY: array[0..1] of Byte;
  Pad_16CA: array[0..1] of Byte;
  SettingsName: array[0..12] of Byte;
  Pad_16D9: array[0..0] of Byte;
  SaveName: array[0..255] of Byte;
  SavedImage: array[0..3] of Byte;
  SavedImageSize: array[0..1] of Byte;
  BannerImage: array[0..3] of Byte;
  MenuChoice: array[0..1] of Byte;
  Pad_17E6: array[0..1] of Byte;
  PanelX: array[0..1] of Byte;
  PanelY: array[0..1] of Byte;
  DisplayModeFlag: array[0..0] of Byte;
  Pad_17ED: array[0..0] of Byte;
  CursorX: array[0..1] of Byte;
  CursorY: array[0..1] of Byte;
  EditCursorX: array[0..1] of Byte;
  PrevCursorY: array[0..1] of Byte;
  BaseY: array[0..1] of Byte;
  TextBottom: array[0..1] of Byte;
  AbortFlag: array[0..0] of Byte;
  WinFlag: array[0..0] of Byte;
  Pad_17FC: array[0..0] of Byte;
  Occupation: array[0..0] of Byte;
  PartyNames: array[0..54] of Byte;
  CurrentDay: array[0..0] of Byte;
  Month: array[0..0] of Byte;
  StartYear: array[0..1] of Byte;
  Oxen: array[0..5] of Byte;
  Food: array[0..1] of Byte;
  ClothingCount: array[0..0] of Byte;
  Ammo: array[0..1] of Byte;
  SpareWheels: array[0..0] of Byte;
  SpareAxles: array[0..0] of Byte;
  SpareTongues: array[0..0] of Byte;
  Money: array[0..5] of Byte;
  Health: array[0..5] of Byte;
  PartyIllness: array[0..4] of Byte;
  PartyIllnessDays: array[0..4] of Byte;
  Pace: array[0..0] of Byte;
  Rations: array[0..0] of Byte;
  CurrentLandmark: array[0..1] of Byte;
  WeatherFactor: array[0..5] of Byte;
  ConditionFactor: array[0..5] of Byte;
  VisitedLandmarks: array[0..17] of Byte;
  VisitedCount: array[0..0] of Byte;
  TotalMiles: array[0..1] of Byte;
  MilesSinceLandmark: array[0..1] of Byte;
  DistanceToNext: array[0..0] of Byte;
  NextLandmark: array[0..0] of Byte;
  Real1611: array[0..5] of Byte;
  FirstMenuFlag: array[0..0] of Byte;
  DialogStopped: array[0..0] of Byte;
  EventThreshold: array[0..89] of Byte;
  HighScores: array[0..179] of Byte;
  MapShownFlag: array[0..0] of Byte;
  AtLandmarkFlag: array[0..0] of Byte;
  IllnessCount: array[0..0] of Byte;
  TrailDelay: array[0..0] of Byte;
  TerrainZone: array[0..0] of Byte;
  Pad_19A1: array[0..0] of Byte;
  WeatherIndex: array[0..1] of Byte;
  WeatherSeverity: array[0..1] of Byte;
  WeatherChanged: array[0..1] of Byte;
  WeatherFactor1: array[0..5] of Byte;
  WeatherFactor2: array[0..5] of Byte;
  EventRandom: array[0..1] of Byte;
  Tombstone: array[0..54] of Byte;
  Pad_19ED: array[0..0] of Byte;
  DrownedCount: array[0..1] of Byte;
  NoOxenFlag: array[0..0] of Byte;
  Pad_19F1: array[0..0] of Byte;
  MissingPart: array[0..10] of Byte;
  SongKey: array[0..0] of Byte;
  KeyChar: array[0..0] of Byte;
  KeyScan: array[0..0] of Byte;
  Pad_1A00: array[0..5] of Byte;
  TextCursorX: array[0..1] of Byte;
  TextCursorY: array[0..1] of Byte;
  InputChar: array[0..0] of Byte;
  Pad_1A0B: array[0..0] of Byte;
  FontHandle: array[0..1] of Byte;
  DiskRetry: array[0..0] of Byte;
  Pad_1A0F: array[0..0] of Byte;
  GraphicsColourFlag: array[0..1] of Byte;
  CurrentArchiveName: array[0..255] of Byte;
  ImageHandle: array[0..1] of Byte;

implementation

end.
