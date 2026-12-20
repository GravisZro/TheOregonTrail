{$S-}
unit UTravel;

{ Reconstructed from image module 0x00320 (0x00320..0x04420).
  Travel loop, landmarks, daily events and travel menu. }

interface
procedure TravelTheTrail;

implementation

uses Crt, Graph, UUI, UImage, UMem, URiver, UHunt, UArrival, UFont, UPCX, UGlobals;

type
  TClipRect = record
    A, B, C, D: Integer;
  end;

  TLandmark = record
    Name: string[27];
    Field0: Byte;
    NextLandmark: array[1..2] of Byte;
    Distance: array[1..2] of Byte;
    MapX: Word;
    MapY: Word;
  end;

  TSupplyRecord = TResourceRecord;

  TSceneEntry = record
    A, B: Byte;
  end;

const
  FortText = 'Fort';
  YouAreNowAt = 'You are now at ';
  LookAroundText = '.  Would you like to look around? ';
  YesAnswer = 'Y';
  NoAnswer = 'N';
  JustText = 'just';
  MilesText = ' miles';
  MileText = ' mile';
  YourPartyNow = 'Your party is now ';
  PastText = ' past ';
  NextLandmarkIs = '.  The next landmark is ';
  CommaSpace = ', ';
  AwayText = ' away.';
  PressEnterPrompt = 'Press ENTER to size up the situation';
  DateLabel = 'Date:';
  WeatherLabel = 'Weather:';
  HealthLabel = 'Health:';
  FoodLabel = 'Food:';
  NextLandmarkLabel = 'Next landmark:';
  MilesTraveledLabel = 'Miles traveled:';
  PoundsText = ' pounds';
  LoseText = '.  Lose ';
  DayText = ' day';
  DaysText = 's.';
  DotText = '.';
  EventsPcc = 'events.pcc';
  SnowBoundText = 'Snow bound';
  SnakebiteSuffix = ' has a snakebite.';
  GravesitePrompt = 'You pass a gravesite.  Would you\like to look closer? ';
  IndiansFoodText = 'Indians help find food.';
  RoughTrailText = 'Rough trail';
  ImpassableTrailText = 'Impassable trail';
  LoseTrailText = 'Lose trail';
  WrongTrailText = 'Wrong trail';
  FireInWagonText = 'A fire in the wagon results\in the loss of:';
  ThreeSpacesBreak = '\   ';
  OxWandersText = 'Ox wanders off';
  IsLostText = ' is lost';
  OneOfTheOxen = 'One of the oxen ';
  HasDiedText = 'has died.';
  IsInjuredText = 'is injured.';
  AnOxText = 'an ox';
  WheelText = 'wheel';
  AxleText = 'axle';
  TongueText = 'tongue';
  BrokenWagonText = 'Broken wagon ';
  WouldYouText = '.  Would you';
  TryRepairText = ' like to try to repair it? ';
  RepairedText = 'You were able to repair the wagon ';
  WereUnableText = 'were unable to';
  DidNotText = 'did not';
  YouText = 'You ';
  RepairBrokenWagonText = ' repair the broken wagon ';
  MustReplaceText = '.  You must replace it with a spare part.';
  AWheelText = 'a wheel';
  AnAxleText = 'an axle';
  ATongueText = 'a tongue';
  SinceNoSpareText = 'Since you don''t have a spare ';
  MustTradeForOneText = ', you must trade for one.';
  HasBrokenText = ' has a broken ';
  ArmText = 'arm.';
  LegText = 'leg.';
  HeavyFogText = 'Heavy fog';
  HailStormText = 'Hail storm';
  SevereText = 'Severe ';
  BlizzardText = 'blizzard';
  ThunderstormText = 'thunderstorm';
  FindWildFruitText = 'Find wild fruit.';
  AbandonedWagonText = 'You find an abandoned wagon';
  ItIsEmptyText = ',\but it is empty.';
  WithFollowingText = '\with the following:';
  ThiefText = 'A thief comes during the night\and steals ';
  BadWaterText = 'Bad Water';
  VeryLittleWaterText = 'Very little water';
  InadequateGrassText = 'Inadequate grass';
  MapFileName = 'MAP.PCX';
  TrailDividesText = 'The trail divides here.  You may:\\ 1. head for ';
  HeadForText = '\ 2. head for ';
  SeeMapText = '\ 3. see the map\\';
  Choices123 = '1-3';
  DallesText = 'The trail divides here.\You may:\\\  1. float down the Columbia River\\' +
    '  2. take the Barlow Toll Road\\\';
  Choices12 = '1-2';
  Choice1 = '1';
  BarlowPayPrefix = 'You must pay ';
  BarlowPaySuffix = ' to travel the\Barlow road.  Are you willing to do\this?\';
  NotEnoughCashText = 'You do not have enough cash.';
  NoOxenJourneyText = 'You are unable to continue your journey.  You have no oxen to pull your wagon.';
  RiverText = 'River';
  P16File = 'P16.PCC';
  FromText = 'From ';
  ItIsText = ' it is ';
  MilesToText = ' miles to ';
  RiverDot = '.';
  SuppliesFile = 'supplies.pcc';
  MustTradePrefix = 'You must trade for ';
  MustTradeSuffix = '\to be able to continue.';
  TravelWeatherLabel = 'Weather: ';
  TravelHealthLabel = '\Health: ';
  TravelPaceLabel = '\Pace: ';
  TravelRationsLabel = '\Rations: ';
  YouMayText = 'You may:\';
  TravelMenuItems = '1. Continue on trail\2. Check supplies\3. Look at map\4. Change pace\5. Change food rations' +
    '\6. Stop to rest\7. Attempt to trade';
  Choices18 = '1-8';
  TalkToPeopleText = '8. Talk to people';
  BuySuppliesText = '9. Buy supplies';
  Choices19 = '1-9';
  HuntForFoodText = '8. Hunt for food';
  TravelOxFile = 'travelox.pcc';
  SceneryFile = 'scenery.pcc';
  CrSpaceKeys = #13' ';
  SpaceCrKeys = ' '#13;
  PressSpaceText = 'Press SPACE BAR to continue';
  LocationPromptText = 'What is your choice? ';

  SceneRects: array[0..16] of TClipRect = (
    (A: 0; B: 0; C: 53; D: 32),
    (A: 0; B: 0; C: 319; D: 19),
    (A: 0; B: 24; C: 319; D: 21),
    (A: 0; B: 51; C: 56; D: 22),
    (A: 60; B: 53; C: 48; D: 17),
    (A: 112; B: 53; C: 48; D: 20),
    (A: 160; B: 53; C: 52; D: 19),
    (A: 216; B: 51; C: 80; D: 21),
    (A: 0; B: 82; C: 48; D: 19),
    (A: 51; B: 84; C: 28; D: 20),
    (A: 84; B: 83; C: 64; D: 21),
    (A: 162; B: 85; C: 60; D: 17),
    (A: 0; B: 114; C: 40; D: 13),
    (A: 52; B: 116; C: 44; D: 13),
    (A: 110; B: 110; C: 44; D: 15),
    (A: 164; B: 112; C: 54; D: 13),
    (A: 220; B: 108; C: 84; D: 20)
  );

  AllRects: array[0..3] of TClipRect = (
    (A: 109; B: 0; C: 71; D: 49),
    (A: 0; B: 49; C: 60; D: 36),
    (A: 67; B: 51; C: 79; D: 41),
    (A: 59; B: 0; C: 45; D: 44)
  );

  SmallRects: array[0..10] of TClipRect = (
    (A: 88; B: 0; C: 80; D: 31),
    (A: 0; B: 0; C: 80; D: 31),
    (A: 176; B: 0; C: 80; D: 31),
    (A: 0; B: 35; C: 80; D: 34),
    (A: 88; B: 37; C: 88; D: 31),
    (A: 0; B: 0; C: 28; D: 18),
    (A: 80; B: 2; C: 36; D: 16),
    (A: 36; B: 0; C: 36; D: 16),
    (A: 124; B: 3; C: 40; D: 17),
    (A: 172; B: 3; C: 40; D: 17),
    (A: 224; B: 3; C: 16; D: 22)
  );

