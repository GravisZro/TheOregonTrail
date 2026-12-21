{$S-}
unit USetup;

{ Reconstructed from image module 0x0d080 (0x0d080..0x0f33f).
  New game setup: occupation/family/month selection, Matt's General Store,
  and the Travel-the-trail entry point including saved-game continuation. }

interface
procedure StartNewTravel;

implementation

uses Graph, UMem, UUI, UImage, UGlobals;

type
  TClipRect = record
    A, B, C, D: Integer;
  end;
  TName18 = string[18];
  TSaveState = array[0..143] of Byte;

const
  OccupationMenuText =
    'Many kinds of people made the\trip to Oregon.\\You may:\\  1. Be a banker from Boston\' +
    '  2. Be a carpenter from Ohio\  3. Be a farmer from Illinois\  4. ';
  FindOutDifferencesText = 'Find out the differences\between these choices\';
  OccupationsChoices = '1-4';
  BankerDescription =
    'Traveling to Oregon isn''t easy!\But if you''re a banker, you''ll\have more money for supplies\' +
    'and services than a carpenter\or a farmer.\';
  OccupationPointsText =
    'However, the harder you have\to try, the more points you\deserve!  Therefore, the\' +
    'farmer earns the greatest\number of points and the\banker earns the least.';
  NameChars = 'A-Za-z ''.-';
  FamilyImageFile = 'family.pcc';
  WagonLeaderPrompt = 'What is the first name of the\wagon leader? ';
  PartyPrompt = 'What are the first names of the\four other members in your party?\\';
  NumberedLines = '1. \2. \3. \4. \5. ';
  BackslashOnly = '\';
  EnterNamesHint = '(Enter names or press Enter)';
  AreNamesCorrect = 'Are these names correct? ';
  NoAnswer = 'N';
  ChangeWhichName = 'Change which name? ';
  NameChoices = '1-5';
  BlankName = '          ';
  YesAnswer = 'Y';
  MonthIntroText =
    'It is 1848.  Your jumping off\place for Oregon is Independence,\Missouri.  You must decide which\' +
    'month to leave Independence.\\';
  MonthMenuText = '   1. March\   2. April\   3. May\   4. June\   5. July\   6. Ask for advice\\\';
  MonthChoices = '1-6';
  PublicMeetingText =
    'You attend a public meeting held\for "folks with the California - \Oregon fever."  You''re told:\';
  MonthAdviceText =
    'If you leave too early, there\won''t be any grass for your\oxen to eat.  If you leave too\' +
    'late, you may not get to Oregon\before winter comes.  If you\leave at just the right time,\' +
    'there will be green grass and\the weather will still be cool.';
  StoreIntroText =
    'Before leaving Independence you should buy equipment and supplies.  You have ';
  StoreIntroCashText = ' in cash, but you don''t have';
  StoreIntroEndText = ' to spend it all now.';
  StoreMessageText = 'You can buy whatever you need at Matt''s General Store.';
  MattGreetingText =
    'Hello, I''m Matt.  So you''re going\to Oregon!  I can fix you up with\what you need:';
  MattList1Text = '- a team of oxen to pull\  your wagon\\- clothing for both\  summer and winter';
  MattList2Text =
    '- plenty of food for the\  trip\\- ammunition for your\  rifles\\- spare parts for your\  wagon';
  BillSoFarText = 'Bill so far: ';
  OxenPromptText =
    'There are 2 oxen in a yoke;\I recommend at least 3 yoke.\I charge $40 a yoke.\\How many yoke do you\want? ';
  OxenChoices = '1-9';
  FoodPromptText =
    'I recommend you take at\least 200 pounds of food\for each person in your\family.  I see that you have\' +
    '5 people in all.  You''ll need\flour, sugar, bacon, and\coffee.  My price is 20\cents a pound.';
  FoodQuestionText = '\How many pounds of food do\you want? ';
  DigitChoices = '0-9';
  FoodLimitText = 'Your wagon may only carry\2000 pounds of food.';
  OxenLimitText = 'You may only take 20 oxen.';
  ClothingPromptText =
    'You''ll need warm clothing in\the mountains.  I recommend\taking at least 2 sets of\' +
    'clothes per person.  Each\set is $10.00.\\How many sets of clothes do\you want? ';
  AmmoPromptText =
    'I sell ammunition in boxes\of 20 bullets.  Each box\costs $2.00.\\How many boxes do you\want? ';
  SparePartPrompt = 'How many wagon ';
  QuestionMark = '? ';
  SparePartLimitText = 'Your wagon may only carry 3\wagon ';
  PeriodText = '.';
  SparePartsIntroText =
    'It''s a good idea to have a\few spare parts for your\wagon.  Here are the prices:\';
  WagonWheelLabel = '  wagon wheel  ';
  WagonAxleLabel = '  wagon axle\  wagon tongue\';
  SparePartsPrices = '- $10 each\- $10 each\- $10 each\';
  WheelsText = 'wheels';
  AxlesText = 'axles';
  TonguesText = 'tongues';
  StoreTitleText = 'Matt''s General Store\Independence, Missouri\';
  StoreMenuText = '1. Oxen\2. Food\3. Clothing\4. Ammunition\5. Spare parts';
  TotalsSeparator = '\\\';
  TotalsLabelsText = '      Total bill:\\\Amount you have:';
  WhichItemText = '\Which item would you\like to ';
  LeaveStoreText = '\\Press SPACE BAR to\leave store';
  StoreChoices = '1-5';
  NeedOxenWarning = 'Don''t forget, you''ll need\oxen to pull your wagon.';
  ChangePrompt = 'change?';
  TooExpensiveText = 'Okay, that comes to a total\of ';
  TooExpensiveMidText = '.  But I see that';
  TooExpensiveHaveText = '\you only have ';
  TooExpensiveEndText = '.\We''d better go over the\list again.';
  SuppliesImageFile = 'supplies.pcc';
  BuyPromptText = 'buy?';
  ReadyText =
    'Well then, you''re ready\to start.  Good luck!\You have a long and\difficult journey ahead\of you.';
  ContinueSavedPrompt = 'Would you like to continue\a saved game? ';
  YesChoice = 'Y';
  EmptyPrefix = '';
  SavedGamePattern = '*.gam';
  ReadErrorText = 'Error reading file.';

  SuggestedNames: array[0..9] of string[5] = (
    'Zeke', 'Jed', 'Anna', 'Mary', 'Joey',
    'Beth', 'John', 'Sara', 'Henry', 'Emily'
  );

  StoreX: Word = 75;  { DS:0x0636 }


