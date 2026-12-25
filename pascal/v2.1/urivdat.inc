type
  TClipRect = UImage.TClipRect;

  TRiverInfo = record
    DepthBase: Integer;
    WidthBase: Integer;
    RiskBase: Integer;
    ForDHazard: Integer;
    ExtraValue: Integer;
  end;

const
  CrossSuccess = 'You made the crossing successfully.';
  StuckMud = 'You become stuck in the mud.  Lose 1 day.';
  MuddyNoStuck = 'It was a muddy crossing, but you did not get stuck.';
  RoughNoOverturn = 'It was a rough crossing, but you did not overturn.';
  WagonTipped = 'The wagon tipped over';
  LostNothing = ' but you did not lose anything.';
  LoseSuffix = '.  You lose:';
  SuppliesWet = 'Your supplies got wet.  Lose 1 day.';
  TooDeepToFord = 'The river is too deep to ford.  You lose:';
  TooShallow = 'The river is too shallow';
  ToFloatAcross = 'to float across.';
  NoTroubleFloat = 'You had no trouble floating the wagon across.';
  TippedFloat = 'The wagon tipped over while floating.  You lose:';
  FerryClosed = 'The ferry is not operating today because the river is too shallow.';
  FerryOffer1 = 'The ferry operator says that he will charge you $5.00 and that you will ' +
    'have to wait ';
  FerryDays = ' days.  Are you ';
  FerryWilling = 'willing to do this? ';
  YesAnswer = 'Y';
  FerryNoMoney = 'You do not have enough money to pay for the ferry.';
  NoAnswer = 'N';
  FerrySafe = 'The ferry got your party and wagon safely across.';
  FerryBrokeLoose = 'The ferry broke loose from moorings.  You lose:';
  SomeTrouble = 'Some trouble in crossing but nothing was lost.';
  GuideOffer1 = 'A Shoshoni guide says that he will take your wagon across the river in e' +
    'xchange for ';
  GuideSets = ' sets of clothing.\';
  GuideDontHave = 'You don''t have ';
  GuideSetsEnd = ' sets of clothing.';
  GuideAccept = 'Will you accept this\offer? ';
  GuideNoAnswer = 'N';
  GuideHelp = 'The Shoshoni guide will help you ';
  FordRiverText = 'ford the river.';
  FloatWagonText = 'float your wagon across.';
  CampNearRiver = 'You camp near the river for a day.';
  FordInfo = 'To ford a river means to pull your wagon across a shallow part of the ri' +
    'ver, with the oxen still attached.';
  CaulkInfo = 'To caulk the wagon means to seal it so that no water can get in.  The wa' +
    'gon can then be floated across like a boat.';
  FerryInfo = 'To use a ferry means to put your wagon on top of a flat boat that belong' +
    's to someone else.  The owner of the ferry will take your wagon across t' +
    'he river.';
  FloatImageFile = 'float.pcc';
  MustCross1 = 'You must cross the river in order to continue.  The river at this point ' +
    'is currently ';
  FeetAcross = ' feet across, and ';
  FeetDeep = ' feet deep in the middle.';
  WeatherLabel = 'Weather: ';
  RiverWidthLabel = '\River width: ';
  FeetSlash = ' feet\';
  RiverDepthLabel = 'River depth: ';
  YouMayLabel = 'You may:\';
  MenuOptionsStart = '1. attempt to ford the river\2. caulk the wagon and float it across';
  TakeFerry = '3. take a ferry across';
  HireIndian = '3. hire an Indian to help';
  WaitOption = '. wait to see if conditions improve';
  InfoOption = '. get more information';
  ChoicePrefix = '1-';
  RiverInfo: array[0..3] of TRiverInfo = (
    (DepthBase: 1; WidthBase: 600; RiskBase: 3;
     ForDHazard: 0; ExtraValue: 3),
    (DepthBase: 1; WidthBase: 220; RiskBase: 2;
     ForDHazard: 1; ExtraValue: 2),
    (DepthBase: 20; WidthBase: 400; RiskBase: 5;
     ForDHazard: 2; ExtraValue: 12),
    (DepthBase: 6; WidthBase: 1000; RiskBase: 7;
     ForDHazard: 2; ExtraValue: 9)
  );
  AnimRects: array[0..3] of TClipRect = (
    (A: 92; B: 4; C: 76; D: 42),
    (A: 168; B: 4; C: 56; D: 38),
    (A: 4; B: 5; C: 80; D: 51),
    (A: 8; B: 71; C: 64; D: 30)
  );

var
  PositionedText: UUI.TPositionedText absolute UUI.LocGlobals;
  { Shared data-segment variables used by this unit. }
  QuitRequested: Byte absolute UInit.QuitRequested;
  Answer: string absolute UInit.Answer;
  MenuChoice: Word absolute UInit.MenuChoice;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  CurrentLandmark: Word absolute UInit.CurrentLandmark;
  RiverVariation: Real absolute UInit.WeatherFactor;
  WaitAbortFlag: Byte absolute UInit.AbortFlag;
  ClothingCount: Byte absolute UInit.ClothingCount;
  Money: Real absolute UInit.Money;
  DrownedCount: Word absolute UInit.DrownedCount;
  GraphicsColorFlag: Byte absolute UInit.GraphicsColorFlag;
  TravelProgressFlag: Word absolute UInit.MilesSinceLandmark;
  TravelEventFlag: Byte absolute UInit.AtLandmarkFlag;
