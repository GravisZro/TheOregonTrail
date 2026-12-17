unit UARRIVAL;

{ Reconstructed from image module 0x07ce0. }

interface

procedure ArrivalInOregon;
procedure HandleDeath;
procedure TradeWithEmigrant;
procedure TalkToPeople;
procedure FortStore;
procedure ChangePace;
procedure ChangeFoodRations;
procedure RestPrompt;
procedure HandleDalles;

implementation

uses Crt, Graph, UMem, UUI, UImage;

type
  TClipRect = record
    A, B, C, D: Integer;
  end;

  TScore = record
    Name: string[15];
    Score: Word;
  end;

  TObstacle = record
    A, B, C, D: Integer;
    Kind: Integer;
    Active: Byte;
  end;

const
  S_Congrats = 'Congratulations!  You have\made it to Oregon!  Let''s\see how many points you have\received.';
  S_PointsTitle = 'Points for arriving in Oregon';
  S_People = ' people';
  S_Person = ' person';
  S_In = ' in ';
  S_HealthWagon = ' health\    1 wagon\';
  S_Oxen = ' oxen';
  S_Ox = ' ox';
  S_Backslash = '\';
  S_SparePart = ' spare wagon part';
  S_S = 's';
  S_Sets = ' sets';
  S_Set = ' set';
  S_OfClothing = ' of clothing\';
  S_Bullet = ' bullet';
  S_FiveSpaces = '    1';
  S_Pound = ' pound';
  S_OfFood = ' of food\';
  S_SixSpaces = '      ';
  S_Cash = ' cash\';
  S_Carpenter = 'carpenter';
  S_Doubled = 'doubled';
  S_Farmer = 'farmer';
  S_Tripled = 'tripled';
  S_ForGoingAs = 'For going as a ';
  S_Your = ', your ';
  S_PointsAre = ' points are ';
  S_Period = '.';
  S_TopTen = 'The Oregon Top Ten';
  S_Empty = '';
  S_TypeName = 'Congratulations!  Type your\name as you would like to see\it on the Oregon Top Ten list.';
  S_NameChars = 'A-Za-z ''.-';
  S_MakeChanges = 'Would you like to make any\   changes? ';
  S_Y = 'Y';
  S_N = 'N';
  S_Accumulated = 'You have accumulated ';
  S_PointsTwo = ' points.  ';
  S_NotEnough = 'This is not enough to qualify for the Oregon Top Ten.';
  S_Total = 'Total:';
  S_PressSpace = 'Press SPACE BAR to continue';
  S_CrSpace = #13' ';
  S_EpitaphQ = 'Would you like to write\an epitaph? ';
  S_TombstoneQ = 'What would you like on the\tombstone?\';
  S_TombChars = '0-9A-Za-z ,!?$@#%^&*()"''.-';
  S_Changes = 'Would you like to make\changes? ';
  S_AllPeople = 'All of the people';
  S_PartyDied = 'in your party have died.';
  S_SuppliesPcc = 'supplies.pcc';
  S_NoWant = 'No one wants to';
  S_TradeToday = 'trade with you today.';
  S_Meet = 'You meet another emigrant who wants ';
  S_DotTwo = '.  ';
  S_DontHave = 'You don''t have this.';
  S_She = 'She';
  S_He = 'He';
  S_WillTrade = ' will trade you ';
  S_Dot = '.';
  S_Willing = 'Are you willing to trade? ';
  S_Wh = 'wh';
  S_Ax = 'ax';
  S_To = 'to';
  S_OxItem = 'ox';
  S_DialogsRec = 'DIALOGS.REC';
  S_TellsYou = ' tells you:';
  S_Quote = '"';
  S_Per = ' per ';
  S_CannotAfford = 'You cannot afford that';
  S_MaxOxen = 'You may only take 20 oxen.';
  S_MaxFood = 'Your wagon may only carry 2000 pounds of food.';
  S_MaxParts = 'Your wagon may only carry 3 ';
  S_YouMayBuy = 'You may buy:\';
  S_OxenLine = '1. Oxen           ';
  S_Menu2 = '2. Clothing\3. Ammunition\4. Wagon wheels\5. Wagon axles\6. Wagon tongues\7. Food\8. Leave store';
  S_YouHave = 'You have ';
  S_ToSpend = ' to spend.\Which number? ';
  S_Choices18 = '1-8';
  S_Choice8 = '8';
  S_HowMany = 'How many ';
  S_QSpace = '? ';
  S_Digits = '0-9';
  S_Many = ' many';
  S_ChangePace = 'Change pace';
  S_Currently = '(currently "';
  S_QuoteClose = '")';
  S_PaceMenu = 'The pace at which you travel\can change.  Your choices are:\\  1. a st' +
    'eady pace\  2. a strenuous pace\  3. a grueling pace\  4. ';
  S_PaceFind = 'find out what these\different paces mean\';
  S_Choices14 = '1-4';
  S_Steady = 'steady - You travel about 8 hours a day, taking frequent rests.  You take care not to get too tired.\';
  S_Strenuous = 'strenuous - You travel about 12 hours a day, starting just after sunri' +
    'se and stopping shortly before sunset.  You stop to rest only when nec' +
    'essary.  You finish each day feeling very tired.\';
  S_Grueling = 'grueling - You travel about 16 hours a day, starting before sunrise an' +
    'd continuing until dark.  You almost never stop to rest.  You do not g' +
    'et enough sleep at night.  You finish each day feeling absolutely exha' +
    'usted, and your health suffers.';
  S_ChangeRations = 'Change food rations';
  S_RationMenu = 'The amount of food the people in\your party eat each day can\change.  These amounts are:\\  1. ';
  S_Filling = 'filling - meals are large and\generous.\';
  S_TwoDot = '  2. ';
  S_Meager = 'meager - meals are small, but\adequate.\';
  S_ThreeDot = '  3. ';
  S_BareBones = 'bare bones - meals are very\small; everyone stays hungry.\';
  S_Choices13 = '1-3';
  S_RestQ = 'How many days would you\like to rest? ';
  S_Rock = 'The raft has hit a rock.';
  S_Shore = 'The raft has hit the shore.';
  S_Missed = 'The raft has missed the landing.';
  S_Destroyed = '  The raft is destroyed; everything has been lost.';
  S_YouLost = '  You have lost:\';
  S_EveryoneDied = 'Everyone in the party\has died.';
  S_RaftInstr1 = 'Use the arrow keys to guide\your raft through the rushing\waters of the Columbia River.';
  S_RaftInstr2 = 'After passing the third direction sign, land your raft at the trail to the Willamette Valley.';
  S_FloatPcc = 'float.pcc';

  AnimRects: array[0..18] of TClipRect = (
    (A: 148; B: 85; C: 20; D: 1),
    (A: 140; B: 83; C: 32; D: 1),
    (A: 140; B: 81; C: 36; D: 1),
    (A: 140; B: 79; C: 40; D: 1),
    (A: 144; B: 77; C: 40; D: 1),
    (A: 148; B: 75; C: 36; D: 1),
    (A: 148; B: 73; C: 36; D: 1),
    (A: 148; B: 66; C: 32; D: 6),
    (A: 148; B: 64; C: 32; D: 1),
    (A: 152; B: 60; C: 24; D: 3),
    (A: 188; B: 59; C: 20; D: 9),
    (A: 188; B: 70; C: 20; D: 9),
    (A: 80; B: 68; C: 24; D: 23),
    (A: 108; B: 67; C: 28; D: 31),
    (A: 188; B: 83; C: 12; D: 5),
    (A: 188; B: 83; C: 16; D: 9),
    (A: 188; B: 83; C: 20; D: 13),
    (A: 188; B: 83; C: 20; D: 17),
    (A: 180; B: 83; C: 28; D: 22)
  );

  WaveX: array[0..9] of Integer = (8, 0, 0, 0, 4, 8, 8, 8, 8, 12);
  WaveY: array[0..9] of Integer = (23, 21, 19, 17, 15, 13, 11, 9, 2, 0);
  PatternA: FillPatternType = (0, 0, 95, 0, 190, 0, 0, 0);
  PatternB: FillPatternType = (98, 0, 200, 0, 63, 1, 89, 0);

  TradeRect1: TClipRect = (A: 0; B: 0; C: 53; D: 32);
  TradeRect2: TClipRect = (A: 59; B: 0; C: 45; D: 44);
  TradeRect3: TClipRect = (A: 109; B: 0; C: 71; D: 49);
  TradeRect4: TClipRect = (A: 67; B: 51; C: 79; D: 41);

  ItemNames: array[0..6] of string[6] = (
    'ox', 'set', 'box', 'wheel', 'axle', 'tongue', 'pound'
  );
  ItemSuffix: array[0..6] of string[2] = (
    'en', 's', 'es', 's', 's', 's', 's'
  );
  BasePrices: array[0..6] of Real = (
    20.0, 10.0, 2.0, 10.0, 10.0, 10.0, 0.2
  );
  EmptyScore: array[0..17] of Byte = (
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,$FF,$7F
  );