var
  { Shared data-segment state. }
  FamilyNames: array[0..4] of string[10] absolute UGlobals.G_17FE;
  KeyState: Word absolute UGlobals.G_1588;
  Answer: string absolute UGlobals.G_158C;
  QuitRequested: Byte absolute UGlobals.G_1693;
  SetupStarted: Byte absolute UGlobals.G_16C6;
  MenuChoice: Integer absolute UGlobals.G_17E4;
  CursorX: Word absolute UGlobals.G_17EE;
  CursorY: Word absolute UGlobals.G_17F0;
  EndCursorX: Word absolute UGlobals.G_17F2;
  EndCursorY: Word absolute UGlobals.G_17F4;
  BaseY: Word absolute UGlobals.G_17F6;
  WaitAbortFlag: Byte absolute UGlobals.G_17FA;
  Flag1587: Byte absolute UGlobals.G_17FB;
  Occupation: Byte absolute UGlobals.G_17FD;
  CurrentDay: Byte absolute UGlobals.G_1835;
  StartingMonth: Byte absolute UGlobals.G_1836;
  StartYear: Word absolute UGlobals.G_1837;
  OxenCount: Real absolute UGlobals.G_1839;
  FoodPounds: Word absolute UGlobals.G_183F;
  ClothingCount: Byte absolute UGlobals.G_1841;
  Ammunition: Word absolute UGlobals.G_1842;
  WheelParts: Byte absolute UGlobals.G_1844;
  AxleParts: Byte absolute UGlobals.G_1845;
  TongueParts: Byte absolute UGlobals.G_1846;
  Money: Real absolute UGlobals.G_1847;
  Real15D8: Real absolute UGlobals.G_184D;
  Byte15DE: array[0..4] of Byte absolute UGlobals.G_1853;
  Byte15E3: array[0..4] of Byte absolute UGlobals.G_1858;
  Byte15E8: Byte absolute UGlobals.G_185D;
  Byte15E9: Byte absolute UGlobals.G_185E;
  CurrentLandmark: Word absolute UGlobals.G_185F;
  RiverVariation: Real absolute UGlobals.G_1861;
  RiverSeasonBase: Real absolute UGlobals.G_1867;
  Byte15F8: array[0..17] of Byte absolute UGlobals.G_186D;
  Byte160A: Byte absolute UGlobals.G_187F;
  Word160B: Word absolute UGlobals.G_1880;
  TravelProgressFlag: Word absolute UGlobals.G_1882;
  Byte1610: Byte absolute UGlobals.G_1885;
  Real1611: Real absolute UGlobals.G_1886;
  InputChar: Byte absolute UGlobals.G_1A0A;
  GraphicsColourFlag: Byte absolute UGlobals.G_1A10;
  SaveName: string absolute UGlobals.G_16DA;
  SaveState: TSaveState absolute UGlobals.Pad17FD;
  Thresholds: array[0..14] of Real absolute UGlobals.G_188E;
  SavedY: Word absolute UGlobals.G_16C8;

