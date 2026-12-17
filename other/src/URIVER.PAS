unit URIVER;

{ Reconstructed from image module 0x04420.
  River crossings: menu, ford, caulk/float, ferry, Shoshoni guide, wait,
  information pages and river-screen status display. }

interface

procedure RiverCrossing;

implementation

uses Crt, Graph, UUI, UImage, UTravel;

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
  FerryOffer1 = 'The ferry operator says that he will charge you $5.00 and that you will have to wait' +
    ' ';
  FerryDays = ' days.  Are you ';
  FerryWilling = 'willing to do this? ';
  FerryNoMoney = 'You do not have enough money to pay for the ferry.';
  FerrySafe = 'The ferry got your party and wagon safely across.';
  FerryBrokeLoose = 'The ferry broke loose from moorings.  You lose:';
  SomeTrouble = 'Some trouble in crossing but nothing was lost.';
  GuideOffer1 = 'A Shoshoni guide says that he will take your wagon across the river in exchange for ';
  GuideSets = ' sets of clothing.\';
  GuideDontHave = 'You don''t have ';
  GuideSetsEnd = ' sets of clothing.';
  GuideAccept = 'Will you accept this\offer? ';
  GuideHelp = 'The Shoshoni guide will help you ';
  FordRiverText = 'ford the river.';
  FloatWagonText = 'float your wagon across.';
  CampNearRiver = 'You camp near the river for a day.';
  FordInfo = 'To ford a river means to pull your wagon across a shallow part of the river, with th' +
    'e oxen still attached.';
  CaulkInfo = 'To caulk the wagon means to seal it so that no water can get in.  The wagon can then' +
    ' be floated across like a boat.';
  FerryInfo = 'To use a ferry means to put your wagon on top of a flat boat that belongs to someone' +
    ' else.  The owner of the ferry will take your wagon across the river.';
  MustCross1 = 'You must cross the river in order to continue.  The river at this point is currently' +
    ' ';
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

var
  QuitRequested: Byte;       { DS:0x1520 }
  Choice: Word;              { DS:0x1554 }
  RiverWidth: Word;
  RiverDepth: Word;
  CurrentWeather: Byte;

{ 0x04420:0x02be -- attempt to ford the river. }
procedure FordRiver;
begin
  UUI.ClearPanel;
  { Roll crossing outcome from Weather/river state. }
  if RiverDepth > 3 then
  begin
    UUI.PascalText(0, 0, TooDeepToFord);
    LoseRiverSupplies(WagonTipped, LoseSuffix);
  end
  else if Random(100) < 20 then
  begin
    UUI.PascalText(0, 0, StuckMud);
    LoseDays(1);
  end
  else if Random(100) < 30 then
    UUI.PascalText(0, 0, MuddyNoStuck)
  else if Random(100) < 20 then
    UUI.PascalText(0, 0, RoughNoOverturn)
  else
    UUI.PascalText(0, 0, CrossSuccess);
  UUI.WaitSpace;
end;

{ 0x04420:0x0695 -- caulk the wagon and float it across. }
procedure FloatRiver;
begin
  UUI.ClearPanel;
  if RiverDepth * 2 < RiverWidth then
  begin
    UUI.PascalText(0, 0, TooShallow);
    UUI.PascalText(0, 0, ToFloatAcross);
  end
  else if Random(100) < 20 then
  begin
    UUI.PascalText(0, 0, TippedFloat);
    LoseRiverSupplies(WagonTipped, '.  You lose:');
  end
  else if Random(100) < 20 then
  begin
    UUI.PascalText(0, 0, PropsWet);
    LoseDays(1);
  end
  else
    UUI.PascalText(0, 0, NoTroubleFloat);
  UUI.WaitSpace;
end;

{ 0x04420:0x09ef -- take the ferry across. }
procedure FerryRiver;
var
  WaitDays: Word;