var
  GraphicsColourFlag: Byte;      { DS:0x179A }
  ShowSuppliesFlag: Byte;        { DS:0x04D8 }
  LocationPrompt: string;        { DS:0x0684 }
  ScreenZero: Word;              { DS:0x069C }
  HeaderTop: Word;               { DS:0x069E }
  ScreenMargin: Word;            { DS:0x06A0 }
  Answer: string;                { DS:0x141A }
  FortFlag: Word;                { DS:0x151A }
  QuitRequested: Byte;           { DS:0x1520 }
  IntVec0, IntVec1, IntVec2, IntVec3: Word; { DS:0x1536..153C }
  TickCount: LongInt;            { DS:0x153E }
  MenuChoice: Word;              { DS:0x1570 }
  CursorX, CursorY: Word;        { DS:0x157A,0x157C }
  PrevCursorX, PrevCursorY: Word;{ DS:0x157E,0x1580 }
  AbortFlag: Byte;               { DS:0x1586 }
  Occupation: Byte;              { DS:0x1588 }
  LeaderName: string[10];        { DS:0x1589 }
  Oxen: Real;                    { DS:0x15C4 }
  Food: Word;                    { DS:0x15CA }
  ClothingCount: Byte;           { DS:0x15CC }
  Bullets: Word;                 { DS:0x15CD }
  SpareWheel, SpareAxle, SpareTongue: Byte; { DS:0x15CF..15D1 }
  Money: Real;                   { DS:0x15D2 }
  Health: Real;                  { DS:0x15D8 }
  Pace: Byte;                    { DS:0x15E8 }
  Rations: Byte;                 { DS:0x15E9 }
  CurrentLandmark: Word;         { DS:0x15EA }
  DeathDateByte: Byte;           { DS:0x160F }
  DeathPlaceByte: Byte;          { DS:0x1610 }
  TravelFlag1: Byte;             { DS:0x1728 }
  DrownedCount: Word;            { DS:0x177A }
  EventFlag: Byte;               { DS:0x177C }
  EventItem: string[10];         { DS:0x177E }
  HighScores: array[1..10] of TScore; { DS:0x1674 }
  KeyWaitText: string;            { DS:0x03D8 }
  KeyResult: Char;                { DS:0x1789 }
  TalkCounter: Word;              { DS:0x1740 }

procedure ArrivalInOregon;
var
  ScoreLines: string[255];
  TmpStr: string[255];
  LineBuf: string[255];
  LineBuf2: string[255];
  PeopleStr: string[6];
  OxenStr: string[6];
  PartsStr: string[6];
  ClothesStr: string[6];
  BulletsStr: string[6];
  FoodStr: string[6];
  Rank: Word;
  InsertIndex: Word;
  I, J: Word;
  TotalScore: Word;
  ScoreValues: array[0..7] of Word;
  SaveY: Word;
  BookTitle: string[255];

  procedure ComputeScore;
  var
    ItemStr: string[255];
    K: Word;
  begin
    ScoreLines := '';
    TotalScore := 0;
    K := 0;
    repeat
      Str(ScoreValues[K]:5, ItemStr);
      TmpStr := ItemStr;
      LineBuf := ScoreLines;
      LineBuf := LineBuf + TmpStr;
      LineBuf := LineBuf + S_Backslash;
      ScoreLines := LineBuf;
      TotalScore := TotalScore + ScoreValues[K];
      Inc(K);
    until K = 8;
    UUI.ClearRegion($104, $1E, $13F, SaveY + 8);
    UUI.PascalText($104, $24, ScoreLines);
    Str(TotalScore:5, TmpStr);
    UUI.PascalText($CE, SaveY, S_Total);
    UUI.PascalText($104, SaveY, TmpStr);
  end;

