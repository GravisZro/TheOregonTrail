{$S-}
unit UUI;

{ Reconstructed from image module 0x10490 (0x10490..0x14c60). }

interface

uses UGlobals;
type
  TSaveRecord = record
    Valid: Byte;
    Leader: string[10];
    PadA: array[0..85] of Byte;
    Location: Byte;
    PadB: array[0..43] of Byte;
  end;
  TSaveArray = array[0..39] of TSaveRecord;
  TTombstone = record
    F0, F1, F2: Byte;
    Name: string[10];
    Epitaph: string[40];
  end;
  TResourceRecord = array[0..6] of Real;
  TScoreRecord = record
    Name: string[15];
    Score: Integer;
end;
  TScoreTable = array[1..10] of TScoreRecord;
  TStr6 = string[6];
  TStr8 = string[8];
  TStr10 = string[10];
  TStr18 = string[18];
  TStr27 = string[27];
  TJoyCalRecord = packed record
    XMin, XMax, YMin, YMax: Word;
    Flag: Byte;
  end;
  TLocGlobals = packed record
    X: Word;
    Y: Word;
    Prompt: string[21];
    Pad: Word;
    SecondMargin: Word;
    HeaderTop: Word;
    ScreenMargin: Word;
  end;
  TLandmarkRec = packed record
    Name: string[27];
    Field0: Byte;
    NextLandmark: array[1..2] of Byte;
    Distance: array[1..2] of Byte;
    MapX: Word;
    MapY: Word;
  end;

procedure QuitProgram;
function RandomInt(n: Word): Integer;
procedure PollKeys(var Key1, Key2: Char);
procedure PlayMusicAndWait(Tune, Keys: string; var Ch: Char);
procedure ReadInput(a, b: Byte; Choices: string; var S: string);
procedure ReadChoice(a, b: Byte; Choices: string; var S: string);
function StringWidth(var S: string): Integer;
procedure GetTextPos(var X, Y: Word);
procedure SetTextPos(X, Y: Word);
procedure SetTextMode(Mode: Word);
procedure SetTextAttr(A, B: Word);
procedure DrawFontText(S: string);
procedure PlayTone(StartFreq, EndFreq, Duration: Integer; KeepSound: Boolean);
procedure PlayRandomTone(Base, Top, Count: Integer);
procedure GetJoystickPosition(Channel: Byte; var A, B: Integer; var B1, B2: Byte);
function DetectJoystick: Boolean;
procedure FatalDiskError(Code: Byte);
function HandleDiskError: Word;
procedure PascalTextXY(X, Y: Word; S: string);
procedure ClearRegion(X1, Y1, X2, Y2: Word);
procedure WaitSpace;
procedure GetKey(var Key: Char);
function ParseChoice(S: string): Integer;
procedure PascalText(X, Y: Word; S: string);
function WrapText(W: Integer; S: string): string;
procedure CenteredText(S: string; X, Y: Integer);
procedure ReadLine(var S: string);
procedure DrawRiverShape(X1, Y1, X2, Y2, Color: Word);
function CountLines(S: string): Word;
procedure InitScreen(A, B: Word);
procedure HideCursor;
procedure DrawResultPanel(X1, Y1, X2, Y2: Word);
procedure RestorePalette;
function GetLocationName(Index: Byte): TStr27;
procedure ReadGameRecords(var Recs: TSaveArray);
procedure WriteGameRecords(Recs: TSaveArray);
procedure SelectSavedGame(Prefix: TStr6; var Name: TStr12);
procedure ReadHighScores;
procedure WriteHighScores;
procedure ReadWriteTombstone(var Rec: TTombstone; WriteFlag: Boolean);
procedure DrawTombstone(Rec: TTombstone);
procedure DrawTopTenTable(Title: string; var Table: TScoreTable; Count: Word);
procedure DrawMainMenu;
function GetDateString: TStr18;
function FormatMoney(Amount: Real; Pad: Boolean): TStr8;
function WeatherName: TStr10;
function HealthName: TStr10;
function PaceName: TStr10;
function RationName: TStr10;
function AliveCount: Byte;
function GetTemperature: Integer;
function TempChangeProb: Real;
procedure LossAnimation;
procedure RemovePartyMember(Index: Byte);
procedure LoadResourceRecord(var R: TResourceRecord);
procedure StoreResourceRecord(var R: TResourceRecord);
function ResourceLossLine(Index: Word; Count: Integer): TStr27;
function DrownPeople(P: Real): string;
function LoseOxen(P: Real): string;
function LoseSupplies(P: Real): string;
procedure WaitEnter;
procedure ShowSupplies(MoneyFlag: Byte);
procedure DrawMessagePanel(S: string; Offset: Word);
procedure SelectRandomPerson(var Index: Byte);
procedure RandomIllness;
procedure AddDay(Flag: ShortInt);
procedure ShowLogo;
procedure ShutdownProgram;
procedure InitializeProgram;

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
  LocGlobalsVar: TLocGlobals absolute LocGlobals;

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
  SoundFlag: Byte absolute UGlobals.G_1582;
  JoystickSaved: Byte absolute UGlobals.G_1583;
  EscCount: Word absolute UGlobals.G_1584;
  InputResult: Word absolute UGlobals.G_1588;
  Answer: string absolute UGlobals.G_158C;
  SavedExitProc: Pointer absolute UGlobals.G_168E;
  GameQuitFlag: Boolean absolute UGlobals.G_1693;
  VerifyFlag: Byte absolute UGlobals.G_1692;
  OldTimerVector: Pointer absolute UGlobals.G_16AA;
  TimerVector: Pointer absolute UGlobals.G_16AE;
  DrawRect: array[0..3] of Integer absolute DrawRectInit;
  BannerRect: array[0..3] of Integer absolute BannerRectInit;
  TimerCounter: Pointer absolute UGlobals.G_16B2;
  JoyXMin: Integer absolute UGlobals.G_16B6;
  JoyXMax: Integer absolute UGlobals.G_16B8;
  JoyYMin: Integer absolute UGlobals.G_16BA;
  JoyYMax: Integer absolute UGlobals.G_16BC;
  JoystickCalibrated: Byte absolute UGlobals.G_16BE;
  LastButton1: Byte absolute UGlobals.G_16BF;
  LastButton2: Byte absolute UGlobals.G_16C0;
  LastJoyX: Integer absolute UGlobals.G_16C2;
  LastJoyY: Integer absolute UGlobals.G_16C4;
  SettingsName: string[12] absolute UGlobals.G_16CC;
  SavedImage: Pointer absolute UGlobals.G_17DA;
  SavedImageSize: Word absolute UGlobals.G_17DE;
  BannerImage: Pointer absolute UGlobals.G_17E0;
  PanelX: Word absolute UGlobals.G_17E8;
  PanelY: Word absolute UGlobals.G_17EA;
  PanelActive: Byte absolute UGlobals.G_17EC;
  CursorX: Word absolute UGlobals.G_17EE;
  CursorY: Word absolute UGlobals.G_17F0;
  SaveX: Word absolute UGlobals.G_17F2;
  SaveY: Word absolute UGlobals.G_17F4;
  TextTop: Word absolute UGlobals.G_17F6;
  TextBottom: Word absolute UGlobals.G_17F8;
  PartyAbort: Byte absolute UGlobals.G_17FA;
  PartyNames: array[0..4] of string[10] absolute UGlobals.G_17FE;
  Day: Byte absolute UGlobals.G_1835;
  Month: Byte absolute UGlobals.G_1836;
  Year: Integer absolute UGlobals.G_1837;
  OxenCount: Real absolute UGlobals.G_1839;
  FoodPounds: Integer absolute UGlobals.G_183F;
  ClothingCount: Byte absolute UGlobals.G_1841;
  Bullets: Integer absolute UGlobals.G_1842;
  WagonWheels: Byte absolute UGlobals.G_1844;
  WagonAxles: Byte absolute UGlobals.G_1845;
  WagonTongues: Byte absolute UGlobals.G_1846;
  Money: Real absolute UGlobals.G_1847;
  Health: Real absolute UGlobals.G_184D;
  PartyStatus: array[0..4] of Byte absolute UGlobals.G_1853;
  PartyDays: array[0..4] of Byte absolute UGlobals.G_1858;
  Pace: ShortInt absolute UGlobals.G_185D;
  Rations: ShortInt absolute UGlobals.G_185E;
  CurrentLandmark: Integer absolute UGlobals.G_185F;
  RiverVariation: Real absolute UGlobals.G_1861;
  RiverLevel: Real absolute UGlobals.G_1867;
  HealthTrend: Real absolute UGlobals.G_1886;
  EnterFlag: Byte absolute UGlobals.G_188D;
  HighScores: TScoreTable absolute UGlobals.G_18E8;
  DefaultHighScores: TScoreTable absolute DefaultHighScoresInit;
  Tombstones: array[0..1] of TTombstone;
  DrownedCount: Integer absolute UGlobals.G_19EE;
  KeyOne: Char absolute UGlobals.G_19FE;
  KeyTwo: Char absolute UGlobals.G_19FF;
  TextCursorX: Word absolute UGlobals.G_1A06;
  TextCursorY: Word absolute UGlobals.G_1A08;
  SoundKey: Byte absolute UGlobals.G_1A0A;
  FontHandle: Integer absolute UGlobals.G_1A0C;
  GraphicsColourFlag: Byte absolute UGlobals.G_1A10;
  DiskRetry: Integer absolute UGlobals.G_1A0E;
  SickCount: Byte absolute UGlobals.G_199E;
  HealthAdj: Byte absolute UGlobals.G_199F;
  ClimateZone: Byte absolute UGlobals.G_19A0;
  WeatherIndex: Integer absolute UGlobals.G_19A2;
  WeatherValue: Integer absolute UGlobals.G_19A4;
  WeatherChanged: Word absolute UGlobals.G_19A6;
  WeatherFactor1: Real absolute UGlobals.G_19A8;
  WeatherFactor2: Real absolute UGlobals.G_19AE;

