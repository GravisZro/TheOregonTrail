unit UInit;

{ Shared mutable game data segment for the v2.0 layout.
  Replaces the UD00..UD16 data units and the old UGlobals unit.
  Declaration order and sizes reproduce DS:0x1400.. byte-for-byte;
  each identifier is the semantic name of the memory it maps to. }

{$A-}

interface

uses UTypes;

type
  TStr12 = string[12];

var
  HunterImage: Pointer;
  TerrainImage: Pointer;
  AnimalsImage: Pointer;
  SuppliesImage: Pointer;
  SoundFlag: Byte;
  JoystickSaved: Byte;
  EscCount: Word;
  Pad_1414: array[0..1] of Byte;
  InputResult: Word;
  Pad_1418: array[0..1] of Byte;
  Answer: string;
  FortFlag: Word;
  SavedExitProc: Pointer;
  QuitRequested: Byte;
  Pad_1521: array[0..20] of Byte;
  OldTimerVector: Pointer;
  TimerVector: Pointer;
  TimerCounter: Pointer;
  JoyXMin: Integer;
  JoyXMax: Integer;
  JoyYMin: Integer;
  JoyYMax: Integer;
  JoystickCalibrated: Byte;
  LastButton1: Byte;
  LastButton2: Byte;
  Pad_154D: array[0..0] of Byte;
  LastJoyX: Integer;
  LastJoyY: Integer;
  BetweenLandmarks: Byte;
  Pad_1553: array[0..0] of Byte;
  Choice: Word;
  Pad_1556: array[0..1] of Byte;
  SettingsName: string[12];
  Pad_1565: array[0..0] of Byte;
  SavedImage: Pointer;
  SavedImageSize: Word;
  BannerImage: Pointer;
  MenuChoice: Word;
  Pad_1572: array[0..1] of Byte;
  PanelX: Word;
  PanelY: Word;
  PanelActive: Byte;
  Pad_1579: array[0..0] of Byte;
  CursorX: Word;
  CursorY: Word;
  SaveX: Word;
  SaveY: Word;
  TextTop: Word;
  TextBottom: Word;
  PartyAbort: Byte;
  WinFlag: Byte;
  Occupation: Byte;
  PartyNames: array[0..4] of string[10];
  Day: Byte;
  Month: Byte;
  Year: Integer;
  OxenCount: Real;
  FoodPounds: Integer;
  ClothingCount: Byte;
  Bullets: Integer;
  WagonWheels: Byte;
  WagonAxles: Byte;
  WagonTongues: Byte;
  Money: Real;
  Health: Real;
  PartyStatus: array[0..4] of Byte;
  PartyDays: array[0..4] of Byte;
  Pace: ShortInt;
  Rations: ShortInt;
  CurrentLandmark: Integer;
  RiverVariation: Real;
  RiverLevel: Real;
  VisitedLandmarks: array[0..17] of Byte;
  VisitedCount: Byte;
  TotalMiles: Integer;
  MilesSinceLandmark: Integer;
  DeathDateByte: Byte;
  DeathPlaceByte: Byte;
  HealthTrend: Real;
  FirstMenuFlag: Byte;
  EnterFlag: Byte;
  Pad_1619: array[0..0] of Byte;
  EventThreshold: array[0..14] of Real;
  HighScores: TScoreTable;
  TravelFlag1: Byte;
  AtLandmarkFlag: Byte;
  SickCount: Byte;
  HealthAdj: Byte;
  ClimateZone: Byte;
  Pad_172D: array[0..0] of Byte;
  WeatherIndex: Integer;
  WeatherValue: Integer;
  WeatherChanged: Word;
  WeatherFactor1: Real;
  WeatherFactor2: Real;
  TalkCounter: Integer;
  Tombstone: TTombstone;
  Pad_1779: array[0..0] of Byte;
  DrownedCount: Integer;
  EventFlag: Byte;
  Pad_177D: array[0..0] of Byte;
  EventItem: string[10];
  KeyResult: Char;
  KeyOne: Char;
  KeyTwo: Char;
  Pad_178C: array[0..5] of Byte;
  TextCursorX: Word;
  TextCursorY: Word;
  SoundKey: Byte;
  Pad_1797: array[0..0] of Byte;
  FontHandle: Integer;
  GraphicsColourFlag: Byte;
  Pad_179B: array[0..0] of Byte;
  ArchiveFileName: string;
  ImageHandle: Word;

implementation

end.