procedure StartNewTravel;
var
  SpareWord: Word;              { bp-2 }
  SuppliesImage: Pointer;       { bp-6 }

  { 0x0d080:0x1f7c -- complete new-game setup. }
  procedure NewGameSetup;
  var
    I: Integer;                   { bp-2 }

{ 0x0d080:0x01f2 -- choose an occupation. }
procedure ChooseOccupation;
var
  Code: Word;                   { bp-2 }
  Dummy: Word;
begin
  UUI.InitScreen(UUI.LocGlobalsVar.SecondMargin, UUI.LocGlobalsVar.HeaderTop);
  repeat
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $12, OccupationMenuText);
    UUI.PascalText(EndCursorX, EndCursorY, FindOutDifferencesText);
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, CursorY, UUI.LocGlobalsVar.Prompt);
    UUI.ReadChoice(1, 1, OccupationsChoices, Answer);
    UUI.HideCursor;
    if QuitRequested <> 0 then Exit;
    Val(Answer, MenuChoice, Code);
    if MenuChoice < 4 then
    begin
      Occupation := Lo(MenuChoice);
      case MenuChoice of
        1: Money := 1600.0;
        2: Money := 800.0;
        3: Money := 400.0;
      end;
      ClearDevice;
    end
    else
    begin
      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $22, BankerDescription);
      UUI.PascalText(CursorX, CursorY, OccupationPointsText);
      UUI.WaitSpace;
      UUI.HideCursor;
      if QuitRequested <> 0 then Exit;
    end;
  until MenuChoice < 4;
end;

{ 0x0d080:0x04d0 -- enter family and party names. }
procedure InputFamilyNames;
var
  I: Integer;                   { bp-2 }
  UnusedA: Word;                { bp-4 }
  NameIndex: Integer;           { bp-6 }
  J: Integer;                   { bp-8 }
  R: Integer;                   { bp-0xa }
  UnusedB: Word;                { bp-0xc }
  K: Integer;                   { bp-0xe }
  Used: array[0..9] of Byte;    { bp-0x18..bp-0xf }
  Response: string;             { bp-0x118 }
  ValidName: Byte;              { bp-0x119 }

  { 0x0d080:0x032e -- read and validate a party member name. }
  procedure ReadName;
  var
    Idx: Integer;               { bp-2 }
  begin
    ValidName := 1;
    UUI.ReadChoice(0, 10, NameChars, Answer);
    if QuitRequested <> 0 then Exit;
    for Idx := 1 to Length(Answer) do
      if Answer[Idx] <> ' ' then
        ValidName := 0;
    if ValidName <> 0 then
      Answer[0] := #0;
    if Length(Answer) > 0 then
      Move(Answer, FamilyNames[NameIndex], 10);
  end;