const
  BaseWord0: Integer = $0046;
  BaseWord2: Integer = $00D4;
  BaseWord4: Integer = $001F;
  FillPatternData: FillPatternType = ($AA,$AA,$AA,$AA,$AA,$AA,$AA,$AA);
  SceneTable: array[0..17] of TSceneEntry = (
    (A:$0A;B:$00),(A:$0A;B:$00),(A:$08;B:$06),(A:$09;B:$09),
    (A:$06;B:$07),(A:$0C;B:$12),(A:$0D;B:$13),(A:$03;B:$0A),
    (A:$0A;B:$00),(A:$0E;B:$10),(A:$07;B:$08),(A:$0A;B:$00),
    (A:$05;B:$08),(A:$0F;B:$12),(A:$04;B:$08),(A:$10;B:$0B),
    (A:$0B;B:$0E),(A:$01;B:$00));
  ShowSuppliesFlag: Byte = 1;
var
  GameTick662: Byte absolute UGlobals.G_0662;
  GameTick663: Byte absolute UGlobals.G_0663;
  SecondMargin: Word absolute UGlobals.G_069C;
  HeaderTop: Word absolute UGlobals.G_069E;
  ScreenMargin: Word absolute UGlobals.G_06A0;
  Landmarks: array[0..17] of TLandmark absolute UGlobals.G_0896;
  SoundFlag: Byte absolute UGlobals.G_1582;
  Answer: string absolute UGlobals.G_158C;
  QuitRequested: Byte absolute UGlobals.G_1693;
  OldTimerVector: Pointer absolute UGlobals.G_16AA;
  NewTimerVector: Pointer absolute UGlobals.G_16AE;
  TimerState: Pointer absolute UGlobals.G_16B2;
  BetweenLandmarks: Byte absolute UGlobals.G_16C6;
  MenuChoice: Word absolute UGlobals.G_17E4;
  DisplayModeFlag: Byte absolute UGlobals.G_17EC;
  CursorX: Word absolute UGlobals.G_17EE;
  CursorY: Word absolute UGlobals.G_17F0;
  EditCursorX: Integer absolute UGlobals.G_17F2;
  EditCursorY: Integer;
  AbortFlag: Byte absolute UGlobals.G_17FA;
  WinFlag: Byte absolute UGlobals.G_17FB;
  PartyNames: array[0..4] of string[10] absolute UGlobals.G_17FE;
  Month: Byte absolute UGlobals.G_1836;
  Oxen: Real absolute UGlobals.G_1839;
  Food: Integer absolute UGlobals.G_183F;
  Clothing: Byte;
  Bullets: Word;
  SpareWheels: Byte absolute UGlobals.G_1844;
  SpareAxles: Byte absolute UGlobals.G_1845;
  SpareTongues: Byte absolute UGlobals.G_1846;
  Money: Real absolute UGlobals.G_1847;
  Health: Real absolute UGlobals.G_184D;
  PartyIllness: array[0..4] of Byte absolute UGlobals.G_1853;
  PartyIllnessDays: array[0..4] of Byte absolute UGlobals.G_1858;
  Pace: ShortInt absolute UGlobals.G_185D;
  CurrentLandmark: Integer absolute UGlobals.G_185F;
  WeatherFactor: Real absolute UGlobals.G_1861;
  ConditionFactor: Real absolute UGlobals.G_1867;
  VisitedLandmarks: array[0..17] of Byte absolute UGlobals.G_186D;
  VisitedCount: Byte absolute UGlobals.G_187F;
  TotalMiles: Integer absolute UGlobals.G_1880;
  MilesSinceLandmark: Integer absolute UGlobals.G_1882;
  DistanceToNext: Byte absolute UGlobals.G_1884;
  NextLandmark: Byte absolute UGlobals.G_1885;
  FirstMenuFlag: Byte absolute UGlobals.G_188C;
  DialogStopped: Byte absolute UGlobals.G_188D;
  EventThreshold: array[0..14] of Real absolute UGlobals.G_188E;
  MapShownFlag: Byte absolute UGlobals.G_199C;
  AtLandmarkFlag: Byte absolute UGlobals.G_199D;
  IllnessCount: Byte absolute UGlobals.G_199E;
  TrailDelay: Byte absolute UGlobals.G_199F;
  TerrainZone: Byte absolute UGlobals.G_19A0;
  WeatherIndex: Integer absolute UGlobals.G_19A2;
  WeatherSeverity: Integer absolute UGlobals.G_19A4;
  EventRandom: Integer absolute UGlobals.G_19B4;
  Tombstone: TTombstone absolute UGlobals.G_19B6;
  NoOxenFlag: Byte absolute UGlobals.G_19F0;
  MissingPart: string[10] absolute UGlobals.G_19F2;
  SongKey: Char absolute UGlobals.G_19FD;
  KeyChar: Char absolute UGlobals.G_19FE;
  KeyScan: Char absolute UGlobals.G_19FF;
  GraphicsColourFlag: Byte absolute UGlobals.G_1A0E;
  LocationPrompt: string absolute UGlobals.G_0684;
  PressSpacePrompt: string absolute UGlobals.G_0664;
  CurrentArchiveName: string absolute UGlobals.G_1A10;