implementation

uses Crt, Graph, UFont, UImage, UMem, UPCX, ULicense;

type
  TPCXHeader = record
    Reserved: array[0..3] of Byte;
    XMin, YMin, XMax, YMax: Word;
    Rest: array[0..115] of Byte;
  end;

  { Overlay of the licence data written by ULICENSE at DS:0x1A10.
    Version1/Version2 live at 0x1BA8/0x1BAA and the three licence text
    strings at 0x1BAC, 0x1C50 and 0x1CCB. }
  TLicenseArea = record
    Pad0: array[0..$189] of Byte;
    LicenseFlag: Word;
    Pad1: array[0..$B] of Byte;
    Version1: Integer;
    Version2: Integer;
    Text1: string[163];
    Text2: string[122];
    Text3: string;
  end;

  TSettingsTail = record
    Pad: array[0..13] of Byte;
    Extra: string;
  end;



var
  LicenseArea: TLicenseArea absolute UGlobals.G_1A10;
  { The string just above SettingsName (DS:0x16DA), cleared at startup. }
  SettingsTail: TSettingsTail absolute UGlobals.G_16CC;
  DrawRectRec: UImage.TClipRect absolute DrawRectInit;
  BannerRectRec: UImage.TClipRect absolute BannerRectInit;

procedure QuitProgram;
begin
  Answer := '0';
  GameQuitFlag := True;
end;

procedure TimerISR; interrupt;
begin
  TimerCounter := Pointer(LongInt(TimerCounter) + 1);
end;

function StrLen(S: string): Word;
begin
  StrLen := Length(S);
end;

function RandomInt(n: Word): Integer;
var
  R: Word;
begin
  R := Random(n);
  if R > $7FFF then
    R := R - $7FFF - 1;
  RandomInt := R;
end;

procedure PollKeys(var Key1, Key2: Char);
var
  B1, B2: Byte;
begin
  if KeyPressed then
  begin
    B1 := Ord(ReadKey);
    if B1 = 0 then
      B2 := Ord(ReadKey)
    else
      B2 := 0;
  end
  else
  begin
    B1 := 0;
    B2 := 0;
  end;
  Key1 := Chr(B1);
  Key2 := Chr(B2);
  if Key1 = #27 then
    EscCount := EscCount + 1
  else if Ord(Key1) + Ord(Key2) > 0 then
    EscCount := 0;
  if EscCount = 2 then
    QuitProgram;
end;

procedure PlayMusicAndWait(Tune, Keys: string; var Ch: Char);
var
  EscPress: Byte;
  KeyBuf1, KeyBuf2: Char;
  RKey: Char;
  Octave, Tempo, DelayUnit, DefLen, NoteMode: Integer;
  PadInt: Integer;
  NoteLen, PosI: Integer;
  C: Char;
  Dots: Integer;
  LastDigit: Char;
  Code: Integer;
  CalcReal: Real;
  TChar: Char;
  S3: string[3];
  Staccato: Byte;
  label MusicDone;

  procedure AdjustNote;
  var
    C: Char;
  begin
    C := Tune[PosI];
    if C = '-' then
    begin
      PosI := PosI + 1;
      if (NoteMode > 0) and (NoteMode <> 5) then
        NoteMode := NoteMode - 1;
    end;
    if (C = '#') or (C = '+') then
    begin
      PosI := PosI + 1;
      if (NoteMode < 11) and (NoteMode <> 4) then
        NoteMode := NoteMode + 1;
    end;
  end;

  procedure ParseLength;
  var
    C: Char;
    S: string[3];
  begin
    NoteLen := DefLen;
    Dots := 0;
    C := Tune[PosI];
    if Pos(C, '1234567890') > 0 then
    begin
      S := '';
      while Pos(C, '1234567890') > 0 do
      begin
        S := S + C;
        PosI := PosI + 1;
        C := Tune[PosI];
      end;
      Val(S, NoteLen, Code);
      if NoteLen > $40 then
        NoteLen := $40;
    end;
    while C = '.' do
    begin
      Dots := Dots + 1;
      PosI := PosI + 1;
      C := Tune[PosI];
    end;
  end;

  procedure PlayNote;
  var
    I: Integer;
    Dur: Integer;
    Freq: Integer;
  begin
    Dur := Round(DelayUnit / NoteLen);
    for I := 1 to Dots do
      Dur := Round(Dur * 1.5);
    if Staccato <> 0 then
      Dur := Round(Dur / 2.0);
    if NoteMode <= 11 then
    begin
      Freq := NoteFreq[NoteMode];
      for I := 7 downto Octave do
        Freq := Round(Freq / 2.0);
      if SoundFlag <> 0 then
        Sound(Freq);
    end
    else
      NoSound;
    Delay(Dur);
    NoSound;
    if Staccato <> 0 then
      Delay(Dur);
  end;

  procedure DoNote;
  begin
    PosI := PosI + 1;
    AdjustNote;
    ParseLength;
    PlayNote;
  end;