begin
  UImage.LoadAndShowImage(FamilyImageFile, 0, 0);
  for I := 0 to 9 do
    Used[I] := 0;
  ValidName := 1;
  repeat
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $77, WagonLeaderPrompt);
    UUI.ClearRegion(EndCursorX, EndCursorY, EndCursorX + $50, EndCursorY + 8);
    UUI.ReadChoice(1, 10, NameChars, Answer);
    for K := 1 to Length(Answer) do
      if Answer[K] <> ' ' then
        ValidName := 0;
  until ValidName = 0;
  if QuitRequested <> 0 then Exit;
  Move(Answer, FamilyNames[0], 10);
  UUI.ClearRegion(0, $77, $13F, $C7);
  UUI.PascalText(0, $77, PartyPrompt);
  UUI.PascalText(1, $90, NumberedLines);
  UUI.PascalText($19, $90, FamilyNames[0] + BackslashOnly);
  UUI.CenteredText(EnterNamesHint, $A0, $BE);
  NameIndex := 0;
  repeat
    NameIndex := NameIndex + 1;
    ReadName;
    if QuitRequested <> 0 then Exit;
    UUI.PascalText($19, EndCursorY, BackslashOnly);
  until (NameIndex = 4) or (Length(Answer) = 0);
  EndCursorY := EndCursorY - 9;
  if (NameIndex <= 4) and (Length(Answer) = 0) then
  begin
    for J := NameIndex to 4 do
    begin
      repeat
        R := UUI.RandomInt(10);
      until Used[R] = 0;
      Used[R] := 1;
      Move(SuggestedNames[R], FamilyNames[J], 10);
      UUI.PascalText(EndCursorX, EndCursorY, FamilyNames[J] + BackslashOnly);
    end;
  end;
  repeat
    UUI.ClearRegion(0, $BD, $13F, $C7);
    UUI.PascalText(0, $C0, AreNamesCorrect);
    UUI.ReadLine(Response);
    if QuitRequested <> 0 then Exit;
    if Response = NoAnswer then
    begin
      UUI.ClearRegion(0, $C0, $13F, $C7);
      UUI.PascalText(0, $C0, ChangeWhichName);
      UUI.ReadChoice(1, 1, NameChoices, Answer);
      if QuitRequested <> 0 then Exit;
      NameIndex := UUI.ParseChoice(Answer) - 1;
      EndCursorX := $19;
      EndCursorY := NameIndex * 9 + $90;
      UUI.SetTextPos($19, NameIndex * 9 + $90);
      UUI.DrawFontText(BlankName);
      ReadName;
      if Length(Answer) = 0 then
      begin
        UUI.SetTextPos($19, NameIndex * 9 + $90);
        UUI.DrawFontText(FamilyNames[NameIndex]);
      end;
    end;
  until Response = YesAnswer;
  ClearDevice;
end;