begin
  UUI.DrawResultPanel($24, $41, $11C, $73);
  UUI.PascalText(CursorX, CursorY, S_Congrats);
  UUI.WaitSpace;
  UUI.RestorePalette;
  if QuitRequested <> 0 then
    Exit;
  ClearDevice;
  BookTitle := S_PointsTitle;
  SaveY := Trunc(UUI.StringWidth(BookTitle) / 2.0);
  SetFillStyle(1, 15);
  Bar($9C - SaveY, 2, SaveY + $A4, $D);
  UUI.SetTextAttr(0, 3);
  UUI.PascalText($A0 - SaveY, 4, BookTitle);
  UUI.SetTextAttr(3, 0);

  Str(UUI.GetPartySize:5, PeopleStr);
  ScoreValues[0] := Trunc(Trunc(Health / 35.0) * 100);
  ScoreValues[0] := (500 - ScoreValues[0]) * UUI.GetPartySize;
  ScoreValues[1] := 50;
  Str(Trunc(Oxen + 0.5):5, OxenStr);
  ScoreValues[2] := Trunc(Oxen + 0.5) * 4;
  Str(SpareWheel + SpareAxle + SpareTongue:5, PartsStr);
  ScoreValues[3] := (SpareWheel + SpareAxle + SpareTongue) * 2;
  Str(ClothingCount:5, ClothesStr);
  ScoreValues[4] := ClothingCount * 2;
  Str(Bullets:5, BulletsStr);
  ScoreValues[5] := Trunc(Bullets / 50.0);
  Str(Food:5, FoodStr);
  ScoreValues[6] := Trunc(Food / 25.0);
  ScoreValues[7] := Trunc(Money / 5.0);

  if UUI.GetPartySize <= 1 then
    TmpStr := S_Person
  else
    TmpStr := S_People;
  LineBuf := PeopleStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_In;
  LineBuf := LineBuf + UUI.HealthName;
  LineBuf := LineBuf + S_HealthWagon;
  ScoreLines := LineBuf;

  if Oxen > 1.0 then
    TmpStr := S_Oxen
  else
    TmpStr := S_Ox;
  LineBuf := ScoreLines;
  LineBuf := LineBuf + OxenStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_Backslash;
  ScoreLines := LineBuf;

  TmpStr := S_SparePart;
  if ScoreValues[3] <> 2 then
    TmpStr := TmpStr + S_S;
  LineBuf := ScoreLines;
  LineBuf := LineBuf + PartsStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_Backslash;
  ScoreLines := LineBuf;

  if ScoreValues[4] = 2 then
    TmpStr := S_Set
  else
    TmpStr := S_Sets;
  LineBuf := ScoreLines;
  LineBuf := LineBuf + ClothesStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_OfClothing;
  ScoreLines := LineBuf;

  TmpStr := S_Bullet;
  if BulletsStr <> S_FiveSpaces then
    TmpStr := TmpStr + S_S;
  LineBuf := ScoreLines;
  LineBuf := LineBuf + BulletsStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_Backslash;
  ScoreLines := LineBuf;

  TmpStr := S_Pound;
  if FoodStr <> S_FiveSpaces then
    TmpStr := TmpStr + S_S;
  LineBuf := ScoreLines;
  LineBuf := LineBuf + FoodStr;
  LineBuf := LineBuf + TmpStr;
  LineBuf := LineBuf + S_OfFood;
  ScoreLines := LineBuf;

  LineBuf := ScoreLines;
  LineBuf := LineBuf + S_SixSpaces;
  LineBuf2 := UUI.FormatMoney(Money, 0);
  LineBuf := LineBuf + LineBuf2;
  LineBuf := LineBuf + S_Cash;
  ScoreLines := LineBuf;

  UUI.PascalText(0, $24, ScoreLines);
  SaveY := CursorY;
  ComputeScore;

  if Occupation > 1 then
  begin
    if Occupation = 2 then
    begin
      ScoreLines := S_Carpenter;
      TmpStr := S_Doubled;
    end
    else if Occupation = 3 then
    begin
      ScoreLines := S_Farmer;
      TmpStr := S_Tripled;
    end;
    LineBuf := S_ForGoingAs + ScoreLines + S_Your + S_PointsAre + TmpStr + S_Period;
    UUI.PascalText($1E, SaveY + $1B, UUI.WrapText($104, LineBuf));
    UUI.WaitSpace;
    if QuitRequested <> 0 then
      Exit;
    for I := 0 to 7 do
      ScoreValues[I] := ScoreValues[I] * Occupation;
    ComputeScore;
  end;

  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;

  Rank := 0;
  I := 1;
  while (Rank = 0) and (I <= 10) do
  begin
    if HighScores[I].Score < TotalScore then
    begin
      for J := 10 downto I + 1 do
        HighScores[J] := HighScores[J - 1];
      Move(EmptyScore, HighScores[I], SizeOf(TScore));
      Rank := I;
    end;
    Inc(I);
  end;

  ClearDevice;
  UUI.CenteredText(S_TopTen, $A0, $A);
  UUI.DrawTopTenTable('', HighScores, Rank);
  if Rank <= 0 then
  begin
    UUI.SetTextMode(1);
    Str(TotalScore, TmpStr);
    LineBuf := S_Accumulated + TmpStr + S_PointsTwo + S_NotEnough;
    UUI.PascalText($18, $A0, UUI.WrapText($10E, LineBuf));
    UUI.WaitSpace;
    UUI.SetTextMode(1);
    Exit;
  end;

  UUI.PascalText($18, $A0, S_TypeName);
  repeat
    PrevCursorX := 8;
    PrevCursorY := Rank * 8 + $30;
    UUI.ReadChoice(1, 15, S_NameChars, Answer);
    if QuitRequested <> 0 then
      Exit;
    HighScores[Rank].Name := Answer;
    HighScores[Rank].Score := TotalScore;
    UUI.ClearRegion($C7, $14, $13F, 0);
    UUI.DrawTopTenTable('', HighScores, Rank);
    GotoXY(4, $15);
    UUI.PascalText($20, $A8, S_MakeChanges);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then
      Exit;
    if Answer = S_Y then
    begin
      HighScores[Rank].Name := '';
      HighScores[Rank].Score := $7FFF;
      UUI.ClearRegion($C7, $14, $13F, 0);
      UUI.DrawTopTenTable('', HighScores, Rank);
    end;
  until Answer = S_N;
  UUI.WriteHighScores;
  UUI.SetTextMode(1);
end;

procedure HandleDeath;
var
  Tomb: record
    A, B, C: Byte;
    Name: string[10];
    Epitaph: string[40];
  end;

  procedure PressSpaceBar;
  var
    Size: Word;
    Bitmap: Pointer;
  begin
    Size := ImageSize(1, $BE, $13E, $C7);
    GetMem(Bitmap, Size);
    GetImage(1, $BE, $13E, $C7, Bitmap^);
    ClearRegion(1, $BE, $13E, $C6);
    GotoXY(1, $19);
    UUI.TextAt($37, $C0, S_PressSpace);
    UUI.WaitForChoice(KeyWaitText, S_CrSpace, KeyResult);
    if KeyResult = #0 then
      UUI.WaitSpace;
    PutImage(1, $BE, Bitmap^, 0);
    FreeMem(Bitmap, Size);
  end;