begin
  Octave := 4;
  Tempo := 120;
  Staccato := 0;
  CalcReal := 60000.0 / Tempo * 4.0;
  DelayUnit := Round(CalcReal);
  DefLen := 4;
  Ch := #0;
  PosI := 1;
  EscPress := 0;
  while KeyPressed do
    RKey := ReadKey;
  while True do
  begin
    if Length(Tune) < PosI then
      goto MusicDone;
    PollKeys(KeyBuf1, KeyBuf2);
    if KeyBuf1 > #0 then
    begin
      RKey := KeyBuf1;
      if RKey = #27 then
        EscPress := EscPress + 1
      else
        EscPress := 0;
      if EscPress = 2 then
      begin
        QuitProgram;
        goto MusicDone;
      end;
      if RKey = #19 then
        SoundFlag := Ord(SoundFlag = 0);
      if Pos(RKey, Keys) > 0 then
      begin
        Ch := RKey;
        NoSound;
        goto MusicDone;
      end;
    end;
    C := Tune[PosI];
    case C of
      'c', 'C':
        begin
          NoteMode := 0;
          DoNote;
        end;
      'd', 'D':
        begin
          NoteMode := 2;
          DoNote;
        end;
      'e', 'E':
        begin
          NoteMode := 4;
          DoNote;
        end;
      'f', 'F':
        begin
          NoteMode := 5;
          DoNote;
        end;
      'g', 'G':
        begin
          NoteMode := 7;
          DoNote;
        end;
      'a', 'A':
        begin
          NoteMode := 9;
          DoNote;
        end;
      'b', 'B':
        begin
          NoteMode := 11;
          DoNote;
        end;
      'o', 'O':
        begin
          PosI := PosI + 1;
          while Pos(Tune[PosI], '0123456789') > 0 do
          begin
            LastDigit := Tune[PosI];
            PosI := PosI + 1;
          end;
          Val(LastDigit, Octave, Code);
          if Octave > 7 then
            Octave := 7;
        end;
      '>':
        begin
          if Octave < 11 then
            Octave := Octave + 1;
          PosI := PosI + 1;
        end;
      '<':
        begin
          if Octave > 0 then
            Octave := Octave - 1;
          PosI := PosI + 1;
        end;
      'l', 'L':
        begin
          PosI := PosI + 1;
          ParseLength;
          DefLen := NoteLen;
        end;
      'p', 'P':
        begin
          NoteMode := 12;
          PosI := PosI + 1;
          ParseLength;
          PlayNote;
        end;
      't', 'T':
        begin
          PosI := PosI + 1;
          TChar := Tune[PosI];
          if Pos(TChar, '1234567890') > 0 then
          begin
            S3 := '';
            while Pos(TChar, '1234567890') > 0 do
            begin
              S3 := S3 + TChar;
              PosI := PosI + 1;
              TChar := Tune[PosI];
            end;
            Val(S3, Tempo, Code);
            if (Tempo > $FF) or (Tempo < 0) then
              Tempo := $FF
            else if Tempo < $20 then
              Tempo := $20;
          end;
          CalcReal := 60000.0 / Tempo * 4.0;
          DelayUnit := Round(CalcReal);
        end;
      's', 'S':
        begin
          PosI := PosI + 1;
          if Staccato = 1 then
            Staccato := 0
          else
            Staccato := 1;
        end;
    else
      PosI := PosI + 1;
    end;
  end;
  MusicDone: ;
end;

procedure ReadInput(a, b: Byte; Choices: string; var S: string);
var
  Valid: string[255];
  Key: Byte;
  PrevKey: Byte;
  NoEcho: Byte;
  Ch: Char;
  label NextInput, InputDone;

  procedure ExpandChoices;
  var
    I, J: Integer;
  begin
    Valid := '';
    for I := 1 to StrLen(Choices) do
    begin
      if (Choices[I] = '-') and (I < Integer(StrLen(Choices))) then
      begin
        for J := Ord(Choices[I - 1]) to Ord(Choices[I + 1]) do
          Valid := Valid + Chr(J);
        I := I + 1;
      end
      else
        Valid := Valid + Choices[I];
    end;
  end;

  function MatchKey(C: Char): Boolean;
  var
    Found: Boolean;
    I, Len: Integer;
  begin
    I := 1;
    Found := False;
    Len := StrLen(Valid);
    while (I <= Len) and (not Found) do
    begin
      if Valid[I] = C then
        Found := True;
      I := I + 1;
    end;
    MatchKey := Found;
  end;

  procedure RedrawPrompt;
  var
    R: Word;
  begin
    R := UFont.SetFontColors(0, 0);
    SetTextPos(TextCursorX - 8, TextCursorY);
    DrawFontText('_');
    R := UFont.SetFontColors(3, 0);
    SetTextPos(SaveX, SaveY);
    DrawFontText(S);
    SetTextPos(TextCursorX, TextCursorY);
    DrawFontText('_');
  end;

  function AcceptKey: Boolean;
  begin
    if NoEcho <> 0 then
      AcceptKey := MatchKey(Chr(Key)) and
           (Integer(b) >= Integer(StrLen(S))) and
           (Integer(a) <= Integer(StrLen(S)))
    else
      AcceptKey := (Key = 13) and
           (Integer(b) >= Integer(StrLen(S))) and
           (Integer(a) <= Integer(StrLen(S)));
  end;

begin
  ExpandChoices;
  SetTextPos(SaveX, SaveY);
  NoEcho := Ord(b = 0);
  if NoEcho = 0 then
  begin
    DrawFontText('_');
    RedrawPrompt;
  end;
  PrevKey := 0;
  NextInput:
  Key := Ord(ReadKey);
  if Chr(Key) = Chr(SoundKey) then
  begin
    InputResult := 4;
    goto InputDone;
  end;
  if MatchKey(Chr(Key)) and (Integer(StrLen(S)) < Integer(b)) then
    S := Concat(S, Chr(Key))
  else if Key = 8 then
  begin
    if Length(S) <> 0 then
      S := Copy(S, 1, StrLen(S) - 1);
  end;
  if NoEcho = 0 then
    RedrawPrompt;
  if (Key = 27) and (PrevKey = 27) then
  begin
    QuitProgram;
    goto InputDone;
  end;
  PrevKey := Key;
  if not AcceptKey then
    goto NextInput;
  if NoEcho = 0 then
    PascalText(SaveX, SaveY, S + ' ')
  else
    S[1] := Chr(Key);
  InputResult := 0;
  InputDone: ;
end;

procedure ReadChoice(a, b: Byte; Choices: string; var S: string);
var
  Special: Boolean;
begin
  EscCount := 0;
  repeat
    S := '';
    ReadInput(a, b, Choices, S);
    Special := (SoundKey = 19) and (InputResult = 4);
    if Special then
      SoundFlag := Ord(SoundFlag = 0);
  until (not Special) or GameQuitFlag;
end;

function StringWidth(var S: string): Integer;
begin
  StringWidth := Length(S) * 8;
end;

procedure GetTextPos(var X, Y: Word);
begin
  X := TextCursorX;
  Y := TextCursorY;
end;

procedure SetTextPos(X, Y: Word);
begin
  TextCursorX := X;
  TextCursorY := Y;
end;

procedure SetTextMode(Mode: Word);
var
  R: Word;
begin
  R := UFont.SelectFont(Mode);
end;

procedure SetTextAttr(A, B: Word);
var
  R: Word;
begin
  R := UFont.SetFontColors(A, B);
end;

procedure DrawFontText(S: string);
var
  Pad1: array[1..84] of Byte;
  R: Word;
  Pad2: Word;
begin
  R := UFont.DrawString(S, TextCursorX, TextCursorY + 6);
  TextCursorX := TextCursorX + StrLen(S) * 8;
end;

procedure LoadFont(FileName: string);
var
  R: Word;
begin
  FontHandle := UFont.LoadFont(1, FileName);
  if FontHandle < 1 then
    Halt(2);
  R := UFont.SelectFont(FontHandle);
  R := UFont.SetFontRenderMode(0);
end;

procedure UnloadFont;
var
  R: Word;
begin
  R := UFont.UnloadFont(FontHandle);
  if R <> 0 then
    DrawFontText('Problem unloading font.');
end;

procedure PlayTone(StartFreq, EndFreq, Duration: Integer; KeepSound: Boolean);
var
  Step: Integer;
  Ratio: Real;
  DelayTime, Diff, Count: Integer;
