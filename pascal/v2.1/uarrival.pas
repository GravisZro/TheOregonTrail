{$I ver.inc}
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

uses Crt, Graph, UMem, UInit, UUI, UImage;

{$I uarrdat.inc}

procedure ArrivalInOregon;
var
  ScoreLines: string;
  TmpStr: string;
  InsertIndex: Integer;
  SaveY: Integer;
  I, J: Integer;
  TotalScore: Integer;
  ScoreValues: array[0..7] of Integer;
  Pad8: array[0..7] of Byte;
  Strs: TStr6Pack;
  Rank: Integer;
  SavedScore: TScoreRecord;

  procedure ComputeScore;
  var
    K: Word;
  begin
    ScoreLines := '';
    TotalScore := 0;
    for K := 0 to 7 do
    begin
      Str(ScoreValues[K]:5, TmpStr);
      ScoreLines := ScoreLines + TmpStr + S_Backslash;
      TotalScore := TotalScore + ScoreValues[K];
    end;
    UUI.ClearRegion(260, 30, UUI.ScreenWidth - 1, SaveY + 8);
    UUI.PascalText(260, 36, ScoreLines);
    Str(TotalScore:5, TmpStr);
    UUI.PascalText(206, SaveY, S_Total);
    UUI.PascalText(260, SaveY, TmpStr);
  end;