begin
  Tomb.A := Lo(CurrentLandmark);
  Tomb.B := DeathPlaceByte;
  Tomb.C := DeathDateByte;
  Tomb.Name := LeaderName;
  Tomb.Epitaph := '';
  ClearDevice;
  UUI.DrawTombstone(Tomb);
  PressSpaceBar;
  if QuitRequested <> 0 then
    Exit;
  UUI.ClearRegion($C7, $AA, $13F, 0);
  UUI.PascalText(0, $AF, S_EpitaphQ);
  GotoXY($D, $18);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer <> S_Y then
  begin
    UUI.SaveTombstone(Tomb, 1);
    UUI.ClearRegion($C7, $AC, $13F, 0);
    UUI.CenteredText(S_AllPeople, $A0, $AC);
    UUI.CenteredText(S_PartyDied, $A0, $B5);
    PressSpaceBar;
    Exit;
  end;
  repeat
    UUI.ClearRegion($C7, $AA, $13F, 0);
    UUI.PascalText(0, $AD, S_TombstoneQ);
    GotoXY(1, $19);
    UUI.ReadChoice(0, 39, S_TombChars, Answer);
    if QuitRequested <> 0 then
      Exit;
    Tomb.Epitaph := Answer;
    if Answer = '' then
    begin
      Answer := S_N;
    end
    else
    begin
      UUI.DrawTombstone(Tomb);
      UUI.ClearRegion($C7, $AA, $13F, 0);
      UUI.PascalText(0, $AF, S_Changes);
      GotoXY($A, $18);
      UUI.ReadLine(Answer);
      if QuitRequested <> 0 then
        Exit;
    end;
  until Answer = S_N;
  UUI.SaveTombstone(Tomb, 1);
  UUI.ClearRegion($C7, $AC, $13F, 0);
  UUI.CenteredText(S_AllPeople, $A0, $AC);
  UUI.CenteredText(S_PartyDied, $A0, $B5);
  PressSpaceBar;
end;

procedure TradeWithEmigrant;
var
  ImageData: Pointer;
  StrA: string[255];
  StrB: string[255];
  StrC: string[255];
  Supplies: array[0..6] of Real;
  SexStr: string[5];
  RType, GType: Word;
  Factor: Word;
  HaveCount: Word;
  Want, Give: Word;
  PriceR, PriceG: Real;
  Ratio: Real;
  AcceptFlag: Byte;
  SpecialFlag: Byte;
begin
  if QuitRequested <> 0 then
    Exit;
  ClearDevice;
  UImage.LoadImage(S_SuppliesPcc, ImageData);
  UImage.DrawImage(ImageData, TradeRect1, $0A, $26);
  UImage.DrawImage(ImageData, TradeRect2, $18, $56);
  UImage.DrawImage(ImageData, TradeRect3, $64, $60);
  UImage.DrawImage(ImageData, TradeRect4, $C8, $5E);
  UImage.FreeImage(ImageData);
  UUI.ShowSupplies(ShowSuppliesFlag);
  UUI.AddDay(0);
  if (AbortFlag <> 0) or (QuitRequested <> 0) then
    Exit;

  RType := UUI.RandomInt(7);
  GType := UUI.RandomInt(7);
  if GType = RType then
    GType := (RType + 1) mod 7;

  if RType = 2 then
    Factor := $14
  else
    Factor := 1;
  PriceR := BasePrices[RType] / Factor;

  if GType = 2 then
    Factor := $14
  else
    Factor := 1;
  PriceG := BasePrices[GType] / Factor;

  Ratio := Random * 1.2 + 1.0;
  Ratio := PriceR / (PriceG * Ratio);

  HaveCount := Trunc(Supplies[RType] + 0.5);
  if Ratio >= 1.0 then
  begin
    Want := 1;
    Give := Trunc(Ratio);
  end
  else
  begin
    Want := Trunc(1.0 / Ratio);
    Give := 1;
  end;
  if ((RType = 6) and (GType = 2)) or ((RType = 2) and (GType = 6)) then
  begin
    Want := Want * $32;
    Give := Give * $32;
  end;

  AcceptFlag := 0;
  if (GType > 2) and (GType < 6) then
    if Give + Supplies[GType] > 3.0 then
      AcceptFlag := 1;
  if GType = 6 then
    if Give + Supplies[6] > 2000.0 then
      AcceptFlag := 1;
  if GType = 0 then
    if Give + Supplies[0] > 20.0 then
      AcceptFlag := 1;
  if (AcceptFlag = 0) and (Random > 0.95) then
    AcceptFlag := 1;
  if AcceptFlag <> 0 then
  begin
    UUI.CenteredText(S_NoWant, $A0, $A0);
    UUI.CenteredText(S_TradeToday, $A0, $A9);
    UUI.WaitSpace;
    Exit;
  end;

  StrB := S_Meet + UUI.ItemText(RType, Want) + S_DotTwo;
  StrA := StrB;
  if HaveCount < Want then
  begin
    StrB := StrA + S_DontHave;
    StrA := StrB;
    UUI.PascalText($0E, $9B, UUI.WrapText($114, StrA));
    UUI.WaitSpace;
    Exit;
  end;

  if Random > 0.67 then
    SexStr := S_She
  else
    SexStr := S_He;
  StrB := StrA + SexStr + S_WillTrade + UUI.ItemText(GType, Give) + S_Dot;
  StrA := StrB;
  UUI.PascalText($0E, $9B, UUI.WrapText($112, StrA));
  UUI.PascalText($0E, $C0, S_Willing);
  GotoXY($1C, $19);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer <> S_Y then
    Exit;

  SpecialFlag := 0;
  if (Pos(S_Wh, EventItem) > 0) and (GType = 3) then
    SpecialFlag := 1
  else if (Pos(S_Ax, EventItem) > 0) and (GType = 4) then
    SpecialFlag := 1
  else if (Pos(S_To, EventItem) > 0) and (GType = 5) then
    SpecialFlag := 1;

  Supplies[GType] := Give + Supplies[GType] - SpecialFlag;
  Supplies[RType] := HaveCount - Want;
  UUI.SaveSupplies(Supplies);
  if EventFlag <> 0 then
  begin
    if ((Pos(S_OxItem, EventItem) > 0) and (GType = 0)) or (SpecialFlag <> 0) then
    begin
      EventFlag := 0;
      EventItem := '';
    end;
  end;
  UUI.ShowSupplies(ShowSuppliesFlag);
  Delay(1000);
end;

procedure TalkToPeople;
type
  TDialogRec = record
    Speaker: string[29];
    Message: string[255];
  end;
var
  DlgFile: file;
  DialogBuf: TDialogRec;
  IOResultCode: Word;
  DialogIndex: Word;
  WrapWidth: Word;
begin
  if QuitRequested <> 0 then
    Exit;
  Assign(DlgFile, S_DialogsRec);
  repeat
    Reset(DlgFile, SizeOf(TDialogRec));
    IOResultCode := UUI.CheckDiskError;
  until (IOResultCode = 1) or (IOResultCode = 3);
  if IOResultCode = 3 then
    Exit;

  DialogIndex := CurrentLandmark * 3 + TalkCounter;
  TalkCounter := (TalkCounter + 1) mod 3;
  Seek(DlgFile, DialogIndex);
  IOResultCode := IOResult;
  BlockRead(DlgFile, DialogBuf, 1);
  IOResultCode := IOResult;
  Close(DlgFile);
  IOResultCode := IOResult;

  ClearDevice;
  InitScreen(ScreenZero, HeaderTop);
  WrapWidth := $140 - 2 * ScreenMargin;
  UUI.PascalText(ScreenMargin, $2D,
    UUI.WrapText(WrapWidth, DialogBuf.Speaker + S_TellsYou) + S_Backslash);
  UUI.PascalText(CursorX, CursorY,
    UUI.WrapText(WrapWidth, S_Quote + DialogBuf.Message + S_Quote));
  UUI.WaitSpace;
