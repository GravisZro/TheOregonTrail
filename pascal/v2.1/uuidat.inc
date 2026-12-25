const

  PanelDefaultOn: Byte = 1;
  PanelDefaultOff: Byte = 0;

  PressSpace: string[27] = 'Press SPACE BAR to continue';

  LocGlobals: array[0..33] of Byte = (
    $00,$00,$00,$00,$15,$57,$68,$61,$74,$20,$69,$73,$20,$79,$6F,$75,
    $72,$20,$63,$68,$6F,$69,$63,$65,$3F,$20,$00,$00,$00,$00,$AA,$00,
    $24,$00
  );

var
  PositionedText: TPositionedText absolute LocGlobals;

const
  BasePrices: array[0..6] of Real = (
    20.0, 10.0, 2.0, 10.0, 10.0, 10.0, 0.2);

  MonthNames: array[1..12] of string[10] = (
    'January', 'February', 'March', 'April', 'May', 'June',
    'July', 'August', 'September', 'October', 'November', 'December');

  DefaultHighScoresInit: array[0..179] of Byte = (
    $0C,$53,$74,$65,$70,$68,$65,$6E,$20,$4D,$65,$65,$6B,$00,$00,$00,
    $E2,$1D,$0D,$43,$65,$6C,$69,$6E,$64,$61,$20,$48,$69,$6E,$65,$73,
    $00,$00,$3E,$16,$0F,$41,$6E,$64,$72,$65,$77,$20,$53,$75,$62,$6C,
    $65,$74,$74,$65,$2A,$10,$0E,$44,$61,$76,$69,$64,$20,$48,$61,$73,
    $74,$69,$6E,$67,$73,$00,$81,$0B,$0B,$45,$7A,$72,$61,$20,$4D,$65,
    $65,$6B,$65,$72,$00,$00,$00,$00,$04,$08,$0E,$57,$69,$6C,$6C,$69,
    $61,$6D,$20,$56,$61,$75,$67,$68,$6E,$00,$79,$05,$0D,$4D,$61,$72,
    $79,$20,$42,$61,$72,$74,$6C,$65,$74,$74,$00,$00,$A9,$03,$0F,$57,
    $69,$6C,$6C,$69,$61,$6D,$20,$57,$69,$67,$67,$69,$6E,$73,$67,$02,
    $0E,$43,$68,$61,$72,$6C,$65,$73,$20,$48,$6F,$70,$70,$65,$72,$00,
    $8C,$01,$0C,$45,$6C,$69,$6A,$61,$68,$20,$57,$68,$69,$74,$65,$00,
    $00,$00,$FA,$00
  );

  ResourceNames: array[0..6] of string[18] = (
    'oxen', 'sets of clothing', 'bullets', 'wagon wheels',
    'wagon axles', 'wagon tongues', 'pounds of food');

  DaysInMonth: array[1..12] of Byte = (
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);

  LocationNames: array[0..17] of TLandmarkRec = (
    (Name: 'Independence'; Field0: 20; NextLandmark: (1,0); Distance: (102,0); MapX: 579; MapY: 149),
    (Name: 'the Kansas River crossing'; Field0: 20; NextLandmark: (2,0); Distance: (83,0); MapX: 551; MapY: 145),
    (Name: 'the Big Blue River crossing'; Field0: 20; NextLandmark: (3,0); Distance: (119,0); MapX: 535; MapY: 136),
    (Name: 'Fort Kearney'; Field0: 20; NextLandmark: (4,0); Distance: (250,0); MapX: 503; MapY: 134),
    (Name: 'Chimney Rock'; Field0: 20; NextLandmark: (5,0); Distance: (86,0); MapX: 461; MapY: 130),
    (Name: 'Fort Laramie'; Field0: 12; NextLandmark: (6,0); Distance: (190,0); MapX: 414; MapY: 123),
    (Name: 'Independence Rock'; Field0: 12; NextLandmark: (7,0); Distance: (102,0); MapX: 371; MapY: 111),
    (Name: 'South Pass'; Field0: 12; NextLandmark: (9,8); Distance: (57,125); MapX: 338; MapY: 117),
    (Name: 'Fort Bridger'; Field0: 12; NextLandmark: (10,0); Distance: (162,0); MapX: 305; MapY: 136),
    (Name: 'Green River crossing'; Field0: 12; NextLandmark: (10,0); Distance: (144,0); MapX: 306; MapY: 121),
    (Name: 'Soda Springs'; Field0: 12; NextLandmark: (11,0); Distance: (57,0); MapX: 292; MapY: 116),
    (Name: 'Fort Hall'; Field0: 12; NextLandmark: (12,0); Distance: (182,0); MapX: 257; MapY: 107),
    (Name: 'the Snake River crossing'; Field0: 12; NextLandmark: (13,0); Distance: (114,0); MapX: 212; MapY: 100),
    (Name: 'Fort Boise'; Field0: 12; NextLandmark: (14,0); Distance: (160,0); MapX: 194; MapY: 85),
    (Name: 'the Blue Mountains'; Field0: 12; NextLandmark: (15,16); Distance: (55,125); MapX: 165; MapY: 71),
    (Name: 'Fort Walla Walla'; Field0: 12; NextLandmark: (16,0); Distance: (120,0); MapX: 160; MapY: 57),
    (Name: 'The Dalles'; Field0: 12; NextLandmark: (17,0); Distance: (100,0); MapX: 139; MapY: 62),
    (Name: 'the Willamette Valley'; Field0: 12; NextLandmark: (99,0); Distance: (0,0); MapX: 109; MapY: 62));

  TempTable: array[0..5, 1..24] of Byte = (
    (59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64, 45),
    (53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99, 63, 105, 57, 103, 52, 93, 46, 81, 40, 67, 35, 57, 35),
    (53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92, 43, 101, 40, 99, 36, 88, 39, 77, 39, 63, 37, 56, 35),
    (49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91, 43, 99, 38, 97, 35, 87, 41, 76, 44, 61, 38, 51, 36),
    (60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95, 39, 104, 33, 102, 33, 93, 36, 82, 40, 70, 43, 62, 44),
    (68, 87, 73, 71, 76, 66, 81, 53, 87, 51, 91, 46, 96, 35, 96, 40, 93, 47, 84, 63, 76, 84, 71, 94));

  NoteFreq: array[0..11] of Word = (
    2093, 2218, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951);

  DrawRectInit: array[0..3] of Integer = (0, 36, 306, 19);
  TombstonePoly: array[0..7] of Integer = (94, 98, 100, 100, 100, 165, 94, 157);
  BannerRectInit: array[0..3] of Integer = (0, 0, 306, 29);

  WeatherNames: array[0..9] of string[10] = (
    'very cold', 'cold', 'cool', 'warm', 'hot', 'very hot',
    'rainy', 'snowy', 'very rainy', 'very snowy');
  HealthNames: array[0..3] of string[10] = (
    'good', 'fair', 'poor', 'very poor');
  PaceNames: array[0..2] of string[10] = (
    'steady', 'strenuous', 'grueling');
  RationNames: array[0..2] of string[10] = (
    'filling', 'meager', 'bare bones');
  IllnessNames: array[3..8] of string[10] = (
    'exhaustion', 'typhoid', 'cholera', 'measles', 'dysentery', 'a fever');

