unit UUI;

{ Reconstructed from image module 0x10490 (0x10490..0x14c60). }

interface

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
  TScoreTable = array[0..9] of TScoreRecord;
  TStr8 = string[8];
  TStr10 = string[10];
  TStr18 = string[18];
  TStr27 = string[27];
  TJoyCalRecord = packed record
    XMin, XMax, YMin, YMax: Word;
    Flag: Byte;
  end;

procedure QuitProgram;
function RandomInt(n: Word): Word;
procedure PollKeys(var Key1, Key2: Char);
procedure PlayMusicAndWait(Tune, Keys: string; var Ch: Char);
procedure ReadInput(a, b: Byte; Choices: string; var S: string);
procedure ReadChoice(a, b: Byte; Choices: string; var S: string);
function StringWidth(var S: string): Word;
procedure GetTextPos(var X, Y: Word);
procedure SetTextPos(X, Y: Word);
procedure SetTextMode(Mode: Word);
procedure SetTextAttr(A, B: Word);
procedure DrawFontText(S: string);
procedure PlayTone(StartFreq, EndFreq, Duration: Word; KeepSound: Boolean);
procedure PlayRandomTone(Base, Top, Count: Word);
procedure ReadJoystick(Channel: Byte; var A, B: Word; var B1, B2: Byte);
function DetectJoystick: Boolean;
procedure FatalDiskError(Code: Byte);
function HandleDiskError: Word;
procedure PascalTextXY(X, Y: Word; S: string);
procedure ClearRegion(X1, Y1, X2, Y2: Word);
procedure WaitSpace;
procedure GetJoystickPosition(var Key: Char);
function ParseChoice(S: string): Word;
procedure PascalText(X, Y: Word; S: string);
function WrapText(W: Word; S: string): string;
procedure CenteredText(S: string; X, Y: Word);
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
procedure SelectSavedGame(Prefix: string; var Slot: Integer);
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
function ResourceLossLine(Index, Count: Word): TStr27;
function DrownPeople(P: Real): string;
function LoseOxen(P: Real): string;
function LoseSupplies(P: Real): string;
procedure WaitEnter;
procedure ShowSupplies(MoneyFlag: Byte);
procedure DrawMessagePanel(S: string; Offset: Word);
procedure SelectRandomPerson(var Index: Byte);
procedure RandomIllness;
procedure AddDay(Flag: Byte);
procedure ShowLogo;
procedure ShutdownProgram;
procedure InitializeProgram;