{ 0x0d080:0x0a4f -- choose the starting month. }
procedure ChooseMonth;
begin
  repeat
    UUI.InitScreen(UUI.LocGlobalsVar.SecondMargin, $B5);
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $22, MonthIntroText);
    UUI.PascalText(CursorX, CursorY, MonthMenuText + UUI.LocGlobalsVar.Prompt);
    UUI.ReadChoice(1, 1, MonthChoices, Answer);
    if QuitRequested <> 0 then Exit;
    MenuChoice := UUI.ParseChoice(Answer);
    ClearDevice;
    if MenuChoice < 6 then
      StartingMonth := MenuChoice + 2
    else
    begin
      UUI.InitScreen(UUI.LocGlobalsVar.SecondMargin, UUI.LocGlobalsVar.HeaderTop);
      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $25, PublicMeetingText);
      UUI.PascalText(CursorX, CursorY, MonthAdviceText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      ClearDevice;
    end;
  until MenuChoice < 6;
  StartYear := $738;
  CurrentDay := 1;
end;

{ 0x0d080:0x1e78 -- run the store session for the new party. }
procedure StoreSession;
var
  Unused1: array[0..9] of Byte; { bp-1..bp-0xa, original reserved locals }
  Costs: array[1..5] of Real;   { bp-0x28..bp-0xb }
  TotalBill: Real;              { bp-0x2e }
  ItemPrompt: string[8];        { bp-0x38 }
  I: Integer;                   { bp-0x3a }

  { 0x0d080:0x0cff -- draw the store intro screens and portrait. }
  procedure StoreIntro;
  var
    IntroUnused: Word;          { bp-2 }
  begin
    UUI.InitScreen($14, UUI.LocGlobalsVar.HeaderTop);
    UUI.PascalText($1E, $52,
      UUI.WrapText($104,
        StoreIntroText + UUI.FormatMoney(Money, False) +
        StoreIntroCashText + StoreIntroEndText));
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    UUI.HideCursor;
    UUI.PascalText($18, $5A,
      UUI.WrapText($10E, StoreMessageText));
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    ClearDevice;
    UImage.DrawImage(SuppliesImage, UImage.ImageRects[0], 0, $34);
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $14, MattGreetingText);
    UUI.PascalText(StoreX + 8, $50, MattList1Text);
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    UUI.ClearRegion(StoreX, $42, $13F, $BF);
    UUI.PascalText(StoreX + 8, $40, MattList2Text);
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    UUI.ClearRegion(StoreX, $2F, $13F, $BF);
    UUI.ClearRegion(0, 0, $13F, $2F);
  end;

  { 0x0d080:0x0e90 -- display the running bill at the store counter. }
  procedure ShowBill;
  begin
    UUI.SetTextPos(StoreX + $0A, $BF);
    UUI.DrawFontText(BillSoFarText + UUI.FormatMoney(TotalBill, False));
  end;

  { 0x0d080:0x0f5b -- buy oxen. }
  procedure BuyOxen;
  begin
    UImage.DrawImage(SuppliesImage, UImage.ImageRects[1], $A3, $83);
    repeat
      UUI.PascalText(StoreX + $0A, $3B, OxenPromptText);
      SavedY := CursorY;
      UUI.ReadChoice(1, 2, DigitChoices, Answer);
      if UUI.ParseChoice(Answer) * 2 > 20 then
      begin
        UUI.ClearRegion(StoreX + $0A, $26, $13F, SavedY);
        UUI.PascalText(StoreX + $0A, $3B, OxenLimitText);
        UUI.WaitSpace;
        UUI.ClearRegion(StoreX + $0A, $23, $13F, SavedY);
        if QuitRequested <> 0 then Exit;
      end;
    until UUI.ParseChoice(Answer) * 2 <= 20;
    Costs[1] := UUI.ParseChoice(Answer) * 40;
    OxenCount := UUI.ParseChoice(Answer) * 2;
  end;

  { 0x0d080:0x1122 -- buy food. }
  procedure BuyFood;
  var
    Pounds: Integer;            { bp-2 }
    SavedY: Word;               { bp-4 }
  begin
    repeat
      UImage.DrawImage(SuppliesImage, UImage.ImageRects[5], $A0, $94);
      UUI.PascalText(StoreX + $0A, $26, FoodPromptText);
      UUI.PascalText(CursorX, CursorY, FoodQuestionText);
      SavedY := CursorY;
      UUI.ReadChoice(1, 4, DigitChoices, Answer);
      if QuitRequested <> 0 then Exit;
      Pounds := UUI.ParseChoice(Answer);
      if Pounds > 2000 then
      begin
        UUI.ClearRegion(StoreX + $0A, $26, $13F, SavedY);
        UUI.PascalText(StoreX + $0A, $3B, FoodLimitText);
        UUI.WaitSpace;
        UUI.ClearRegion(StoreX + $0A, $23, $13F, SavedY);
        if QuitRequested <> 0 then Exit;
        ShowBill;
      end;
    until Pounds <= 2000;
    Costs[2] := Pounds * 0.2;
    FoodPounds := Pounds;
  end;

  { 0x0d080:0x12f0 -- buy clothing. }
  procedure BuyClothing;
  begin
    UImage.DrawImage(SuppliesImage, UImage.ImageRects[2], $A0, $91);
    UUI.PascalText(StoreX + $0A, $29, ClothingPromptText);
    UUI.ReadChoice(1, 2, DigitChoices, Answer);
    if QuitRequested <> 0 then Exit;
    ClothingCount := Lo(UUI.ParseChoice(Answer));
    Costs[3] := ClothingCount * 10;
  end;

  { 0x0d080:0x13e7 -- buy ammunition. }
  procedure BuyAmmunition;
  begin
    UImage.DrawImage(SuppliesImage, UImage.ImageRects[3], $A0, $8B);
    UUI.PascalText(StoreX + $0A, $3B, AmmoPromptText);
    UUI.ReadChoice(1, 2, DigitChoices, Answer);
    if QuitRequested <> 0 then Exit;
    Costs[4] := UUI.ParseChoice(Answer) * 2;
    Ammunition := UUI.ParseChoice(Answer) * 20;
  end;

  { 0x0d080:0x16ad -- buy spare wagon parts. }
  procedure BuySpareParts;
  var
    SavedEndX: Word;            { bp-2 }
    SavedX: Word;               { bp-4 }
    SavedEndY: Word;            { bp-6 }
    SavedY: Word;               { bp-8 }
    SpareCount: Integer;        { bp-0xa }

    { 0x0d080:0x14be -- prompt for one kind of spare part. }
    procedure BuyWagonPart(PartName: TName18);
    begin
      repeat
        UUI.PascalText(SavedX, SavedY,
          SparePartPrompt + PartName + QuestionMark);
        UUI.ReadChoice(1, 1, DigitChoices, Answer);
        if QuitRequested <> 0 then Exit;
        SpareCount := UUI.ParseChoice(Answer);
        if SpareCount > 3 then
        begin
          UUI.ClearRegion(SavedX, SavedY, $13F, SavedY + $11);
          UUI.PascalText(SavedX, SavedY,
            SparePartLimitText + PartName + PeriodText);
          UUI.WaitSpace;
          if QuitRequested <> 0 then Exit;
          ShowBill;
        end;
        UUI.ClearRegion(SavedX, SavedY, $13F, SavedY + $11);
      until SpareCount <= 3;
    end;

  begin
    UImage.DrawImage(SuppliesImage, UImage.ImageRects[4], $A0, $86);
    UUI.PascalText(StoreX + $0A, $28, SparePartsIntroText);
    UUI.PascalText(CursorX, CursorY, WagonWheelLabel);
    SavedEndX := EndCursorX;
    SavedEndY := EndCursorY;
    UUI.PascalText(CursorX, CursorY, WagonAxleLabel);
    SavedX := CursorX;
    SavedY := CursorY;
    UUI.PascalText(SavedEndX, SavedEndY, SparePartsPrices);
    BuyWagonPart(WheelsText);
    if QuitRequested <> 0 then Exit;
    WheelParts := Lo(SpareCount);
    BuyWagonPart(AxlesText);
    if QuitRequested <> 0 then Exit;
    AxleParts := Lo(SpareCount);
    BuyWagonPart(TonguesText);
    if QuitRequested <> 0 then Exit;
    TongueParts := Lo(SpareCount);
    Costs[5] := (WheelParts + AxleParts + TongueParts) * 10;
  end;

  { 0x0d080:0x1938 -- main store layout, item loop and checkout. }
  procedure OpenStore;
  var
    SpaceFlag: Boolean;         { bp-1 }
    I: Word;                    { bp-4 }
    SavedY: Word;               { bp-6 }
    FillColour: Word;           { bp-8 }
  begin
    repeat
      SpaceFlag := False;
      UUI.ClearRegion(StoreX, 0, $13F, $C7);
      if GraphicsColourFlag <> 0 then
        FillColour := $28
      else
        FillColour := 2;
      SetFillStyle(1, FillColour);
      Bar(StoreX, 0, $13F, 2);
      Bar(StoreX, $2B, $13F, $2D);
      Bar(StoreX, $62, $13F, $64);
      UUI.PascalText(StoreX + $18, 6, StoreTitleText);
      UUI.PascalText(StoreX + $64, CursorY, UUI.GetDateString + BackslashOnly);
      SavedY := CursorY;
      UUI.PascalText(StoreX + $0A, SavedY, StoreMenuText);
      TotalBill := 0.0;
      CursorY := SavedY;
      for I := 1 to 5 do
      begin
        UUI.PascalText(StoreX + $96, CursorY, UUI.FormatMoney(Costs[I], True));
        TotalBill := TotalBill + Costs[I];
      end;
      SavedY := CursorY + 9;
      UUI.PascalText(CursorX, SavedY,
        UUI.FormatMoney(TotalBill, True) + TotalsSeparator +
        UUI.FormatMoney(Money, True));
      UUI.PascalText(StoreX + $0A, SavedY, TotalsLabelsText);
      UUI.PascalText(StoreX + $12, CursorY + 1,
        WhichItemText + ItemPrompt + LeaveStoreText);
      if ItemPrompt[1] = 'b' then
        EndCursorX := $C5
      else
        EndCursorX := $DD;
      EndCursorY := $A0;
      InputChar := $20;
      UUI.ReadChoice(1, 1, StoreChoices, Answer);
      InputChar := $13;
      if QuitRequested <> 0 then Exit;
      SpaceFlag := (KeyState and 4) > 0;
      if SpaceFlag then
      begin
        if Costs[1] = 0.0 then
        begin
          UUI.ClearRegion(StoreX, $82, $13F, $C7);
          UUI.PascalText(StoreX + $0A, $82, NeedOxenWarning);
          UUI.WaitSpace;
          if QuitRequested <> 0 then Exit;
        end;
        if TotalBill > Money then
        begin
          ItemPrompt := 'change?';
          UUI.ClearRegion(StoreX, $82, $13F, $C7);
          UUI.PascalText(StoreX + $0A, $82,
            TooExpensiveText + UUI.FormatMoney(TotalBill, False) +
            TooExpensiveMidText + TooExpensiveHaveText +
            UUI.FormatMoney(Money, False) + TooExpensiveEndText);
          UUI.WaitSpace;
          if QuitRequested <> 0 then Exit;
        end;
      end;
      if not SpaceFlag then
      begin
        UUI.ClearRegion(StoreX, $19, $13F, $C7);
        Bar(StoreX, $19, $13F, $1B);
        ShowBill;
        MenuChoice := UUI.ParseChoice(Answer);
        case MenuChoice of
          1: BuyOxen;
          2: BuyFood;
          3: BuyClothing;
          4: BuyAmmunition;
          5: BuySpareParts;
        end;
        if QuitRequested <> 0 then Exit;
      end;
    until SpaceFlag and (Costs[1] > 0.0) and (TotalBill <= Money);
    Money := Money - TotalBill;
  end;

