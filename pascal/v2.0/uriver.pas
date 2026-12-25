{$I ver.inc}
unit URIVER;

{ Reconstructed from image module 0x04420.
  River crossings: the river screen and menu, fording, caulking/floating,
  the ferry, the Shoshoni guide, waiting/camping and information pages,
  plus the crossing animation shown at the end of a successful crossing. }

interface
procedure RiverCrossing;

implementation

uses Crt, Graph, UPCX, UInit, UUI, UImage;

{$I urivdat.inc}

procedure RiverCrossing;
var
  Weather: Byte;             { bp-1 }
  RiverWidth: Integer;       { bp-4 }
  RiverDepth: Real;          { bp-0A }
  Danger: Real;              { bp-10 }
  DepthStr: string[10];      { bp-1C }
  WidthStr: string[10];      { bp-28 }
  MessageText: string[255];  { bp-128 }
  LossText: string[255];     { bp-228 }
  ChoiceChar: Byte;          { bp-229 }
  CanTakeFerry: Boolean;     { bp-22A }
  CanHireGuide: Boolean;     { bp-22B }
  CrossingDone: Boolean;     { bp-22C }
  CrossingMode: Char;        { bp-22D }

{ 0x04420:0x0000 -- calculate the river's depth, width and danger. }
procedure UpdateRiverConditions;
begin
  RiverDepth := Trunc((RiverInfo[Weather].DepthBase +
    2.0 * RiverVariation) * 10.0 + 0.5) / 10.0;
  RiverWidth := Trunc(RiverInfo[Weather].WidthBase +
    15.0 * RiverVariation);
  Danger := RiverInfo[Weather].RiskBase + RiverVariation;
  Str(RiverWidth, WidthStr);
  Str(RiverDepth:3:1, DepthStr);
  if DepthStr[1] = ' ' then
    Delete(DepthStr, 1, 1);
end;

{ 0x04420:0x02be -- attempt to ford the river. }
procedure FordRiver(Factor: Byte);
label
  DeepFord, FordDone;
begin
  CrossingMode := #0;
  CrossingDone := True;
  MessageText := CrossSuccess;
  if RiverDepth >= 2.5 then
    goto DeepFord;
  case RiverInfo[Weather].ForDHazard of
    0: goto FordDone;
    1:
      begin
        if Random < 0.4 / Factor then
        begin
          MessageText := StuckMud;
          UUI.AddDay(0);
        end
        else
          MessageText := MuddyNoStuck;
        goto FordDone;
      end;
    2:
      begin
        MessageText := RoughNoOverturn;
        if Random < 0.16 / Factor then
        begin
          MessageText := WagonTipped;
          LossText := UUI.LoseSupplies(Random * 0.3 + 0.1);
          if Length(LossText) = 0 then
            MessageText := MessageText + ' but you did not lose anything.'
          else
            MessageText := MessageText + '.  You lose:';
        end;
        goto FordDone;
      end;
  end;

DeepFord:
  if RiverDepth < 3.0 then
  begin
    MessageText := SuppliesWet;
    UUI.AddDay(0);
  end
  else
  begin
    LossText :=
      UUI.LoseSupplies(RiverDepth / (Factor * 10)) +
      UUI.LoseOxen((RiverDepth - 1.0) / (Factor * 10)) +
      UUI.DrownPeople((RiverDepth - 2.5) / (Factor * 10));
    if Length(LossText) > 0 then
      MessageText := TooDeepToFord;
  end;
FordDone:
end;

{ 0x04420:0x0695 -- caulk the wagon and float it across. }
procedure FloatRiver(Factor: Byte);
var
  TipProbability: Real;
begin
  if RiverDepth < 1.5 then
  begin
    UUI.HideCursor;
    UUI.CenteredText(TooShallow, UUI.ScreenCenterX, 90);
    UUI.CenteredText(ToFloatAcross, UUI.ScreenCenterX, 99);
    UUI.WaitSpace;
    Exit;
  end;

  UUI.AddDay(0);
  CrossingMode := #1;
  CrossingDone := True;
  MessageText := NoTroubleFloat;
  if RiverDepth > 2.5 then
    TipProbability := Danger / (Factor * 20)
  else
    TipProbability := 0.0;

  if Random < TipProbability then
    LossText :=
      UUI.LoseSupplies((0.4 + Danger) / (Factor * 20)) +
      UUI.DrownPeople((RiverDepth - 3.0) / (Factor * 15));

  if Length(LossText) > 0 then
    MessageText := TippedFloat;
end;

{ 0x04420:0x09ef -- take the ferry across. }
procedure FerryRiver;
var
  WaitDays: Integer;
  WaitIndex: Integer;
  Risk: Real;
begin
  if RiverDepth < 2.5 then
  begin
    UUI.HideCursor;
    UUI.PascalText(PositionedText.ScreenMargin, 80,
      UUI.WrapText(200, FerryClosed));
    UUI.WaitSpace;
    Exit;
  end;

  WaitDays := UUI.RandomInt(5) + 2;
  Str(WaitDays, Answer);
  MessageText := UUI.WrapText(235,
    FerryOffer1 + Answer + FerryDays + FerryWilling);
  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin + 8, 76, MessageText);
  GotoXY(12, 15);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;

  if Answer = YesAnswer then
  begin
    if Money < 5.0 then
    begin
      UUI.HideCursor;
      UUI.PascalText(PositionedText.ScreenMargin, 70,
        UUI.WrapText(220, FerryNoMoney));
      UUI.WaitSpace;
      Exit;
    end;
  end;
  if Answer = NoAnswer then
    Exit;

  CrossingDone := True;
  CrossingMode := #2;
  Money := Money - 5.0;

  WaitIndex := 0;
  while (WaitIndex < WaitDays) and (WaitAbortFlag = 0) do
  begin
    Delay(500);
    UUI.AddDay(0);
    UUI.ClearRegion(0, 9, UUI.ScreenWidth - 1, 19);
    UUI.CenteredText(UUI.GetDateString, UUI.ScreenCenterX, 9);
    WaitIndex := WaitIndex + 1;
  end;

  UpdateRiverConditions;

  Risk := 0.0;
  if Danger > 5.0 then
    Risk := 0.05;
  if Danger > 10.0 then
    Risk := 0.1;

  if Random >= Risk then
    MessageText := FerrySafe
  else
  begin
    LossText :=
      UUI.LoseSupplies(0.8) +
      UUI.LoseOxen(0.5) +
      UUI.DrownPeople(0.2);
    if Length(LossText) > 0 then
      MessageText := FerryBrokeLoose
    else
      MessageText := SomeTrouble;
  end;