const
  ResourceNames: array[0..6] of string[18] = (
    'oxen', 'sets of clothing', 'bullets', 'wagon wheels',
    'wagon axles', 'wagon tongues', 'pounds of food');
  RationNames: array[0..2] of string[10] = (
    'filling', 'meager', 'bare bones');
  IllnessNames: array[3..8] of string[10] = (
    'exhaustion', 'typhoid', 'cholera', 'measles', 'dysentery', 'a fever');
  HealthNames: array[0..3] of string[10] = (
    'good', 'fair', 'poor', 'very poor');
  PaceNames: array[0..2] of string[10] = (
    'steady', 'strenuous', 'grueling');
  WeatherNames: array[0..9] of string[10] = (
    'very cold', 'cold', 'cool', 'warm', 'hot', 'very hot',
    'rainy', 'snowy', 'very rainy', 'very snowy');
  MonthNames: array[1..12] of string[10] = (
    'January', 'February', 'March', 'April', 'May', 'June',
    'July', 'August', 'September', 'October', 'November', 'December');
  DaysInMonth: array[1..12] of Byte = (
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);
  TempTable: array[0..167] of Byte = (
    0, 59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64,
    45, 53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99, 63, 105, 57, 103, 52, 93, 46, 81, 40, 67, 35, 57,
    35, 53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92, 43, 101, 40, 99, 36, 88, 39, 77, 39, 63, 37, 56,
    35, 49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91, 43, 99, 38, 97, 35, 87, 41, 76, 44, 61, 38, 51,
    36, 60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95, 39, 104, 33, 102, 33, 93, 36, 82, 40, 70, 43, 62,
    44, 68, 87, 73, 71, 76, 66, 81, 53, 87, 51, 91, 46, 96, 35, 96, 40, 93, 47, 84, 63, 76, 84, 71,
    94, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
  NoteFreq: array[0..11] of Word = (
    2093, 2218, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951);
  LocationNames: array[0..17] of string[27] = (
    'Independence',
    'the Kansas River crossing',
    'the Big Blue River crossing',
    'Fort Kearney',
    'Chimney Rock',
    'Fort Laramie',
    'Independence Rock',
    'South Pass',
    'Fort Bridger',
    'Green River crossing',
    'Soda Springs',
    'Fort Hall',
    'the Snake River crossing',
    'Fort Boise',
    'the Blue Mountains',
    'Fort Walla Walla',
    'The Dalles',
    'the Willamette Valley');

var
  SoundFlag: Byte;
  JoystickSaved: Byte;
  EscCount: Word;
  InputResult: Word;
  Answer: string;
  SavedExitProc: Pointer;
  GameQuitFlag: Boolean;
  OldTimerVector: Pointer;
  TimerVector: Pointer;
  DrawRect: array[0..3] of Integer;
  TimerCounter: Pointer;
  JoyXMin, JoyXMax, JoyYMin, JoyYMax: Word;
  JoystickCalibrated: Byte;
  LastButton1, LastButton2: Byte;
  LastJoyX, LastJoyY: Word;
  SettingsName: string[11];
  SavedImage: Pointer;
  SavedImageSize: Word;
  BannerImage: Pointer;
  PanelX, PanelY: Word;
  PanelActive: Byte;
  CursorX, CursorY: Word;
  SaveX, SaveY: Word;
  TextTop, TextBottom: Word;
  PartyAbort: Byte;
  PartyNames: array[0..4] of string[10];
  Day: Byte;
  Month: Byte;
  Year: Word;
  OxenCount: Real;
  FoodPounds: Word;
  ClothingCount: Byte;
  Bullets: Word;
  WagonWheels: Byte;
  WagonAxles: Byte;
  WagonTongues: Byte;
  Money: Real;
  Health: Real;
  PartyStatus: array[0..4] of Byte;
  PartyDays: array[0..4] of Byte;
  Pace: Byte;
  Rations: Byte;
  CurrentLandmark: Word;
  RiverVariation: Real;
  RiverLevel: Real;
  HealthTrend: Real;
  EnterFlag: Byte;
  HighScores: TScoreTable;
  DefaultHighScores: TScoreTable;
  Tombstones: array[0..1] of TTombstone;
  DrownedCount: Word;
  KeyOne, KeyTwo: Char;
  TextCursorX, TextCursorY: Word;
  SoundKey: Byte;
  FontHandle: Word;
  GraphicsColourFlag: Byte;
  SickCount: Byte;
  HealthAdj: Byte;
  ClimateZone: Byte;
  WeatherIndex: Word;
  WeatherValue: Word;
  WeatherChanged: Word;
  WeatherFactor1: Real;
  WeatherFactor2: Real;

implementation

uses Crt, Graph, UFont, UImage, UMem, UPCX;

const
  FillPattern: Graph.FillPatternType = (0, 0, 0, 0, 0, 0, 0, 0);
  PanelDefaultOn: Byte = 1;
  PanelDefaultOff: Byte = 0;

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

function RandomInt(n: Word): Word;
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
  Octave, Tempo, DelayUnit, DefLen, NoteMode, NoteLen, PosI, Dots: Word;
  LastDigit: Char;
  Code: Integer;
  CalcReal: Real;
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
    if Pos('1234567890', C) <= 0 then
      Exit;
    S := '';
    while Pos('1234567890', C) > 0 do
    begin
      S := S + C;
      PosI := PosI + 1;
      C := Tune[PosI];
    end;
    Val(S, NoteLen, Code);
    if NoteLen > $40 then
      NoteLen := $40;
    while C = '.' do
    begin
      Dots := Dots + 1;
      PosI := PosI + 1;
      C := Tune[PosI];
    end;
  end;

  procedure PlayNote;
  var
    I: Word;
    Dur: Word;
    Freq: Word;
    WaitTime: Word;
  begin
    Dur := Round(NoteLen * CalcReal);
    WaitTime := Dots;
    for I := 1 to WaitTime do
      Dur := Round(Dur * 1.5);
    if Staccato <> 0 then
      Dur := Round(Dur / 2.0);
    if NoteMode <= 11 then
    begin
      Freq := NoteFreq[NoteMode];
      for I := 7 downto Octave do
        Freq := Round(Freq * 2.0);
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
  CalcReal := 60000.0 / Tempo * 5.0;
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
    if KeyBuf1 <> #0 then
    begin
      RKey := KeyBuf1;
      if RKey = #27 then
        Inc(EscPress)
      else
        EscPress := 0;
      if EscPress = 2 then
      begin
        QuitProgram;
        goto MusicDone;
      end;
      if RKey = #19 then
      begin
        if SoundFlag <> 0 then
          SoundFlag := 0
        else
          SoundFlag := 1;
      end;
      if Pos(RKey, Keys) > 0 then
      begin
        Ch := RKey;
        goto MusicDone;
      end;
    end;
    RKey := Tune[PosI];
    if (RKey = 'c') or (RKey = 'C') then
    begin
      NoteMode := 0;
      DoNote;
    end
    else if (RKey = 'd') or (RKey = 'D') then
    begin
      NoteMode := 2;
      DoNote;
    end
    else if (RKey = 'e') or (RKey = 'E') then
    begin
      NoteMode := 4;
      DoNote;
    end
    else if (RKey = 'f') or (RKey = 'F') then
    begin
      NoteMode := 5;
      DoNote;
    end
    else if (RKey = 'g') or (RKey = 'G') then
    begin
      NoteMode := 7;
      DoNote;
    end
    else if (RKey = 'a') or (RKey = 'A') then
    begin
      NoteMode := 9;
      DoNote;
    end
    else if (RKey = 'b') or (RKey = 'B') then
    begin
      NoteMode := 11;
      DoNote;
    end
    else if (RKey = 'o') or (RKey = 'O') then
    begin
      Inc(PosI);
      while Pos('0123456789', Tune[PosI]) > 0 do
      begin
        LastDigit := Tune[PosI];
        Inc(PosI);
      end;
      Val(LastDigit, Octave, Code);
      if Octave > 7 then
        Octave := 7;
    end
    else if RKey = '>' then
    begin
      if Octave < 11 then
        Inc(Octave);
      Inc(PosI);
    end
    else if RKey = '<' then
    begin
      if Octave > 0 then
        Dec(Octave);
      Inc(PosI);
    end
    else if (RKey = 'l') or (RKey = 'L') then
    begin
      Inc(PosI);
      ParseLength;
      DefLen := NoteLen;
    end
    else if (RKey = 'p') or (RKey = 'P') then
    begin
      NoteMode := 12;
      Inc(PosI);
      ParseLength;
      PlayNote;
    end
    else if (RKey = 't') or (RKey = 'T') then
    begin
      Inc(PosI);
      RKey := Tune[PosI];
      S3 := '';
      while Pos('1234567890', RKey) > 0 do
      begin
        S3 := S3 + RKey;
        Inc(PosI);
        RKey := Tune[PosI];
      end;
      Val(S3, Tempo, Code);
      if Tempo > $FF then
        Tempo := $FF
      else if Tempo < 0 then
        Tempo := $FF
      else if Tempo < $20 then
        Tempo := $20;
      CalcReal := 60000.0 / Tempo * 5.0;
      DelayUnit := Round(CalcReal);
    end
    else if (RKey = 's') or (RKey = 'S') then
    begin
      Inc(PosI);
      if Staccato = 1 then
        Staccato := 0
      else
        Staccato := 1;
    end
    else
      Inc(PosI);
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
    I, J, Len: Word;
    C1, C2: Char;
  begin
    Valid := '';
    Len := StrLen(Choices);
    I := 1;
    while I <= Len do
    begin
      C1 := Choices[I];
      if (C1 = '-') and (I < StrLen(Choices)) then
      begin
        C1 := Choices[I - 1];
        C2 := Choices[I + 1];
        for J := Ord(C1) to Ord(C2) do
          Valid := Valid + Chr(J);
        Inc(I);
      end
      else
        Valid := Valid + C1;
      Inc(I);
    end;
  end;

  function MatchKey(C: Char): Boolean;
  var
    I: Word;
    Found: Boolean;
  begin
    Found := False;
    I := 1;
    while (I <= StrLen(Valid)) and (not Found) do
    begin
      if Valid[I] = C then
        Found := True;
      Inc(I);
    end;
    MatchKey := Found;
  end;

  procedure RedrawPrompt;
  var
    R: Word;
  begin
    R := UFont.SetFontSize(0, 0);
    SetTextPos(TextCursorX - 8, TextCursorY);
    DrawFontText('_');
    R := UFont.SetFontSize(3, 0);
    SetTextPos(SaveX, SaveY);
    DrawFontText(S);
    SetTextPos(TextCursorX, TextCursorY);
    DrawFontText('_');
  end;

  function AcceptKey: Boolean;
  begin
    if NoEcho <> 0 then
    begin
      if MatchKey(Chr(Key)) then
      begin
        if b >= Length(S) then
          AcceptKey := a <= Length(S)
        else
          AcceptKey := False;
      end
      else
        AcceptKey := False;
    end
    else
    begin
      if Key = 13 then
      begin
        if b >= Length(S) then
          AcceptKey := a <= Length(S)
        else
          AcceptKey := False;
      end
      else
        AcceptKey := False;
    end;
  end;

begin
  ExpandChoices;
  SetTextPos(SaveX, SaveY);
  if b = 0 then
    NoEcho := 1
  else
    NoEcho := 0;
  if NoEcho = 0 then
    DrawFontText('_');
  S := '';
  PrevKey := 0;
  while True do
  begin
    Key := Ord(ReadKey);
    if Chr(Key) = Chr(SoundKey) then
    begin
      InputResult := 4;
      goto InputDone;
    end;
    if MatchKey(Chr(Key)) and (Length(S) < b) then
      S := S + Chr(Key)
    else if Key = 8 then
    begin
      if Length(S) > 0 then
        S := Copy(S, 1, Length(S) - 1);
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
    begin
      PascalText(SaveX, SaveY, S + ' ');
      InputResult := 0;
      goto InputDone;
    end
    else
    begin
      S[1] := Chr(Key);
      InputResult := 0;
      goto InputDone;
    end;
    NextInput:
  end;
  InputDone: ;
end;

procedure ReadChoice(a, b: Byte; Choices: string; var S: string);
var
  Tmp: string;
  Special: Boolean;
begin
  Tmp := Choices;
  repeat
    EscCount := 0;
    ReadInput(a, b, Tmp, S);
    Special := (SoundKey = 19) and (InputResult = 4);
    if Special then
      SoundFlag := Ord(SoundFlag = 0);
  until (not Special) or GameQuitFlag;
end;

function StringWidth(var S: string): Word;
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
  R := UFont.LoadFontObject(Mode);
end;

procedure SetTextAttr(A, B: Word);
var
  R: Word;
begin
  R := UFont.SetFontSize(A, B);
end;

procedure DrawFontText(S: string);
var
  R: Word;
begin
  R := UFont.DrawString(S, TextCursorX, TextCursorY + 6);
  TextCursorX := TextCursorX + StrLen(S) * 8;
end;

procedure LoadFont(FileName: string);
var
  H, R: Word;
begin
  H := UFont.OpenFontFile(1, FileName);
  FontHandle := H;
  if FontHandle < 1 then
    Halt($CB);
  R := UFont.LoadFontObject(FontHandle);
  R := UFont.SetDefaultFont(0);
end;

procedure UnloadFont;
var
  R: Word;
begin
  R := UFont.UnloadFont(FontHandle);
  if R <> 0 then
    DrawFontText('Problem unloading font.');
end;

procedure PlayTone(StartFreq, EndFreq, Duration: Word; KeepSound: Boolean);
var
  Diff, Step, DelayTime, Count: Word;
  Ratio: Real;
begin
  if StartFreq > EndFreq then
    Diff := StartFreq - EndFreq
  else
    Diff := EndFreq - StartFreq;
  if Duration <> 0 then
    Ratio := Diff / Duration
  else
    Ratio := 0.0;
  if Ratio = 0.0 then
  begin
    Step := 1;
    DelayTime := Duration;
  end;
  if (Ratio > 0.0) and (Ratio < 1.0) then
  begin
    Step := 1;
    DelayTime := Round(Duration / Diff);
  end;
  if Ratio > 1.0 then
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

procedure PlayRandomTone(Base, Top, Count: Word);
var
  Diff, I, J, Freq: Word;
begin
  if Base > Top then
    Diff := Base - Top
  else
    Diff := Top - Base;
  I := 0;
  while I <= Count do
  begin
    I := I + 1;
    J := 1;
    repeat
      Freq := Base + Random(Diff);
      if SoundFlag <> 0 then
        Sound(Freq);
      Inc(J);
    until J = 4;
  end;
  NoSound;
end;

procedure ReadJoystick(Channel: Byte; var A, B: Word; var B1, B2: Byte);
var
  M1, M2, X1, X2: Byte;
  Data: array[1..200] of Byte;
  I: Word;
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
    A := A + Ord((Data[I] and M1) <> 0);
    B := B + Ord((Data[I] and M2) <> 0);
  end;
  B1 := Ord((Data[200] and X1) = 0);
  B2 := Ord((Data[200] and X2) = 0);
end;

function DetectJoystick: Boolean;
var
  I: Word;
  A, B: Word;
  B1, B2: Byte;
  Ok: Boolean;
begin
  Ok := True;
  for I := 1 to 100 do
  begin
    ReadJoystick(1, A, B, B1, B2);
    if (B1 = 0) and (B2 = 0) then
      Ok := False;
  end;
  DetectJoystick := Ok;
end;

procedure FatalDiskError(Code: Byte);
var
  S: string;
  Tmp: string;
  Ch: Char;
begin
  DrawResultPanel($2E, $50, $112, $85);
  if Code = 5 then
    PascalText($3A, $5A, '   File access denied.')
  else if Code = $96 then
    PascalText($3A, $5A, '   Please remove write\protection from the disk.')
  else if Code = $98 then
    PascalText($3A, $5A, ' Please insert the disk.')
  else
  begin
    Str(Code, Tmp);
    S := '    Disk error: ' + Tmp;
    PascalText($3A, $5A, S);
  end;
  PascalText($3A, $78, 'Press any key to continue.');
  Ch := ReadKey;
  RestorePalette;
end;

function HandleDiskError: Word;
var
  Code, Retry, ResultCode: Word;
begin
  ResultCode := 1;
  Code := IOResult;
  if Code <> 0 then
  begin
    Retry := 0;
    ResultCode := 2;
    if Code = 5 then
    begin
      FatalDiskError(5);
      ResultCode := 3;
    end
    else if Code = $A2 then
    begin
      Delay(100);
      Retry := Retry + 1;
      if Retry >= 5 then
      begin
        FatalDiskError($A2);
        ResultCode := 3;
      end;
    end
    else
      FatalDiskError(Code);
  end;
  HandleDiskError := ResultCode;
end;

procedure PascalTextXY(X, Y: Word; S: string);
var
  Tmp: string[255];
begin
  Tmp := S;
  SetTextPos(X, Y);
  DrawFontText(Tmp);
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
  PascalTextXY($37, $BF, 'Press SPACE BAR to continue');
  ReadChoice(0, 0, ' ' + #13, S);
  PutImage(1, 190, Img^, 0);
  FreeMem(Img, Size);
end;

procedure GetJoystickPosition(var Key: Char);
var
  X, Y: Word;
  B1, B2: Byte;
begin
  Key := #0;
  if JoystickSaved = 0 then
  begin
    ReadJoystick(1, X, Y, B1, B2);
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
  if KeyOne <> #0 then
    Key := KeyOne;
  if KeyTwo <> #0 then
    Key := Chr(Ord(KeyTwo) + $80);
end;

function ParseChoice(S: string): Word;
var
  N: Word;
  Code: Integer;
begin
  Val(S, N, Code);
  ParseChoice := N;
end;

procedure PascalText(X, Y: Word; S: string);
var
  P: Word;
begin
  SetTextPos(X, Y);
  repeat
    P := Pos('\', S);
    if P = 0 then
      DrawFontText(S)
    else
    begin
      if P > 1 then
        DrawFontText(Copy(S, 1, P - 1));
      Delete(S, 1, P);
    end;
    Y := Y + 9;
    GetTextPos(SaveX, SaveY);
    SetTextPos(X, Y);
  until P = 0;
  CursorX := X;
  CursorY := Y;
end;

function WrapText(W: Word; S: string): string;
var
  WordPart, Line, Candidate, Out: string;
  P, LastW: Word;
  label WrapNext, WrapDone;
begin
  Out := '';
  Line := '';
  while True do
  begin
    if StringWidth(S) <= W then
      goto WrapDone;
    while S[1] = ' ' do
      Delete(S, 1, 1);
    Line := '';
    while True do
    begin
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
      end
      else
      begin
        Out := Out + Line + '\';
        goto WrapNext;
      end;
    end;
    WrapNext:
  end;
  WrapDone: ;
  WrapText := Out + S;
end;

procedure CenteredText(S: string; X, Y: Word);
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
  Count, Len, I: Word;
begin
  Count := 0;
  Len := Length(S);
  for I := 1 to Len do
    if S[I] = '\' then
      Count := Count + 1;
  CountLines := Count;
end;

procedure InitScreen(A, B: Word);
begin
  TextTop := A + $13;
  TextBottom := B;
  UImage.DrawImageClipped(BannerImage, DrawRect, 8, A);
  UImage.DrawImageClipped(BannerImage, DrawRect, 8, B);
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
  PutImage(PanelX, PanelY, SavedImage^, 0);
  FreeMem(SavedImage, SavedImageSize);
  PanelActive := PanelDefaultOff;
end;

function GetLocationName(Index: Byte): TStr27;
var
  Tmp: string[27];
begin
  Tmp := LocationNames[Index];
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
  repeat
    Reset(F);
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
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
  repeat
    Rewrite(F);
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    for I := 0 to 39 do
      Write(F, Recs[I]);
    Close(F);
  end;
end;

procedure SelectSavedGame(Prefix: string; var Slot: Integer);
var
  P: string[6];
  Recs: TSaveArray;
  TempRec: TSaveRecord;
  Lines: array[0..39] of string[27];
  Locs: array[0..39] of string[27];
  I, Last, StartIdx, EndIdx, Row: Word;
  RangeStr: string[6];
  Ch: Char;
  label AskAgain, AskDone;
begin
  P := Prefix;
  ReadGameRecords(Recs);
  for I := 0 to 39 do
    if Recs[I].Valid > 0 then
    begin
      Last := I;
      Str(I + 1: 2, Lines[I]);
      TempRec := Recs[I];
      Lines[I] := Lines[I] + '. ' + TempRec.Leader;
      Locs[I] := GetLocationName(TempRec.Location);
    end;
  ClearDevice;
  CenteredText(P + 'Saved Games', $A0, 0);
  PascalText($24, $12, 'Leader');
  SetColor(1);
  Line($24, $1C, SaveX, $1C);
  PascalText($82, $12, 'Current location');
  Line($82, $1C, SaveX, $1C);
  if Last >= 9 then
    RangeStr := '90'
  else
    Str(Last + 1, RangeStr);
  RangeStr := '1-' + RangeStr;
  StartIdx := 0;
  while StartIdx <= Last do
  begin
    ClearRegion(0, $23, $13F, $C7);
    CursorX := 8;
    CursorY := $23;
    if StartIdx + 11 < Last then
      EndIdx := StartIdx + 11
    else
      EndIdx := Last;
    for I := StartIdx to EndIdx do
      PascalText(CursorX, CursorY, Lines[I]);
    CursorX := $82;
    CursorY := $23;
    for I := StartIdx to EndIdx do
      PascalText(CursorX, CursorY, Locs[I]);
    StartIdx := EndIdx + 1;
    if EndIdx <> Last then
      WaitSpace;
    if GameQuitFlag then
      Exit;
  end;
  repeat
    PascalText(8, $A8, 'Which game? ');
    ClearRegion(SaveX, SaveY, SaveX + $10, SaveY + 8);
    ReadChoice(1, 2, RangeStr, Answer);
    if GameQuitFlag then
      Exit;
    if ParseChoice(Answer) - 1 > Last then
      goto AskAgain;
    if ParseChoice(Answer) - 1 < 0 then
      goto AskAgain;
    Slot := ParseChoice(Answer) - 1;
    goto AskDone;
    AskAgain:
  until False;
  AskDone: ;
end;

procedure ReadHighScores;
var
  F: file of TScoreTable;
  Code: Word;
begin
  Assign(F, 'hiscores.rec');
  repeat
    Reset(F);
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    Read(F, HighScores);
    Close(F);
  end
  else
    Move(DefaultHighScores, HighScores, $B4);
end;

procedure WriteHighScores;
var
  F: file of TScoreTable;
  Code: Word;
begin
  if GameQuitFlag then
    Exit;
  Assign(F, 'hiscores.rec');
  repeat
    Rewrite(F);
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
  F: file of TTombstone;
  Data: array[0..1] of TTombstone;
  Code: Word;
  I: Word;
  Idx: Word;
begin
  if CurrentLandmark < 8 then
    Idx := 0
  else
    Idx := 1;
  if GameQuitFlag then
    Exit;
  Assign(F, 'TOMB.REC');
  repeat
    Reset(F);
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    for I := 0 to 1 do
      Read(F, Data[I]);
    Close(F);
  end
  else
  begin
    for I := 0 to 1 do
    begin
      Data[I].F0 := 0;
      Data[I].F1 := 0;
      Data[I].F2 := 0;
      Data[I].Name := '';
      Data[I].Epitaph := '';
    end;
  end;
  if not WriteFlag then
    Move(Data[Idx], Rec, $37)
  else
  begin
    Move(Rec, Data[Idx], $37);
    repeat
      Rewrite(F);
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
  P: Word;
  FillColor, LineColor: Word;
  FontResult: Word;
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
  SetFillPattern(FillPattern, 4);
  SetFillStyle(1, 15);
  SetColor(15);
  PieSlice($BE, $64, 0, $B4, $5A);
  Line($64, $64, $64, $A5);
  FontResult := UFont.SetFontSize(0, 3);
  CenteredText('Here lies', $BC, $46);
  CenteredText(Rec.Name, $BC, $51);
  CenteredText(Line1, $BC, $69);
  CenteredText(Line2, $BC, $72);
  CenteredText(Line3, $BC, $7B);
  FontResult := UFont.SetFontSize(3, 0);
end;

procedure DrawTopTenTable(Title: string; var Table: TScoreTable; Count: Word);
var
  Scores: TScoreTable absolute Table;
  I: Word;
  Y: Word;
  Score: Integer;
begin
  CenteredText(Title, $A0, 8);
  PascalText(0, $1F, '  Name            Points    Rating\\');
  Y := CursorY - Count - 1;
  CursorY := Y;
  for I := 1 to 10 do
    PascalText(8, CursorY, Scores[I - 1].Name);
  CursorY := Y;
  for I := 1 to 10 do
  begin
    Score := Scores[I - 1].Score;
    if Score < $7FFF then
      Str(Score: 5, Answer)
    else
      Answer := '';
    if (Score >= 0) and (Score <= $BB7) then
      Answer := Answer + '   Greenhorn'
    else if (Score >= $BB8) and (Score <= $176F) then
      Answer := Answer + '   Adventurer'
    else if (Score >= $1770) and (Score <= $7530) then
      Answer := Answer + '   Trail guide';
    PascalText($90, CursorY, Answer);
  end;
end;

procedure DrawMainMenu;
begin
  ClearDevice;
  UImage.DrawImageClipped(BannerImage, DrawRect, 8, 0);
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
  while (Length(S) < 8) and Pad do
    S := ' ' + S;
  FormatMoney := S;
end;

function WeatherName: TStr10;
begin
  WeatherName := WeatherNames[WeatherIndex];
end;

function HealthName: TStr10;
begin
  HealthName := HealthNames[Trunc(Health / 32.0)];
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
  GetTemperature := TempTable[ClimateZone * 24 + Month * 2 - 1] - 50;
end;

function TempChangeProb: Real;
begin
  TempChangeProb := (TempTable[ClimateZone * 24 + Month * 2] - 30) * 0.003;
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

function ResourceLossLine(Index, Count: Word): TStr27;
var
  S: string[27];
  Num: string[10];
begin
  S := ResourceNames[Index];
  if Count = 1 then
  begin
    if Index = 0 then
      Delete(S, 3, 2)
    else if Index = 1 then
      Delete(S, 4, 1)
    else
      Delete(S, Pos('s', S), 1);
  end;
  Str(Count, Num);
  ResourceLossLine := Num + ' ' + S;
end;

function DrownPeople(P: Real): string;
var
  S: string;
  Alive, First, I: Word;
  label DrownDone;
begin
  S := '';
  Alive := AliveCount;
  if Alive > 1 then
    First := 1
  else
    First := 0;
  I := Alive - 1;
  while I >= First do
  begin
    if Random < P then
    begin
      S := S + PartyNames[I] + ' (drowned)\';
      RemovePartyMember(I);
      DrownedCount := DrownedCount + 1;
      if DrownedCount > 10 then
        P := 0.0;
    end;
    if I = First then
      goto DrownDone;
    Dec(I);
  end;
  DrownDone: ;
  DrownPeople := S;
end;

function LoseOxen(P: Real): string;
var
  Oxen, Lost, I: Integer;
  S: string;
begin
  S := '';
  Oxen := Trunc(OxenCount + 0.5);
  Lost := 0;
  if Oxen > 0 then
    for I := 1 to Oxen do
      if Random < P then
        Lost := Lost + 1;
  Str(Lost, Answer);
  if Lost = 0 then
    S := ''
  else if Lost = 1 then
    S := Answer + ' ox\'
  else if (Lost >= 2) and (Lost <= 20) then
    S := Answer + ' oxen\';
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
  I, N: Word;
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
  PascalTextXY($37, $C0, 'Press SPACE BAR to continue');
  ReadChoice(0, 0, ' ' + #13, S);
  EnterFlag := Ord(S[1] = #13);
  PutImage(1, $BE, Img^, 0);
  FreeMem(Img, Size);
end;

procedure ShowSupplies(MoneyFlag: Byte);
var
  R: TResourceRecord;
  I: Word;
  S: TStr8;
  X, Y: Word;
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
  W: Word;
begin
  W := StringWidth(S) + $1E;
  DrawResultPanel(160 - Trunc(W / 2), Offset + $47,
    160 + Trunc(W / 2), Offset + $5A);
  CenteredText(S, $A0, CursorY);
end;

procedure SelectRandomPerson(var Index: Byte);
var
  Count, R: Byte;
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
  Person, Ill: Byte;
  S: string;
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

procedure AddDay(Flag: Byte);
var
  I: Word;
  FlagB: Word;
  HealthFactor: Word;
  TempFactor: Word;
  RPart, RFood, RBase: Real;

  function NeededFood: Word;
  var
    R: Word;
  begin
    R := (3 - Rations) * AliveCount;
    NeededFood := R;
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
    WeatherValue := RandomInt(41) + GetTemperature;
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
      WeatherFactor2 := WeatherFactor1 * 8.0;
      WeatherFactor1 := 0.0;
    end;
  end;
  if WeatherValue < 3 then
    TempFactor := 2 - WeatherValue
  else
    TempFactor := WeatherValue - 3;
  RPart := ClothingCount / AliveCount - (5 - WeatherValue - WeatherValue);
  if RPart < 0.0 then
    RPart := 0.0;
  I := Ord(RPart > 0.5);
  if FoodPounds > 0 then
    RFood := Rations * 2
  else
    RFood := 8.0;
  HealthFactor := Ord(WeatherIndex > 7) + Ord(WeatherIndex > 5) +
    2 * (Pace + 1) * Flag;
  RBase := HealthTrend * 0.5;
  if (RPart > 0.5) or (FoodPounds = 0) then
    RBase := HealthTrend + 0.8;
  HealthTrend := RBase;
  Health := Health * 0.9 + TempFactor + RPart + RFood + HealthFactor +
    HealthTrend + SickCount + HealthAdj;
  if FoodPounds > NeededFood then
    FoodPounds := FoodPounds - NeededFood
  else
    FoodPounds := 0;
  if Health > 139.0 then
    RandomIllness;
  RiverVariation := RiverVariation * 0.9 + WeatherFactor1;
  RiverLevel := RiverLevel * 0.97 + WeatherFactor2;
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
begin
  ExitProc := SavedExitProc;
  CloseGraph;
  UImage.FreeImage(BannerImage);
  UnloadFont;
  if ExitCode <> 0 then
  begin
    if ExitCode = 1 then
    begin
      WriteLn('No graphics hardware was detected.');
      WriteLn('Your computer must have at least CGA');
      WriteLn('graphics capability to run Oregon Trail.');
    end
    else if ExitCode = 2 then
    begin
      WriteLn('Unable to find necessary files.');
      WriteLn('Please start the program from the');
      WriteLn('Oregon Trail directory.');
    end
    else if ExitCode = $CB then
      WriteLn('Not enough memory.')
    else
    begin
      Write('Error: ');
      WriteLn(ExitCode);
      WriteLn('Please report this error to MECC.');
    end;
  end;
end;

procedure ReadJoyCalFile;
var
  F: file of TJoyCalRecord;
  Code: Word;
  Data: TJoyCalRecord;
begin
  Assign(F, 'JOYCAL.REC');
  repeat
    Reset(F);
    Code := HandleDiskError;
  until (Code = 1) or (Code = 3);
  if Code = 1 then
  begin
    Read(F, Data);
    Close(F);
    JoyXMin := Data.XMin;
    JoyXMax := Data.XMax;
    JoyYMin := Data.YMin;
    JoyYMax := Data.YMax;
    JoystickSaved := Data.Flag;
  end;
end;

procedure InitializeProgram;
var
  Mem: LongInt;
  R: Word;
  Path: string[79];
  Ch: Char;
begin
  Mem := MemAvail;
  if Mem < $88B8 then
  begin
    WriteLn('Your computer must have at least 512K memory to run Oregon Trail.');
    Halt(0);
  end;
  SavedExitProc := ExitProc;
  ExitProc := @ShutdownProgram;
  SoundKey := $13;
  InputResult := 4;
  SoundFlag := 1;
  GraphicsColourFlag := 1;
  UImage.InitialiseGraphics;
  ClearDevice;
  LoadFont('BIT8X8.GFT');
  R := UFont.SetFontSize(3, 0);
  if GraphicsColourFlag <> 0 then
  begin
    SetRGBPalette(0, 0, 0, 0);
    UPCX.DisplayImage('LOGO.256', 0, 0, 0);
    repeat
      Path := UMem.ResolveFilePath('OTMCGA.PCL', '');
      if Length(Path) = 0 then
      begin
        DrawResultPanel($2E, $50, $112, $8F);
        PascalText($3A, $5A, ' Please insert The Oregon\      Trail Disk 2.\\\Press any key to continue.');
        Ch := ReadKey;
        RestorePalette;
      end;
    until Length(Path) > 0;
  end
  else
  begin
    SetBkColor(0);
    UPCX.DisplayImage('LOGO.004', 0, 0, 0);
  end;
  UImage.LoadImage('banner.pcc', BannerImage);
  PanelActive := PanelDefaultOff;
  ReadHighScores;
  SettingsName := 'global.pit';
  JoyXMin := 6;
  JoyXMax := 15;
  JoyYMin := 6;
  JoyYMax := 15;
  if ParamStr(1) <> 'nojoy' then
    ReadJoyCalFile;
  JoystickCalibrated := Ord(DetectJoystick);
  UMem.GetInterruptVector($1C, OldTimerVector);
  TimerVector := @TimerISR;
end;

end.