begin
  UImage.LoadImage(SuppliesImageFile, SuppliesImage);
  StoreIntro;
  if QuitRequested <> 0 then Exit;
  ItemPrompt := 'buy?';
  for I := 1 to 5 do
    Costs[I] := 0.0;
  OxenCount := 0.0;
  FoodPounds := 0;
  ClothingCount := 0;
  Ammunition := 0;
  WheelParts := 0;
  TongueParts := 0;
  AxleParts := 0;
  TotalBill := 0.0;
  OpenStore;
  UImage.FreeImage(SuppliesImage);
  if QuitRequested <> 0 then Exit;
  UUI.ClearRegion(StoreX, 0, $13F, $C7);
  UUI.PascalText(StoreX + $0A, $40, ReadyText);
  UUI.WaitSpace;
end;

  begin
  ClearDevice;
  ChooseOccupation;
  if QuitRequested <> 0 then Exit;
  InputFamilyNames;
  if QuitRequested <> 0 then Exit;
  ChooseMonth;
  if QuitRequested <> 0 then Exit;
  StoreSession;
  if QuitRequested <> 0 then Exit;

  Byte15E8 := 0;
  Byte15E9 := 0;
  Real15D8 := 0.0;
  CurrentLandmark := 0;
  Byte1610 := 1;
  if StartingMonth < 4 then
    RiverSeasonBase := Random * 12.0
  else
    RiverSeasonBase := 0.0;
  RiverVariation := (7 - StartingMonth) + Random;
  for I := 0 to $11 do
    Byte15F8[I] := 0;
  for I := 0 to 4 do
    Byte15DE[I] := 0;
  for I := 0 to 4 do
    Byte15E3[I] := 0;
  Byte160A := 0;
  Word160B := 0;
  TravelProgressFlag := 0;
  Real1611 := 0.0;