end;

procedure FortStore;
var
  BigBuf: string[255];
  ItemBuf: string[255];
  SuffixStr: string[6];
  SavedX, SavedY: Word;
  ItemIndex: Word;
  Amount: Word;
  PriceMult: Real;
  Prices: array[0..6] of Real;
  Supplies: array[0..6] of Real;
  LoopI: Word;

  function ValidatePurchase: Boolean;
  var
    ItemTextStr: string[255];
    Msg: string[255];
    ResultCode: Boolean;
  begin
    ResultCode := False;
    if Prices[ItemIndex] * Amount > Money then
    begin
      UUI.ClearRegion(0, SavedY, $13F, $C7);
      Msg := S_CannotAfford + SuffixStr + S_Period;
      UUI.PascalText(0, SavedY, Msg);
      UUI.WaitSpace;
      ValidatePurchase := False;
      Exit;
    end;
    if ItemIndex = 0 then
      if Amount + Supplies[0] > 20.0 then
      begin
        UUI.ClearRegion(0, SavedY, $13F, $C7);
        UUI.PascalText(0, SavedY, S_MaxOxen);
        UUI.WaitSpace;
        ValidatePurchase := False;
        Exit;
      end;
    if ItemIndex = 6 then
      if Amount + Supplies[6] > 2000.0 then
      begin
        UUI.ClearRegion(0, SavedY, $13F, $C7);
        UUI.PascalText(0, SavedY, S_MaxFood);
        UUI.WaitSpace;
        ValidatePurchase := False;
        Exit;
      end;
    if (ItemIndex > 2) and (ItemIndex < 6) then
      if Amount + Supplies[ItemIndex] > 3.0 then
      begin
        UUI.ClearRegion(0, SavedY, $13F, $C7);
        Answer := UUI.ItemText(ItemIndex, 3);
        Delete(Answer, 1, 2);
        Msg := S_MaxParts + Answer + S_Period;
        UUI.PascalText(0, SavedY, UUI.WrapText($10E, Msg));
        UUI.WaitSpace;
        ValidatePurchase := False;
        Exit;
      end;
    ResultCode := True;
    ValidatePurchase := ResultCode;
  end;

begin
  UUI.LoadSupplies(Supplies);
  if (CurrentLandmark >= 0) and (CurrentLandmark <= 2) then
    PriceMult := 1.0
  else if (CurrentLandmark >= 3) and (CurrentLandmark <= 4) then
    PriceMult := 1.25
  else if (CurrentLandmark >= 5) and (CurrentLandmark <= 7) then
    PriceMult := 1.5
  else if (CurrentLandmark >= 8) and (CurrentLandmark <= 10) then
    PriceMult := 1.75
  else if (CurrentLandmark >= 11) and (CurrentLandmark <= 12) then
    PriceMult := 2.0
  else if CurrentLandmark = 13 then
    PriceMult := 2.25
  else
    PriceMult := 2.5;

  ClearDevice;
  SetFillStyle(1, 3);
  Bar($56, 0, $EA, $17);
  FortFlag := 0;
  UUI.SetTextAttr(0, 3);
  UUI.CenteredText(UUI.GetLocationName(Lo(CurrentLandmark)), $A0, 3);
  UUI.CenteredText(UUI.GetDateString, $A0, $C);
  UUI.SetTextAttr(3, 0);
  FortFlag := 3;
  UUI.PascalText(0, $26, S_YouMayBuy);
  UUI.PascalText(CursorX + $14, CursorY, S_OxenLine);
  SavedX := PrevCursorX;
  SavedY := PrevCursorY;
  UUI.PascalText(CursorX, CursorY, S_Menu2);
  CursorX := SavedX;
  CursorY := SavedY;

  for LoopI := 0 to 6 do
  begin
    Prices[LoopI] := BasePrices[LoopI] * PriceMult;
    Str(Prices[LoopI]:5:2, SuffixStr);
    ItemBuf := SuffixStr + S_Per + ItemNames[LoopI];
    UUI.PascalText(CursorX, CursorY, ItemBuf);
  end;

  while True do
  begin
    UUI.ClearRegion($C7, $85, $13F, 0);
    BigBuf := S_YouHave + UUI.FormatMoney(Money, 0) + S_ToSpend;
    UUI.PascalText(0, $87, BigBuf);
    GotoXY($0F, $13);
    UUI.ReadChoice(1, 1, S_Choices18, Answer);
    if QuitRequested <> 0 then
      Exit;
    if Answer = S_Choice8 then
    begin
      UUI.SaveSupplies(Supplies);
      Exit;
    end;
    ItemIndex := UUI.ParseChoice(Answer) - 1;
    Amount := 1;
    SuffixStr := '';
    SavedX := CursorX;
    SavedY := CursorY + 7;
    if ValidatePurchase then
    begin
      BigBuf := S_HowMany + ItemNames[ItemIndex] + ItemSuffix[ItemIndex] + S_QSpace;
      UUI.PascalText(0, SavedY, BigBuf);
      if ItemIndex = 6 then
        Amount := 4
      else
        Amount := 3;
      GotoXY((PrevCursorX + 4) div 8 + 1, $15);
      UUI.ReadChoice(1, Amount, S_Digits, Answer);
      if QuitRequested <> 0 then
        Exit;
      Amount := UUI.ParseChoice(Answer);
      SuffixStr := S_Many;
      SavedX := 0;
      if ValidatePurchase then
      begin
        if ItemIndex = 2 then
          Supplies[ItemIndex] := Supplies[ItemIndex] + Amount * 20.0
        else
          Supplies[ItemIndex] := Supplies[ItemIndex] + Amount;
        Money := Money - Amount * Prices[ItemIndex];
      end;
    end;
    if QuitRequested <> 0 then
      Exit;
  end;
end;

procedure ChangePace;
var
  Choice: Integer;
  TempStr: string[255];
begin
  repeat
    ClearDevice;
    UUI.InitScreen(ScreenZero, HeaderTop);
    UUI.CenteredText(S_ChangePace, $A0, $1B);
    TempStr := S_Currently + UUI.PaceName + S_QuoteClose;
    UUI.CenteredText(TempStr, $A0, $24);
    UUI.PascalText(ScreenMargin, $37, S_PaceMenu);
    UUI.PascalText(PrevCursorX, PrevCursorY, S_PaceFind);
    UUI.PascalText(ScreenMargin, CursorY, LocationPrompt);
    GotoXY($1A, $12);
    UUI.ReadChoice(0, 1, S_Choices14, Answer);
    ClearDevice;
    if QuitRequested <> 0 then
      Exit;
    if Answer = '' then
      Exit;
    Choice := UUI.ParseChoice(Answer);
    case Choice of
      1: Pace := 0;
      2: Pace := 1;
      3: Pace := 2;
      4:
        begin
          SetColor(1);
          Line($0A, $12, $38, $12);
          UUI.PascalText($0A, $0A, UUI.WrapText($12C, S_Steady));
          Line($0A, CursorY + 8, $50, CursorY + 8);
          UUI.PascalText($0A, CursorY, UUI.WrapText($12C, S_Strenuous));
          Line($0A, CursorY + 8, $44, CursorY + 8);
          UUI.PascalText($0A, CursorY, UUI.WrapText($12C, S_Grueling));
          UUI.WaitSpace;
          ClearDevice;
          if QuitRequested <> 0 then
            Exit;
        end;
    end;
  until Choice < 4;