var
  SoundFlag: Byte absolute UInit.SoundFlag;
  JoystickSaved: Byte absolute UInit.JoystickEnabled;
  EscCount: Word absolute UInit.EscCount;
  InputResult: Word absolute UInit.KeyState;
  Answer: string absolute UInit.Answer;
  SavedExitProc: Pointer absolute UInit.SavedExitProc;
  GameQuitFlag: Boolean absolute UInit.QuitRequested;
  VerifyFlag: Byte absolute UInit.VerifyFlag;
  OldTimerVector: Pointer absolute UInit.OldTimerVector;
  TimerVector: Pointer absolute UInit.NewTimerVector;
  DrawRect: array[0..3] of Integer absolute DrawRectInit;
  BannerRect: array[0..3] of Integer absolute BannerRectInit;
  TimerCounter: Pointer absolute UInit.TimerState;
  JoyXMin: Integer absolute UInit.JoyLeft;
  JoyXMax: Integer absolute UInit.JoyRight;
  JoyYMin: Integer absolute UInit.JoyUp;
  JoyYMax: Integer absolute UInit.JoyDown;
  JoystickCalibrated: Byte absolute UInit.JoystickCalibrated;
  LastButton1: Byte absolute UInit.Flag154B;
  LastButton2: Byte absolute UInit.Flag154C;
  LastJoyX: Integer absolute UInit.LastJoyX;
  LastJoyY: Integer absolute UInit.LastJoyY;
  SettingsName: string[12] absolute UInit.SettingsName;
  SavedImage: Pointer absolute UInit.SavedImage;
  SavedImageSize: Word absolute UInit.SavedImageSize;
  BannerImage: Pointer absolute UInit.BannerImage;
  PanelX: Word absolute UInit.PanelX;
  PanelY: Word absolute UInit.PanelY;
  PanelActive: Byte absolute UInit.DisplayModeFlag;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  SaveX: Word absolute UInit.EditCursorX;
  SaveY: Word absolute UInit.PrevCursorY;
  TextTop: Word absolute UInit.TextTop;
  TextBottom: Word absolute UInit.TextBottom;
  PartyAbort: Byte absolute UInit.AbortFlag;
  PartyNames: array[0..4] of string[10] absolute UInit.PartyNames;
  Day: Byte absolute UInit.CurrentDay;
  Month: Byte absolute UInit.Month;
  Year: Integer absolute UInit.StartYear;
  OxenCount: Real absolute UInit.Oxen;
  FoodPounds: Integer absolute UInit.Food;
  ClothingCount: Byte absolute UInit.ClothingCount;
  Bullets: Integer absolute UInit.Ammo;
  WagonWheels: Byte absolute UInit.SpareWheels;
  WagonAxles: Byte absolute UInit.SpareAxles;
  WagonTongues: Byte absolute UInit.SpareTongues;
  Money: Real absolute UInit.Money;
  Health: Real absolute UInit.Health;
  PartyStatus: array[0..4] of Byte absolute UInit.PartyIllness;
  PartyDays: array[0..4] of Byte absolute UInit.PartyIllnessDays;
  Pace: ShortInt absolute UInit.Pace;
  Rations: ShortInt absolute UInit.Rations;
  CurrentLandmark: Integer absolute UInit.CurrentLandmark;
  RiverVariation: Real absolute UInit.WeatherFactor;
  RiverLevel: Real absolute UInit.ConditionFactor;
  HealthTrend: Real absolute UInit.Real1611;
  EnterFlag: Byte absolute UInit.DialogStopped;
  HighScores: TScoreTable absolute UInit.HighScores;
  DefaultHighScores: TScoreTable absolute DefaultHighScoresInit;
  Tombstones: array[0..1] of TTombstone;
  DrownedCount: Integer absolute UInit.DrownedCount;
  KeyOne: Char absolute UInit.KeyChar;
  KeyTwo: Char absolute UInit.KeyScan;
  TextCursorX: Word absolute UInit.TextCursorX;
  TextCursorY: Word absolute UInit.TextCursorY;
  SoundKey: Byte absolute UInit.InputChar;
  FontHandle: Integer absolute UInit.FontHandle;
  GraphicsColorFlag: Byte absolute UInit.GraphicsColorFlag;
  DiskRetry: Integer absolute UInit.DiskRetry;
  SickCount: Byte absolute UInit.IllnessCount;
  HealthAdj: Byte absolute UInit.TrailDelay;
  ClimateZone: Byte absolute UInit.TerrainZone;
  WeatherIndex: Integer absolute UInit.WeatherIndex;
  WeatherValue: Integer absolute UInit.WeatherSeverity;
  WeatherChanged: Word absolute UInit.WeatherChanged;
  WeatherFactor1: Real absolute UInit.WeatherFactor1;
  WeatherFactor2: Real absolute UInit.WeatherFactor2;