procedure TravelTheTrail;
var
  TravelOxImage, SceneryImage: Pointer;
  PromptShown: Byte;
  StatusColor: Byte;
  DallesRoute: Byte;
  RiverCrossed: Byte;
  RoughTrailFlag: ShortInt;
  SpareByte: Byte;

  { 0x00320:0x0005 }
  function AtFort: Boolean;
  begin
    AtFort := (AtLandmarkFlag <> 0) and
      ((CurrentLandmark = 0) or (Pos(FortText, Landmarks[CurrentLandmark].Name) > 0));
  end;

  { 0x00320:0x0051 }
  function DailyMiles: Real;
  var
    T: Real;
  begin
    T := Oxen / 4.0;
    if T > 1.0 then
      T := 1.0;
    DailyMiles := ((Landmarks[CurrentLandmark].Field0 * T) * (Pace + 2)) / 2.0;
  end;

  { 0x00320:0x011d }
  procedure ShowArrivalPicture;
  var
    FileName: string[12];
    SongFile: Text;
    SongLine: string[255];
    I: Integer;
    Pad: Word;
    Status: Word;
  begin
    ClearDevice;
    Str(CurrentLandmark, FileName);
    FileName := 'P' + FileName + '.PCC';
    if QuitRequested <> 0 then
      Exit;
    if GraphicsColourFlag <> 0 then
      UImage.LoadAndShowImage(FileName, 0, 0)
    else
      UImage.LoadAndShowImage(FileName, $1E, 0);
    SetFillStyle(1, 3);
    Bar($3C, $A6, $104, $BB);
    SetColor(0);
    Line($3C, $BB, $3C, $A5);
    Line($3C, $A5, $104, $A5);
    Line($104, $A5, $104, $BB);
    UUI.SetTextAttr(0, 3);
    UUI.CenteredText(UUI.GetLocationName(Lo(CurrentLandmark)), $A0, $A9);
    UUI.CenteredText(UUI.GetDateString, $A0, $B2);
    UUI.SetTextAttr(3, 0);
    GotoXY(1, 1);
    Assign(SongFile, 'songs.txt');
    Status := 0;
    repeat
      {$I-} Reset(SongFile); {$I+}
      Status := UUI.HandleDiskError;
    until (Status = 1) or (Status = 3);
    if Status <> 3 then
    begin
      for I := 0 to CurrentLandmark do
        ReadLn(SongFile, SongLine);
      Close(SongFile);
    end;
    UUI.ClearRegion(0, $BE, $13F, $C7);
    GotoXY(1, $19);
    UUI.PascalTextXY($37, $C0, PressSpacePrompt);
    if Status <> 3 then
    begin
      repeat
        UUI.PlayMusicAndWait(SongLine, CrSpaceKeys, SongKey);
      until (SongKey > #0) or (QuitRequested <> 0);
    end
    else
      UUI.ReadChoice(0, 0, SpaceCrKeys, Answer);
  end;

  { 0x00320:0x03a6 }
  procedure LandmarkArrivalPrompt;
  var
    Reply: string;
  begin
    FirstMenuFlag := 1;
    if BetweenLandmarks = 0 then
    begin
      UUI.DrawResultPanel($24, BaseWord0 + 1, $11A, BaseWord0 + $27);
      UUI.PascalText(CursorX, CursorY,
        UUI.WrapText($E4,
          YouAreNowAt + Landmarks[CurrentLandmark].Name + LookAroundText));
      if EditCursorX < $FA then
        GotoXY(Trunc((EditCursorX + 6) / 8.0 + 1.5), $0D)
      else
        GotoXY(6, $0D);
      UUI.ReadLine(Reply);
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
      if Reply = NoAnswer then
        FirstMenuFlag := 0;
    end;
    if FirstMenuFlag <> 0 then
      ShowArrivalPicture;
    if QuitRequested <> 0 then
      Exit;
    VisitedLandmarks[VisitedCount] := Lo(CurrentLandmark);
    VisitedCount := VisitedCount + 1;
  end;

  { 0x00320:0x04d4 }
  procedure InitialiseTerrain;
  begin
    case CurrentLandmark of
      0..2: TerrainZone := 0;
      3..5: TerrainZone := 1;
      6..$A: TerrainZone := 2;
      $B..$D: TerrainZone := 3;
      $E..$11: TerrainZone := 4;
    end;
    WeatherIndex := Trunc((UUI.GetTemperature + 10) / 20.0);
    WeatherSeverity := WeatherIndex;
    AtLandmarkFlag := 1;
    EventRandom := UUI.RandomInt(3);
    if TerrainZone > 2 then
    begin
      EventThreshold[8] := 0.07;
      EventThreshold[10] := 0.05;
    end
    else
    begin
      EventThreshold[8] := 0.04;
      EventThreshold[10] := 0.0;
    end;
    if (Month > 4) and (Month < $0A) then
      EventThreshold[11] := 0.04
    else
      EventThreshold[11] := 0.0;
    RiverCrossed := 0;
    MapShownFlag := 0;
  end;

  { 0x00320:0x0655 }
  procedure MilesPastLandmarkMessage;
  var
    DistStr: string[10];
    NextStr: string[10];
  begin
    ClearDevice;
    UUI.InitScreen(SecondMargin, HeaderTop);
    Str(MilesSinceLandmark, DistStr);
    if MilesSinceLandmark = 1 then
      DistStr := JustText
    else
      DistStr := DistStr + MilesText;
    Str(DistanceToNext, NextStr);
    if DistanceToNext = 1 then
      NextStr := NextStr + MileText
    else
      NextStr := NextStr + MilesText;
    UUI.PascalText($1E, $46, UUI.WrapText($104,
      YourPartyNow + DistStr + PastText +
      Landmarks[CurrentLandmark].Name + NextLandmarkIs +
      Landmarks[NextLandmark].Name + CommaSpace + NextStr + AwayText));
    UUI.WaitSpace;
    AtLandmarkFlag := 0;
  end;

  { 0x00320:0x080d }
  procedure UpdateEnterPrompt(Minute: Byte);
  begin
    if Minute = GameTick662 then
    begin
      UUI.ClearRegion(0, $73, $13F, $7F);
      UUI.CenteredText(PressEnterPrompt, $A0, $75);
      PromptShown := 1;
    end
    else
    begin
      SetFillStyle(1, 3);
      Bar(0, $73, $13F, $7F);
      PromptShown := 0;
    end;
  end;

  { 0x00320:0x088e }
  procedure DrawStatusLine;
  var
    NumStr: string[18];
    Color1, Color2: Word;
  begin
    if GraphicsColourFlag <> 0 then
    begin
      Color1 := $C4;
      Color2 := $6A;
    end
    else
    begin
      Color1 := 1;
      Color2 := 1;
    end;
    if DisplayModeFlag = 0 then
    begin
      if ConditionFactor >= 1.0 then
      begin
        if StatusColor <> 0 then
        begin
          SetFillStyle(1, 3);
          Bar(0, BaseWord0 + 1, $13F, $72);
        end;
        StatusColor := 0;
      end;
      if (ConditionFactor < 1.0) and (WeatherFactor <= 0.2) then
      begin
        if StatusColor <> 2 then
        begin
          SetFillStyle(1, Color1);
          if GraphicsColourFlag = 0 then
            SetFillPattern(FillPatternData, Color1);
          Bar(0, BaseWord0 + 1, $13F, $72);
        end;
        StatusColor := 2;
      end;
      if (ConditionFactor < 1.0) and (WeatherFactor > 0.2) then
      begin
        if StatusColor <> 1 then
        begin
          SetFillStyle(1, Color2);
          Bar(0, BaseWord0 + 1, $13F, $72);
        end;
        StatusColor := 1;
      end;
    end;
    SetFillStyle(1, 3);
    Bar($A8, $80, $13F, $BC);
    Delay(50);
    UUI.SetTextAttr(0, 3);
    CursorY := $84;
    UUI.PascalText($A8, CursorY, UUI.GetDateString);
    UUI.PascalText(CursorX, CursorY, UUI.WeatherName);
    UUI.PascalText(CursorX, CursorY, UUI.HealthName);
    Str(Food, NumStr);
    UUI.PascalText(CursorX, CursorY, NumStr + PoundsText);
    Str(DistanceToNext, NumStr);
    UUI.PascalText(CursorX, CursorY, NumStr + MilesText);
    Str(TotalMiles, NumStr);
    UUI.PascalText(CursorX, CursorY, NumStr + MilesText);
    UUI.SetTextAttr(3, 0);
  end;

  { 0x00320:0x0bd4 }
  procedure DrawStatusPanel;
  var
    ImageIndex: Word;

    { 0x00320:0x0b47 }
    procedure CenterAtCursor(S: string);
    begin
      CursorX := $A0 - UUI.StringWidth(S);
      UUI.PascalText(CursorX, CursorY, S);
    end;

  begin
    StatusColor := 3;
    DisplayModeFlag := 0;
    ClearDevice;
    if CurrentLandmark < 5 then
      ImageIndex := 1
    else
      ImageIndex := 2;
    UImage.DrawImage(SceneryImage, SceneRects[ImageIndex], 0, $10);
    UImage.DrawImage(TravelOxImage, SmallRects[0], BaseWord2, BaseWord0 - BaseWord4);
    SetFillStyle(1, 3);
    Bar(0, $73, $13F, $BC);
    DrawStatusLine;
    UUI.SetTextAttr(0, 3);
    CursorY := $84;
    CenterAtCursor(DateLabel);
    CenterAtCursor(WeatherLabel);
    CenterAtCursor(HealthLabel);
    CenterAtCursor(FoodLabel);
    CenterAtCursor(NextLandmarkLabel);
    CenterAtCursor(MilesTraveledLabel);
    UUI.SetTextAttr(3, 0);
  end;

  { 0x00320:0x0ccd }
  procedure WaitDays(Days: Byte);
  var
    I: Byte;
  begin
    UpdateEnterPrompt(GameTick663);
    I := 1;
    Delay(1000);
    while I <= Days do
    begin
      UUI.AddDay(0);
      DrawStatusLine;
      Delay(650);
      I := I + 1;
    end;
  end;

  { 0x00320:0x27f3 }
  procedure DailyUpdate;
  var
    EventIndex: Byte;
    FlagA, FlagB: Boolean;
    Spare: Byte;
    EventImage: Pointer;

    { 0x00320:0x0d35 }
    procedure LoseDays(Count: Byte; Msg: string);
    var
      N: Integer;
      NumStr: string[10];
    begin
      N := UUI.RandomInt(Count) + 1;
      Str(N, NumStr);
      Msg := Msg + LoseText + NumStr + DayText;
      if N > 1 then
        Msg := Msg + DaysText
      else
        Msg := Msg + DotText;
      UUI.DrawMessagePanel(Msg, 0);
      WaitDays(N);
      UpdateEnterPrompt(GameTick662);
      UUI.WaitEnter;
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
    end;

    { 0x00320:0x0e77 }
    procedure SnowBoundEvent;
    begin
      UImage.LoadImage(EventsPcc, EventImage);
      UImage.DrawImage(EventImage, SmallRects[7], $91, BaseWord0 - $15);
      LoseDays(10, SnowBoundText);
      UImage.FreeImage(EventImage);
      UUI.ClearRegion($91, BaseWord0 - $15, $B5, BaseWord0 - 4);
    end;

    { 0x00320:0x0f05 }
    procedure SnakebiteEvent;
    var
      Person: Byte;
      Text: string[255];
    begin
      if WeatherSeverity > 2 then
      begin
        UUI.SelectRandomPerson(Person);
        Text := PartyNames[Person] + SnakebiteSuffix;
        PartyIllness[Person] := 2;
        PartyIllnessDays[Person] := 10;
        UUI.DrawMessagePanel(Text, 0);
        UUI.WaitEnter;
        UUI.RestorePalette;
      end;
    end;

    { 0x00320:0x0fca }
    procedure GravesiteEvent;
    begin
      Tombstone.F2 := 0;
      UUI.DrawResultPanel($14, BaseWord0 + 2, $12B, BaseWord0 + $1F);
      UUI.PascalText(CursorX, CursorY, GravesitePrompt);
      GotoXY($19, $0C);
      UUI.ReadLine(Answer);
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
      if Answer = YesAnswer then
      begin
        DisplayModeFlag := 0;
        UUI.DrawTombstone(Tombstone);
        UUI.WaitSpace;
        if QuitRequested <> 0 then
          Exit;
        DrawStatusPanel;
        UpdateEnterPrompt(GameTick662);
        Delay(1000);
      end;
    end;

    { 0x00320:0x1096 }
    procedure IndiansFoodEvent;
    begin
      Food := Food + 30;
      UUI.DrawMessagePanel(IndiansFoodText, 0);
      UUI.WaitEnter;
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
      DrawStatusLine;
    end;

    { 0x00320:0x10f6 }
    procedure RoughTrailEvent;
    begin
      if Random < 0.5 then
      begin
        TrailDelay := 10;
        UUI.DrawMessagePanel(RoughTrailText, 0);
        UUI.WaitEnter;
        UUI.RestorePalette;
        RoughTrailFlag := 1;
      end
      else
        LoseDays(10, ImpassableTrailText);
    end;

    { 0x00320:0x1168 }
    procedure LostTrailEvent;
    begin
      if Random < 0.5 then
        LoseDays(5, LoseTrailText)
      else
        LoseDays(5, WrongTrailText);
    end;

    { 0x00320:0x145e }
    procedure LoseOxEvent;
    var
      Choice: Word;

      { 0x00320:0x11da }
      procedure FireInWagonEvent;
      var
        Pad: array[0..21] of Byte;
        Message: string[255];
        Supplies: TSupplyRecord;
        Amount, I, LostCount: Integer;
      begin
        LostCount := 2;
        Message := FireInWagonText;
        UUI.LoadResourceRecord(Supplies);
        for I := 1 to 6 do
        begin
          if Supplies[I] > 0.0 then
          begin
            if Random < 0.5 then
            begin
              Amount := UUI.RandomInt(Round(Supplies[I])) + 1;
              Supplies[I] := Supplies[I] - Amount;
              Message := Message + ThreeSpacesBreak + UUI.ResourceLossLine(I, Amount);
              LostCount := LostCount + 1;
            end;
          end;
        end;
        UUI.StoreResourceRecord(Supplies);
        if LostCount > 2 then
        begin
          UpdateEnterPrompt(GameTick663);
          UImage.DrawImage(TravelOxImage, SmallRects[4], BaseWord2, BaseWord0 - SmallRects[4].D);
          UUI.DrawResultPanel($1E, BaseWord0 + 1, $122, BaseWord0 + $0C + LostCount * 9);
          UUI.PascalText(CursorX, CursorY, Message);
          UUI.WaitEnter;
          UUI.RestorePalette;
          if (QuitRequested <> 0) or (DialogStopped <> 0) then
            Exit;
          DrawStatusPanel;
        end;
      end;

      { 0x00320:0x13e0 }
      procedure OxWandersEvent;
      begin
        LoseDays(3, OxWandersText);
      end;

      { 0x00320:0x140b }
      procedure OxLostEvent;
      var
        Person: Byte;
      begin
        UUI.SelectRandomPerson(Person);
        LoseDays(5, PartyNames[Person] + IsLostText);
      end;

    begin
      Choice := UUI.RandomInt(3);
      case Choice of
        0: FireInWagonEvent;
        1: OxWandersEvent;
        2: OxLostEvent;
      end;
    end;

    { 0x00320:0x1c72 }
    procedure InjuryEvent;
    var
      Msg: string[255];

      { 0x00320:0x14cd }
      procedure OxDiedInjuredEvent;
      begin
        Msg := OneOfTheOxen;
        Oxen := Oxen - 0.5;
        if Trunc(Oxen) = Oxen then
          Msg := Msg + HasDiedText
        else
          Msg := Msg + IsInjuredText;
        UUI.DrawMessagePanel(Msg, 0);
        UUI.WaitEnter;
        if Oxen = 0.0 then
        begin
          NoOxenFlag := 1;
          MissingPart := AnOxText;
        end;
        UUI.RestorePalette;
      end;

      { 0x00320:0x1711 }
      procedure BrokenWagonEvent;
      var
        Choice: Word;
        SavedX, SavedY: Integer;
        Success: Boolean;
        PartName: string[10];
      begin
        UpdateEnterPrompt(GameTick663);
        UImage.DrawImage(TravelOxImage, SmallRects[3], BaseWord2, BaseWord0 - SmallRects[3].D);
        if SoundFlag <> 0 then
        begin
          for SavedX := 8 downto 6 do
            UUI.PlayTone(EventIndex * 100, 50, (11 - SavedX) * 10, False);
        end;
        Choice := UUI.RandomInt(3);
        case Choice of
          0: PartName := WheelText;
          1: PartName := AxleText;
          2: PartName := TongueText;
        end;
        UUI.DrawResultPanel(8, BaseWord0 + 2, $137, BaseWord0 + $28);
        SavedX := CursorX;
        SavedY := CursorY;
        UUI.PascalText(CursorX, CursorY,
          UUI.WrapText($118,
            BrokenWagonText + PartName + WouldYouText + TryRepairText));
        GotoXY(((EditCursorX + 4) div 8) + 1, $0C);
        UUI.ReadLine(Answer);
        if QuitRequested <> 0 then
        begin
          UUI.RestorePalette;
          Exit;
        end;
        UUI.ClearRegion(SavedX, SavedY, $132, BaseWord0 + $22);
        Success := Random < 0.5;
        if (Answer = YesAnswer) and Success then
        begin
          UUI.PascalText(SavedX, SavedY,
            UUI.WrapText($118, RepairedText + PartName + DotText));
          UpdateEnterPrompt(GameTick662);
          UUI.WaitEnter;
        end
        else
        begin
          if not Success then
            Msg := WereUnableText;
          if Answer <> YesAnswer then
            Msg := DidNotText;
          UUI.PascalText(SavedX, SavedY,
            UUI.WrapText($118,
              YouText + Msg + RepairBrokenWagonText + PartName + MustReplaceText));
          NoOxenFlag := 0;
          case Choice of
            0:
              if SpareWheels > 0 then
                SpareWheels := SpareWheels - 1
              else
              begin
                MissingPart := AWheelText;
                NoOxenFlag := 1;
              end;
            1:
              if SpareAxles > 0 then
                SpareAxles := SpareAxles - 1
              else
              begin
                MissingPart := AnAxleText;
                NoOxenFlag := 1;
              end;
            2:
              if SpareTongues > 0 then
                SpareTongues := SpareTongues - 1
              else
              begin
                MissingPart := ATongueText;
                NoOxenFlag := 1;
              end;
          end;
          if NoOxenFlag = 0 then
            UUI.WaitEnter
          else
          begin
            UUI.WaitSpace;
            if QuitRequested <> 0 then
            begin
              UUI.RestorePalette;
              Exit;
            end;
            UUI.ClearRegion(SavedX, SavedY, $132, SavedY + $1A);
            UUI.PascalText(SavedX, SavedY,
              UUI.WrapText($118,
                SinceNoSpareText + PartName + MustTradeForOneText));
            UUI.WaitSpace;
          end;
        end;
        UUI.RestorePalette;
        if QuitRequested <> 0 then
          Exit;
        WaitDays(1);
        if NoOxenFlag = 0 then
        begin
          UUI.ClearRegion(BaseWord2, BaseWord0 - $23, $13F, BaseWord0 - $1E);
          UImage.DrawImage(TravelOxImage, SmallRects[0], BaseWord2, BaseWord0 - SmallRects[0].D);
        end;
      end;

      { 0x00320:0x1b71 }
      procedure BrokenLimbEvent;
      var
        Limb: Word;
        Person: Byte;
      begin
        Limb := UUI.RandomInt(2);
        UUI.SelectRandomPerson(Person);
        PartyIllness[Person] := Lo(Limb);
        PartyIllnessDays[Person] := 30;
        Msg := PartyNames[Person] + HasBrokenText;
        if Limb = 0 then
          Msg := Msg + ArmText
        else
          Msg := Msg + LegText;
        UUI.DrawMessagePanel(Msg, 0);
        UUI.WaitEnter;
        UUI.RestorePalette;
      end;

    begin
      if Random < 0.33 then
        BrokenWagonEvent
      else if Random < 0.5 then
        OxDiedInjuredEvent
      else
        BrokenLimbEvent;
    end;

    { 0x00320:0x1cdf }
    procedure FogHailEvent;
    var
      Text: string[27];
    begin
      if (CurrentLandmark > $B) and (WeatherSeverity < 5) then
      begin
        Text := HeavyFogText;
        if Random > 0.5 then
          LoseDays(1, Text)
        else
        begin
          UUI.DrawMessagePanel(Text, 0);
          UUI.WaitEnter;
          UUI.RestorePalette;
        end;
      end;
      if (CurrentLandmark < $B) and (WeatherSeverity > 4) then
      begin
        UImage.LoadImage(EventsPcc, EventImage);
        UImage.DrawImage(EventImage, SmallRects[8], $94, 0);
        UImage.FreeImage(EventImage);
        UUI.DrawMessagePanel(HailStormText, 0);
        UUI.WaitEnter;
        UUI.RestorePalette;
        if QuitRequested <> 0 then
          Exit;
        UUI.ClearRegion($94, 0, $BE, $11);
      end;
    end;

    { 0x00320:0x1df8 }
    procedure SevereStormEvent;
    var
      Text: string[27];
      I: Byte;
    begin
      if (WeatherSeverity = 2) or (WeatherSeverity = 3) then
        Exit;
      UImage.LoadImage(EventsPcc, EventImage);
      Text := SevereText;
      if WeatherSeverity < 2 then
      begin
        Text := Text + BlizzardText;
        ConditionFactor := ConditionFactor + 8.0;
        SetFillStyle(1, 3);
        Bar(0, BaseWord0 + 1, $13F, $72);
        UImage.DrawImage(EventImage, SmallRects[6], $94, 0);
      end
      else
      begin
        Text := Text + ThunderstormText;
        WeatherFactor := WeatherFactor + 1.0;
        for I := 1 to 4 do
        begin
          UImage.DrawImage(EventImage, SmallRects[9], $94, 0);
          if SoundFlag <> 0 then
            Delay(UUI.RandomInt($8C) + 100);
          UUI.ClearRegion($94, 0, $BE, $10);
          Delay(20);
          UImage.DrawImage(EventImage, SmallRects[9], $94, 0);
          if SoundFlag <> 0 then
            Delay(UUI.RandomInt($8C) + 100);
          Delay(20);
        end;
        for I := 1 to $50 do
        begin
          if SoundFlag <> 0 then
            Delay(UUI.RandomInt($82));
          Delay(5);
        end;
        NoSound;
      end;
      LoseDays(1, Text);
      UUI.ClearRegion($94, 0, $BE, $10);
      UImage.FreeImage(EventImage);
    end;

    { 0x00320:0x2046 }
    procedure WildFruitEvent;
    var
      ImageSizeVal: Word;
      Img: Pointer;
    begin
      if Food < $7BC then
        Food := Food + 20
      else
        Food := $7D0;
      ImageSizeVal := ImageSize(BaseWord2 - $2E, BaseWord0 - $12,
        BaseWord2 - $11, BaseWord0 - 1);
      GetMem(Img, ImageSizeVal);
      GetImage(BaseWord2 - $2E, BaseWord0 - $12, BaseWord2 - $11, BaseWord0 - 1, Img^);
      UImage.LoadImage(EventsPcc, EventImage);
      UImage.DrawImage(EventImage, SmallRects[5], BaseWord2 - $2E, BaseWord0 - $12);
      UImage.FreeImage(EventImage);
      UUI.DrawMessagePanel(FindWildFruitText, 0);
      UUI.WaitEnter;
      UUI.RestorePalette;
      Graph.PutImage(BaseWord2 - $2E, BaseWord0 - $12, Img^, 0);
      FreeMem(Img, ImageSizeVal);
      if QuitRequested <> 0 then
        Exit;
      DrawStatusLine;
    end;

    { 0x00320:0x267d }
    procedure NightEvent;
    var
      Pad: array[0..21] of Byte;
      Msg2, Msg1: string[255];
      SupplyRec: TSupplyRecord;
      ItemAmount, ItemKind, ItemCount: Integer;
      FoundFlag: Byte;

      { 0x00320:0x21a7 }
      procedure AbandonedWagonEvent;
      var
        I: Integer;
      begin
        Msg2 := AbandonedWagonText;
        Msg1 := '';
        for I := 1 to 5 do
        begin
          if Random < 0.5 then
          begin
            ItemAmount := UUI.RandomInt(3) + 1;
            if I = 2 then
              ItemAmount := ItemAmount * 21;
            if (I < 3) or (SupplyRec[I] + ItemAmount < 4.0) then
            begin
              SupplyRec[I] := SupplyRec[I] + ItemAmount;
              Msg1 := Msg1 + ThreeSpacesBreak + UUI.ResourceLossLine(I, ItemAmount);
              ItemCount := ItemCount + 1;
            end;
          end;
        end;
        if ItemCount = 2 then
          Msg2 := Msg2 + ItIsEmptyText + Msg1
        else
          Msg2 := Msg2 + WithFollowingText + Msg1;
      end;

      { 0x00320:0x23fb }
      procedure ThiefEvent;
      begin
        FoundFlag := 0;
        Msg2 := ThiefText;
        ItemKind := UUI.RandomInt(4);
        if ItemKind = 3 then
          ItemKind := 6;
        if SupplyRec[ItemKind] <= 0.0 then
          Exit;
        if SupplyRec[ItemKind] > 100.0 then
          ItemAmount := 100
        else
          ItemAmount := Round(SupplyRec[ItemKind]);
        ItemAmount := UUI.RandomInt(ItemAmount) + 1;
        SupplyRec[ItemKind] := SupplyRec[ItemKind] - ItemAmount;
        if SupplyRec[ItemKind] < 0.0 then
          SupplyRec[ItemKind] := 0.0;
        Msg2 := Msg2 + UUI.ResourceLossLine(ItemKind, ItemAmount) + DotText;
        UImage.LoadImage(EventsPcc, EventImage);
        UImage.DrawImage(EventImage, SmallRects[10], BaseWord2 + $56, BaseWord0 - $16);
        UImage.FreeImage(EventImage);
        FoundFlag := 1;
      end;

    begin
      FoundFlag := 1;
      ItemCount := 2;
      UUI.LoadResourceRecord(SupplyRec);
      if Random < 0.5 then
        AbandonedWagonEvent
      else
        ThiefEvent;
      if FoundFlag <> 0 then
      begin
        UUI.StoreResourceRecord(SupplyRec);
        UpdateEnterPrompt(GameTick663);
        UUI.DrawResultPanel($1A, BaseWord0 + 1, $126,
          BaseWord0 + $0B + ItemCount * 9);
        UUI.PascalText(CursorX - 4, CursorY, Msg2);
        UUI.WaitEnter;
        UUI.RestorePalette;
        if QuitRequested = 0 then
        begin
          if DialogStopped <> 0 then
            Exit;
          UUI.ClearRegion(BaseWord2 + $51, BaseWord0 - $17, $13F, BaseWord0);
        end;
      end;
    end;

    { 0x00320:0x2786 }
    procedure FoodWaterGrassEvent;
    begin
      if Random < 0.2 then
      begin
        TrailDelay := 20;
        UUI.DrawMessagePanel(BadWaterText, 0);
      end
      else if Random < 0.5 then
      begin
        TrailDelay := 10;
        UUI.DrawMessagePanel(VeryLittleWaterText, 0);
      end
      else
        UUI.DrawMessagePanel(InadequateGrassText, 0);
    end;

  begin
    if ConditionFactor > 30.0 then
      EventThreshold[0] := 1.0
    else
      EventThreshold[0] := 0.0;
    if WeatherFactor < 0.1 then
      EventThreshold[14] := 0.5
    else
      EventThreshold[14] := 0.0;
    EventThreshold[3] := Health / 1500.0 + 0.01;
    FlagA := (Tombstone.F0 = CurrentLandmark) and
      (Tombstone.F1 = NextLandmark) and
      (Tombstone.F2 > DistanceToNext);
    FlagB := (Tombstone.F0 = Tombstone.F1) and
      (Tombstone.F0 = CurrentLandmark) and
      (AtLandmarkFlag <> 0);
    if (FlagA or FlagB) and (Length(Tombstone.Name) > 0) then
      EventThreshold[4] := 1.0
    else
      EventThreshold[4] := 0.0;
    if Food = 0 then
      EventThreshold[5] := 0.05
    else
      EventThreshold[5] := 0.0;
    EventThreshold[6] := 0.0;
    if WeatherIndex > 7 then
      EventThreshold[6] := 1.0
    else if WeatherSeverity < 2 then
      EventThreshold[6] := 0.15;
    EventIndex := 0;
    repeat
      if Random < EventThreshold[EventIndex] then
        case EventIndex of
          0: SnowBoundEvent;
          1: SnakebiteEvent;
          2: ;
          3: UUI.RandomIllness;
          4: GravesiteEvent;
          5: IndiansFoodEvent;
          6: SevereStormEvent;
          7: FogHailEvent;
          8: InjuryEvent;
          9: LostTrailEvent;
          10: RoughTrailEvent;
          11: WildFruitEvent;
          12: LoseOxEvent;
          13: NightEvent;
          14: FoodWaterGrassEvent;
        else
          ;
        end;
      if (QuitRequested <> 0) or (AbortFlag <> 0) then
        Exit;
      EventIndex := EventIndex + 1;
    until (DialogStopped <> 0) or (EventIndex = 15);
  end;

  { 0x00320:0x2d16 }
  procedure ShowMap;
  var
    Pad: Word;
    Res: Word;

    { 0x00320:0x2ab6 }
    procedure DrawMapRoute;
    var
      I: Integer;
      X1, Y1, X2, Y2: Integer;
      Scale: Real;
      Pad: Word;
    begin
      SetColor(0);
      if VisitedCount > 0 then
        for I := 1 to VisitedCount - 1 do
        begin
          X1 := Landmarks[VisitedLandmarks[I - 1]].MapX;
          Y1 := Landmarks[VisitedLandmarks[I - 1]].MapY;
          X2 := Landmarks[VisitedLandmarks[I]].MapX;
          Y2 := Landmarks[VisitedLandmarks[I]].MapY;
          Line(X1, Y1, X2, Y2);
          Line(X1 - 1, Y1, X2 - 1, Y2);
        end;
      if DistanceToNext + MilesSinceLandmark > 0 then
      begin
        Scale := MilesSinceLandmark / (DistanceToNext + MilesSinceLandmark);
        X1 := Landmarks[CurrentLandmark].MapX;
        Y1 := Landmarks[CurrentLandmark].MapY;
        X2 := Landmarks[NextLandmark].MapX;
        Y2 := Landmarks[NextLandmark].MapY;
        X2 := Trunc(X1 + (X2 - X1) * Scale);
        Y2 := Trunc(Y1 + (Y2 - Y1) * Scale);
        Line(X1, Y1, X2, Y2);
        Line(X1 - 1, Y1, X2 - 1, Y2);
      end;
    end;

    { 0x00320:0x2ca2 }
    procedure SetMapMode(Mode: Word);
    var
      GraphMode, Driver, Err: Integer;
      Path: string[79];
    begin
      CloseGraph;
      if Mode = 1 then
      begin
        Driver := 1;
        GraphMode := 4;
        InitGraph(Driver, GraphMode, '');
        Err := GraphResult;
        Res := UFont.Initialize(1);
        Res := UPCX.OpenArchive(1);
      end
      else
        UImage.InitialiseGraphics;
    end;

  begin
    SetMapMode(1);
    if QuitRequested <> 0 then
      Exit;
    Res := UPCX.LoadMapScreen(CurrentArchiveName, MapFileName, 0, 0, 0);
    DrawMapRoute;
    UUI.WaitSpace;
    SetMapMode(2);
  end;

  { 0x00320:0x361a }
  procedure TravelDayOrLandmark;
  var
    MoveReal: Real;
    MilesToMove: Integer;
    InfoText: string[255];

    { 0x00320:0x2dbe }
    procedure TrailDivideMenu;
    var
      Choice: Byte;
    begin
      if Landmarks[CurrentLandmark].NextLandmark[2] = 0 then
        Choice := 1
      else
        repeat
          UUI.DrawResultPanel($0F, $43, $130, $96);
          UUI.PascalText(CursorX, CursorY,
            TrailDividesText + Landmarks[Landmarks[CurrentLandmark].NextLandmark[1]].Name +
            HeadForText + Landmarks[Landmarks[CurrentLandmark].NextLandmark[2]].Name +
            SeeMapText + LocationPrompt);
          GotoXY($19, $11);
          UUI.ReadChoice(1, 1, Choices123, Answer);
          UUI.RestorePalette;
          if QuitRequested <> 0 then
            Exit;
          Choice := UUI.ParseChoice(Answer);
          if Choice = 3 then
          begin
            ShowMap;
            if QuitRequested <> 0 then
              Exit;
            DrawStatusPanel;
          end;
        until Choice < 3;
      NextLandmark := Landmarks[CurrentLandmark].NextLandmark[Choice];
      DistanceToNext := Landmarks[CurrentLandmark].Distance[Choice];
      MilesSinceLandmark := 0;
    end;

    { 0x00320:0x2ff5 }
    procedure DallesMenu;
    var
      Toll: Real;
      Paid: Boolean;
    begin
      ClearDevice;
      UUI.InitScreen($14, HeaderTop);
      Paid := False;
      repeat
        UUI.HideCursor;
        UUI.PascalText(ScreenMargin - $0A, $37, DallesText + LocationPrompt);
        GotoXY($19, $12);
        UUI.ReadChoice(1, 1, Choices12, Answer);
        if QuitRequested <> 0 then
          Exit;
        if Answer = Choice1 then
          DallesRoute := 1
        else
        begin
          DallesRoute := 0;
          Toll := Trunc(Oxen + 0.5) * 0.5 + 5.0;
          UUI.HideCursor;
          UUI.PascalText(ScreenMargin - $0A, $4E,
            BarlowPayPrefix + UUI.FormatMoney(Toll, False) + BarlowPaySuffix);
          GotoXY($0A, $0D);
          UUI.ReadLine(Answer);
          if QuitRequested <> 0 then
            Exit;
          if Answer = YesAnswer then
          begin
            if Money >= Toll then
            begin
              Money := Money - Toll;
              Paid := True;
            end
            else
            begin
              UUI.PascalText(CursorX, CursorY, NotEnoughCashText);
              UUI.WaitSpace;
              if QuitRequested <> 0 then
                Exit;
            end;
          end;
        end;
      until Paid or (DallesRoute <> 0);
    end;

    { 0x00320:0x31df }
    procedure AnimateOxTeam;
    var
      I: Integer;
      XPos: Integer;
      YPos: Integer;
      Bmp: Pointer;
      StepThreshold: Integer;
      FrameWidth: Integer;
      Pad: Integer;
      ImageSizeVal: Word;
      PadByte: Byte;
      DustFlag: Boolean;
    begin
      FrameWidth := SceneRects[SceneTable[NextLandmark].A].C;
      YPos := BaseWord0 - SceneTable[NextLandmark].B -
        SceneRects[SceneTable[NextLandmark].A].D;
      DustFlag := False;
      TimerState := nil;
      UMem.SetInterruptVector($1C, NewTimerVector);
      for I := 0 to MilesToMove do
      begin
        StepThreshold :=
          Ord(I < MilesToMove) *
          (Ord(CurrentLandmark > 5) * 5 + RoughTrailFlag * $26) + 1;
        UImage.DrawImage(TravelOxImage, SmallRects[I mod 3],
          BaseWord2, BaseWord0 - BaseWord4);
        SetColor(0);
        Line(BaseWord2 + $20, BaseWord0 - $1F,
          BaseWord2 + $50, BaseWord0 - $1F);
        if DustFlag then
          Delay(50);
        DustFlag := False;
        if (UUI.RandomInt(50) < StepThreshold) and (I < MilesToMove) then
        begin
          DustFlag := True;
          ImageSizeVal := ImageSize(BaseWord2 + $20, BaseWord0 - $1E,
            BaseWord2 + $50, BaseWord0);
          GetMem(Bmp, ImageSizeVal);
          GetImage(BaseWord2 + $20, BaseWord0 - $1E,
            BaseWord2 + $50, BaseWord0, Bmp^);
          Line(BaseWord2 + $20, BaseWord0,
            BaseWord2 + $50, BaseWord0);
          Graph.PutImage(BaseWord2 + $20, BaseWord0 - $1F, Bmp^, 0);
          FreeMem(Bmp, ImageSizeVal);
        end;
        UUI.PollKeys(KeyChar, KeyScan);
        if QuitRequested <> 0 then
        begin
          UMem.SetInterruptVector($1C, OldTimerVector);
          Exit;
        end;
        if KeyChar = #13 then
        begin
          DialogStopped := 1;
          MilesToMove := I;
          UMem.SetInterruptVector($1C, OldTimerVector);
          Exit;
        end;
        XPos := BaseWord2 - 8 - FrameWidth - DistanceToNext * 2 + I * 2;
        XPos := XPos + Ord(Odd(XPos)) +
          Ord(SceneTable[NextLandmark].A = $0A);
        if XPos >= 0 then
          UImage.DrawImage(SceneryImage,
            SceneRects[SceneTable[NextLandmark].A], XPos, YPos);
        Delay($3C);
        TimerState := nil;
      end;
      UImage.DrawImage(TravelOxImage, SmallRects[0],
        BaseWord2, BaseWord0 - BaseWord4);
      UMem.SetInterruptVector($1C, OldTimerVector);
    end;

    { 0x00320:0x356a }
    procedure NoOxenCheck;
    begin
      if Oxen <= 0.0 then
      begin
        NoOxenFlag := 1;
        MissingPart := AnOxText;
        UUI.DrawResultPanel($24, $3F, $11A, $65);
        UUI.PascalText(CursorX, CursorY, UUI.WrapText($E0, NoOxenJourneyText));
        UUI.WaitSpace;
        UUI.RestorePalette;
        Exit;
      end;
    end;

  begin
    if AtLandmarkFlag <> 0 then
    begin
      TrailDivideMenu;
      if QuitRequested <> 0 then
        Exit;
      if (Pos(RiverText, Landmarks[CurrentLandmark].Name) > 0) and
         (RiverCrossed = 0) then
      begin
        URiver.RiverCrossing;
        RiverCrossed := 1;
        DistanceToNext := DistanceToNext - 1;
        TotalMiles := TotalMiles + 1;
        MilesSinceLandmark := 1;
        NextLandmark := CurrentLandmark + 1;
        if QuitRequested <> 0 then
          Exit;
      end;
      if CurrentLandmark = $10 then
      begin
        DallesMenu;
        if QuitRequested <> 0 then
          Exit;
        if DallesRoute <> 0 then
        begin
          if QuitRequested <> 0 then
            Exit;
          ClearDevice;
          if GraphicsColourFlag <> 0 then
            UImage.LoadAndShowImage(P16File, 0, 0)
          else
            UImage.LoadAndShowImage(P16File, $1E, 0);
          NextLandmark := $11;
          UArrival.HandleDalles;
          Exit;
        end;
      end;
      NoOxenCheck;
      if (QuitRequested <> 0) or (NoOxenFlag <> 0) then
        Exit;
      DrawStatusPanel;
      Str(DistanceToNext, InfoText);
      InfoText := FromText + Landmarks[CurrentLandmark].Name + ItIsText +
        InfoText + MilesToText + Landmarks[NextLandmark].Name + RiverDot;
      UUI.DrawResultPanel($24, BaseWord0 + 1, $11A, BaseWord0 + $27);
      UUI.PascalText(CursorX, CursorY, UUI.WrapText($E0, InfoText));
      UUI.WaitSpace;
      UUI.RestorePalette;
      if QuitRequested <> 0 then
        Exit;
    end
    else
      DrawStatusPanel;
    DialogStopped := 0;
    UpdateEnterPrompt(GameTick662);
    repeat
      Delay(300);
      UUI.PollKeys(KeyChar, KeyScan);
      if QuitRequested <> 0 then
      begin
        if DisplayModeFlag <> 0 then
          UUI.RestorePalette;
        Exit;
      end;
      DialogStopped := Ord(KeyChar = #13);
      if DialogStopped = 0 then
      begin
        if DisplayModeFlag <> 0 then
          UUI.RestorePalette;
        DailyUpdate;
        if QuitRequested <> 0 then
        begin
          if DisplayModeFlag <> 0 then
            UUI.RestorePalette;
          Exit;
        end;
        AtLandmarkFlag := 0;
        NoOxenCheck;
        if (DialogStopped <> 0) or (NoOxenFlag <> 0) or
           (AbortFlag <> 0) or (QuitRequested <> 0) then
        begin
          if DisplayModeFlag <> 0 then
            UUI.RestorePalette;
          Exit;
        end;
        UUI.AddDay(1);
        if QuitRequested <> 0 then
        begin
          if DisplayModeFlag <> 0 then
            UUI.RestorePalette;
          Exit;
        end;
        MoveReal := 1.0 - ConditionFactor / 40.0;
        if MoveReal < 0.0 then
          MoveReal := 0.0;
        MilesToMove := Trunc(
          MoveReal * (DailyMiles * (1.0 - 0.1 * IllnessCount)));
        if MilesToMove * 1.1 > DistanceToNext then
          MilesToMove := DistanceToNext;
        if DistanceToNext < MilesToMove then
          MilesToMove := DistanceToNext;
        if PromptShown = 0 then
          UpdateEnterPrompt(GameTick662);
        AnimateOxTeam;
        if QuitRequested <> 0 then
        begin
          if DisplayModeFlag <> 0 then
            UUI.RestorePalette;
          Exit;
        end;
        DistanceToNext := DistanceToNext - MilesToMove;
        TotalMiles := TotalMiles + MilesToMove;
        MilesSinceLandmark := MilesSinceLandmark + MilesToMove;
        RoughTrailFlag := 0;
        DrawStatusLine;
        if DialogStopped = 0 then
          Delay(500);
        MapShownFlag := Ord(DistanceToNext = 0);
      end;
    until (DialogStopped <> 0) or (MapShownFlag <> 0);
    if DisplayModeFlag <> 0 then
      UUI.RestorePalette;
    if QuitRequested = 0 then
      UpdateEnterPrompt(GameTick663);
  end;

  { 0x00320:0x3a82 }
  procedure ShowSuppliesScreen;
  var
    Img: Pointer;
  begin
    ClearDevice;
    UImage.LoadImage(SuppliesFile, Img);
    UImage.DrawImage(Img, SceneRects[0], $0A, $1C);
    UImage.DrawImage(Img, AllRects[3], $18, $4C);
    UImage.DrawImage(Img, AllRects[0], $1E, $83);
    UImage.DrawImage(Img, AllRects[1], $82, $72);
    UImage.DrawImage(Img, AllRects[2], $D2, $81);
    UImage.FreeImage(Img);
    UUI.ShowSupplies(ShowSuppliesFlag);
    UUI.WaitSpace;
  end;

  { 0x00320:0x3b68 }
  procedure MustTradePrompt;
  begin
    UUI.ClearRegion(0, $49, $13F, $C7);
    UUI.PascalText(ScreenMargin, $69,
      MustTradePrefix + MissingPart + MustTradeSuffix);
    UUI.WaitSpace;
  end;

  { 0x00320:0x3cb3 }
  procedure DrawTravelMenu;
  var
    Allowed: string[3];
  begin
    repeat
      if FirstMenuFlag = 0 then
      begin
        FirstMenuFlag := 1;
        TravelDayOrLandmark;
        if QuitRequested <> 0 then
          Exit;
      end
      else
      begin
        StatusColor := 3;
        ClearDevice;
        UUI.SetTextAttr(3, 0);
        if AtLandmarkFlag <> 0 then
          UUI.CenteredText(UUI.GetLocationName(Lo(CurrentLandmark)), $A0, 0);
        UUI.CenteredText(UUI.GetDateString, $A0, 9);
        SetFillStyle(1, 3);
        Bar(2, $1C, $136, $48);
        UUI.SetTextAttr(0, 3);
        UUI.PascalText($0E, $20,
          TravelWeatherLabel + UUI.WeatherName +
          TravelHealthLabel + UUI.HealthName +
          TravelPaceLabel + UUI.PaceName +
          TravelRationsLabel + UUI.RationName);
        UUI.SetTextAttr(3, 0);
        UUI.PascalText(2, $4E, YouMayText);
        UUI.PascalText($20, CursorY, TravelMenuItems);
        Allowed := Choices18;
        if AtLandmarkFlag <> 0 then
        begin
          UUI.PascalText(CursorX, CursorY, TalkToPeopleText);
          if AtFort then
          begin
            UUI.PascalText(CursorX, CursorY, BuySuppliesText);
            Allowed := Choices19;
          end;
        end
        else
          UUI.PascalText(CursorX, CursorY, HuntForFoodText);
        UUI.PascalText(2, $C0, LocationPrompt);
        GotoXY($16, $19);
        UUI.ReadChoice(1, 1, Allowed, Answer);
        if QuitRequested <> 0 then
          Exit;
        MenuChoice := UUI.ParseChoice(Answer);
        case MenuChoice of
          1:
            if NoOxenFlag <> 0 then
              MustTradePrompt
            else
              TravelDayOrLandmark;
          2: ShowSuppliesScreen;
          3: ShowMap;
          4: UArrival.ChangePace;
          5: UArrival.ChangeFoodRations;
          6: UArrival.RestPrompt;
          7: UArrival.TradeWithEmigrant;
          8:
            if AtLandmarkFlag <> 0 then
              UArrival.TalkToPeople
            else
            begin
              UHunt.HuntForFood;
              UUI.AddDay(0);
            end;
          9: UArrival.FortStore;
        end;
        if QuitRequested <> 0 then
          Exit;
      end;
    until (AbortFlag <> 0) or (MapShownFlag <> 0);
  end;

begin
  UImage.LoadImage(TravelOxFile, TravelOxImage);
  UImage.LoadImage(SceneryFile, SceneryImage);
  NoOxenFlag := 0;
  DallesRoute := 0;
  TrailDelay := 0;
  StatusColor := 3;
  RoughTrailFlag := 0;
  while (AbortFlag = 0) and (WinFlag = 0) do
  begin
    if (BetweenLandmarks <> 0) or (CurrentLandmark = 8) then
      UUI.ReadWriteTombstone(Tombstone, False);
    InitialiseTerrain;
    LandmarkArrivalPrompt;
    if QuitRequested <> 0 then
    begin
      UImage.FreeImage(SceneryImage);
      UImage.FreeImage(TravelOxImage);
      Exit;
    end;
    if (BetweenLandmarks <> 0) and (MilesSinceLandmark > 0) and
       (NextLandmark <> CurrentLandmark) then
      MilesPastLandmarkMessage;
    if QuitRequested <> 0 then
    begin
      UImage.FreeImage(SceneryImage);
      UImage.FreeImage(TravelOxImage);
      Exit;
    end;
    BetweenLandmarks := 0;
    DrawTravelMenu;
    if QuitRequested <> 0 then
    begin
      UImage.FreeImage(SceneryImage);
      UImage.FreeImage(TravelOxImage);
      Exit;
    end;
    if AbortFlag <> 0 then
      UArrival.HandleDeath;
    CurrentLandmark := NextLandmark;
    WinFlag := Ord((CurrentLandmark = $11) and (AbortFlag = 0));
  end;
  UImage.FreeImage(SceneryImage);
  UImage.FreeImage(TravelOxImage);
  if WinFlag <> 0 then
  begin
    ShowArrivalPicture;
    if QuitRequested <> 0 then
      Exit;
    UArrival.ArrivalInOregon;
  end;
  ClearDevice;
end;

end.