end;

{ 0x04420:0x0e2c -- hire a Shoshoni guide. }
procedure HireGuide;
var
  NeededClothes: Integer;
begin
  NeededClothes := UUI.RandomInt(2) + 2;
  Str(NeededClothes, Answer);
  MessageText := UUI.WrapText(235,
    GuideOffer1 + Answer + GuideSets);
  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin + 4, 74, MessageText);

  if ClothingCount < NeededClothes then
  begin
    UUI.PascalText(CursorX, CursorY,
      UUI.WrapText(235, GuideDontHave + Answer + GuideSetsEnd));
    UUI.WaitSpace;
    Exit;
  end;

  UUI.PascalText(CursorX, CursorY, GuideAccept);
  GotoXY(13, 17);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = GuideNoAnswer then
    Exit;

  ClothingCount := ClothingCount - NeededClothes;
  MessageText := GuideHelp;
  if RiverDepth < 2.5 then
    MessageText := MessageText + FordRiverText
  else
    MessageText := MessageText + FloatWagonText;

  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin, 70,
    UUI.WrapText(235, MessageText));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;

  if RiverDepth < 2.5 then
    FordRiver(5)
  else
    FloatRiver(5);
end;

{ 0x04420:0x1090 -- wait/camp near the river for a day. }
procedure WaitAtRiver;
begin
  UUI.CenteredText(CampNearRiver, UUI.ScreenCenterX, 100);
  UUI.WaitSpace;
  UUI.AddDay(0);
  UUI.ClearRegion(0, 9, UUI.ScreenWidth - 1, 17);
  UUI.CenteredText(UUI.GetDateString, UUI.ScreenCenterX, 9);
  UpdateRiverConditions;
