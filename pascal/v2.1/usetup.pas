{$I ver.inc}
unit USetup;

{ Reconstructed from image module 0x0d080 (0x0d080..0x0f33f).
  New game setup: occupation/family/month selection, Matt's General Store,
  and the Travel-the-trail entry point including saved-game continuation. }

interface
procedure StartNewTravel;

implementation

uses Graph, UPCX, UMem, UInit, UUI, UImage;

{$I usetdat.inc}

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
  ErrorCode: Word;                   { bp-2 }
  Dummy: Word;
begin
  UUI.InitScreen(LocGlobalsVar.SecondMargin, LocGlobalsVar.HeaderTop);
  repeat
    UUI.PascalText(LocGlobalsVar.ScreenMargin, BaseY + $12, OccupationMenuText);
    UUI.PascalText(EndCursorX, EndCursorY, FindOutDifferencesText);
    UUI.PascalText(LocGlobalsVar.ScreenMargin, CursorY, LocGlobalsVar.Prompt);
    UUI.ReadChoice(1, 1, OccupationsChoices, Answer);
    UUI.HideCursor;
    if QuitRequested <> 0 then Exit;
    Val(Answer, MenuChoice, ErrorCode);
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
      UUI.PascalText(LocGlobalsVar.ScreenMargin, $22, BankerDescription);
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
      FamilyNames[NameIndex] := Answer;
  end;

begin
  UImage.LoadAndShowImage(FamilyImageFile, 0, 0);
  for I := 0 to 9 do
    Used[I] := 0;
  ValidName := 1;
  repeat
    UUI.PascalText(LocGlobalsVar.ScreenMargin - 2, $77, WagonLeaderPrompt);
    UUI.ClearRegion(EndCursorX, EndCursorY, EndCursorX + $50, EndCursorY + 8);
    UUI.ReadChoice(1, 10, NameChars, Answer);
    for K := 1 to Length(Answer) do
      if Answer[K] <> ' ' then
        ValidName := 0;
  until ValidName = 0;
  if QuitRequested <> 0 then Exit;
  FamilyNames[0] := Answer;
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
      FamilyNames[J] := SuggestedNames[R];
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
    UUI.InitScreen(LocGlobalsVar.SecondMargin, $B5);
    UUI.PascalText(LocGlobalsVar.ScreenMargin, $22, MonthIntroText);
    UUI.PascalText(CursorX, CursorY, MonthMenuText + LocGlobalsVar.Prompt);
    UUI.ReadChoice(1, 1, MonthChoices, Answer);
    if QuitRequested <> 0 then Exit;
    MenuChoice := UUI.ParseChoice(Answer);
    ClearDevice;
    if MenuChoice < 6 then
      StartingMonth := MenuChoice + 2
    else
    begin
      UUI.InitScreen(LocGlobalsVar.SecondMargin, LocGlobalsVar.HeaderTop);
      UUI.PascalText(LocGlobalsVar.ScreenMargin, $25, PublicMeetingText);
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
    UUI.InitScreen($14, LocGlobalsVar.HeaderTop);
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
    UImage.DrawImage(SuppliesImage, ImageRects[0], 0, $34);
    UUI.PascalText(LocGlobalsVar.ScreenMargin, $14, MattGreetingText);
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
    UImage.DrawImage(SuppliesImage, ImageRects[1], $A3, $83);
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
      UImage.DrawImage(SuppliesImage, ImageRects[5], $A0, $94);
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
    UImage.DrawImage(SuppliesImage, ImageRects[2], $A0, $91);
    UUI.PascalText(StoreX + $0A, $29, ClothingPromptText);
    UUI.ReadChoice(1, 2, DigitChoices, Answer);
    if QuitRequested <> 0 then Exit;
    ClothingCount := Lo(UUI.ParseChoice(Answer));
    Costs[3] := ClothingCount * 10;
  end;

  { 0x0d080:0x13e7 -- buy ammunition. }
  procedure BuyAmmunition;
  begin
    UImage.DrawImage(SuppliesImage, ImageRects[3], $A0, $8B);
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
    UImage.DrawImage(SuppliesImage, ImageRects[4], $A0, $86);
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
