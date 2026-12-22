#include "usetup.h"

#include <chrono>
#include <cstdint>
#include <random>

#include "lib/globals.h"
#include "lib/render.h"

namespace usetup
{
namespace
{
// --- Constants ----------------------------------------------------------
const char* const OccupationMenuText =
    "Many kinds of people made the\\trip to Oregon.\\\\You may:\\\\  1. Be a banker from Boston\\"
    "  2. Be a carpenter from Ohio\\  3. Be a farmer from Illinois\\  4. ";
const char* const FindOutDifferencesText = "Find out the differences\\between these choices\\";
const char* const OccupationsChoices = "1-4";
const char* const BankerDescription =
    "Traveling to Oregon isn't easy!\\But if you're a banker, you'll\\have more money for supplies\\"
    "and services than a carpenter\\or a farmer.\\";
const char* const OccupationPointsText =
    "However, the harder you have\\to try, the more points you\\deserve!  Therefore, the\\"
    "farmer earns the greatest\\number of points and the\\banker earns the least.";
const char* const NameChars = "A-Za-z '.-";
const char* const FamilyImageFile = "family.pcc";
const char* const WagonLeaderPrompt = "What is the first name of the\\wagon leader? ";
const char* const PartyPrompt = "What are the first names of the\\four other members in your party?\\\\";
const char* const NumberedLines = "1. \\2. \\3. \\4. \\5. ";
const char* const BackslashOnly = "\\";
const char* const EnterNamesHint = "(Enter names or press Enter)";
const char* const AreNamesCorrect = "Are these names correct? ";
const char* const NoAnswer = "N";
const char* const ChangeWhichName = "Change which name? ";
const char* const NameChoices = "1-5";
const char* const BlankName = "          ";
const char* const YesAnswer = "Y";
const char* const MonthIntroText =
    "It is 1848.  Your jumping off\\place for Oregon is Independence,\\Missouri.  You must decide which\\"
    "month to leave Independence.\\\\";
const char* const MonthMenuText =
    "   1. March\\   2. April\\   3. May\\   4. June\\   5. July\\   6. Ask for advice\\\\\\";
const char* const MonthChoices = "1-6";
const char* const PublicMeetingText =
    "You attend a public meeting held\\for \"folks with the California - \\Oregon fever.\"  You're told:\\";
const char* const MonthAdviceText =
    "If you leave too early, there\\won't be any grass for your\\oxen to eat.  If you leave too\\"
    "late, you may not get to Oregon\\before winter comes.  If you\\leave at just the right time,\\"
    "there will be green grass and\\the weather will still be cool.";
const char* const StoreIntroText = "Before leaving Independence you should buy equipment and supplies.  You have ";
const char* const StoreIntroCashText = " in cash, but you don't have";
const char* const StoreIntroEndText = " to spend it all now.";
const char* const StoreMessageText = "You can buy whatever you need at Matt's General Store.";
const char* const MattGreetingText =
    "Hello, I'm Matt.  So you're going\\to Oregon!  I can fix you up with\\what you need:";
const char* const MattList1Text = "- a team of oxen to pull\\  your wagon\\\\- clothing for both\\  summer and winter";
const char* const MattList2Text =
    "- plenty of food for the\\  trip\\\\- ammunition for your\\  rifles\\\\- spare parts for your\\  wagon";
const char* const BillSoFarText = "Bill so far: ";
const char* const OxenPromptText =
    "There are 2 oxen in a yoke;\\I recommend at least 3 yoke.\\I charge $40 a yoke.\\\\How many yoke do you\\want? ";
const char* const OxenChoices = "1-9";
const char* const FoodPromptText =
    "I recommend you take at\\least 200 pounds of food\\for each person in your\\family.  I see that you have\\"
    "5 people in all.  You'll need\\flour, sugar, bacon, and\\coffee.  My price is 20\\cents a pound.";
const char* const FoodQuestionText = "\\How many pounds of food do\\you want? ";
const char* const DigitChoices = "0-9";
const char* const FoodLimitText = "Your wagon may only carry\\2000 pounds of food.";
const char* const ClothingPromptText =
    "You'll need warm clothing in\\the mountains.  I recommend\\taking at least 2 sets of\\"
    "clothes per person.  Each\\set is $10.00.\\\\How many sets of clothes do\\you want? ";
const char* const AmmoPromptText =
    "I sell ammunition in boxes\\of 20 bullets.  Each box\\costs $2.00.\\\\How many boxes do you\\want? ";
const char* const SparePartPrompt = "How many wagon ";
const char* const QuestionMark = "? ";
const char* const SparePartLimitText = "Your wagon may only carry 3\\wagon ";
const char* const PeriodText = ".";
const char* const SparePartsIntroText =
    "It's a good idea to have a\\few spare parts for your\\wagon.  Here are the prices:\\";
const char* const WagonWheelLabel = "  wagon wheel  ";
const char* const WagonAxleLabel = "  wagon axle\\  wagon tongue\\";
const char* const SparePartsPrices = "- $10 each\\- $10 each\\- $10 each\\";
const char* const WheelsText = "wheels";
const char* const AxlesText = "axles";
const char* const TonguesText = "tongues";
const char* const StoreTitleText = "Matt's General Store\\Independence, Missouri\\";
const char* const StoreMenuText = "1. Oxen\\2. Food\\3. Clothing\\4. Ammunition\\5. Spare parts";
const char* const TotalsSeparator = "\\\\\\";
const char* const TotalsLabelsText = "      Total bill:\\\\\\Amount you have:";
const char* const WhichItemText = "\\Which item would you\\like to ";
const char* const LeaveStoreText = "\\\\Press SPACE BAR to\\leave store";
const char* const StoreChoices = "1-5";
const char* const NeedOxenWarning = "Don't forget, you'll need\\oxen to pull your wagon.";
const char* const ChangePrompt = "change?";
const char* const TooExpensiveText = "Okay, that comes to a total\\of ";
const char* const TooExpensiveMidText = ".  But I see that";
const char* const TooExpensiveHaveText = "\\you only have ";
const char* const TooExpensiveEndText = ".\\We'd better go over the\\list again.";
const char* const SuppliesImageFile = "supplies.pcc";
const char* const BuyPromptText = "buy?";
const char* const ReadyText =
    "Well then, you're ready\\to start.  Good luck!\\You have a long and\\difficult journey ahead\\of you.";
const char* const ContinueSavedPrompt = "Would you like to continue\\a saved game? ";
const char* const YesChoice = "Y";
const char* const EmptyPrefix = "";

// Turbo Pascal Val into the 16-bit Pascal scalars used by this unit.
void Val(const string& S, Integer& X, Word& Code)
{
  int Value = 0;
  int ErrorCode = 0;
  pascal::Val(S, Value, ErrorCode);
  X = static_cast<Integer>(Value);
  Code = static_cast<Word>(ErrorCode);
}

// Lo() for the 16-bit Integer values returned by ParseChoice.
Byte Lo(Integer Value)
{
  return static_cast<Byte>(static_cast<Word>(Value) & 0x00FF);
}

// SYSTEM.Random / SYSTEM.Randomize.
Real Random()
{
  return game.rngReal().toDouble();
}

void Randomize()
{
  if (render::headless)
    return;
  std::random_device rd;
  std::uint32_t seed = static_cast<std::uint32_t>(
      std::chrono::high_resolution_clock::now().time_since_epoch().count());
  seed ^= (static_cast<std::uint32_t>(rd()) << 1) ^ static_cast<std::uint32_t>(rd());
  if (seed == 0)
    seed = 1;
  game.setSeed(seed);
}
} // namespace

void StartNewTravel()
{
  using namespace graph;

  Word SpareWord;         // { bp-2 }
  Pointer SuppliesImage;  // { bp-6 }
  (void)SpareWord;

  // { 0x0d080:0x1f7c -- complete new-game setup. }
  auto NewGameSetup = [&]()
  {
    Integer I;  // { bp-2 }

    // { 0x0d080:0x01f2 -- choose an occupation. }
    auto ChooseOccupation = [&]()
    {
      Word Code;   // { bp-2 }
      Word Dummy;
      (void)Dummy;
      uui::InitScreen(FrameLeft, HeaderTop);
      do
      {
        uui::PascalText(ScreenMargin, BaseY + 0x12, OccupationMenuText);
        uui::PascalText(EndCursorX, EndCursorY, FindOutDifferencesText);
        uui::PascalText(ScreenMargin, CursorY, LocationPrompt);
        uui::ReadChoice(1, 1, OccupationsChoices, Answer);
        uui::HideCursor();
        if (QuitRequested != 0)
          return;
        Val(Answer, MenuChoice, Code);
        if (MenuChoice < 4)
        {
          Occupation = Lo(MenuChoice);
          switch (MenuChoice)
          {
            case 1:
              Money = 1600.0;
              break;
            case 2:
              Money = 800.0;
              break;
            case 3:
              Money = 400.0;
              break;
          }
          ClearDevice();
        }
        else
        {
          uui::PascalText(ScreenMargin, 0x22, BankerDescription);
          uui::PascalText(CursorX, CursorY, OccupationPointsText);
          uui::WaitSpace();
          uui::HideCursor();
          if (QuitRequested != 0)
            return;
        }
      } while (MenuChoice >= 4);
    };

    // { 0x0d080:0x04d0 -- enter family and party names. }
    auto InputFamilyNames = [&]()
    {
      Integer I;                    // { bp-2 }
      Word UnusedA;                 // { bp-4 }
      Integer NameIndex;            // { bp-6 }
      Integer J;                    // { bp-8 }
      Integer R;                    // { bp-0xa }
      Word UnusedB;                 // { bp-0xc }
      Integer K;                    // { bp-0xe }
      Byte Used[10];                // { bp-0x18..bp-0xf }
      string Response;              // { bp-0x118 }
      Byte ValidName;               // { bp-0x119 }
      (void)UnusedA;
      (void)UnusedB;

      // { 0x0d080:0x032e -- read and validate a party member name. }
      auto ReadName = [&]()
      {
        Integer Idx;  // { bp-2 }
        ValidName = 1;
        uui::ReadChoice(0, 10, NameChars, Answer);
        if (QuitRequested != 0)
          return;
        for (Idx = 1; Idx <= Length(Answer); ++Idx)
          if (Answer[Idx] != ' ')
            ValidName = 0;
        if (ValidName != 0)
          Answer[0] = '\0';
        if (Length(Answer) > 0)
          FamilyNames[NameIndex] = Answer;
      };

      uimage::LoadAndShowImage(FamilyImageFile, 0, 0);
      for (I = 0; I <= 9; ++I)
        Used[I] = 0;
      ValidName = 1;
      do
      {
        uui::PascalText(ScreenMargin - 2, 0x77, WagonLeaderPrompt);
        uui::ClearRegion(EndCursorX, EndCursorY, EndCursorX + 0x50, EndCursorY + 8);
        uui::ReadChoice(1, 10, NameChars, Answer);
        for (K = 1; K <= Length(Answer); ++K)
          if (Answer[K] != ' ')
            ValidName = 0;
      } while (ValidName != 0);
      if (QuitRequested != 0)
        return;
      FamilyNames[0] = Answer;
      uui::ClearRegion(0, 0x77, 0x13F, 0xC7);
      uui::PascalText(0, 0x77, PartyPrompt);
      uui::PascalText(1, 0x90, NumberedLines);
      uui::PascalText(0x19, 0x90, FamilyNames[0] + BackslashOnly);
      uui::CenteredText(EnterNamesHint, 0xA0, 0xBE);
      NameIndex = 0;
      do
      {
        NameIndex = NameIndex + 1;
        ReadName();
        if (QuitRequested != 0)
          return;
        uui::PascalText(0x19, EndCursorY, BackslashOnly);
      } while (!((NameIndex == 4) || (Length(Answer) == 0)));
      EndCursorY = EndCursorY - 9;
      if ((NameIndex <= 4) && (Length(Answer) == 0))
      {
        for (J = NameIndex; J <= 4; ++J)
        {
          do
          {
            R = uui::RandomInt(10);
          } while (Used[R] != 0);
          Used[R] = 1;
          FamilyNames[J] = SuggestedNames[R];
          uui::PascalText(EndCursorX, EndCursorY, FamilyNames[J] + BackslashOnly);
        }
      }
      do
      {
        uui::ClearRegion(0, 0xBD, 0x13F, 0xC7);
        uui::PascalText(0, 0xC0, AreNamesCorrect);
        uui::ReadLine(Response);
        if (QuitRequested != 0)
          return;
        if (Response == NoAnswer)
        {
          uui::ClearRegion(0, 0xC0, 0x13F, 0xC7);
          uui::PascalText(0, 0xC0, ChangeWhichName);
          uui::ReadChoice(1, 1, NameChoices, Answer);
          if (QuitRequested != 0)
            return;
          NameIndex = uui::ParseChoice(Answer) - 1;
          EndCursorX = 0x19;
          EndCursorY = NameIndex * 9 + 0x90;
          uui::SetTextPos(0x19, NameIndex * 9 + 0x90);
          uui::DrawFontText(BlankName);
          ReadName();
          if (Length(Answer) == 0)
          {
            uui::SetTextPos(0x19, NameIndex * 9 + 0x90);
            uui::DrawFontText(FamilyNames[NameIndex]);
          }
        }
      } while (Response != YesAnswer);
      ClearDevice();
    };

    // { 0x0d080:0x0a4f -- choose the starting month. }
    auto ChooseMonth = [&]()
    {
      do
      {
        uui::InitScreen(FrameLeft, 0xB5);
        uui::PascalText(ScreenMargin, 0x22, MonthIntroText);
        uui::PascalText(CursorX, CursorY, MonthMenuText + LocationPrompt);
        uui::ReadChoice(1, 1, MonthChoices, Answer);
        if (QuitRequested != 0)
          return;
        MenuChoice = uui::ParseChoice(Answer);
        ClearDevice();
        if (MenuChoice < 6)
          StartingMonth = MenuChoice + 2;
        else
        {
          uui::InitScreen(FrameLeft, HeaderTop);
          uui::PascalText(ScreenMargin, 0x25, PublicMeetingText);
          uui::PascalText(CursorX, CursorY, MonthAdviceText);
          uui::WaitSpace();
          if (QuitRequested != 0)
            return;
          ClearDevice();
        }
      } while (MenuChoice >= 6);
      StartYear = 0x738;
      CurrentDay = 1;
    };

    // { 0x0d080:0x1e78 -- run the store session for the new party. }
    auto StoreSession = [&]()
    {
      Byte Unused1[10];      // { bp-1..bp-0xa, original reserved locals }
      Real Costs[6];         // { bp-0x28..bp-0xb }  (Costs[1..5])
      Real TotalBill;        // { bp-0x2e }
      String<8> ItemPrompt;  // { bp-0x38 }
      Integer I;             // { bp-0x3a }
      (void)Unused1;

      // { 0x0d080:0x0cff -- draw the store intro screens and portrait. }
      auto StoreIntro = [&]()
      {
        Word IntroUnused;  // { bp-2 }
        (void)IntroUnused;
        uui::InitScreen(0x14, HeaderTop);
        uui::PascalText(0x1E, 0x52,
                        uui::WrapText(0x104, StoreIntroText + uui::FormatMoney(Money, false) + StoreIntroCashText +
                                                 StoreIntroEndText));
        uui::WaitSpace();
        if (QuitRequested != 0)
          return;
        uui::HideCursor();
        uui::PascalText(0x18, 0x5A, uui::WrapText(0x10E, StoreMessageText));
        uui::WaitSpace();
        if (QuitRequested != 0)
          return;
        ClearDevice();
        uimage::DrawImage(SuppliesImage, ImageRects[0], 0, 0x34);
        uui::PascalText(ScreenMargin, 0x14, MattGreetingText);
        uui::PascalText(StoreX + 8, 0x50, MattList1Text);
        uui::WaitSpace();
        if (QuitRequested != 0)
          return;
        uui::ClearRegion(StoreX, 0x42, 0x13F, 0xBF);
        uui::PascalText(StoreX + 8, 0x40, MattList2Text);
        uui::WaitSpace();
        if (QuitRequested != 0)
          return;
        uui::ClearRegion(StoreX, 0x2F, 0x13F, 0xBF);
        uui::ClearRegion(0, 0, 0x13F, 0x2F);
      };

      // { 0x0d080:0x0e90 -- display the running bill at the store counter. }
      auto ShowBill = [&]()
      {
        uui::SetTextPos(StoreX + 0x0A, 0xBF);
        uui::DrawFontText(BillSoFarText + uui::FormatMoney(TotalBill, false));
      };

      // { 0x0d080:0x0f5b -- buy oxen. }
      auto BuyOxen = [&]()
      {
        uimage::DrawImage(SuppliesImage, ImageRects[1], 0xA3, 0x83);
        uui::PascalText(StoreX + 0x0A, 0x3B, OxenPromptText);
        uui::ReadChoice(1, 1, OxenChoices, Answer);
        if (QuitRequested != 0)
          return;
        Costs[1] = uui::ParseChoice(Answer) * 40;
        OxenCount = uui::ParseChoice(Answer) * 2;
      };

      // { 0x0d080:0x1122 -- buy food. }
      auto BuyFood = [&]()
      {
        Integer Pounds;  // { bp-2 }
        Word SavedY;     // { bp-4 }
        do
        {
          uimage::DrawImage(SuppliesImage, ImageRects[5], 0xA0, 0x94);
          uui::PascalText(StoreX + 0x0A, 0x26, FoodPromptText);
          uui::PascalText(CursorX, CursorY, FoodQuestionText);
          SavedY = CursorY;
          uui::ReadChoice(1, 4, DigitChoices, Answer);
          if (QuitRequested != 0)
            return;
          Pounds = uui::ParseChoice(Answer);
          if (Pounds > 2000)
          {
            uui::ClearRegion(StoreX + 0x0A, 0x26, 0x13F, SavedY);
            uui::PascalText(StoreX + 0x0A, 0x3B, FoodLimitText);
            uui::WaitSpace();
            uui::ClearRegion(StoreX + 0x0A, 0x23, 0x13F, SavedY);
            if (QuitRequested != 0)
              return;
            ShowBill();
          }
        } while (Pounds > 2000);
        Costs[2] = Pounds * 0.2;
        FoodPounds = Pounds;
      };

      // { 0x0d080:0x12f0 -- buy clothing. }
      auto BuyClothing = [&]()
      {
        uimage::DrawImage(SuppliesImage, ImageRects[2], 0xA0, 0x91);
        uui::PascalText(StoreX + 0x0A, 0x29, ClothingPromptText);
        uui::ReadChoice(1, 2, DigitChoices, Answer);
        if (QuitRequested != 0)
          return;
        ClothingCount = Lo(uui::ParseChoice(Answer));
        Costs[3] = ClothingCount * 10;
      };

      // { 0x0d080:0x13e7 -- buy ammunition. }
      auto BuyAmmunition = [&]()
      {
        uimage::DrawImage(SuppliesImage, ImageRects[3], 0xA0, 0x8B);
        uui::PascalText(StoreX + 0x0A, 0x3B, AmmoPromptText);
        uui::ReadChoice(1, 2, DigitChoices, Answer);
        if (QuitRequested != 0)
          return;
        Costs[4] = uui::ParseChoice(Answer) * 2;
        Ammunition = uui::ParseChoice(Answer) * 20;
      };

      // { 0x0d080:0x16ad -- buy spare wagon parts. }
      auto BuySpareParts = [&]()
      {
        Word SavedEndX;    // { bp-2 }
        Word SavedX;       // { bp-4 }
        Word SavedEndY;    // { bp-6 }
        Word SavedY;       // { bp-8 }
        Integer SpareCount;  // { bp-0xa }

        // { 0x0d080:0x14be -- prompt for one kind of spare part. }
        auto BuyWagonPart = [&](TName18 PartName)
        {
          do
          {
            uui::PascalText(SavedX, SavedY, SparePartPrompt + PartName + QuestionMark);
            uui::ReadChoice(1, 1, DigitChoices, Answer);
            if (QuitRequested != 0)
              return;
            SpareCount = uui::ParseChoice(Answer);
            if (SpareCount > 3)
            {
              uui::ClearRegion(SavedX, SavedY, 0x13F, SavedY + 0x11);
              uui::PascalText(SavedX, SavedY, SparePartLimitText + PartName + PeriodText);
              uui::WaitSpace();
              if (QuitRequested != 0)
                return;
              ShowBill();
            }
            uui::ClearRegion(SavedX, SavedY, 0x13F, SavedY + 0x11);
          } while (SpareCount > 3);
        };

        uimage::DrawImage(SuppliesImage, ImageRects[4], 0xA0, 0x86);
        uui::PascalText(StoreX + 0x0A, 0x28, SparePartsIntroText);
        uui::PascalText(CursorX, CursorY, WagonWheelLabel);
        SavedEndX = EndCursorX;
        SavedEndY = EndCursorY;
        uui::PascalText(CursorX, CursorY, WagonAxleLabel);
        SavedX = CursorX;
        SavedY = CursorY;
        uui::PascalText(SavedEndX, SavedEndY, SparePartsPrices);
        BuyWagonPart(WheelsText);
        if (QuitRequested != 0)
          return;
        WheelParts = Lo(SpareCount);
        BuyWagonPart(AxlesText);
        if (QuitRequested != 0)
          return;
        AxleParts = Lo(SpareCount);
        BuyWagonPart(TonguesText);
        if (QuitRequested != 0)
          return;
        TongueParts = Lo(SpareCount);
        Costs[5] = (WheelParts + AxleParts + TongueParts) * 10;
      };

      // { 0x0d080:0x1938 -- main store layout, item loop and checkout. }
      auto OpenStore = [&]()
      {
        Boolean SpaceFlag;  // { bp-1 }
        Word I;             // { bp-4 }
        Word SavedY;        // { bp-6 }
        Word FillColour;    // { bp-8 }
        do
        {
          SpaceFlag = false;
          uui::ClearRegion(StoreX, 0, 0x13F, 0xC7);
          if (GraphicsColourFlag != 0)
            FillColour = 0x28;
          else
            FillColour = 2;
          SetFillStyle(1, FillColour);
          Bar(StoreX, 0, 0x13F, 2);
          Bar(StoreX, 0x2B, 0x13F, 0x2D);
          Bar(StoreX, 0x62, 0x13F, 0x64);
          uui::PascalText(StoreX + 0x18, 6, StoreTitleText);
          uui::PascalText(StoreX + 0x64, CursorY, uui::GetDateString() + BackslashOnly);
          SavedY = CursorY;
          uui::PascalText(StoreX + 0x0A, SavedY, StoreMenuText);
          TotalBill = 0.0;
          CursorY = SavedY;
          for (I = 1; I <= 5; ++I)
          {
            uui::PascalText(StoreX + 0x96, CursorY, uui::FormatMoney(Costs[I], true));
            TotalBill = TotalBill + Costs[I];
          }
          SavedY = CursorY + 9;
          uui::PascalText(CursorX, SavedY,
                          uui::FormatMoney(TotalBill, true) + TotalsSeparator + uui::FormatMoney(Money, true));
          uui::PascalText(StoreX + 0x0A, SavedY, TotalsLabelsText);
          uui::PascalText(StoreX + 0x12, CursorY + 1, WhichItemText + ItemPrompt + LeaveStoreText);
          if (ItemPrompt[1] == 'b')
            EndCursorX = 0xC5;
          else
            EndCursorX = 0xDD;
          EndCursorY = 0xA0;
          InputChar = 0x20;
          uui::ReadChoice(1, 1, StoreChoices, Answer);
          InputChar = 0x13;
          if (QuitRequested != 0)
            return;
          SpaceFlag = (KeyState & 4) > 0;
          if (SpaceFlag)
          {
            if (Costs[1] == 0.0)
            {
              uui::ClearRegion(StoreX, 0x82, 0x13F, 0xC7);
              uui::PascalText(StoreX + 0x0A, 0x82, NeedOxenWarning);
              uui::WaitSpace();
              if (QuitRequested != 0)
                return;
            }
            if (TotalBill > Money)
            {
              ItemPrompt = "change?";
              uui::ClearRegion(StoreX, 0x82, 0x13F, 0xC7);
              uui::PascalText(StoreX + 0x0A, 0x82,
                              TooExpensiveText + uui::FormatMoney(TotalBill, false) + TooExpensiveMidText +
                                  TooExpensiveHaveText + uui::FormatMoney(Money, false) + TooExpensiveEndText);
              uui::WaitSpace();
              if (QuitRequested != 0)
                return;
            }
          }
          if (!SpaceFlag)
          {
            uui::ClearRegion(StoreX, 0x19, 0x13F, 0xC7);
            Bar(StoreX, 0x19, 0x13F, 0x1B);
            ShowBill();
            MenuChoice = uui::ParseChoice(Answer);
            switch (MenuChoice)
            {
              case 1:
                BuyOxen();
                break;
              case 2:
                BuyFood();
                break;
              case 3:
                BuyClothing();
                break;
              case 4:
                BuyAmmunition();
                break;
              case 5:
                BuySpareParts();
                break;
            }
            if (QuitRequested != 0)
              return;
          }
        } while (!(SpaceFlag && (Costs[1] > 0.0) && (TotalBill <= Money)));
        Money = Money - TotalBill;
      };

      uimage::LoadImage(SuppliesImageFile, SuppliesImage);
      StoreIntro();
      if (QuitRequested != 0)
        return;
      ItemPrompt = "buy?";
      for (I = 1; I <= 5; ++I)
        Costs[I] = 0.0;
      OxenCount = 0.0;
      FoodPounds = 0;
      ClothingCount = 0;
      Ammunition = 0;
      WheelParts = 0;
      TongueParts = 0;
      AxleParts = 0;
      TotalBill = 0.0;
      OpenStore();
      uimage::FreeImage(SuppliesImage);
      if (QuitRequested != 0)
        return;
      uui::ClearRegion(StoreX, 0, 0x13F, 0xC7);
      uui::PascalText(StoreX + 0x0A, 0x40, ReadyText);
      uui::WaitSpace();
    };

    ClearDevice();
    ChooseOccupation();
    if (QuitRequested != 0)
      return;
    InputFamilyNames();
    if (QuitRequested != 0)
      return;
    ChooseMonth();
    if (QuitRequested != 0)
      return;
    StoreSession();
    if (QuitRequested != 0)
      return;

    Byte15E8 = 0;
    Byte15E9 = 0;
    Real15D8 = 0.0;
    CurrentLandmark = 0;
    Byte1610 = 1;
    if (StartingMonth < 4)
      RiverSeasonBase = Random() * 12.0;
    else
      RiverSeasonBase = 0.0;
    RiverVariation = (7 - StartingMonth) + Random();
    for (I = 0; I <= 0x11; ++I)
      Byte15F8[I] = 0;
    for (I = 0; I <= 4; ++I)
      Byte15DE[I] = 0;
    for (I = 0; I <= 4; ++I)
      Byte15E3[I] = 0;
    Byte160A = 0;
    Word160B = 0;
    TravelProgressFlag = 0;
    Real1611 = 0.0;
  };

  // { 0x0d080:0x20ee -- continue a saved game or start a new game. }
  auto LoadOrCreateGame = [&]()
  {
    Integer Slot;  // { bp-2 }
    Integer I;     // { bp-4 }
    uui::TSaveArray SavedGames;  // { bp-0x165c }
    uui::ReadGameRecords(SavedGames);
    if (SavedGames[0].Valid > 0)
    {
      uui::PascalText(0x10, 0x5F, ContinueSavedPrompt);
      uui::ReadLine(Answer);
      if (QuitRequested != 0)
        return;
      if (Answer == YesChoice)
      {
        if (SavedGames[1].Valid > 0)
          uui::SelectSavedGame(EmptyPrefix, Slot);
        else
          Slot = 0;
        if (QuitRequested != 0)
          return;
        CurrentSaveRecord = SavedGames[Slot];
        uui::ReadGameRecords(SavedGames);
        if (Slot < 39)
        {
          for (I = Slot; I <= 38; ++I)
            SavedGames[I] = SavedGames[I + 1];
        }
        SavedGames[39] = EmptySaveRecord;
        uui::WriteGameRecords(SavedGames);
      }
      else
        NewGameSetup();
    }
    else
      NewGameSetup();
  };

  Randomize();
  WaitAbortFlag = 0;
  Flag1587 = 0;
  uui::HideCursor();
  SetupStarted = 1;
  LoadOrCreateGame();
  if (QuitRequested != 0)
    return;
  Thresholds[1] = 0.007;
  Thresholds[2] = 0.0;
  Thresholds[7] = 0.06;
  Thresholds[9] = 0.02;
  Thresholds[12] = 0.01;
  Thresholds[13] = 0.02;
}

} // namespace usetup