end;

{ 0x04420:0x126f -- ford, caulk and ferry information pages. }
procedure ShowRiverInformation;
begin
  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin, 80,
    UUI.WrapText(228, FordInfo));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;

  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin, 80,
    UUI.WrapText(228, CaulkInfo));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;

  UUI.HideCursor;
  UUI.PascalText(PositionedText.ScreenMargin, 75,
    UUI.WrapText(228, FerryInfo));
  UUI.WaitSpace;
end;

{ 0x04420:0x1321 -- draw the crossing animation and result text. }
procedure PlayCrossingAnimation;
var
  LineCount: Word;
  X1, X2, Y1, Y2: Word;
  CurX, CurY: Word;
  I: Word;
  SpareWord: Word;          { reserved local word in original frame }
  DelayTime: Word;
  AnimImage: Pointer;
  FillColor, LineColor: Word;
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

  UImage.LoadImage(FloatImageFile, AnimImage);
  ClearDevice;

  X1 := 80;
  Y1 := 25;
  X2 := 240;
  Y2 := 150;
  UUI.DrawRiverShape(X1, Y1, X2, Y2, 3);
  X2 := X2 - 5;
  Y2 := Y2 - 4;
  SetFillStyle(1, FillColor);
  Bar(X1 + 5, Y1 + 4, X2, Y2);
  X1 := X2 - 104;
  Y1 := Y2;
  Y2 := Y2 - 52;
  SetColor(LineColor);
  CurX := X1;
  CurY := Y2;
  for I := 0 to $33 do
  begin
    CurX := CurX + 2;
    CurY := CurY + 1;
    Line(CurX, Y1, X2, CurY);
    PutPixel(CurX - 1, Y1, LineColor);
  end;

  case CrossingMode of
    #0:
      UImage.DrawImage(AnimImage, AnimRects[0], 126,
        110 - AnimRects[0].D);
    #1:
      UImage.DrawImage(AnimImage, AnimRects[1], 126,
        110 - AnimRects[1].D);
    #2:
      UImage.DrawImage(AnimImage, AnimRects[2], 124,
        110 - AnimRects[2].D);
  end;

  Delay(1000);
  SetColor(FillColor);
  for I := 0 to $33 do
  begin
    X1 := X1 + 2;
    Y2 := Y2 + 1;
    Line(X1, Y1, X2, Y2);
    PutPixel(X1 - 1, Y1, FillColor);
    Delay(50);
  end;

  DelayTime := (RiverWidth - $96) * 4;
  if Length(LossText) > 0 then
    DelayTime := UUI.RandomInt(DelayTime);
  Delay(DelayTime);

  if Length(LossText) = 0 then
  begin
    X1 := 85;
    Y1 := 29;
    X2 := X1;
    Y2 := Y1;
    SetColor(LineColor);
    PutPixel(X1, Y1, LineColor);
    for I := 0 to $39 do
    begin
      X2 := X2 + 2;
      Y1 := Y1 + 1;
      PutPixel(X2 - 1, Y2, LineColor);
      Line(X1, Y1, X2, Y2);
      Delay(50);
    end;
  end;

  if Length(LossText) > 0 then
  begin
    if (CrossingMode = #2) or (CrossingMode = #1) then
    begin
      SetFillStyle(1, FillColor);
      Bar(90, 35, 230, 140);
      UImage.DrawImage(AnimImage, AnimRects[3], 126,
        110 - AnimRects[3].D);
      UUI.LossAnimation;
    end
    else
    begin
      X1 := 110;
      Y1 := 95;
      X2 := 200;
      Y2 := 120;
      for I := 0 to $16 do
      begin
        Y1 := Y1 - 1;
        Y2 := Y2 - 1;
        SetColor(FillColor);
        Line(X1, Y1, X2, Y2);
        Delay($3C);
      end;
    end;
  end;

  Delay($2BC);

  MessageText := UUI.WrapText(200, MessageText);
  LineCount := UUI.CountLines(MessageText) + 1;
  if Length(LossText) > 0 then
    LineCount := LineCount + UUI.CountLines(LossText);
  UUI.DrawResultPanel(50, 67 - LineCount, 270,
    LineCount * 8 + 78);
  UUI.PascalText(CursorX, CursorY, MessageText);
  if Length(LossText) > 0 then
    UUI.PascalText(CursorX + 24, CursorY, LossText);
  UUI.WaitSpace;
  UUI.RestorePalette;
  UImage.FreeImage(AnimImage);
  if QuitRequested <> 0 then
    Exit;
  Delay($384);
end;


begin
  ClearDevice;
  UUI.InitScreen(22, PositionedText.HeaderTop);
  UUI.CenteredText(
    UUI.GetLocationName(Lo(CurrentLandmark)), UUI.ScreenCenterX, 0);
  UUI.CenteredText(UUI.GetDateString, UUI.ScreenCenterX, 9);

  case CurrentLandmark of
    1: Weather := 0;
    2: Weather := 1;
    9: Weather := 2;
    12: Weather := 3;
  end;

  CanTakeFerry := (Weather = 0) or (Weather = 2);
  CanHireGuide := Weather = 3;

  UpdateRiverConditions;

  MessageText := MustCross1 + WidthStr + FeetAcross +
    DepthStr + FeetDeep;
  UUI.PascalText(PositionedText.ScreenMargin, 80,
    UUI.WrapText(228, MessageText));
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;

  CrossingDone := False;
  MessageText := '';
  LossText := '';
  DrownedCount := 0;

  while not CrossingDone do
  begin
    UUI.HideCursor;
    UUI.PascalText(4, 45,
      'Weather: ' + UUI.WeatherName +
      '\River width: ' + WidthStr + ' feet\' +
      'River depth: ' + DepthStr + ' feet\');
    UUI.PascalText(4, CursorY - 2, YouMayLabel);
    UUI.PascalText(4, CursorY - 2, MenuOptionsStart);
    if CanTakeFerry then
      UUI.PascalText(4, CursorY, TakeFerry);
    if CanHireGuide then
      UUI.PascalText(4, CursorY, HireIndian);
    if CanTakeFerry or CanHireGuide then
      ChoiceChar := Ord('4')
    else
      ChoiceChar := Ord('3');
    UUI.PascalText(4, CursorY, Chr(ChoiceChar) + WaitOption);
    ChoiceChar := Succ(ChoiceChar);
    UUI.PascalText(4, CursorY, Chr(ChoiceChar) + InfoOption);
    UUI.PascalText(4, 152, PositionedText.Prompt);
    GotoXY(22, 20);
    UUI.ReadChoice(1, 1,
      ChoicePrefix + Chr(ChoiceChar), Answer);
    UUI.HideCursor;
    if QuitRequested <> 0 then
      Exit;

    MenuChoice := UUI.ParseChoice(Answer);
    case MenuChoice of
      1: FordRiver(1);
      2: FloatRiver(1);
      3:
        begin
          if CanTakeFerry then
            FerryRiver;
          if CanHireGuide then
            HireGuide;
          if (not CanTakeFerry) and (not CanHireGuide) then
            WaitAtRiver;
        end;
      4:
        if CanTakeFerry or CanHireGuide then
          WaitAtRiver
        else
          ShowRiverInformation;
      5: ShowRiverInformation;
    end;

    if QuitRequested <> 0 then
      Exit;
  end;

  PlayCrossingAnimation;
  TravelProgressFlag := 1;
  TravelEventFlag := 0;
end;

end.