end;

procedure ChangeFoodRations;
var
  TempStr: string[255];
  SavedX: Word;
begin
  ClearDevice;
  UUI.InitScreen(ScreenZero, $B6);
  UUI.CenteredText(S_ChangeRations, $A0, $18);
  TempStr := S_Currently + UUI.RationName + S_QuoteClose;
  UUI.CenteredText(TempStr, $A0, $21);
  UUI.PascalText(ScreenMargin, $33, S_RationMenu);
  SavedX := PrevCursorX;
  UUI.PascalText(SavedX, PrevCursorY, S_Filling);
  UUI.PascalText(ScreenMargin, CursorY, S_TwoDot);
  UUI.PascalText(SavedX, PrevCursorY, S_Meager);
  UUI.PascalText(ScreenMargin, CursorY, S_ThreeDot);
  UUI.PascalText(SavedX, PrevCursorY, S_BareBones);
  UUI.PascalText(ScreenMargin, CursorY, LocationPrompt);
  GotoXY($1A, $16);
  UUI.ReadChoice(0, 1, S_Choices13, Answer);
  ClearDevice;
  if QuitRequested <> 0 then
    Exit;
  if Answer = '' then
    Exit;
  MenuChoice := UUI.ParseChoice(Answer);
  case MenuChoice of
    1: Rations := 0;
    2: Rations := 1;
    3: Rations := 2;
  end;
end;

procedure RestPrompt;
var
  Days, I: Integer;
  DateStr: string[255];
begin
  UUI.DrawResultPanel($5D, $40, $108, $37);
  UUI.PascalText(CursorX, CursorY, S_RestQ);
  GotoXY($17, $0B);
  UUI.ReadChoice(1, 1, S_Digits, Answer);
  Days := UUI.ParseChoice(Answer);
  I := 0;
  while (I < Days) and (AbortFlag = 0) do
  begin
    Delay($2BC);
    UUI.AddDay(0);
    UUI.ClearRegion(0, 9, $13F, $13);
    UUI.CenteredText(UUI.GetDateString, $A0, 9);
    Inc(I);
  end;
  UUI.RestorePalette;
end;

procedure HandleDalles;
const
  MAX_RECT = 18;
type
  TImagePtr = Pointer;