begin
  Diff := Abs(EndFreq - StartFreq);
  if Duration <> 0 then
    Ratio := Abs(Diff / Duration)
  else
    Ratio := 0.0;
  if Abs(Ratio) = 0.0 then
  begin
    Step := 1;
    DelayTime := Duration;
  end;
  if (Abs(Ratio) < 1.0) and (Ratio <> 0.0) then
  begin
    Step := 1;
    DelayTime := Round(Duration / Diff);
  end;
  if Abs(Ratio) > 1.0 then
  begin
    Step := Round(Ratio);
    DelayTime := 1;
  end;
  if StartFreq < EndFreq then
  begin
    Count := 0;
    repeat
      Count := Count + 1;
      if SoundFlag <> 0 then
        Sound(StartFreq);
      Delay(DelayTime);
      StartFreq := StartFreq + Step;
    until (Count * DelayTime >= Duration) or (StartFreq >= EndFreq);
  end
  else
  begin
    Count := 0;
    repeat
      Count := Count + 1;
      if SoundFlag <> 0 then
        Sound(StartFreq);
      Delay(DelayTime);
      StartFreq := StartFreq - Step;
    until (Count * DelayTime >= Duration) or (StartFreq <= EndFreq);
  end;
  if not KeepSound then
    NoSound;
end;

procedure PlayRandomTone(Base, Top, Count: Integer);
var
  Diff, I, Freq, J: Integer;
begin
  Diff := Abs(Top - Base);
  I := 0;
  while I <= Count do
  begin
    I := I + 1;
    for J := 1 to 4 do
    begin
      Freq := Base + Random(Diff);
      if SoundFlag <> 0 then
        Sound(Freq);
    end;
  end;
  NoSound;
end;

procedure GetJoystickPosition(Channel: Byte; var A, B: Integer; var B1, B2: Byte);
var
  Data: array[0..200] of Byte;
  I: Word;
  Pad: Word;
  M1, M2, X1, X2: Byte;
begin
  A := 0;
  B := 0;
  if Channel = 1 then
  begin
    M1 := 1; M2 := 2; X1 := $10; X2 := $20;
  end
  else
  begin
    M1 := 4; M2 := 8; X1 := $40; X2 := $80;
  end;
  Port[$201] := 0;
  for I := 1 to 200 do
    Data[I] := Port[$201];
  for I := 1 to 200 do
  begin
    A := A + Ord((Data[I] and M1) > 0);
    B := B + Ord((Data[I] and M2) > 0);
  end;
  B1 := Ord((Data[200] and X1) = 0);
  B2 := Ord((Data[200] and X2) = 0);
end;

function DetectJoystick: Boolean;
var
  I: Integer;
  A, B: Integer;
  B1, B2: Byte;
begin
  DetectJoystick := True;
  for I := 1 to 100 do
  begin
    GetJoystickPosition(1, A, B, B1, B2);
    if (B1 <> 0) or (B2 <> 0) then
      DetectJoystick := False;
  end;
end;

procedure FatalDiskError(Code: Byte);
var
  Ch: Char;
  Tmp: string;
  S: string;
begin
  DrawResultPanel($2E, $50, $112, $85);
  case Code of
    5:
      PascalText($3A, $5A, '   File access denied.');
    $96:
      PascalText($3A, $5A, '   Please remove write\protection from the disk.');
    $98:
      PascalText($3A, $5A, ' Please insert the disk.');
    $A2:
      PascalText($3A, $5A, '  Unable to access file.');
  else
    begin
      Str(Code, Tmp);
      S := '    Disk error: ' + Tmp;
      PascalText($3A, $5A, S);
    end;
  end;
  PascalText($3A, $78, 'Press any key to continue.');
  Ch := ReadKey;
  if Ch = #27 then
    Halt(0);
  RestorePalette;
end;

function HandleDiskError: Word;
var
  Code: Integer;
begin
  HandleDiskError := 1;
  Code := IOResult;
  if Code = 0 then
    Exit;
  HandleDiskError := 2;
  if Code = 5 then
  begin
    FatalDiskError(5);
    HandleDiskError := 3;
  end
  else if Code = $A2 then
  begin
    Delay(100);
    DiskRetry := DiskRetry + 1;
    if DiskRetry >= 6 then
    begin
      FatalDiskError($A2);
      HandleDiskError := 3;
    end;
  end
  else
    FatalDiskError(Code);
end;

procedure PascalTextXY(X, Y: Word; S: string);
begin
  SetTextPos(X, Y);
  DrawFontText(S);
end;

procedure ClearRegion(X1, Y1, X2, Y2: Word);
begin
  SetViewport(X1, Y1, X2, Y2, True);
  ClearViewport;
  SetViewport(0, 0, 319, 199, True);
end;

procedure WaitSpace;
var
  Img: Pointer;
  S: string;
  Size: Word;
  Code: Word;
