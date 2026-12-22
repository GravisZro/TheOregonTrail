#include "uriver.h"

#include "lib/globals.h"
#include "lib/render.h"

namespace uriver
{

// ---------------------------------------------------------------------------
// String constants (URIVER.PAS implementation constants).
// ---------------------------------------------------------------------------
static const string CrossSuccess = "You made the crossing successfully.";
static const string StuckMud = "You become stuck in the mud.  Lose 1 day.";
static const string MuddyNoStuck = "It was a muddy crossing, but you did not get stuck.";
static const string RoughNoOverturn = "It was a rough crossing, but you did not overturn.";
static const string WagonTipped = "The wagon tipped over";
static const string LostNothing = " but you did not lose anything.";
static const string LoseSuffix = ".  You lose:";
static const string SuppliesWet = "Your supplies got wet.  Lose 1 day.";
static const string TooDeepToFord = "The river is too deep to ford.  You lose:";
static const string TooShallow = "The river is too shallow";
static const string ToFloatAcross = "to float across.";
static const string NoTroubleFloat = "You had no trouble floating the wagon across.";
static const string TippedFloat = "The wagon tipped over while floating.  You lose:";
static const string FerryClosed = "The ferry is not operating today because the river is too shallow.";
static const string FerryOffer1 =
    "The ferry operator says that he will charge you $5.00 and that you will "
    "have to wait ";
static const string FerryDays = " days.  Are you ";
static const string FerryWilling = "willing to do this? ";
static const string YesAnswer = "Y";
static const string FerryNoMoney = "You do not have enough money to pay for the ferry.";
static const string NoAnswer = "N";
static const string FerrySafe = "The ferry got your party and wagon safely across.";
static const string FerryBrokeLoose = "The ferry broke loose from moorings.  You lose:";
static const string SomeTrouble = "Some trouble in crossing but nothing was lost.";
static const string GuideOffer1 =
    "A Shoshoni guide says that he will take your wagon across the river in e"
    "xchange for ";
static const string GuideSets = " sets of clothing.\\";
static const string GuideDontHave = "You don't have ";
static const string GuideSetsEnd = " sets of clothing.";
static const string GuideAccept = "Will you accept this\\offer? ";
static const string GuideNoAnswer = "N";
static const string GuideHelp = "The Shoshoni guide will help you ";
static const string FordRiverText = "ford the river.";
static const string FloatWagonText = "float your wagon across.";
static const string CampNearRiver = "You camp near the river for a day.";
static const string FordInfo =
    "To ford a river means to pull your wagon across a shallow part of the ri"
    "ver, with the oxen still attached.";
static const string CaulkInfo =
    "To caulk the wagon means to seal it so that no water can get in.  The wa"
    "gon can then be floated across like a boat.";
static const string FerryInfo =
    "To use a ferry means to put your wagon on top of a flat boat that belong"
    "s to someone else.  The owner of the ferry will take your wagon across t"
    "he river.";
static const string FloatImageFile = "float.pcc";
static const string MustCross1 =
    "You must cross the river in order to continue.  The river at this point "
    "is currently ";
static const string FeetAcross = " feet across, and ";
static const string FeetDeep = " feet deep in the middle.";
static const string WeatherLabel = "Weather: ";
static const string RiverWidthLabel = "\\River width: ";
static const string FeetSlash = " feet\\";
static const string RiverDepthLabel = "River depth: ";
static const string YouMayLabel = "You may:\\";
static const string MenuOptionsStart = "1. attempt to ford the river\\2. caulk the wagon and float it across";
static const string TakeFerry = "3. take a ferry across";
static const string HireIndian = "3. hire an Indian to help";
static const string WaitOption = ". wait to see if conditions improve";
static const string InfoOption = ". get more information";
static const string ChoicePrefix = "1-";

void RiverCrossing()
{
  Byte Weather;             // bp-1
  Integer RiverWidth;       // bp-4
  Real RiverDepth;          // bp-0A
  Real Danger;              // bp-10
  String<10> DepthStr;      // bp-1C
  String<10> WidthStr;      // bp-28
  String<255> MessageText;  // bp-128
  String<255> LossText;     // bp-228
  Byte ChoiceChar;          // bp-229
  Boolean CanTakeFerry;     // bp-22A
  Boolean CanHireGuide;     // bp-22B
  Boolean CrossingDone;     // bp-22C
  Char CrossingMode;        // bp-22D

  // 0x04420:0x0000 -- calculate the river's depth, width and danger.
  auto UpdateRiverConditions = [&]()
  {
    RiverDepth = Trunc((RiverInfo[Weather].DepthBase + 2.0 * RiverVariation) * 10.0 + 0.5) / 10.0;
    RiverWidth = static_cast<Integer>(Trunc(RiverInfo[Weather].WidthBase + 15.0 * RiverVariation));
    Danger = RiverInfo[Weather].RiskBase + RiverVariation;
    Str(RiverWidth, WidthStr);
    Str(RiverDepth, DepthStr, 3, 1);
    if (DepthStr[1] == ' ')
      Delete(DepthStr, 1, 1);
  };

  // 0x04420:0x02be -- attempt to ford the river.
  auto FordRiver = [&](Byte Factor)
  {
    CrossingMode = '\0';
    CrossingDone = true;
    MessageText = CrossSuccess;
    if (RiverDepth >= 2.5)
      goto DeepFord;
    switch (RiverInfo[Weather].ForDHazard)
    {
      case 0:
        goto FordDone;
      case 1:
      {
        if (game.rngReal().toDouble() < 0.4 / Factor)
        {
          MessageText = StuckMud;
          uui::AddDay(0);
        }
        else
          MessageText = MuddyNoStuck;
        goto FordDone;
      }
      case 2:
      {
        MessageText = RoughNoOverturn;
        if (game.rngReal().toDouble() < 0.16 / Factor)
        {
          MessageText = WagonTipped;
          LossText = uui::LoseSupplies(game.rngReal().toDouble() * 0.3 + 0.1);
          if (Length(LossText) == 0)
            MessageText = MessageText + " but you did not lose anything.";
          else
            MessageText = MessageText + ".  You lose:";
        }
        goto FordDone;
      }
    }

  DeepFord:
    if (RiverDepth < 3.0)
    {
      MessageText = SuppliesWet;
      uui::AddDay(0);
    }
    else
    {
      LossText = uui::LoseSupplies(RiverDepth / (Factor * 10)) +
                 uui::LoseOxen((RiverDepth - 1.0) / (Factor * 10)) +
                 uui::DrownPeople((RiverDepth - 2.5) / (Factor * 10));
      if (Length(LossText) > 0)
        MessageText = TooDeepToFord;
    }
  FordDone:;
  };

  // 0x04420:0x0695 -- caulk the wagon and float it across.
  auto FloatRiver = [&](Byte Factor)
  {
    Real TipProbability;
    if (RiverDepth < 1.5)
    {
      uui::HideCursor();
      uui::CenteredText(TooShallow, 0xA0, 0x5A);
      uui::CenteredText(ToFloatAcross, 0xA0, 0x63);
      uui::WaitSpace();
      return;
    }

    uui::AddDay(0);
    CrossingMode = '\1';
    CrossingDone = true;
    MessageText = NoTroubleFloat;
    if (RiverDepth > 2.5)
      TipProbability = Danger / (Factor * 20);
    else
      TipProbability = 0.0;

    if (game.rngReal().toDouble() < TipProbability)
      LossText = uui::LoseSupplies((0.4 + Danger) / (Factor * 20)) +
                 uui::DrownPeople((RiverDepth - 3.0) / (Factor * 15));

    if (Length(LossText) > 0)
      MessageText = TippedFloat;
  };

  // 0x04420:0x09ef -- take the ferry across.
  auto FerryRiver = [&]()
  {
    Integer WaitDays;
    Integer WaitIndex;
    Real Risk;
    if (RiverDepth < 2.5)
    {
      uui::HideCursor();
      uui::PascalText(ScreenMargin, 0x50, uui::WrapText(0xC8, FerryClosed));
      uui::WaitSpace();
      return;
    }

    WaitDays = static_cast<Integer>(uui::RandomInt(5) + 2);
    Str(WaitDays, Answer);
    MessageText = uui::WrapText(0xEB, FerryOffer1 + Answer + FerryDays + FerryWilling);
    uui::HideCursor();
    uui::PascalText(ScreenMargin + 8, 0x4C, MessageText);
    crt::GotoXY(0x0C, 0x0F);
    uui::ReadLine(Answer);
    if (QuitRequested != 0)
      return;

    if (Answer == YesAnswer)
    {
      if (Money < 5.0)
      {
        uui::HideCursor();
        uui::PascalText(ScreenMargin, 0x46, uui::WrapText(0xDC, FerryNoMoney));
        uui::WaitSpace();
        return;
      }
    }
    if (Answer == NoAnswer)
      return;

    CrossingDone = true;
    CrossingMode = '\2';
    Money = Money - 5.0;

    WaitIndex = 0;
    while ((WaitIndex < WaitDays) && (WaitAbortFlag == 0))
    {
      render::animationDelay(500);
      uui::AddDay(0);
      uui::ClearRegion(0, 9, 0x13F, 0x13);
      uui::CenteredText(uui::GetDateString(), 0xA0, 9);
      render::present();
      WaitIndex = WaitIndex + 1;
    }

    UpdateRiverConditions();

    Risk = 0.0;
    if (Danger > 5.0)
      Risk = 0.05;
    if (Danger > 10.0)
      Risk = 0.1;

    if (game.rngReal().toDouble() >= Risk)
      MessageText = FerrySafe;
    else
    {
      LossText = uui::LoseSupplies(0.8) + uui::LoseOxen(0.5) + uui::DrownPeople(0.2);
      if (Length(LossText) > 0)
        MessageText = FerryBrokeLoose;
      else
        MessageText = SomeTrouble;
    }
  };

  // 0x04420:0x0e2c -- hire a Shoshoni guide.
  auto HireGuide = [&]()
  {
    Integer NeededClothes;
    NeededClothes = static_cast<Integer>(uui::RandomInt(2) + 2);
    Str(NeededClothes, Answer);
    MessageText = uui::WrapText(0xEB, GuideOffer1 + Answer + GuideSets);
    uui::HideCursor();
    uui::PascalText(ScreenMargin + 4, 0x4A, MessageText);

    if (ClothingCount < NeededClothes)
    {
      uui::PascalText(CursorX, CursorY, uui::WrapText(0xEB, GuideDontHave + Answer + GuideSetsEnd));
      uui::WaitSpace();
      return;
    }

    uui::PascalText(CursorX, CursorY, GuideAccept);
    crt::GotoXY(0x0D, 0x11);
    uui::ReadLine(Answer);
    if (QuitRequested != 0)
      return;
    if (Answer == GuideNoAnswer)
      return;

    ClothingCount = static_cast<Byte>(ClothingCount - NeededClothes);
    MessageText = GuideHelp;
    if (RiverDepth < 2.5)
      MessageText = MessageText + FordRiverText;
    else
      MessageText = MessageText + FloatWagonText;

    uui::HideCursor();
    uui::PascalText(ScreenMargin, 0x46, uui::WrapText(0xEB, MessageText));
    uui::WaitSpace();
    if (QuitRequested != 0)
      return;

    if (RiverDepth < 2.5)
      FordRiver(5);
    else
      FloatRiver(5);
  };

  // 0x04420:0x1090 -- wait/camp near the river for a day.
  auto WaitAtRiver = [&]()
  {
    uui::CenteredText(CampNearRiver, 0xA0, 0x64);
    uui::WaitSpace();
    uui::AddDay(0);
    uui::ClearRegion(0, 9, 0x13F, 0x11);
    uui::CenteredText(uui::GetDateString(), 0xA0, 9);
    UpdateRiverConditions();
  };

  // 0x04420:0x126f -- ford, caulk and ferry information pages.
  auto ShowRiverInformation = [&]()
  {
    uui::HideCursor();
    uui::PascalText(ScreenMargin, 0x50, uui::WrapText(0xE4, FordInfo));
    uui::WaitSpace();
    if (QuitRequested != 0)
      return;

    uui::HideCursor();
    uui::PascalText(ScreenMargin, 0x50, uui::WrapText(0xE4, CaulkInfo));
    uui::WaitSpace();
    if (QuitRequested != 0)
      return;

    uui::HideCursor();
    uui::PascalText(ScreenMargin, 0x4B, uui::WrapText(0xE4, FerryInfo));
    uui::WaitSpace();
  };

  // 0x04420:0x1321 -- draw the crossing animation and result text.
  auto PlayCrossingAnimation = [&]()
  {
    Word LineCount;
    Word X1, X2, Y1, Y2;
    Word CurX, CurY;
    Word I;
    Word SpareWord;  // reserved local word in original frame
    Word DelayTime;
    Pointer AnimImage;
    Word FillColor, LineColor;
    (void)SpareWord;
    if (GraphicsColourFlag != 0)
    {
      FillColor = 0x85;
      LineColor = 0xC7;
    }
    else
    {
      FillColor = 1;
      LineColor = 0;
    }

    uimage::LoadImage(FloatImageFile, AnimImage);
    graph::ClearDevice();

    X1 = 0x50;
    Y1 = 0x19;
    X2 = 0xF0;
    Y2 = 0x96;
    uui::DrawRiverShape(X1, Y1, X2, Y2, 3);
    X2 = static_cast<Word>(X2 - 5);
    Y2 = static_cast<Word>(Y2 - 4);
    graph::SetFillStyle(1, FillColor);
    graph::Bar(X1 + 5, Y1 + 4, X2, Y2);
    X1 = static_cast<Word>(X2 - 0x68);
    Y1 = Y2;
    Y2 = static_cast<Word>(Y2 - 0x34);
    graph::SetColor(LineColor);
    CurX = X1;
    CurY = Y2;
    for (I = 0; I <= 0x33; ++I)
    {
      CurX = CurX + 2;
      CurY = CurY + 1;
      graph::Line(CurX, Y1, X2, CurY);
      graph::PutPixel(CurX - 1, Y1, LineColor);
    }

    switch (CrossingMode)
    {
      case '\0':
        uimage::DrawImage(AnimImage, AnimRects[0], 0x7E, 0x6E - AnimRects[0].D);
        break;
      case '\1':
        uimage::DrawImage(AnimImage, AnimRects[1], 0x7E, 0x6E - AnimRects[1].D);
        break;
      case '\2':
        uimage::DrawImage(AnimImage, AnimRects[2], 0x7C, 0x6E - AnimRects[2].D);
        break;
    }

    render::animationDelay(1000);
    graph::SetColor(FillColor);
    for (I = 0; I <= 0x33; ++I)
    {
      X1 = X1 + 2;
      Y2 = Y2 + 1;
      graph::Line(X1, Y1, X2, Y2);
      graph::PutPixel(X1 - 1, Y1, FillColor);
      render::animationDelay(50);
    }

    DelayTime = static_cast<Word>((RiverWidth - 0x96) * 4);
    if (Length(LossText) > 0)
      DelayTime = static_cast<Word>(uui::RandomInt(DelayTime));
    render::animationDelay(DelayTime);

    if (Length(LossText) == 0)
    {
      X1 = 0x55;
      Y1 = 0x1D;
      X2 = X1;
      Y2 = Y1;
      graph::SetColor(LineColor);
      graph::PutPixel(X1, Y1, LineColor);
      for (I = 0; I <= 0x39; ++I)
      {
        X2 = X2 + 2;
        Y1 = Y1 + 1;
        graph::PutPixel(X2 - 1, Y2, LineColor);
        graph::Line(X1, Y1, X2, Y2);
        render::animationDelay(50);
      }
    }

    if (Length(LossText) > 0)
    {
      if ((CrossingMode == '\2') || (CrossingMode == '\1'))
      {
        graph::SetFillStyle(1, FillColor);
        graph::Bar(0x5A, 0x23, 0xE6, 0x8C);
        uimage::DrawImage(AnimImage, AnimRects[3], 0x7E, 0x6E - AnimRects[3].D);
        uui::LossAnimation();
      }
      else
      {
        X1 = 0x6E;
        Y1 = 0x5F;
        X2 = 0xC8;
        Y2 = 0x78;
        for (I = 0; I <= 0x16; ++I)
        {
          Y1 = Y1 - 1;
          Y2 = Y2 - 1;
          graph::SetColor(FillColor);
          graph::Line(X1, Y1, X2, Y2);
          render::animationDelay(0x3C);
        }
      }
    }

    render::animationDelay(0x2BC);

    MessageText = uui::WrapText(0xC8, MessageText);
    LineCount = static_cast<Word>(uui::CountLines(MessageText) + 1);
    if (Length(LossText) > 0)
      LineCount = static_cast<Word>(LineCount + uui::CountLines(LossText));
    uui::DrawResultPanel(0x32, static_cast<Word>(0x43 - LineCount), 0x10E,
                         static_cast<Word>(LineCount * 8 + 0x4E));
    uui::PascalText(CursorX, CursorY, MessageText);
    if (Length(LossText) > 0)
      uui::PascalText(static_cast<Word>(CursorX + 0x18), CursorY, LossText);
    uui::WaitSpace();
    uui::RestorePalette();
    uimage::FreeImage(AnimImage);
    if (QuitRequested != 0)
      return;
    render::animationDelay(0x384);
  };

  graph::ClearDevice();
  uui::InitScreen(0x16, HeaderTop);
  uui::CenteredText(uui::GetLocationName(static_cast<Byte>(CurrentLandmark)), 0xA0, 0);
  uui::CenteredText(uui::GetDateString(), 0xA0, 9);

  switch (CurrentLandmark)
  {
    case 1:
      Weather = 0;
      break;
    case 2:
      Weather = 1;
      break;
    case 9:
      Weather = 2;
      break;
    case 12:
      Weather = 3;
      break;
  }

  CanTakeFerry = (Weather == 0) || (Weather == 2);
  CanHireGuide = Weather == 3;

  UpdateRiverConditions();

  MessageText = MustCross1 + string(WidthStr) + FeetAcross + string(DepthStr) + FeetDeep;
  uui::PascalText(ScreenMargin, 0x50, uui::WrapText(0xE4, MessageText));
  uui::WaitSpace();
  if (QuitRequested != 0)
    return;

  CrossingDone = false;
  MessageText = "";
  LossText = "";
  DrownedCount = 0;

  while (!CrossingDone)
  {
    uui::HideCursor();
    uui::PascalText(4, 0x2D, string("Weather: ") + string(uui::WeatherName()) + "\\River width: " +
                                      string(WidthStr) + " feet\\" + "River depth: " + string(DepthStr) +
                                      " feet\\");
    uui::PascalText(4, CursorY - 2, YouMayLabel);
    uui::PascalText(4, CursorY - 2, MenuOptionsStart);
    if (CanTakeFerry)
      uui::PascalText(4, CursorY, TakeFerry);
    if (CanHireGuide)
      uui::PascalText(4, CursorY, HireIndian);
    if (CanTakeFerry || CanHireGuide)
      ChoiceChar = Ord('4');
    else
      ChoiceChar = Ord('3');
    uui::PascalText(4, CursorY, string(Chr(ChoiceChar)) + WaitOption);
    ChoiceChar = static_cast<Byte>(ChoiceChar + 1);
    uui::PascalText(4, CursorY, string(Chr(ChoiceChar)) + InfoOption);
    uui::PascalText(4, 0x98, LocationPrompt);
    crt::GotoXY(0x16, 0x14);
    uui::ReadChoice(1, 1, ChoicePrefix + Chr(ChoiceChar), Answer);
    uui::HideCursor();
    if (QuitRequested != 0)
      return;

    MenuChoice = static_cast<Word>(uui::ParseChoice(Answer));
    switch (MenuChoice)
    {
      case 1:
        FordRiver(1);
        break;
      case 2:
        FloatRiver(1);
        break;
      case 3:
      {
        if (CanTakeFerry)
          FerryRiver();
        if (CanHireGuide)
          HireGuide();
        if ((!CanTakeFerry) && (!CanHireGuide))
          WaitAtRiver();
        break;
      }
      case 4:
        if (CanTakeFerry || CanHireGuide)
          WaitAtRiver();
        else
          ShowRiverInformation();
        break;
      case 5:
        ShowRiverInformation();
        break;
    }

    if (QuitRequested != 0)
      return;
  }

  PlayCrossingAnimation();
  TravelProgressFlag = 1;
  TravelEventFlag = 0;
}

} // namespace uriver