begin
  UUI.ClearPanel;
  if not FerryOperating then
  begin
    UUI.PascalText(0, 0, FerryClosed);
    UUI.WaitSpace;
    Exit;
  end;
  WaitDays := Random(5) + 1;
  UUI.PascalText(0, 0, FerryOffer1 + IntToStr(WaitDays) + FerryDays);
  UUI.PascalText(0, 0, FerryWilling);
  if not AskYesNo then Exit;
  if Money < 500 then
  begin
    UUI.PascalText(0, 0, FerryNoMoney);
    UUI.WaitSpace;
    Exit;
  end;
  Money := Money - 500;
  AddDays(WaitDays);
  if Random(100) < 10 then
  begin
    UUI.PascalText(0, 0, FerryBrokeLoose);
    LoseRiverSupplies(WagonTipped, LoseSuffix);
  end
  else if Random(100) < 20 then
    UUI.PascalText(0, 0, SomeTrouble)
  else
    UUI.PascalText(0, 0, FerrySafe);
  UUI.WaitSpace;
end;

{ 0x04420:0x0e2c -- hire a Shoshoni guide. }
procedure HireShoshoniGuide;
var
  NeededClothes: Word;
begin
  UUI.ClearPanel;
  NeededClothes := 2;
  UUI.PascalText(0, 0, GuideOffer1 + IntToStr(NeededClothes) + GuideSets);
  if Clothing < NeededClothes then
  begin
    UUI.PascalText(0, 0, GuideDontHave + IntToStr(NeededClothes) + GuideSetsEnd);
    UUI.WaitSpace;
    Exit;
  end;
  UUI.PascalText(0, 0, GuideAccept);
  if not AskYesNo then Exit;
  Clothing := Clothing - NeededClothes;
  UUI.PascalText(0, 0, GuideHelp);
  if RiverDepth > 2 then
    UUI.PascalText(0, 0, FloatWagonText)
  else
    UUI.PascalText(0, 0, FordRiverText);
  UUI.WaitSpace;
end;

{ 0x04420:0x1090 -- camp near the river for one day. }
procedure WaitAtRiver;
begin
  UUI.PascalText(0, 0, CampNearRiver);
  LoseDays(1);
  UUI.WaitSpace;
end;

{ 0x04420:0x126f -- ford / caulk / ferry information pages. }
procedure RiverInformation;
begin
  ClearDevice;
  UUI.WrappedText(10, 10, 300, FordInfo);
  UUI.WaitSpace;
  UUI.WrappedText(10, 10, 300, CaulkInfo);
  UUI.WaitSpace;
  UUI.WrappedText(10, 10, 300, FerryInfo);
  UUI.WaitSpace;
end;

{ 0x04420:0x1321 -- display river image / animation for float.pcc. }
procedure PlayRiverAnimation;
begin
  DrawImageResource('float.pcc', 0, 0);
  { Animation frames and sound are driven by the original timer loop. }
  WaitTimer(500);
end;

{ 0x04420:0x18bb -- draw river status and menu. }
procedure DrawRiverScreen;
begin
  ClearDevice;
  UUI.WrappedText(0, 0, 300,
    MustCross1 + IntToStr(RiverWidth) + FeetAcross +
    IntToStr(RiverDepth) + FeetDeep);
  UUI.PascalText(0, 0, WeatherLabel + GetWeatherName(CurrentWeather));
  UUI.PascalText(0, 0, RiverWidthLabel + IntToStr(RiverWidth) + FeetSlash);
  UUI.PascalText(0, 0, RiverDepthLabel + IntToStr(RiverDepth) + FeetSlash);
  UUI.PascalText(0, 0, YouMayLabel);
  UUI.PascalText(0, 0, MenuOptionsStart);
  UUI.PascalText(0, 0, TakeFerry);
  UUI.PascalText(0, 0, HireIndian);
  UUI.PascalText(0, 0, WaitOption);
  UUI.PascalText(0, 0, InfoOption);
end;

{ 0x04420:0x0000 -- river crossing main loop. }
procedure RiverCrossing;
begin
  repeat
    DrawRiverScreen;
    UUI.ReadChoice('123456', Choice);
    case Choice of
      1: FordRiver;
      2: FloatRiver;
      3: FerryRiver;
      4: HireShoshoniGuide;
      5: WaitAtRiver;
      6: RiverInformation;
    end;
  until CrossingComplete or QuitRequested;
end;

end.