var
  TempBuf: string[255];
  LineColor: Word;
  FillColor: Word;
  Frame4: Pointer;
  Frame3: Pointer;
  Frame2: Pointer;
  Frame1: Pointer;
  SavedImage: Pointer;
  Size1: LongInt;
  Size2: LongInt;
  Size3: LongInt;
  SizeSaved: LongInt;
  FloatImage: Pointer;
  FlagFB, FlagFC, FlagFD, FlagFE: Byte;
  OutF8, OutFA: Word;
  Timer, FrameCounter: Integer;
  Speed, Direction: Integer;
  LeftBase, MidA, MidB, RightBase: Integer;
  Obstacles: array[0..8] of TObstacle;
  Ch: Char;

  function RectIntersect(var R1, R2: TObstacle): Boolean;
  var
    Hit: Boolean;
  begin
    if (R2.A > R1.C) or (R2.D > R1.B) or (R1.A > R2.C) or (R1.D > R2.B) then
      Hit := False
    else
      Hit := True;
    RectIntersect := Hit;
  end;

  procedure DrawScene;
  var
    P: ^TObstacle;
    I: Integer;
    X, Y: Integer;
    Count: Integer;
  begin
    P := @Obstacles[0];
    for I := 0 to 9 do
    begin
      X := P^.A + WaveX[I] - 2;
      Y := P^.B - $1A + WaveY[I] - AnimRects[I].D;
      UImage.DrawImage(FloatImage, AnimRects[I], X, Y);
    end;
    if Y < $32 then
    begin
      SetColor(LineColor);
      if $35 - Y >= 0 then
        for I := $35 - Y downto 0 do
          Line(P^.A - 4, LeftBase - Trunc((P^.A - 4) / 2.0) - I - 1,
               P^.C, LeftBase - Trunc(P^.C / 2.0) - I - 1);
    end;
    if Y < $26 then
    begin
      Count := Round(($26 - Y) / 2.0);
      if GraphicsColourFlag <> 0 then
        Y := Y + 1;
      if Count >= 1 then
        for I := Count downto 1 do
          UImage.DrawImage(FloatImage, AnimRects[14 + Count], X, Y);
    end;
    if P^.B + 9 > $84 then
    begin
      SetColor(LineColor);
      Count := P^.B + 9 - $84;
      if Count >= 0 then
      begin
        for I := Count downto 0 do
          Line(P^.A - $C, I + $C7 - Trunc((P^.A - $C - RightBase) / 2.0),
               P^.C + 8, I + $C7 - Trunc((P^.C + 8 - RightBase) / 2.0));
        Line(P^.A - $A, I + $C7 - Trunc((P^.A - $C - RightBase) / 2.0),
             P^.C + 6, I + $C7 - Trunc((P^.C + 8 - RightBase) / 2.0));
      end;
    end;
  end;

  procedure MoveRaft(Delta: Integer);
  var
    P: ^TObstacle;
  begin
    if Abs(Delta) > 1 then
      Delta := Trunc(Delta / 2.0);
    P := @Obstacles[0];
    P^.B := P^.B + Delta;
    P^.D := P^.D + Delta;
    P^.A := P^.A + Delta * 2;
    P^.C := P^.C + Delta * 2;
    if Delta <> 0 then
      DrawScene
    else
      Delay(6);
  end;

  procedure BuildDamage(SlotIndex: Integer);
  var
    MessageText: string[255];
    LossText: string[255];
    TempStr: string[255];
    TempStr2: string[255];
    TempStr3: string[255];
    LineCount: Integer;
  begin
    if SlotIndex <> 8 then
      UUI.PlayCrashSound;
    if (SlotIndex >= 2) and (SlotIndex <= 5) then
    begin
      MessageText := S_Rock;
      LossText := UUI.DrownPeople(0.6) + UUI.LoseOxen(0.6) + UUI.LoseSupplies(0.7);
    end;
    if SlotIndex = 9 then
    begin
      MessageText := S_Shore;
      LossText := UUI.DrownPeople(0.15) + UUI.LoseOxen(0.3) + UUI.LoseSupplies(0.5);
    end;
    if SlotIndex = 8 then
    begin
      MessageText := S_Missed;
      LossText := UUI.LoseSupplies(0.5);
      if Length(LossText) = 0 then
        LossText := S_Backslash;
    end;
    if DrownedCount > 9 then
    begin
      MessageText := LossText + S_Destroyed;
      LossText := S_Backslash;
      AbortFlag := 1;
    end
    else if Length(LossText) > 0 then
      MessageText := MessageText + S_YouLost;

    MessageText := UUI.WrapText($F0, MessageText);
    TempStr := MessageText + LossText;
    LineCount := UUI.CountLines(TempStr);
    if LineCount = 0 then
      LineCount := 1;
    UUI.DrawResultPanel($1E, $32, $122, LineCount * 9 + $3D);
    UUI.PascalText(CursorX, CursorY, MessageText);
    if Length(LossText) > 0 then
      UUI.PascalText(CursorX + $18, PrevCursorY, LossText);
    UUI.WaitSpace;
    UUI.RestorePalette;
    if QuitRequested <> 0 then
      Exit;
    Delay($1F4);
    if AbortFlag <> 0 then
    begin
      UUI.DrawResultPanel($6D, $50, $102, $3E);
      UUI.PascalText(CursorX, CursorY, S_EveryoneDied);
      UUI.WaitSpace;
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
      Delay($1F4);
    end;
  end;

  procedure UpdateSpecial(Index: Integer);
  var
    P: ^TObstacle;
    Image: Pointer;
  begin
    if Index = 8 then
      Image := Frame4
    else
      Image := Frame3;
    P := @Obstacles[Index];
    if P^.C > $13D then
    begin
      P^.Active := 0;
      SetFillStyle(1, FillColor);
      Bar(P^.A, P^.D, $13F, P^.B);
    end
    else
    begin
      PutImage(P^.A, P^.B - AnimRects[P^.Kind].D, Image^, 0);
      P^.A := P^.A + 2;
      P^.C := P^.C + 2;
      P^.D := P^.D - 1;
      P^.B := P^.B - 1;
    end;
  end;

  procedure UpdateSpecials;
  var
    P: ^TObstacle;
  begin
    P := @Obstacles[7];
    if P^.Active = 0 then
      Delay(6)
    else
    begin
      UpdateSpecial(7);
      if P^.Active = 0 then
      begin
        P^.A := RightBase + $2E;
        P^.B := $C7;
        P^.C := P^.A + $17;
        P^.D := P^.B - $16;
      end;
    end;
    if Obstacles[8].Active <> 0 then
      UpdateSpecial(8)
    else
      Delay(6);
  end;

  procedure CollisionGeometry(Index: Integer; var HitType, HitFlag: Word);
  var
    RelX, RelY: Integer;
    Cond1, Cond2, Cond3, Cond4: Boolean;
  begin
    HitType := 0;
    HitFlag := 0;
    RelX := Obstacles[Index].A + $13 - Obstacles[0].A;
    RelY := Obstacles[0].B - Obstacles[Index].B + 8;
    if (RelX < 0) or (RelX > $32) or (RelY < 0) or (RelY > $24) then
      Exit;
    HitType := 1;
    Cond1 := RelY + 5 > Trunc((RelX - $13) / 2.0);
    Cond2 := RelY * 2 + RelX > $B;
    Cond3 := RelY - $B < Trunc(RelX / 2.0);
    Cond4 := RelY - $A < $10 - Trunc((RelX - $1B) / 2.0);
    if Cond1 and Cond2 and Cond3 and Cond4 then
    begin
      HitType := 2;
      if RelY <= RelX / 2.0 then
        HitFlag := 1;
    end;
  end;

  procedure RemoveObstacle(Index: Integer);
  var
    P: ^TObstacle;
  begin
    P := @Obstacles[Index];
    SetFillStyle(1, FillColor);
    if P^.C > $13F then
      P^.C := $13F;
    if P^.D < 0 then
      P^.D := 0;
    Bar(P^.A, P^.D, P^.C, P^.B);
    P^.C := 0;
    P^.A := 0;
    P^.D := 0;
    P^.B := 0;
  end;

  procedure UpdateObstacles;
  var
    I, J, EmptySlot, R: Integer;
    P: ^TObstacle;
    Image: Pointer;
    Ok: Boolean;
  begin
    EmptySlot := 0;
    for I := 2 to 5 do
      if Obstacles[I].C = 0 then
        EmptySlot := I;
    if (Random < 0.04) and (EmptySlot > 0) then
    begin
      P := @Obstacles[EmptySlot];
      repeat
        P^.Kind := UUI.RandomInt(2) + 10;
        R := UUI.RandomInt(2);
        if R = 0 then
        begin
          P^.A := 0;
          P^.C := $14;
          P^.B := UUI.RandomInt($B4 - LeftBase) + LeftBase + $14;
          P^.D := P^.B - $13;
        end
        else if R = 1 then
        begin
          P^.A := UUI.RandomInt(RightBase - $14);
          P^.C := P^.A + $14;
          P^.B := $C7;
          P^.D := P^.B - $13;
        end;
        Ok := True;
        for J := 2 to 5 do
          if J <> EmptySlot then
            if RectIntersect(Obstacles[EmptySlot], Obstacles[J]) then
              Ok := False;
      until Ok;
    end;
    DrownedCount := 0;
    for I := 2 to 5 do
    begin
      if Obstacles[I].C > 0 then
      begin
        P := @Obstacles[I];
        P^.A := P^.A + 2;
        P^.C := P^.C + 2;
        P^.D := P^.D - 1;
        P^.B := P^.B - 1;
        if (P^.C > $13F) or (P^.D < 0) then
          RemoveObstacle(I)
        else
        begin
          CollisionGeometry(I, OutF8, OutFA);
          if P^.Kind = 10 then
            Image := Frame1
          else
            Image := Frame2;
          PutImage(P^.A, P^.B - AnimRects[P^.Kind].D, Image^, 0);
          if OutF8 > 0 then
            if OutFA = 0 then
              DrawScene;
          if OutF8 = 2 then
          begin
            BuildDamage(I);
            if (AbortFlag = 0) and (QuitRequested = 0) then
            begin
              RemoveObstacle(I);
              DrawScene;
            end;
          end;
        end;
      end;
    end;
  end;

  procedure CaptureFrames(Save: Boolean);
  begin
    if Save then
    begin
      Size1 := ImageSize(AnimRects[11].A, AnimRects[11].B,
                         AnimRects[11].A + AnimRects[11].C,
                         AnimRects[11].B + AnimRects[11].D);
      GetMem(Frame1, Size1);
      GetMem(Frame2, Size1);
      Size2 := ImageSize(AnimRects[12].A, AnimRects[12].B,
                         AnimRects[12].A + AnimRects[12].C,
                         AnimRects[12].B + AnimRects[12].D);
      GetMem(Frame3, Size2);
      Size3 := ImageSize(AnimRects[13].A, AnimRects[13].B,
                         AnimRects[13].A + AnimRects[13].C,
                         AnimRects[13].B + AnimRects[13].D);
      GetMem(Frame4, Size3);

      UImage.DrawImage(FloatImage, AnimRects[10], 0, 0);
      GetImage(0, 0, AnimRects[10].C - 1, AnimRects[10].D, Frame1^);
      UImage.DrawImage(FloatImage, AnimRects[11], 0, 0);
      GetImage(0, 0, AnimRects[11].C - 1, AnimRects[11].D, Frame2^);
      UImage.DrawImage(FloatImage, AnimRects[12], 0, 0);
      GetImage(0, 0, AnimRects[12].C - 1, AnimRects[12].D, Frame3^);
      UImage.DrawImage(FloatImage, AnimRects[13], 0, 0);
      GetImage(0, 0, AnimRects[13].C - 1, AnimRects[13].D, Frame4^);
    end
    else
    begin
      FreeMem(Frame4, Size3);
      FreeMem(Frame3, Size2);
      FreeMem(Frame2, Size1);
      FreeMem(Frame1, Size1);
    end;
  end;

  procedure InitSimulation;
  var
    I: Integer;
    P: ^TObstacle;
  begin
    SetFillStyle(1, FillColor);
    Bar(0, 0, $13F, $C7);
    for I := 2 to 5 do
    begin
      Obstacles[I].A := 0;
      Obstacles[I].B := 0;
      Obstacles[I].C := 0;
      Obstacles[I].D := 0;
      Obstacles[I].Kind := 0;
      Obstacles[I].Active := 0;
    end;
    LeftBase := $5F;
    MidA := $BE;
    MidB := $59;
    RightBase := $64;
    SetFillStyle(1, LineColor);
    SetColor(LineColor);
    SetFillPattern(PatternA, 3);
    SetFillPattern(PatternB, 3);
    while KeyPressed do
      Ch := ReadKey;
    Speed := 0;
    Direction := -1;
    P := @Obstacles[0];
    P^.Kind := 0;
    P^.A := $BE;
    P^.B := $73;
    P^.C := P^.A + $23;
    P^.D := P^.B - $1A;
    P := @Obstacles[8];
    P^.Kind := $D;
    P^.A := RightBase + $3E;
    P^.B := $C7;
    P^.C := P^.A + $21;
    P^.D := P^.B - $1F;
    P^.Active := 0;
    P := @Obstacles[7];
    P^.Kind := $C;
    P^.A := RightBase + $2E;
    P^.B := $C7;
    P^.C := P^.A + $19;
    P^.D := P^.B - $16;
    P^.Active := 0;
    DrawScene;
    Timer := -12;
    FrameCounter := 1;
    FlagFD := 0;
    FlagFE := 0;
    TickCount := 0;
  end;

  procedure HandleKey;
  var
    Key: Char;
    OldSpeed: Integer;
  begin
    OldSpeed := Speed;
    UUI.GetKey(Key);
    if QuitRequested <> 0 then
      Exit;
    if (Key = #$C8) or (Key = #$38) or (Key = #$C7) or (Key = #$37) or
       (Key = #$CB) or (Key = #$34) or (Key = #$3C) or (Key = #$2C) then
    begin
      Dec(Direction);
      if Direction < -1 then
        Direction := -1;
      if Direction <> Speed then
        Timer := 0;
    end
    else if (Key = #$D0) or (Key = #$32) or (Key = #$D1) or (Key = #$33) or
            (Key = #$CD) or (Key = #$36) or (Key = #$3E) or (Key = #$2E) then
    begin
      Inc(Direction);
      if Direction > 1 then
        Direction := 1;
      if Direction <> Speed then
        Timer := 0;
    end;
  end;

  procedure FrameStep;
  begin
    while True do
    begin
      if QuitRequested <> 0 then
        Exit;
      if AbortFlag <> 0 then
        Exit;
      if FlagFD <> 0 then
        Exit;
      HandleKey;
      if QuitRequested <> 0 then
        Exit;
      if Odd(Timer) or (Timer > 6) then
      begin
        MoveRaft(Speed + Direction);
        FlagFB := Ord(Obstacles[0].B > $82);
        FlagFC := Ord(Obstacles[0].D + $E < $32);
        if (FlagFC = 0) and (FlagFB <> 0) and (FlagFE = 0) then
        begin
          BuildDamage(9);
          Speed := -Speed;
          if FlagFB <> 0 then
            Direction := -1
          else
            Direction := 1;
        end;
        if (FlagFB <> 0) and (FlagFE <> 0) then
          FlagFD := 1;
      end;
      UpdateObstacles;
      if (AbortFlag <> 0) or (QuitRequested <> 0) then
        Exit;
      UpdateSpecials;
      if FrameCounter = 6 then
        Speed := Direction;
      if FrameCounter mod $258 = 0 then
        Obstacles[7].Active := 1;
      if FrameCounter = $7D0 then
        Obstacles[8].Active := 1;
      if FrameCounter = $7DF then
        FlagFE := 1;
      if FrameCounter = $834 then
      begin
        BuildDamage(8);
        FlagFD := 1;
      end;
      while TickCount < 1 do
        ;
      TickCount := 0;
      Inc(Timer);
      Inc(FrameCounter);
    end;
  end;

begin
  if GraphicsColourFlag <> 0 then
  begin
    FillColor := $85;
    LineColor := $C7;
  end
  else
  begin
    FillColor := 1;
    LineColor := 0;
  end;
  SizeSaved := ImageSize($26, $31, $11A, $52);
  GetMem(SavedImage, SizeSaved);
  GetImage($26, $31, $11A, $52, SavedImage^);
  UUI.ClearRegion($26, $31, $11A, $52);
  UUI.PascalText($2C, $35, S_RaftInstr1);
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  FreeMem(SavedImage, SizeSaved);
  Delay($12C);
  SizeSaved := ImageSize($22, $31, $11C, $5C);
  GetMem(SavedImage, SizeSaved);
  GetImage($22, $31, $11C, $5C, SavedImage^);
  UUI.ClearRegion($22, $31, $11C, $5C);
  UUI.PascalText($28, $35, UUI.WrapText($F0, S_RaftInstr2));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  FreeMem(SavedImage, SizeSaved);
  Delay($258);
  UImage.LoadImage(S_FloatPcc, FloatImage);
  CaptureFrames(True);
  InitSimulation;
  UMem.SetInterruptVector($1C, Ptr(IntVec3, IntVec2));
  FrameStep;
  UMem.SetInterruptVector($1C, Ptr(IntVec1, IntVec0));
  CaptureFrames(False);
  UImage.FreeImage(FloatImage);
  if (AbortFlag <> 0) or (QuitRequested <> 0) then
    Exit;
  Delay($3E8);
  ClearDevice;
  DeathDateByte := 0;
  TravelFlag1 := 1;
end;

end.