end;

{ 0x0d080:0x20ee -- continue a saved game or start a new game.
  v2.1 enumerates the "*.gam" files instead of scanning GAMES.REC: the first
  match is offered directly, and the saved-game picker is only shown when a
  second file exists.  The chosen file is read into the shared state area and
  the game name (minus its extension) is kept for later saves. }
procedure LoadOrCreateGame;
var
  SR: UMem.TSearchRec;                { bp-0x2C }
  GameName: TStr12;             { bp-0x3A }
  SaveFile: file of TSaveState; { bp-0xBA }
  NewGame: Boolean;             { bp-0xBB }
  Errors: Integer;              { bp-0xBE }
begin
  NewGame := True;
  Errors := 0;
  UMem.FindFirst(SavedGamePattern, $3F, SR);
  if UMem.DosError = 0 then
  begin
    GameName := SR.Name;
    UUI.PascalText($10, $5F, ContinueSavedPrompt);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then Exit;
    if Answer = YesChoice then
    begin
      UMem.FindNext(SR);
      if UMem.DosError = 0 then
      begin
        UUI.SelectSavedGame(EmptyPrefix, GameName);
        if QuitRequested <> 0 then Exit;
      end;
      {$I-}
      Assign(SaveFile, GameName);
      Errors := Errors + IOResult;
      Reset(SaveFile);
      Errors := Errors + IOResult;
      Read(SaveFile, SaveState);
      Errors := Errors + IOResult;
      Close(SaveFile);
      Errors := Errors + IOResult;
      {$I+}
      if Errors > 0 then
      begin
        ClearDevice;
        UUI.PascalText($10, $5F, ReadErrorText);
        UUI.WaitSpace;
        if QuitRequested <> 0 then Exit;
      end
      else
      begin
        NewGame := False;
        SaveName := GameName;
        Delete(SaveName, Pos(PeriodText, SaveName), 12);
      end;
    end;
  end;
  if NewGame then
  begin
    SaveName := '';
    NewGameSetup;
  end;
end;

begin
  Randomize;
  WaitAbortFlag := 0;
  Flag1587 := 0;
  UUI.HideCursor;
  SetupStarted := 1;
  FileMode := 0;
  LoadOrCreateGame;
  if QuitRequested <> 0 then Exit;
  Thresholds[1] := 0.007;
  Thresholds[2] := 0.0;
  Thresholds[7] := 0.06;
  Thresholds[9] := 0.02;
  Thresholds[12] := 0.01;
  Thresholds[13] := 0.02;
end;

end.