begin
  UUI.DrawResultPanel(36, 65, 284, 115);
  UUI.PascalText(CursorX, CursorY, S_Congrats);
  UUI.WaitSpace;
  UUI.RestorePalette;
  if QuitRequested <> 0 then
    Exit;
  ClearDevice;
  ScoreLines := S_PointsTitle;
  SaveY := Trunc(UUI.StringWidth(ScoreLines) / 2.0);
  SetFillStyle(1, 15);
  Bar(156 - SaveY, 2, SaveY + 164, 13);
  UUI.SetTextAttr(0, 3);
  UUI.PascalText(160 - SaveY, 4, ScoreLines);
  UUI.SetTextAttr(3, 0);

  Str(UUI.AliveCount:5, Strs.PeopleStr);
  ScoreValues[0] := UUI.AliveCount * (500 - Trunc(Health / 35.0) * 100);
  ScoreValues[1] := 50;
  Str(Trunc(Oxen + 0.5):5, Strs.OxenStr);
  ScoreValues[2] := Trunc(Oxen + 0.5) * 4;
  Str(SpareWheel + SpareAxle + SpareTongue:5, Strs.PartsStr);
  ScoreValues[3] := (SpareWheel + SpareAxle + SpareTongue) * 2;
  Str(ClothingCount:5, Strs.ClothesStr);
  ScoreValues[4] := ClothingCount * 2;
  Str(Bullets:5, Strs.BulletsStr);
  ScoreValues[5] := Trunc(Bullets / 50.0);
  Str(Food:5, Strs.FoodStr);
  ScoreValues[6] := Trunc(Food / 25.0);
  ScoreValues[7] := Trunc(Money / 5.0);

  if UUI.AliveCount > 1 then
    TmpStr := S_People
  else
    TmpStr := S_Person;
  ScoreLines := Strs.PeopleStr + TmpStr + S_In + UUI.HealthName + S_HealthWagon;

  if Oxen > 1.0 then
    TmpStr := S_Oxen
  else
    TmpStr := S_Ox;
  ScoreLines := ScoreLines + Strs.OxenStr + TmpStr + S_Backslash;

  TmpStr := S_SparePart;
  if ScoreValues[3] <> 2 then
    TmpStr := TmpStr + S_S;
  ScoreLines := ScoreLines + Strs.PartsStr + TmpStr + S_Backslash;

  if ScoreValues[4] <> 2 then
    TmpStr := S_Sets
  else
    TmpStr := S_Set;
  ScoreLines := ScoreLines + Strs.ClothesStr + TmpStr + S_OfClothing;

  TmpStr := S_Bullet;
  if Strs.BulletsStr <> S_FiveSpaces then
    TmpStr := TmpStr + S_S;
  ScoreLines := ScoreLines + Strs.BulletsStr + TmpStr + S_Backslash;

  TmpStr := S_Pound;
  if Strs.FoodStr <> S_FiveSpaces then
    TmpStr := TmpStr + S_S;
  ScoreLines := ScoreLines + Strs.FoodStr + TmpStr + S_OfFood;

  ScoreLines := ScoreLines + S_SixSpaces + UUI.FormatMoney(Money, False) + S_Cash;

  UUI.PascalText(0, 36, ScoreLines);
  SaveY := CursorY;
  ComputeScore;

  if Occupation > 1 then
  begin
    case Occupation of
      2:
        begin
          ScoreLines := S_Carpenter;
          TmpStr := S_Doubled;
        end;
      3:
        begin
          ScoreLines := S_Farmer;
          TmpStr := S_Tripled;
        end;
    end;
    UUI.PascalText(30, SaveY + 27,
      UUI.WrapText(260, S_ForGoingAs + ScoreLines + S_Your + S_PointsAre + TmpStr + S_Period));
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
  UUI.ReadHighScores;
  for I := 1 to 10 do
    if Rank = 0 then
      if HighScores[I].Score < TotalScore then
      begin
        for J := 10 downto I + 1 do
          HighScores[J] := HighScores[J - 1];
        HighScores[I] := ArrivalPad;
        Rank := I;
      end;

  ClearDevice;
  UUI.CenteredText(S_TopTen, UUI.ScreenCenterX, 10);
  UUI.DrawTopTenTable('', HighScores, Rank);
  if Rank > 0 then
  begin
    UUI.PascalText(24, 160, S_TypeName);
    repeat
      PrevCursorX := 8;
      PrevCursorY := Rank * 8 + 48;
      UUI.ReadChoice(1, 15, S_NameChars, Answer);
      if QuitRequested <> 0 then
        Exit;
      HighScores[Rank].Name := Answer;
      HighScores[Rank].Score := TotalScore;
      UUI.ClearRegion(0, 20, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
      UUI.DrawTopTenTable('', HighScores, Rank);
      GotoXY(4, 21);
      UUI.PascalText(32, 168, S_MakeChanges);
      UUI.ReadLine(Answer);
      if QuitRequested <> 0 then
        Exit;
      if Answer = S_Y then
      begin
        HighScores[Rank].Name := '';
        HighScores[Rank].Score := $7FFF;
        UUI.ClearRegion(0, 20, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
        UUI.DrawTopTenTable('', HighScores, Rank);
      end;
    until Answer = S_N;
    SavedScore := HighScores[Rank];
    Rank := 0;
    UUI.ReadHighScores;
    for I := 1 to 10 do
      if Rank = 0 then
        if HighScores[I].Score < TotalScore then
        begin
          for J := 10 downto I + 1 do
            HighScores[J] := HighScores[J - 1];
          HighScores[I] := SavedScore;
          Rank := I;
        end;
    if Rank > 0 then
      UUI.WriteHighScores;
  end
  else
  begin
    UUI.SetTextMode(1);
    Str(TotalScore, TmpStr);
    UUI.PascalText(24, 160,
      UUI.WrapText(270, S_Accumulated + TmpStr + S_PointsTwo + S_NotEnough));
    UUI.WaitSpace;
  end;
  UUI.SetTextMode(1);
end;

procedure HandleDeath;
var
  Tomb: TTombstone;

  procedure PressSpaceBar;
  var
    Bitmap: Pointer;
    Size: Word;
  begin
    Size := ImageSize(1, 190, 318, UUI.ScreenHeight - 1);
    GetMem(Bitmap, Size);
    GetImage(1, 190, 318, UUI.ScreenHeight - 1, Bitmap^);
    ClearRegion(1, 190, 318, 198);
    GotoXY(1, 25);
    UUI.PascalTextXY(55, 192, S_PressSpace);
    UUI.PlayMusicAndWait(KeyWaitText, S_CrSpace, KeyResult);
    if KeyResult = #0 then
      UUI.WaitSpace;
    PutImage(1, 190, Bitmap^, 0);
    FreeMem(Bitmap, Size);
  end;

begin
  Tomb.F0 := Lo(CurrentLandmark);
  Tomb.F1 := DeathPlaceByte;
  Tomb.F2 := DeathDateByte;
  Tomb.Name := LeaderName;
  Tomb.Epitaph := '';
  ClearDevice;
  UUI.DrawTombstone(Tomb);
  PressSpaceBar;
  if QuitRequested <> 0 then
    Exit;
  UUI.ClearRegion(0, 170, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
  UUI.PascalText(0, 175, S_EpitaphQ);
  GotoXY(13, 24);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = S_Y then
  begin
    repeat
      UUI.ClearRegion(0, 170, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
      UUI.PascalText(0, 173, S_TombstoneQ);
      GotoXY(1, 25);
      UUI.ReadChoice(0, 39, S_TombChars, Answer);
      if QuitRequested <> 0 then
        Exit;
      Tomb.Epitaph := Answer;
      if Answer = '' then
        Answer := S_N
      else
      begin
        UUI.DrawTombstone(Tomb);
        UUI.ClearRegion(0, 170, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
        UUI.PascalText(0, 175, S_Changes);
        GotoXY(10, 24);
        UUI.ReadLine(Answer);
        if QuitRequested <> 0 then
          Exit;
      end;
    until Answer = S_N;
  end;
  UUI.ReadWriteTombstone(Tomb, True);
  UUI.ClearRegion(0, 172, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
  UUI.CenteredText(S_AllPeople, UUI.ScreenCenterX, 172);
  UUI.CenteredText(S_PartyDied, UUI.ScreenCenterX, 181);
  PressSpaceBar;
end;

procedure TradeWithEmigrant;
var
  Supplies: TResourceRecord;
  Pad10: string[7];
  SexStr: string[6];
  RType, GType: Integer;
  Factor: Integer;
  HaveCount: Integer;
  Want, Give: Integer;
  Pad2: Integer;
  PriceR, PriceG: Real;
  Ratio: Real;
  AcceptFlag: Boolean;
  Pad1: Byte;
  MessageText: string[255];
  SpecialFlag: Boolean;
  Pad1b: Byte;
  ImageData: Pointer;
begin
  UUI.LoadResourceRecord(Supplies);
  ClearDevice;
  UImage.LoadImage(S_SuppliesPcc, ImageData);
  UImage.DrawImage(ImageData, TradeRect1, 10, 38);
  UImage.DrawImage(ImageData, TradeRect2, 24, 86);
  UImage.DrawImage(ImageData, TradeRect3, 100, 96);
  UImage.DrawImage(ImageData, TradeRect4, 200, 94);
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
  if Ratio < 1.0 then
  begin
    Want := Trunc(1.0 / Ratio);
    Give := 1;
  end
  else
  begin
    Want := 1;
    Give := Trunc(Ratio);
  end;
  if ((RType = 6) and (GType = 2)) or ((RType = 2) and (GType = 6)) then
  begin
    Want := Want * $32;
    Give := Give * $32;
  end;

  AcceptFlag :=
    ((GType > 2) and (GType < 6) and (Give + Supplies[GType] > 3.0)) or
    ((GType = 6) and (Give + Supplies[6] > 2000.0)) or
    ((GType = 0) and (Give + Supplies[0] > 20.0));
  if AcceptFlag or (Random > 0.95) then
  begin
    UUI.CenteredText(S_NoWant, UUI.ScreenCenterX, 160);
    UUI.CenteredText(S_TradeToday, UUI.ScreenCenterX, 169);
    UUI.WaitSpace;
    Exit;
  end;

  MessageText := S_Meet + UUI.ResourceLossLine(RType, Want) + S_DotTwo;
  if HaveCount < Want then
  begin
    MessageText := MessageText + S_DontHave;
    UUI.PascalText(14, 155, UUI.WrapText(276, MessageText));
    UUI.WaitSpace;
    Exit;
  end;

  if Random > 0.67 then
    SexStr := S_She
  else
    SexStr := S_He;
  MessageText := MessageText + SexStr + S_WillTrade + UUI.ResourceLossLine(GType, Give) + S_Dot;
  UUI.PascalText(14, 155, UUI.WrapText(274, MessageText));
  UUI.PascalText(14, 192, S_Willing);
  GotoXY(28, 25);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer <> S_Y then
    Exit;

  SpecialFlag :=
    ((Pos(S_Wh, EventItem) > 0) and (GType = 3)) or
    ((Pos(S_Ax, EventItem) > 0) and (GType = 4)) or
    ((Pos(S_To, EventItem) > 0) and (GType = 5));

  Supplies[GType] := Give + Supplies[GType] - Ord(SpecialFlag);
  Supplies[RType] := HaveCount - Want;
  UUI.StoreResourceRecord(Supplies);
  if EventFlag <> 0 then
    if ((Pos(S_OxItem, EventItem) > 0) and (GType = 0)) or SpecialFlag then
    begin
      EventFlag := 0;
      EventItem := '';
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
  DialogBuf: TDialogRec;
  DlgFile: file of TDialogRec;
  DialogIndex: Integer;
  WrapWidth: Integer;
  IOResultCode: Word;
begin
  if QuitRequested <> 0 then
    Exit;
  Assign(DlgFile, S_DialogsRec);
  DiskRetry := 0;
  {$I-}
  repeat
    Reset(DlgFile);
    IOResultCode := UUI.HandleDiskError;
  until (IOResultCode = UUI.DiskErrorRetry) or (IOResultCode = UUI.DiskErrorFatal);
  {$I+}
  if IOResultCode = UUI.DiskErrorFatal then
    Exit;

  DialogIndex := CurrentLandmark * 3 + TalkCounter;
  TalkCounter := (TalkCounter + 1) mod 3;
  Seek(DlgFile, DialogIndex);
  Read(DlgFile, DialogBuf);
  Close(DlgFile);

  ClearDevice;
  InitScreen(PositionedText.SecondMargin, PositionedText.HeaderTop);
  WrapWidth := UUI.ScreenWidth - 2 * PositionedText.ScreenMargin;
  UUI.PascalText(PositionedText.ScreenMargin, 45,
    UUI.WrapText(WrapWidth, DialogBuf.Speaker + S_TellsYou) + S_Backslash);
  UUI.PascalText(CursorX, CursorY,
    UUI.WrapText(WrapWidth, S_Quote + DialogBuf.Message + S_Quote));
  UUI.WaitSpace;
end;

procedure FortStore;
var
  Supplies: TResourceRecord;
  Prices: array[0..6] of Real;
  LoopI: Integer;
  SavedX, SavedY: Integer;
  SuffixStr: string[6];
  PriceMult: Real;
  ItemIndex: Integer;
  Amount: Integer;
  Pad2: Integer;

  function ValidatePurchase: Boolean;
  begin
    ValidatePurchase := False;
    if Amount * Prices[ItemIndex] > Money then
    begin
      UUI.ClearRegion(0, SavedY, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
      UUI.PascalText(0, SavedY, S_CannotAfford + SuffixStr + S_Period);
      UUI.WaitSpace;
      Exit;
    end;
    if ItemIndex = 0 then
      if Supplies[0] + Amount > 20.0 then
      begin
        UUI.ClearRegion(0, SavedY, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
        UUI.PascalText(0, SavedY, S_MaxOxen);
        UUI.WaitSpace;
        Exit;
      end;
    if ItemIndex = 6 then
      if Supplies[6] + Amount > 2000.0 then
      begin
        UUI.ClearRegion(0, SavedY, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
        UUI.PascalText(0, SavedY, UUI.WrapText(270, S_MaxFood));
        UUI.WaitSpace;
        Exit;
      end;
    if (ItemIndex > 2) and (ItemIndex < 6) then
      if Supplies[ItemIndex] + Amount > 3.0 then
      begin
        UUI.ClearRegion(0, SavedY, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
        Answer := UUI.ResourceLossLine(ItemIndex, 3);
        Delete(Answer, 1, 2);
        UUI.PascalText(0, SavedY,
          UUI.WrapText(270, S_MaxParts + Answer + S_Period));
        UUI.WaitSpace;
        Exit;
      end;
    ValidatePurchase := True;
  end;

begin
  UUI.LoadResourceRecord(Supplies);
  case CurrentLandmark of
    0..2: PriceMult := 1.0;
    3..4: PriceMult := 1.25;
    5..7: PriceMult := 1.5;
    8..10: PriceMult := 1.75;
    11..12: PriceMult := 2.0;
    13: PriceMult := 2.25;
    14..17: PriceMult := 2.5;
  end;

  ClearDevice;
  SetFillStyle(1, 3);
  Bar(86, 0, 234, 23);
  FortFlag := 0;
  UUI.SetTextAttr(0, 3);
  UUI.CenteredText(UUI.GetLocationName(Lo(CurrentLandmark)), UUI.ScreenCenterX, 3);
  UUI.CenteredText(UUI.GetDateString, UUI.ScreenCenterX, 12);
  UUI.SetTextAttr(3, 0);
  FortFlag := 3;
  UUI.PascalText(0, 38, S_YouMayBuy);
  UUI.PascalText(CursorX + 20, CursorY, S_OxenLine);
  SavedX := PrevCursorX;
  SavedY := PrevCursorY;
  UUI.PascalText(CursorX, CursorY, S_Menu2);
  CursorX := SavedX;
  CursorY := SavedY;

  for LoopI := 0 to 6 do
  begin
    Prices[LoopI] := BasePrices[LoopI] * PriceMult;
    Str(Prices[LoopI]:5:2, SuffixStr);
    UUI.PascalText(CursorX, CursorY, SuffixStr + S_Per + ItemNames[LoopI]);
  end;

  while True do
  begin
    UUI.ClearRegion(0, 133, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    UUI.PascalText(0, 135, S_YouHave + UUI.FormatMoney(Money, False) + S_ToSpend);
    GotoXY(15, 19);
    UUI.ReadChoice(1, 1, S_Choices18, Answer);
    if QuitRequested <> 0 then
      Exit;
    if Answer = S_Choice8 then
    begin
      UUI.StoreResourceRecord(Supplies);
      Exit;
    end;
    ItemIndex := UUI.ParseChoice(Answer) - 1;
    Amount := 1;
    SuffixStr := '';
    SavedX := CursorX;
    SavedY := CursorY + 7;
    if ValidatePurchase then
    begin
      UUI.PascalText(0, SavedY,
        S_HowMany + ItemNames[ItemIndex] + ItemSuffix[ItemIndex] + S_QSpace);
      GotoXY((PrevCursorX + 4) div 8 + 1, 21);
      if ItemIndex = 6 then
        Amount := 4
      else
        Amount := 3;
      UUI.ReadChoice(1, Amount, S_Digits, Answer);
      if QuitRequested <> 0 then
        Exit;
      Amount := UUI.ParseChoice(Answer);
      SuffixStr := S_Many;
      SavedX := 0;
      if ValidatePurchase then
      begin
        if ItemIndex = 2 then
          Supplies[2] := Supplies[2] + Amount * 20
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
begin
  repeat
    ClearDevice;
    UUI.InitScreen(PositionedText.SecondMargin, PositionedText.HeaderTop);
    UUI.CenteredText(S_ChangePace, UUI.ScreenCenterX, 27);
    UUI.CenteredText(S_Currently + UUI.PaceName + S_QuoteClose, UUI.ScreenCenterX, 36);
    UUI.PascalText(PositionedText.ScreenMargin, 55, S_PaceMenu);
    UUI.PascalText(PrevCursorX, PrevCursorY, S_PaceFind);
    UUI.PascalText(PositionedText.ScreenMargin, CursorY, PositionedText.Prompt);
    GotoXY(26, 18);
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
          Line(10, 18, 56, 18);
          UUI.PascalText(10, 10, UUI.WrapText(300, S_Steady));
          Line(10, CursorY + 8, 80, CursorY + 8);
          UUI.PascalText(10, CursorY, UUI.WrapText(300, S_Strenuous));
          Line(10, CursorY + 8, 68, CursorY + 8);
          UUI.PascalText(10, CursorY, UUI.WrapText(300, S_Grueling));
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
  SavedX: Word;
begin
  ClearDevice;
  UUI.InitScreen(PositionedText.SecondMargin, 182);
  UUI.CenteredText(S_ChangeRations, UUI.ScreenCenterX, 24);
  UUI.CenteredText(S_Currently + UUI.RationName + S_QuoteClose, UUI.ScreenCenterX, 33);
  UUI.PascalText(PositionedText.ScreenMargin, 51, S_RationMenu);
  SavedX := PrevCursorX;
  UUI.PascalText(SavedX, PrevCursorY, S_Filling);
  UUI.PascalText(PositionedText.ScreenMargin, CursorY, S_TwoDot);
  UUI.PascalText(SavedX, PrevCursorY, S_Meager);
  UUI.PascalText(PositionedText.ScreenMargin, CursorY, S_ThreeDot);
  UUI.PascalText(SavedX, PrevCursorY, S_BareBones);
  UUI.PascalText(PositionedText.ScreenMargin, CursorY, PositionedText.Prompt);
  GotoXY(26, 22);
  UUI.ReadChoice(0, 1, S_Choices13, Answer);
  ClearDevice;
  if (QuitRequested <> 0) or (Answer = '') then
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
begin
  UUI.DrawResultPanel(55, 64, 264, 93);
  UUI.PascalText(CursorX, CursorY, S_RestQ);
  GotoXY(23, 11);
  UUI.ReadChoice(1, 1, S_Digits, Answer);
  Days := UUI.ParseChoice(Answer);
  I := 0;
  while (I < Days) and (AbortFlag = 0) do
  begin
    Delay($2BC);
    UUI.AddDay(0);
    UUI.ClearRegion(0, 9, UUI.ScreenWidth - 1, 19);
    UUI.CenteredText(UUI.GetDateString, UUI.ScreenCenterX, 9);
    I := I + 1;
  end;
  UUI.RestorePalette;
end;

procedure HandleDalles;
const
  MAX_RECT = 18;
type
  TImagePtr = Pointer;
var
  Ch: Char;
  Obstacles: array[0..8] of TObstacle;
  RightBase, MidB, MidA, LeftBase: Integer;
  Speed, Direction: Integer;
  Pad130: array[0..129] of Byte;
  FrameCounter, Timer: Integer;
  OutF8, OutFA: Integer;
  FlagFB, FlagFC, FlagFD, FlagFE: Byte;
  FloatImage: Pointer;
  SizeSaved: LongInt;
  Size1, Size2, Size3: LongInt;
  SavedImage: Pointer;
  Frame1, Frame2, Frame3, Frame4: Pointer;
  FillColor, LineColor: Word;

  function RectIntersect(var R1, R2: TObstacle): Boolean;
  var
    Hit: Boolean;
  begin
    Hit := (R1.A > R2.C) or (R1.D > R2.B) or
           (R2.A > R1.C) or (R2.D > R1.B);
    RectIntersect := not Hit;
  end;

  procedure DrawScene;
  var
    Count, I, X, Y: Integer;
    P: ^TObstacle;
  begin
    with Obstacles[0] do
    begin
      for I := 0 to 9 do
      begin
        X := Obstacles[0].A + WaveX[I] - 2;
        Y := Obstacles[0].B - 26 + WaveY[I] - AnimRects[I].D;
        UImage.DrawImage(FloatImage, AnimRects[I], X, Y);
      end;
      if Y < 50 then
      begin
        SetColor(LineColor);
        for I := 53 - Y downto 0 do
          Line(A - 4, LeftBase - Trunc((A - 4) * 0.5) - I,
               C, LeftBase - Trunc(C * 0.5) - I - 1);
        if Y < 38 then
        begin
          Count := Round((38 - Y) * 0.5);
          if GraphicsColorFlag <> 0 then
            Y := Y + 1;
          for I := Count downto 1 do
            UImage.DrawImage(FloatImage, AnimRectsTail[Count], X, Y);
        end;
      end;
      if B + 9 > 132 then
      begin
        SetColor(LineColor);
        for I := B + 9 - 132 downto 0 do
          Line(A - 12, I + (UUI.ScreenHeight - 1) - Trunc((A - 12 - RightBase) * 0.5),
               C + 8, I + (UUI.ScreenHeight - 1) - Trunc((C + 8 - RightBase) * 0.5));
        Line(A - 10, I + (UUI.ScreenHeight - 1) - Trunc((A - 12 - RightBase) * 0.5),
             C + 6, I + (UUI.ScreenHeight - 1) - Trunc((C + 8 - RightBase) * 0.5));
      end;
    end;
  end;

  procedure MoveRaft(Delta: Integer);
  begin
    if Abs(Delta) > 1 then
      Delta := Trunc(Delta / 2.0);
    with Obstacles[0] do
    begin
      B := B + Delta;
      D := D + Delta;
      A := A + Delta * 2;
      C := C + Delta * 2;
    end;
    if Delta <> 0 then
      DrawScene
    else
      Delay(6);
  end;

  procedure BuildDamage(SlotIndex: Integer);
  var
    Pad2: Integer;
    LineCount: Integer;
    MessageText: string[255];
    LossText: string[255];
  begin
    if SlotIndex <> 8 then
      UUI.LossAnimation;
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
      MessageText := MessageText + S_Destroyed;
      LossText := S_Backslash;
      AbortFlag := 1;
    end
    else if Length(LossText) > 0 then
      MessageText := MessageText + S_YouLost;

    MessageText := UUI.WrapText(240, MessageText);
    LineCount := UUI.CountLines(MessageText + LossText);
    if LineCount = 0 then
      LineCount := 1;
    UUI.DrawResultPanel(30, 50, 290, LineCount * 9 + 61);
    UUI.PascalText(CursorX, CursorY, MessageText);
    UUI.PascalText(CursorX + 24, PrevCursorY, LossText);
    UUI.WaitSpace;
    UUI.RestorePalette;
    if QuitRequested <> 0 then
      Exit;
    Delay($1F4);
    if AbortFlag <> 0 then
    begin
      UUI.DrawResultPanel(62, 80, 258, 109);
      UUI.PascalText(CursorX, CursorY, S_EveryoneDied);
      UUI.WaitSpace;
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
      Delay($1F4);
    end;
  end;

  procedure UpdateSpecials;

    procedure UpdateSpecial(Index: Integer);
    var
      Image: Pointer;
    begin
      if Index = 8 then
        Image := Frame4
      else
        Image := Frame3;
      with Obstacles[Index] do
      begin
        if C > 317 then
        begin
          Active := 0;
          SetFillStyle(1, LineColor);
          Bar(A, D, UUI.ScreenWidth - 1, B);
        end
        else
        begin
          PutImage(A, B - AnimRects[Kind].D, Image^, 0);
          A := A + 2;
          C := C + 2;
          D := D - 1;
          B := B - 1;
        end;
      end;
    end;

  begin
    with Obstacles[7] do
    begin
      if Active = 0 then
        Delay(6)
      else
      begin
        UpdateSpecial(7);
        if Active = 0 then
        begin
          A := RightBase + 46;
          B := UUI.ScreenHeight - 1;
          C := A + 23;
          D := B - 22;
        end;
      end;
    end;
    if Obstacles[8].Active <> 0 then
      UpdateSpecial(8)
    else
      Delay(6);
  end;

  procedure UpdateObstacles;
  var
    I, J, EmptySlot: Integer;
    Ok: Boolean;
    Image: Pointer;
  procedure CollisionGeometry(Index: Integer; var HitType, HitFlag: Integer);
  var
    RelX, RelY: Integer;
    Cond1, Cond2, Cond3, Cond4: Boolean;
  begin
    HitType := 0;
    HitFlag := 0;
    RelX := Obstacles[Index].A + 19 - Obstacles[0].A;
    RelY := Obstacles[0].B - Obstacles[Index].B + 8;
    if (RelX < 0) or (RelX > 50) or (RelY < 0) or (RelY > 36) then
      Exit;
    HitType := 1;
    Cond1 := RelY + 5 > Trunc((RelX - 19) / 2.0);
    Cond2 := RelY * 2 + RelX > 11;
    Cond3 := RelY - 11 < Trunc(RelX / 2.0);
    Cond4 := RelY - 10 < 16 - Trunc((RelX - 27) / 2.0);
    if not (Cond1 and Cond2 and Cond3 and Cond4) then
      Exit;
    HitType := 2;
    if RelY <= RelX / 2.0 then
      HitFlag := 1;
  end;

  procedure RemoveObstacle(Index: Integer);
  begin
    with Obstacles[Index] do
    begin
      SetFillStyle(1, FillColor);
      if C > UUI.ScreenWidth - 1 then
        C := UUI.ScreenWidth - 1;
      if D < 0 then
        D := 0;
      Bar(A, D, C, B);
      C := 0;
      A := 0;
      D := 0;
      B := 0;
    end;
  end;

  begin
    EmptySlot := 0;
    for I := 2 to 5 do
      if Obstacles[I].C = 0 then
        EmptySlot := I;
    if (Random < 0.04) and (EmptySlot > 0) then
    begin
      with Obstacles[EmptySlot] do
      begin
        repeat
          Ok := True;
          Kind := UUI.RandomInt(2) + 10;
          I := UUI.RandomInt(2);
          case I of
            0:
              begin
                A := 0;
                C := 20;
                B := UUI.RandomInt(180 - LeftBase) + LeftBase + 20;
                D := B - 19;
              end;
            1:
              begin
                A := UUI.RandomInt(RightBase - 20);
                C := A + 20;
                B := UUI.ScreenHeight - 1;
                D := B - 19;
              end;
          end;
          for J := 2 to 5 do
            if J <> EmptySlot then
              if RectIntersect(Obstacles[EmptySlot], Obstacles[J]) then
                Ok := False;
        until Ok;
      end;
    end;
    DrownedCount := 0;
    for I := 2 to 5 do
    begin
      if Obstacles[I].C > 0 then
      begin
        with Obstacles[I] do
        begin
          A := A + 2;
          C := C + 2;
          D := D - 1;
          B := B - 1;
          if (C > UUI.ScreenWidth - 1) or (D < 0) then
            RemoveObstacle(I)
          else
          begin
            CollisionGeometry(I, OutF8, OutFA);
            if Kind = 10 then
              Image := Frame1
            else
              Image := Frame2;
            PutImage(A, B - AnimRects[Kind].D, Image^, 0);
            if OutF8 > 0 then
              if OutFA = 0 then
                DrawScene;
            if OutF8 = 2 then
            begin
              BuildDamage(I);
              if (AbortFlag <> 0) or (QuitRequested <> 0) then
                Exit;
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
    if Save = True then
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
    Ch: Char;
  begin
    SetFillStyle(1, FillColor);
    Bar(0, 0, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    for I := 2 to 5 do
    begin
      Obstacles[I].D := 0;
      Obstacles[I].B := 0;
      Obstacles[I].A := 0;
      Obstacles[I].C := 0;
      Obstacles[I].Kind := 0;
      Obstacles[I].Active := 0;
    end;
    RightBase := 100;
    MidB := 89;
    MidA := 190;
    LeftBase := 95;
    SetFillStyle(1, LineColor);
    SetColor(LineColor);
    FillPoly(3, PatternA);
    FillPoly(3, PatternB);
    while KeyPressed do
      Ch := ReadKey;
    Speed := 0;
    Direction := -1;
    with Obstacles[0] do
    begin
      Kind := 0;
      A := 190;
      B := 115;
      C := A + 35;
      D := B - 26;
    end;
    with Obstacles[8] do
    begin
      Kind := $D;
      A := RightBase + 62;
      B := UUI.ScreenHeight - 1;
      C := A + 33;
      D := B - 31;
      Active := 0;
    end;
    with Obstacles[7] do
    begin
      Kind := $C;
      A := RightBase + 46;
      B := UUI.ScreenHeight - 1;
      C := A + 25;
      D := B - 22;
      Active := 0;
    end;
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
    PadKey: Integer;
    OldSpeed: Integer;
  begin
    OldSpeed := Speed;
    UUI.GetKey(Key);
    if QuitRequested <> 0 then
      Exit;
    case Key of
      #$C8, #$38, #$C7, #$37, #$CB, #$34, #$3C, #$2C:
        begin
          Direction := Direction - 1;
          if Direction < -1 then
            Direction := -1;
          if Direction <> Speed then
            Timer := 0;
        end;
      #$D0, #$32, #$D1, #$33, #$CD, #$36, #$3E, #$2E:
        begin
          Direction := Direction + 1;
          if Direction > 1 then
            Direction := 1;
          if Direction <> Speed then
            Timer := 0;
        end;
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
        FlagFB := Ord(Obstacles[0].B > 130);
        FlagFC := Ord(Obstacles[0].D + 14 < 50);
        if (FlagFC <> 0) or ((FlagFB <> 0) and (FlagFE = 0)) then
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
      if Timer = 6 then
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
      repeat
      until TickCount >= 1;
      TickCount := 0;
      Timer := Timer + 1;
      FrameCounter := FrameCounter + 1;
    end;
  end;

begin
  if GraphicsColorFlag <> 0 then
  begin
    FillColor := $85;
    LineColor := $C7;
  end
  else
  begin
    FillColor := 1;
    LineColor := 0;
  end;
  SizeSaved := ImageSize(38, 49, 282, 82);
  GetMem(SavedImage, SizeSaved);
  GetImage(38, 49, 282, 82, SavedImage^);
  UUI.ClearRegion(38, 49, 282, 82);
  UUI.PascalText(44, 53, S_RaftInstr1);
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  FreeMem(SavedImage, SizeSaved);
  Delay($12C);
  SizeSaved := ImageSize(34, 49, 284, 92);
  GetMem(SavedImage, SizeSaved);
  GetImage(34, 49, 284, 92, SavedImage^);
  UUI.ClearRegion(34, 49, 284, 92);
  UUI.PascalText(40, 53, UUI.WrapText(240, S_RaftInstr2));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  FreeMem(SavedImage, SizeSaved);
  Delay($258);
  UImage.LoadImage(S_FloatPcc, FloatImage);
  CaptureFrames(True);
  InitSimulation;
  UMem.SetInterruptVector($1C, UUI.TimerVector);
  FrameStep;
  UMem.SetInterruptVector($1C, UUI.OldTimerVector);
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