begin
  Size := ImageSize(1, 190, 318, 199);
  GetMem(Img, Size);
  GetImage(1, 190, 318, 199, Img^);
  ClearRegion(1, 190, 318, 198);
  GotoXY(1, $19);
  PascalTextXY($37, $BF, PressSpace);
  ReadChoice(0, 0, ' ' + #13, S);
  Graph.PutImage(1, 190, Img^, 0);
  FreeMem(Img, Size);
end;

procedure GetKey(var Key: Char);
var
  X, Y: Integer;
  B1, B2: Byte;
begin
  Key := #0;
  if JoystickSaved = 0 then
  begin
    GetJoystickPosition(1, X, Y, B1, B2);
    if JoyXMin <= JoyXMax then
    begin
      if X <= JoyXMin then X := 0
      else if X < JoyXMax then X := 1
      else X := 2;
    end
    else
    begin
      if X >= JoyXMin then X := 0
      else if X > JoyXMax then X := 1
      else X := 2;
    end;
    if JoyYMin <= JoyYMax then
    begin
      if Y <= JoyYMin then Y := 0
      else if Y < JoyYMax then Y := 1
      else Y := 2;
    end
    else
    begin
      if Y >= JoyYMin then Y := 0
      else if Y > JoyYMax then Y := 1
      else Y := 2;
    end;
  end;
  if (JoystickCalibrated <> 0) and (JoystickSaved = 0) and
     (X < 200) and (Y < 200) then
  begin
    if (X <> LastJoyX) or (Y <> LastJoyY) then
      Key := Chr($37 - Y * 3 + X);
    LastJoyX := X;
    LastJoyY := Y;
    if (B2 <> 0) and (LastButton2 = 0) then
      Key := #13;
    LastButton2 := B2;
    if (B1 <> 0) and (LastButton1 = 0) then
      Key := ' ';
    LastButton1 := B1;
  end;
  PollKeys(KeyOne, KeyTwo);
  if GameQuitFlag then
    Exit;
  if KeyOne > #0 then
    Key := KeyOne;
  if KeyTwo > #0 then
    Key := Chr(Ord(KeyTwo) + $80);
end;

function ParseChoice(S: string): Integer;
var
  N: Word;
  Code: Integer;
begin
  Val(S, N, Code);
  ParseChoice := N;
end;

procedure PascalText(X, Y: Word; S: string);
var
  Tmp: string;
  P: Integer;
begin
  SetTextPos(X, Y);
  repeat
    P := Pos('\', S);
    if P = 0 then
      DrawFontText(S)
    else
    begin
      if P > 1 then
      begin
        Tmp := Copy(S, 1, P - 1);
        DrawFontText(Tmp);
      end;
      Delete(S, 1, P);
    end;
    Y := Y + 9;
    GetTextPos(SaveX, SaveY);
    SetTextPos(X, Y);
  until P = 0;
  CursorX := X;
  CursorY := Y;
end;

function WrapText(W: Integer; S: string): string;
var
  WordPart, Line, Candidate, Out: string;
  LastW, P: Integer;
  label WrapOuter, WrapInner, WrapDone;
begin
  Out := '';
  WrapOuter:
  if StringWidth(S) <= W then
    goto WrapDone;
  while S[1] = ' ' do
    Delete(S, 1, 1);
  Line := '';
  WrapInner:
  P := Pos(' ', S);
  if (P = 0) or ((W div 8 + 1) < P) then
  begin
    P := W div 9;
    Insert(' ', S, P);
  end;
  WordPart := Copy(S, 1, P - 1);
  Candidate := Line + ' ' + WordPart;
  LastW := StringWidth(Candidate);
  if LastW <= W then
  begin
    Delete(S, 1, P);
    if Length(Line) > 0 then
      Line := Line + ' ';
    Line := Line + WordPart;
  end;
  if LastW <= W then
    goto WrapInner;
  Out := Out + Line + '\';
  goto WrapOuter;
  WrapDone: ;
  WrapText := Out + S;
end;

procedure CenteredText(S: string; X, Y: Integer);
begin
  SetTextPos(X - Trunc(StringWidth(S) / 2), Y);
  DrawFontText(S);
end;

procedure ReadLine(var S: string);
var
  X, Y: Word;
begin
  X := SaveX;
  Y := SaveY;
  repeat
    SaveX := X;
    SaveY := Y;
    SetTextPos(X, Y);
    DrawFontText('   ');
    S := '';
    ReadInput(1, 3, 'YESNOyesno', S);
    if GameQuitFlag then
      Exit;
  until (S[1] = 'Y') or (S[1] = 'y') or (S[1] = 'N') or (S[1] = 'n');
  S := UpCase(S[1]);
end;

procedure DrawRiverShape(X1, Y1, X2, Y2, Color: Word);
var
  I: Word;
begin
  SetColor(Color);
  for I := 0 to 2 do
  begin
    Line(X1 + 3 - I, Y1 + 1 + I, X1 + 3 - I, Y2 - 1 - I);
    Line(X1 + 3 - I, Y2 - 1 - I, X2 - 3 + I, Y2 - 1 - I);
    Line(X2 - 3 + I, Y2 - 1 - I, X2 - 3 + I, Y1 + 1 + I);
    Line(X2 - 3 + I, Y1 + 1 + I, X1 + 3 - I, Y1 + 1 + I);
  end;
  Line(X1 + 4, Y1 + 1, X1 + 4, Y2 - 1);
  Line(X2 - 4, Y1 + 1, X2 - 4, Y2 - 1);
  CursorX := X1 + $D;
  CursorY := Y1 + 7;
end;

function CountLines(S: string): Word;
var
  I, Count: Integer;
begin
  Count := 0;
  for I := 1 to Length(S) do
    if S[I] = '\' then
      Count := Count + 1;
  CountLines := Count;
end;

procedure InitScreen(A, B: Word);
begin
  TextTop := A + $13;
  TextBottom := B;
  UImage.DrawImage(BannerImage, DrawRectRec, 8, A);
  UImage.DrawImage(BannerImage, DrawRectRec, 8, B);
end;

procedure HideCursor;
begin
  ClearRegion(0, TextTop, $13F, TextBottom);
end;

procedure DrawResultPanel(X1, Y1, X2, Y2: Word);
begin
  SavedImageSize := ImageSize(X1, Y1, X2, Y2);
  GetMem(SavedImage, SavedImageSize);
  GetImage(X1, Y1, X2, Y2, SavedImage^);
  ClearRegion(X1, Y1, X2, Y2);
  DrawRiverShape(X1, Y1, X2, Y2, 3);
  PanelX := X1;
  PanelY := Y1;
  PanelActive := PanelDefaultOn;
end;

procedure RestorePalette;
begin
  Graph.PutImage(PanelX, PanelY, SavedImage^, 0);
  FreeMem(SavedImage, SavedImageSize);
  PanelActive := PanelDefaultOff;
end;

function GetLocationName(Index: Byte): TStr27;
var
  Tmp: string[27];
begin
  Tmp := LocationNames[Index].Name;
  if Tmp[1] = 't' then
    Delete(Tmp, 1, 4);
  GetLocationName := Tmp;
end;

procedure ReadGameRecords(var Recs: TSaveArray);
var
  F: file of TSaveRecord;
  Code: Word;
  I: Word;
begin
  Assign(F, 'games.rec');
  DiskRetry := 0;
  repeat
    {$I-}
    Reset(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code <> 3 then
  begin
    for I := 0 to 39 do
      Read(F, Recs[I]);
    Close(F);
  end
  else
    Recs[0].Valid := 0;
end;

procedure WriteGameRecords(Recs: TSaveArray);
var
  F: file of TSaveRecord;
  Code: Word;
  I: Word;
begin
  Assign(F, 'games.rec');
  DiskRetry := 0;
  repeat
    {$I-}
    Rewrite(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code <> 3 then
  begin
    for I := 0 to 39 do
      Write(F, Recs[I]);
    Close(F);
  end;
end;

{ 0x10420:0x1eb9 -- v2.1 saved-game selector.  The v2.0 GAMES.REC slot
  list was replaced by named *.gam files: enumerate up to 36 file names
  with FindFirst/FindNext, list them numbered twelve per column, prompt
  for a number (allowing an empty answer for "more" when the directory
  holds more than 36 files) and hand the chosen file name back.

  The original signature is `(Prefix: TStr6; var Name: TStr12)`: the
  disassembly stores an empty length byte through [bp+6] and copies the
  twelve-byte directory entry there. }
procedure SelectSavedGame(Prefix: TStr6; var Name: TStr12);
var
  Names: array[1..36] of string[12];
  PadStr: string[13];
  Rec: UMem.TSearchRec;
  Prompt: string;
  Count, I: Integer;
  MinLen, MaxLen: Word;
  Choice: Integer;
  Pad2: Word;
  Entry: string[13];
  Selected, Done, MoreFiles: Boolean;
  Choices: string;
begin
  Selected := False;
  Name[0] := #0;
  MoreFiles := False;
  ClearDevice;
  CenteredText(Prefix + 'Saved Games', $A0, 0);
  SetColor(1);
  Line(0, $11, $13F, $11);
  SetColor(15);
  CursorX := 8;
  repeat
    Done := False;
    UMem.FindFirst('*.gam', $3F, Rec);
    if UMem.DosError > 0 then
      Exit;
    repeat
      ClearRegion(0, $18, $13F, $C7);
      Count := 0;
      while (Count < $24) and (UMem.DosError = 0) do
      begin
        Count := Count + 1;
        Names[Count] := Rec.Name;
        UMem.FindNext(Rec);
      end;
      if UMem.DosError = 0 then
        MoreFiles := True
      else
        Done := True;
      for I := 1 to Count do
      begin
        if I mod 12 = 1 then
        begin
          CursorY := $18;
          CursorX := (I div 12) * $70;
        end;
        Str(I: 2, Entry);
        Entry := Entry + '. ' + Copy(Names[I], 1, Pos('.', Names[I]) - 1);
        PascalText(CursorX, CursorY + 2, Entry);
      end;
      Prompt := 'Enter the game number';
      MinLen := 1;
      if MoreFiles then
      begin
        Prompt := Prompt + ' or press\the Enter Key for more';
        MinLen := 0;
      end;
      Prompt := Prompt + ': ';
      PascalText(8, $B4, Prompt);
      if Count > 9 then
      begin
        Choices := '0-9';
        MaxLen := 2;
      end
      else
      begin
        Str(Count, Choices);
        Choices := '1-' + Choices;
        MaxLen := 1;
      end;
      ReadChoice(MinLen, MaxLen, Choices, Answer);
      if GameQuitFlag then
        Exit;
      Choice := ParseChoice(Answer);
      if (Choice > 0) and (Choice <= Count) then
      begin
        Done := True;
        Selected := True;
        Name := Names[Choice];
      end;
    until Done;
  until Selected;
end;

procedure ReadHighScores;
var
  Code: Word;
  F: file of TScoreTable;
begin
  Assign(F, 'hiscores.rec');
  DiskRetry := 0;
  repeat
    {$I-}
    Reset(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    if Eof(F) then
      Code := 3
    else
      Read(F, HighScores);
    Close(F);
  end;
  if Code = 3 then
    HighScores := DefaultHighScores;
end;

procedure WriteHighScores;
var
  F: file of TScoreTable;
  Code: Word;
begin
  if GameQuitFlag then
    Exit;
  Assign(F, 'hiscores.rec');
  DiskRetry := 0;
  repeat
    {$I-}
    Rewrite(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    Write(F, HighScores);
    Close(F);
  end;
end;

procedure ReadWriteTombstone(var Rec: TTombstone; WriteFlag: Boolean);
var
  Idx: Word;
  I: Word;
  F: file of TTombstone;
  Data: array[0..1] of TTombstone;
  Code: Word;
begin
  if CurrentLandmark < 8 then
    Idx := 0
  else
    Idx := 1;
  if GameQuitFlag then
    Exit;
  Assign(F, 'TOMB.REC');
  DiskRetry := 0;
  repeat
    {$I-}
    Reset(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    if Eof(F) then
      Code := 3
    else
      for I := 0 to 1 do
        Read(F, Data[I]);
    Close(F);
  end;
  if Code = 3 then
  begin
    for I := 0 to 1 do
      with Data[I] do
      begin
        F0 := 0;
        F1 := 0;
        F2 := 0;
        Name := '';
        Epitaph := '';
      end;
  end;
  if not WriteFlag then
    Rec := Data[Idx]
  else
  begin
    Data[Idx] := Rec;
    DiskRetry := 0;
    repeat
      {$I-}
      Rewrite(F);
      {$I+}
      Code := HandleDiskError;
    until (Code = 1) or (Code = 3);
    if Code = 1 then
    begin
      for I := 0 to 1 do
        Write(F, Data[I]);
      Close(F);
    end;
  end;
end;

procedure DrawTombstone(Rec: TTombstone);
var
  Line1, Line2, Line3: string[42];
  P: Integer;
  Pad: Word;
  FontResult, FillColor, LineColor: Word;
begin
  if GraphicsColourFlag <> 0 then
  begin
    FillColor := $6A;
    LineColor := $15;
  end
  else
  begin
    FillColor := 1;
    LineColor := 2;
  end;
  Line2 := '';
  Line3 := '';
  Line1 := WrapText($8C, Rec.Epitaph);
  P := Pos('\', Line1);
  if P > 0 then
  begin
    Line2 := Copy(Line1, P + 1, 40);
    Line1 := Copy(Line1, 1, P - 1);
    P := Pos('\', Line2);
    if P > 0 then
    begin
      Line3 := Copy(Line2, P + 1, 40);
      Line2 := Copy(Line2, 1, P - 1);
    end;
  end
  else
  begin
    Line2 := Line1;
    Line1 := '';
  end;
  ClearDevice;
  SetFillStyle(1, FillColor);
  Bar(0, $62, $13F, $BD);
  SetFillStyle(1, 15);
  Bar($64, $64, $118, $A5);
  SetFillStyle(1, LineColor);
  SetColor(LineColor);
  PieSlice($B8, $64, $5A, $B4, $5A);
  FillPoly(4, TombstonePoly);
  SetFillStyle(1, 15);
  SetColor(15);
  PieSlice($BE, $64, 0, $B4, $5A);
  Line($64, $64, $64, $A5);
  FontResult := UFont.SetFontColors(0, 3);
  CenteredText('Here lies', $BC, $46);
  CenteredText(Rec.Name, $BC, $51);
  CenteredText(Line1, $BC, $69);
  CenteredText(Line2, $BC, $72);
  CenteredText(Line3, $BC, $7B);
  FontResult := UFont.SetFontColors(3, 0);
end;

procedure DrawTopTenTable(Title: string; var Table: TScoreTable; Count: Word);
var
  Scores: TScoreTable absolute Table;
  I: Word;
  Score: Integer;
  Y: Word;
begin
  CenteredText(Title, $A0, 8);
  PascalText(0, $1F, '  Name            Points    Rating\\');
  Y := CursorY - Count - 1;
  CursorY := Y;
  for I := 1 to 10 do
    PascalText(8, CursorY, Scores[I].Name);
  CursorY := Y;
  for I := 1 to 10 do
  begin
    Score := Scores[I].Score;
    if Score < $7FFF then
      Str(Score: 5, Answer)
    else
      Answer := '';
    case Score of
      0..$BB7:
        Answer := Answer + '   Greenhorn';
      $BB8..$176F:
        Answer := Answer + '   Adventurer';
      $1770..$7530:
        Answer := Answer + '   Trail guide';
    end;
    PascalText($90, CursorY, Answer);
  end;
end;

procedure DrawMainMenu;
begin
  ClearDevice;
  UImage.DrawImage(BannerImage, BannerRectRec, 8, 0);
  InitScreen($1E, $A5);
end;

function GetDateString: TStr18;
var
  MonthStr, DayStr, YearStr: string[10];
begin
  MonthStr := MonthNames[Month];
  Str(Day, DayStr);
  Str(Year, YearStr);
  GetDateString := MonthStr + ' ' + DayStr + ', ' + YearStr;
end;

function FormatMoney(Amount: Real; Pad: Boolean): TStr8;
var
  S: TStr8;
begin
  Str(Amount: 8: 2, S);
  while S[1] = ' ' do
    Delete(S, 1, 1);
  S := '$' + S;
  while (Length(S) < 8) and (Pad = True) do
    S := ' ' + S;
  FormatMoney := S;
end;

function WeatherName: TStr10;
begin
  WeatherName := WeatherNames[WeatherIndex];
end;

function HealthName: TStr10;
begin
  HealthName := HealthNames[Trunc(Health / 35.0)];
end;

function PaceName: TStr10;
begin
  PaceName := PaceNames[Pace];
end;

function RationName: TStr10;
begin
  RationName := RationNames[Rations];
end;

function AliveCount: Byte;
var
  I, C: Byte;
begin
  C := 0;
  for I := 0 to 4 do
    if PartyStatus[I] < $FF then
      C := C + 1;
  AliveCount := C;
end;

function GetTemperature: Integer;
begin
  GetTemperature := TempTable[ClimateZone, Month * 2 - 1] - 50;
end;

function TempChangeProb: Real;
begin
  TempChangeProb := (TempTable[ClimateZone, Month * 2] - 30) * 0.003;
end;

procedure LossAnimation;
begin
  if SoundFlag <> 0 then
  begin
    PlayTone(20, 220, 30, False);
    Delay(30);
    PlayTone(300, 20, 50, False);
    Delay(30);
    PlayTone(150, 20, 70, False);
    PlayRandomTone(200, 2200, 700);
    PlayRandomTone(2000, 10000, 2000);
    PlayRandomTone(3000, 20000, 1000);
  end
  else
    Delay(500);
end;

procedure RemovePartyMember(Index: Byte);
var
  Last: Byte;
  Tmp: string[10];
begin
  if Index = 0 then
  begin
    PartyAbort := 1;
    Exit;
  end;
  if Health > 105.0 then
    Health := 105.0;
  Last := AliveCount - 1;
  PartyStatus[Index] := PartyStatus[Last];
  PartyStatus[Last] := $FF;
  PartyDays[Index] := PartyDays[Last];
  Tmp := PartyNames[Index];
  PartyNames[Index] := PartyNames[Last];
  PartyNames[Last] := Tmp;
end;

procedure LoadResourceRecord(var R: TResourceRecord);
begin
  R[0] := OxenCount;
  R[1] := ClothingCount;
  R[2] := Bullets;
  R[3] := WagonWheels;
  R[4] := WagonAxles;
  R[5] := WagonTongues;
  R[6] := FoodPounds;
end;

procedure StoreResourceRecord(var R: TResourceRecord);
begin
  OxenCount := R[0];
  ClothingCount := Round(R[1]);
  Bullets := Round(R[2]);
  WagonWheels := Round(R[3]);
  WagonAxles := Round(R[4]);
  WagonTongues := Round(R[5]);
  FoodPounds := Round(R[6]);
end;

function ResourceLossLine(Index: Word; Count: Integer): TStr27;
var
  S: string[27];
  Num: string[10];
begin
  S := ResourceNames[Index];
  if Count = 1 then
    case Index of
      0:
        Delete(S, 3, 2);
      1:
        Delete(S, 4, 1);
    else
      Delete(S, Pos('s', S), 1);
    end;
  Str(Count, Num);
  ResourceLossLine := Num + ' ' + S;
end;

function DrownPeople(P: Real): string;
var
  S: string;
  Alive, First, I: Integer;
begin
  S := '';
  Alive := AliveCount;
  if Alive > 1 then
    First := 1
  else
    First := 0;
  for I := Alive - 1 downto First do
  begin
    if Random < P then
    begin
      S := S + PartyNames[I] + ' (drowned)\';
      RemovePartyMember(I);
      DrownedCount := DrownedCount + 1;
      if DrownedCount > 10 then
        P := 0.0;
    end;
  end;
  DrownPeople := S;
end;

function LoseOxen(P: Real): string;
var
  Oxen, I, Lost: Integer;
  S: string;
begin
  Oxen := Trunc(OxenCount + 0.5);
  Lost := 0;
  if Oxen > 0 then
    for I := 1 to Oxen do
      if Random < P then
        Lost := Lost + 1;
  Str(Lost, Answer);
  case Lost of
    0:
      S := '';
    1:
      S := Answer + ' ox\';
    2..20:
      S := Answer + ' oxen\';
  end;
  if Lost > 0 then
    DrownedCount := DrownedCount + 1;
  OxenCount := Oxen - Lost;
  if OxenCount < 0.0 then
    OxenCount := 0.0;
  LoseOxen := S;
end;

function LoseSupplies(P: Real): string;
var
  S: string;
  R: TResourceRecord;
  I: Word;
  N: Integer;
begin
  S := '';
  LoadResourceRecord(R);
  for I := 1 to 6 do
  begin
    if (R[I] > 0.0) and (Random < P) then
    begin
      N := RandomInt(Trunc(R[I])) + 1;
      R[I] := R[I] - N;
      S := S + ResourceLossLine(I, N) + '\';
      DrownedCount := DrownedCount + 1;
    end;
  end;
  StoreResourceRecord(R);
  LoseSupplies := S;
end;

procedure WaitEnter;
var
  Img: Pointer;
  S: string;
  Size: Word;
begin
  Size := ImageSize(1, $BE, $13E, $C6);
  GetMem(Img, Size);
  GetImage(1, $BE, $13E, $C6, Img^);
  ClearRegion(1, $BE, $13E, $C6);
  GotoXY(1, $19);
  PascalTextXY($37, $C0, PressSpace);
  ReadChoice(0, 0, ' ' + #13, S);
  EnterFlag := Ord(S[1] = #13);
  Graph.PutImage(1, $BE, Img^, 0);
  FreeMem(Img, Size);
end;

procedure ShowSupplies(MoneyFlag: Byte);
var
  R: TResourceRecord;
  X, Y, I: Word;
  S: TStr8;
begin
  LoadResourceRecord(R);
  CenteredText('Your Supplies', $A0, 10);
  PascalText($5A, $1E, 'oxen             ');
  X := SaveX - 4;
  Y := SaveY;
  ClearRegion(X, Y, $13F, Y + $41);
  for I := 1 to 6 do
    PascalText(CursorX, CursorY, ResourceNames[I]);
  if MoneyFlag <> 0 then
    PascalText(CursorX, CursorY, 'money left');
  CursorX := X;
  CursorY := Y;
  for I := 0 to 6 do
  begin
    Str(Trunc(R[I] + 0.5): 4, S);
    PascalText(CursorX, CursorY, S);
  end;
  if MoneyFlag <> 0 then
    PascalText(CursorX - 10, CursorY, FormatMoney(Money, True));
end;

procedure DrawMessagePanel(S: string; Offset: Word);
var
  W: Integer;
begin
  W := StringWidth(S) + $1E;
  DrawResultPanel(160 - Trunc(W / 2), Offset + $47,
    160 + Trunc(W / 2), Offset + $5A);
  CenteredText(S, $A0, CursorY);
end;

procedure SelectRandomPerson(var Index: Byte);
var
  R, Count: Byte;
begin
  Count := AliveCount;
  R := RandomInt(Count);
  repeat
    if R < Count - 1 then
      R := R + 1
    else
      R := 0;
  until PartyStatus[R] < $FF;
  if (R = 0) and (Count > 1) then
    Index := 1
  else
    Index := R;
end;

procedure RandomIllness;
var
  Person: Byte;
  S: string;
  Ill: Byte;
  OldActive: Byte;
  OldX, OldY, OldSize: Word;
  OldPtr: Pointer;
begin
  HealthAdj := $14;
  Ill := RandomInt(6) + 3;
  SelectRandomPerson(Person);
  S := PartyNames[Person] + ' has ';
  if PartyStatus[Person] > 0 then
  begin
    S := S + 'died.';
    RemovePartyMember(Person);
  end
  else
  begin
    S := S + IllnessNames[Ill] + '.';
    PartyStatus[Person] := Ill;
    PartyDays[Person] := 10;
  end;
  OldActive := PanelActive;
  if OldActive <> 0 then
  begin
    OldX := PanelX;
    OldY := PanelY;
    OldSize := SavedImageSize;
    OldPtr := SavedImage;
  end;
  DrawMessagePanel(S, $13);
  WaitEnter;
  RestorePalette;
  if OldActive <> 0 then
  begin
    PanelX := OldX;
    PanelY := OldY;
    SavedImageSize := OldSize;
    SavedImage := OldPtr;
    PanelActive := 1;
  end;
end;

procedure AddDay(Flag: ShortInt);
var
  I: Word;
  FlagB: Integer;
  HealthFactor: Integer;
  TempFactor: Integer;
  RPart, RFood, RBase: Real;

  function NeededFood: Integer;
  begin
    NeededFood := (3 - Rations) * AliveCount;
  end;

begin
  Day := Day + 1;
  if Day > DaysInMonth[Month] then
  begin
    Day := 1;
    Month := Month + 1;
    if Month = 13 then
    begin
      Month := 1;
      Year := Year + 1;
    end;
  end;
  if Health > 139.0 then
    Health := 139.0;
  SickCount := 0;
  for I := 0 to 4 do
    if (PartyStatus[I] > 0) and (PartyStatus[I] < $FF) then
    begin
      PartyDays[I] := PartyDays[I] - 1;
      SickCount := SickCount + 1;
      if PartyDays[I] < 1 then
        PartyStatus[I] := 0;
    end;
  if Random < 0.5 then
  begin
    WeatherValue := GetTemperature + RandomInt(41);
    WeatherChanged := Ord(Random < TempChangeProb);
    WeatherIndex := Trunc((WeatherValue + 10) / 20.0);
    WeatherValue := WeatherIndex;
  end;
  WeatherFactor1 := 0.0;
  WeatherFactor2 := 0.0;
  if WeatherChanged = 1 then
  begin
    FlagB := Ord(Random < 0.3);
    WeatherIndex := 6 + FlagB * 2;
    WeatherFactor1 := FlagB * 0.6 + 0.2;
    if WeatherValue < 2 then
    begin
      WeatherIndex := WeatherIndex + 1;
      WeatherFactor2 := 8.0 * WeatherFactor1;
      WeatherFactor1 := 0.0;
    end;
  end;
  if WeatherValue < 3 then
    TempFactor := 2 - WeatherValue
  else
    TempFactor := WeatherValue - 3;
  RPart := (5 - WeatherValue - WeatherValue) - ClothingCount / AliveCount;
  if RPart < 0.0 then
    RPart := 0.0;
  I := Ord(RPart > 0.5);
  if FoodPounds > 0 then
    RFood := Rations * 2
  else
    RFood := 8.0;
  HealthFactor := 2 * (Pace + 1) * Flag + Ord(WeatherIndex > 5) +
    Ord(WeatherIndex > 7);
  RBase := HealthTrend * 0.5;
  if (RPart > 0.5) or (FoodPounds = 0) then
    RBase := HealthTrend + 0.8;
  HealthTrend := RBase;
  Health := 0.9 * Health + TempFactor + RPart + RFood + HealthFactor +
    HealthTrend + SickCount + HealthAdj;
  if FoodPounds > NeededFood then
    FoodPounds := FoodPounds - NeededFood
  else
    FoodPounds := 0;
  if Health > 139.0 then
    RandomIllness;
  RiverVariation := 0.9 * RiverVariation + WeatherFactor1;
  RiverLevel := 0.97 * RiverLevel + WeatherFactor2;
  if RiverLevel > 0.0 then
    if (WeatherValue > 2) or (WeatherIndex = 8) then
    begin
      RiverVariation := RiverVariation + 0.5;
      if RiverLevel > 5.0 then
        RiverLevel := RiverLevel - 5.0
      else
        RiverLevel := 0.0;
    end;
  if Health > 139.0 then
    Health := 139.0;
  HealthAdj := 0;
end;

procedure FilterString(Src: string; var Dest: string);
var
  I: Word;
begin
  I := 0;
  Dest := '';
  while Src[I] <> #0 do
  begin
    Dest := Dest + Src[I];
    I := I + 1;
  end;
end;

{$F+}
procedure ShowLogoImage(FileName: string);
var
  X, Y: Integer;
  Code: Integer;
  ImageData: Pointer;
  Header: TPCXHeader;
begin
  Code := UPCX.GetImageHeader(FileName, @Header);
  Code := UPCX.LoadImage(1, @ImageData, 8,
    Header.XMax - Header.XMin + 1,
    Header.YMax - Header.YMin + 1);
  Code := UPCX.DecodeImageEx(FileName, ImageData);
  SetFillStyle(1, $F);
  Bar(0, 0, $13F, $C7);
  X := 0;
  while X <= $140 do
  begin
    if X > $13F then
      X := $13F;
    Y := 0;
    while Y < (Header.YMax - Header.YMin - 1) do
    begin
      if (Y mod 4) = 0 then
        Code := UPCX.PutImage(ImageData, Header.XMax - X, Header.YMin + Y,
          0, Y + $4B, X, Y + $4B + 1, 0)
      else
        Code := UPCX.PutImage(ImageData, Header.XMin, Header.YMin + Y,
          $13F - X, Y + $4B, $13F, Y + $4B + 1, 0);
      Y := Y + 2;
    end;
    X := X + 8;
  end;
  Code := UPCX.FreeImage(ImageData);
end;
{$F-}

procedure ShowLogo;
var
  EndPtr: LongInt;
begin
  TimerCounter := nil;
  SetInterruptVector($1C, TimerVector);
  EndPtr := LongInt(TimerCounter) + 100;
  repeat
  until KeyPressed or (LongInt(TimerCounter) >= EndPtr);
  SetInterruptVector($1C, OldTimerVector);
end;

procedure ShutdownProgram;
var
  LicDone: Boolean;
begin
  LicDone := ULicense.Done;
  UMem.SetVerifyFlag(VerifyFlag);
  ExitProc := SavedExitProc;
  CloseGraph;
  UImage.FreeImage(BannerImage);
  UnloadFont;
  if ExitCode <> 0 then
    case ExitCode of
      1:
        begin
          WriteLn('No graphics hardware was detected.');
          WriteLn('Your computer must have at least CGA');
          WriteLn('graphics capability to run Oregon Trail.');
        end;
      2:
        begin
          WriteLn('Unable to find necessary files.');
          WriteLn('Please start the program from the');
          WriteLn('Oregon Trail directory.');
        end;
      $CB:
        WriteLn('Not enough memory.');
      $FF:
        WriteLn('^C');
    else
      begin
        WriteLn('Error: ', ExitCode);
        WriteLn('Please report this error to MECC.');
      end;
    end;
end;

procedure InitializeProgram;
var
  Mem: LongInt;
  Licensed: Boolean;
  Pad1: Byte;
  R: Word;
  PadW: Word;
  Ch: Char;
  PadB: Byte;
  PadS: string;
  Path: string[79];
procedure ReadJoyCalFile;
var
  F: file of TJoyCalRecord;
  Data: TJoyCalRecord;
  Code: Word;
begin
  Assign(F, 'JOYCAL.REC');
  DiskRetry := 0;
  repeat
    {$I-}
    Reset(F);
    {$I+}
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    if Eof(F) then
      Code := 3
    else
      Read(F, Data);
    Close(F);
  end;
  if Code = 1 then
  begin
    JoyXMin := Data.XMin;
    JoyXMax := Data.XMax;
    JoyYMin := Data.YMin;
    JoyYMax := Data.YMax;
    JoystickSaved := Data.Flag;
  end
  else
  begin
    JoyXMin := 6;
    JoyXMax := 15;
    JoyYMin := 6;
    JoyYMax := 15;
  end;
end;

procedure ShowLogoDlg;
var
  Lic1, Lic2, VerText, Lic3: string;
  Pad: Word;
  PadA: Byte;
  S1: string[2];
  PadB: Byte;
  S2: string[2];
begin
  if GraphicsColourFlag <> 0 then
  begin
    SetRGBPalette(0, 0, 0, 0);
    ShowLogoImage('LOGO.256');
    Path := UMem.ResolveFilePath('OTMCGA.PCL', '');
    while Length(Path) = 0 do
    begin
      DrawResultPanel($2E, $50, $112, $8F);
      PascalText($3A, $5A,
        ' Please insert The Oregon\      Trail Disk 2.\\\Press any key to continue.');
      Ch := ReadKey;
      RestorePalette;
      Path := UMem.ResolveFilePath('OTMCGA.PCL', '');
    end;
  end
  else
  begin
    SetBkColor(0);
    ShowLogoImage('LOGO.004');
  end;
  SetTextAttr(0, 3);
  Lic2 := '';
  Pad := 0;
  FilterString(LicenseArea.Text3, Lic2);
  CenteredText(Lic2, $A0, $1E);
  Str(LicenseArea.Version1, S1);
  Str(LicenseArea.Version2, S2);
  VerText := 'Version ' + S1 + '.' + S2;
  CenteredText(VerText, $A0, $29);
  FilterString(LicenseArea.Text1, Lic3);
  CenteredText(Lic3, $A0, $B4);
  if LicenseArea.LicenseFlag = 1 then
  begin
    FilterString(LicenseArea.Text2, Lic1);
    CenteredText('This product is licensed to:', $A0, $96);
    CenteredText(Lic1, $A0, $A2);
  end;
  SetTextAttr(3, 0);
end;

begin
  Licensed := ULicense.Check(Pointer($132), 1);
  Mem := MemAvail;
  if Mem < $88B8 then
  begin
    WriteLn('Your computer must have at least 512K memory to run Oregon Trail.');
    Halt(0);
  end;
  SavedExitProc := ExitProc;
  UMem.GetVerifyFlag(VerifyFlag);
  ExitProc := @ShutdownProgram;
  SoundKey := $13;
  InputResult := 4;
  SoundFlag := 1;
  GraphicsColourFlag := 1;
  SettingsTail.Extra := '';
  UImage.InitialiseGraphics;
  ClearDevice;
  LoadFont('BIT8X8.GFT');
  R := UFont.SetFontColors(3, 0);
  ShowLogoDlg;
  UImage.LoadImage('banner.pcc', BannerImage);
  PanelActive := PanelDefaultOff;
  ReadHighScores;
  if ParamStr(1) <> 'nojoy' then
    ReadJoyCalFile;
  JoystickCalibrated := Ord(DetectJoystick);
  UMem.GetInterruptVector($1C, OldTimerVector);
  TimerVector := @TimerISR;
  UMem.SetVerifyFlag(0);
end;

end.
