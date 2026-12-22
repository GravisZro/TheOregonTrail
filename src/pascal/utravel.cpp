#include "pascal/utravel.h"

#include <fstream>
#include <string>
#include <vector>

#include "asset_loader.h"
#include "globals.h"
#include "pascal/uarrival.h"
#include "pascal/uhunt.h"
#include "pascal/uriver.h"
#include "render.h"

namespace utravel
{

// ---------------------------------------------------------------------------
// Local helpers for the UUI/UImage/Graph calls that bridge.h does not expose.
// They are implemented over the existing render::/assets/sound API and the
// shared DS block.
// ---------------------------------------------------------------------------

// System.Random: the same PRNG the UUI bridge uses for RandomInt.
static Real Random()
{
  return game.rngReal().toDouble();
}

// Graph.SetFillPattern
static void SetFillPattern(const FillPatternType& Pattern, Word Color)
{
  (void)Pattern;
  graph::SetFillStyle(1, Color);
}

// Graph.Line, but routed to the 640x200 CGA map surface while the map is up.
static void Line(int X1, int Y1, int X2, int Y2)
{
  if (!render::cgaMode)
  {
    graph::Line(X1, Y1, X2, Y2);
    return;
  }
  int DX = std::abs(X2 - X1), SX = X1 < X2 ? 1 : -1;
  int DY = -std::abs(Y2 - Y1), SY = Y1 < Y2 ? 1 : -1;
  int Err = DX + DY;
  for (;;)
  {
    render::cgaSet(X1, Y1, 0);
    if ((X1 == X2) && (Y1 == Y2))
      break;
    int E2 = 2 * Err;
    if (E2 >= DY)
    {
      Err = Err + DY;
      X1 = X1 + SX;
    }
    if (E2 <= DX)
    {
      Err = Err + DX;
      Y1 = Y1 + SY;
    }
  }
}

// Turbo Pascal GetImage/PutImage heap buffers.
struct TImageHeader
{
  int16_t X1, Y1, X2, Y2;
};

static Word ImageSize(int X1, int Y1, int X2, int Y2)
{
  int W = X2 - X1 + 1;
  int H = Y2 - Y1 + 1;
  if (W < 0)
    W = 0;
  if (H < 0)
    H = 0;
  return static_cast<Word>(W * H + sizeof(TImageHeader));
}

static void GetMem(Pointer& P, Word Size)
{
  P = std::malloc(Size);
}

static void FreeMem(Pointer& P, Word Size)
{
  (void)Size;
  std::free(P);
  P = nullptr;
}

static void GetImage(int X1, int Y1, int X2, int Y2, void* Dest)
{
  TImageHeader Header;
  Header.X1 = static_cast<int16_t>(X1);
  Header.Y1 = static_cast<int16_t>(Y1);
  Header.X2 = static_cast<int16_t>(X2);
  Header.Y2 = static_cast<int16_t>(Y2);
  std::memcpy(Dest, &Header, sizeof Header);
  uint8_t* Dst = static_cast<uint8_t*>(Dest) + sizeof Header;
  int W = X2 - X1 + 1;
  int H = Y2 - Y1 + 1;
  for (int Y = 0; Y < H; ++Y)
    for (int X = 0; X < W; ++X)
    {
      int SX = X1 + X;
      int SY = Y1 + Y;
      uint8_t Pixel = 0;
      if ((SX >= 0) && (SX < SCR_W) && (SY >= 0) && (SY < SCR_H))
        Pixel = render::fb[SY * SCR_W + SX];
      Dst[Y * W + X] = Pixel;
    }
}

static void PutImage(int X, int Y, const void* Src, int Op)
{
  (void)Op;
  TImageHeader Header;
  std::memcpy(&Header, Src, sizeof Header);
  const uint8_t* SrcPixels = static_cast<const uint8_t*>(Src) + sizeof Header;
  int W = Header.X2 - Header.X1 + 1;
  int H = Header.Y2 - Header.Y1 + 1;
  for (int Row = 0; Row < H; ++Row)
    for (int Col = 0; Col < W; ++Col)
    {
      int DX = X + Col;
      int DY = Y + Row;
      if ((DX >= 0) && (DX < SCR_W) && (DY >= 0) && (DY < SCR_H))
        render::fb[DY * SCR_W + DX] = SrcPixels[Row * W + Col];
    }
}

// Graph.CloseGraph / InitGraph / GraphResult (CGAHI map mode).
static void CloseGraph()
{
  if (render::cgaMode)
  {
    render::cgaMode = false;
    render::present();
  }
}

static void InitGraph(Integer& Driver, Integer& GraphMode, const string& Path)
{
  (void)Driver;
  (void)GraphMode;
  (void)Path;
  render::cgaMode = true;
  render::cgaClear(0);
}

static Integer GraphResult()
{
  return 0;
}

// UFont.Initialize / UPCX.OpenArchive (no separate archive in the port).
static Word Initialize(int Mode)
{
  (void)Mode;
  return 0;
}

static Word OpenArchive(int Mode)
{
  (void)Mode;
  return 0;
}

// UPCX.LoadMapScreen
static Word LoadMapScreen(const string& Archive, const string& FileName, int X, int Y, int Flags)
{
  (void)Archive;
  (void)FileName;
  (void)X;
  (void)Y;
  (void)Flags;
  const IndexedImage* Map = assets.image("MAP");
  if (!Map)
    return 1;
  render::cgaMode = true;
  render::cgaClear(0);
  for (int Row = 0; (Row < 200) && (Row < Map->height); ++Row)
    for (int Col = 0; (Col < 640) && (Col < Map->width); ++Col)
      render::cgaSet(Col, Row, Map->pixels[static_cast<std::size_t>(Row) * Map->width + Col] != 0);
  return 0;
}

// The URiver/UArrival translations are separate units; these keep the same
// call sites until they are linked in.
static void RiverCrossing() {}
static void HandleDalles() {}
static void ChangePace() {}
static void ChangeFoodRations() {}
static void RestPrompt() {}
static void TradeWithEmigrant() {}
static void TalkToPeople() {}
static void FortStore() {}
static void HandleDeath() {}
static void ArrivalInOregon() {}

// ---------------------------------------------------------------------------

void TravelTheTrail()
{
  Pointer TravelOxImage, SceneryImage;
  Byte PromptShown;
  Byte StatusColor;
  Byte DallesRoute;
  Byte RiverCrossed;
  ShortInt RoughTrailFlag;
  Byte SpareByte;
  (void)SpareByte;

   // 0x00320:0x0005
    auto AtFort = [&]() -> Boolean
    {
      Boolean Result;
      Result = (AtLandmarkFlag != 0) &&
               ((CurrentLandmark == 0) || (Pos(FortText, Landmarks[CurrentLandmark].Name) > 0));
      return Result;
    };

     // 0x00320:0x0051
      auto DailyMiles = [&]() -> Real
      {
        Real T;
        Real Result;
        T = Oxen / 4.0;
        if (T > 1.0)
          T = 1.0;
        Result = ((Landmarks[CurrentLandmark].Field0 * T) * (Pace + 2)) / 2.0;
        return Result;
      };

       // 0x00320:0x011d
        auto ShowArrivalPicture = [&]()
        {
          String<12> FileName;
          std::ifstream SongFile; // Text
          String<255> SongLine;   // string[255]
          Integer I;
          Word Pad;
          Word Status;
          (void)Pad;

          graph::ClearDevice();
          Str(CurrentLandmark, FileName);
          FileName = "P" + FileName + ".PCC";
          if (QuitRequested != 0)
            return;
          if (GraphicsColourFlag != 0)
            uimage::LoadAndShowImage(FileName, 0, 0);
          else
            uimage::LoadAndShowImage(FileName, 0x1E, 0);
          graph::SetFillStyle(1, 3);
          graph::Bar(0x3C, 0xA6, 0x104, 0xBB);
          graph::SetColor(0);
          Line(0x3C, 0xBB, 0x3C, 0xA5);
          Line(0x3C, 0xA5, 0x104, 0xA5);
          Line(0x104, 0xA5, 0x104, 0xBB);
          uui::SetTextAttr(0, 3);
          uui::CenteredText(uui::GetLocationName(static_cast<Byte>(CurrentLandmark)), 0xA0, 0xA9);
          uui::CenteredText(uui::GetDateString(), 0xA0, 0xB2);
          uui::SetTextAttr(3, 0);
          crt::GotoXY(1, 1);
          do
          {
            // {$I-} Reset(SongFile); {$I+}
            SongFile.open("songs.txt");
            Status = static_cast<Word>(SongFile.is_open() ? 1 : 3);
          } while (!((Status == 1) || (Status == 3)));
          if (Status != 3)
          {
            for (I = 0; I <= CurrentLandmark; ++I)
            {
              std::string LineText;
              std::getline(SongFile, LineText);
              SongLine = LineText;
            }
            SongFile.close();
          }
          uui::ClearRegion(0, 0xBE, 0x13F, 0xC7);
          crt::GotoXY(1, 0x19);
          uui::PascalTextXY(0x37, 0xC0, PressSpacePrompt);
          if (Status != 3)
          {
            do
            {
              uui::PlayMusicAndWait(SongLine, CrSpaceKeys, SongKey);
            } while (!((SongKey > '\0') || (QuitRequested != 0)));
          }
          else
            uui::ReadChoice(0, 0, SpaceCrKeys, Answer);
        };

         // 0x00320:0x03a6
          auto LandmarkArrivalPrompt = [&]()
          {
            string Reply;
            FirstMenuFlag = 1;
            if (BetweenLandmarks == 0)
            {
              uui::DrawResultPanel(0x24, BaseWord0 + 1, 0x11A, BaseWord0 + 0x27);
              uui::PascalText(CursorX, CursorY,
                         uui::WrapText(0xE4, YouAreNowAt + Landmarks[CurrentLandmark].Name + LookAroundText));
              if (EditCursorX < 0xFA)
                crt::GotoXY(Trunc((EditCursorX + 6) / 8.0 + 1.5), 0x0D);
              else
                crt::GotoXY(6, 0x0D);
              uui::ReadLine(Reply);
              uui::RestorePalette();
              if (QuitRequested != 0)
                return;
              if (Reply == NoAnswer)
                FirstMenuFlag = 0;
            }
            if (FirstMenuFlag != 0)
              ShowArrivalPicture();
            if (QuitRequested != 0)
              return;
            VisitedLandmarks[VisitedCount] = static_cast<Byte>(CurrentLandmark);
            VisitedCount = static_cast<Byte>(VisitedCount + 1);
          };

           // 0x00320:0x04d4
            auto InitialiseTerrain = [&]()
            {
              switch (CurrentLandmark)
              {
                case 0:
                case 1:
                case 2:
                  TerrainZone = 0;
                  break;
                case 3:
                case 4:
                case 5:
                  TerrainZone = 1;
                  break;
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                  TerrainZone = 2;
                  break;
                case 11:
                case 12:
                case 13:
                  TerrainZone = 3;
                  break;
                case 14:
                case 15:
                case 16:
                case 17:
                  TerrainZone = 4;
                  break;
              }
              WeatherIndex = Trunc((uui::GetTemperature() + 10) / 20.0);
              WeatherSeverity = WeatherIndex;
              AtLandmarkFlag = 1;
              EventRandom = static_cast<Integer>(uui::RandomInt(3));
              if (TerrainZone > 2)
              {
                EventThreshold[8] = 0.07;
                EventThreshold[10] = 0.05;
              }
              else
              {
                EventThreshold[8] = 0.04;
                EventThreshold[10] = 0.0;
              }
              if ((Month > 4) && (Month < 0x0A))
                EventThreshold[11] = 0.04;
              else
                EventThreshold[11] = 0.0;
              RiverCrossed = 0;
              MapShownFlag = 0;
            };

             // 0x00320:0x0655
              auto MilesPastLandmarkMessage = [&]()
              {
                String<10> DistStr;
                String<10> NextStr;
                graph::ClearDevice();
                uui::InitScreen(SecondMargin, HeaderTop);
                Str(MilesSinceLandmark, DistStr);
                if (MilesSinceLandmark == 1)
                  DistStr = JustText;
                else
                  DistStr = DistStr + MilesText;
                Str(DistanceToNext, NextStr);
                if (DistanceToNext == 1)
                  NextStr = NextStr + MileText;
                else
                  NextStr = NextStr + MilesText;
                uui::PascalText(0x1E, 0x46,
                           uui::WrapText(0x104, YourPartyNow + DistStr + PastText +
                                                   Landmarks[CurrentLandmark].Name + NextLandmarkIs +
                                                   Landmarks[NextLandmark].Name + CommaSpace + NextStr + AwayText));
                uui::WaitSpace();
                AtLandmarkFlag = 0;
              };

               // 0x00320:0x080d
                auto UpdateEnterPrompt = [&](Byte Minute)
                {
                  if (Minute == GameTick662)
                  {
                    uui::ClearRegion(0, 0x73, 0x13F, 0x7F);
                    uui::CenteredText(PressEnterPrompt, 0xA0, 0x75);
                    PromptShown = 1;
                  }
                  else
                  {
                    graph::SetFillStyle(1, 3);
                    graph::Bar(0, 0x73, 0x13F, 0x7F);
                    PromptShown = 0;
                  }
                };

                 // 0x00320:0x088e
                  auto DrawStatusLine = [&]()
                  {
                    String<18> NumStr;
                    Word Color1, Color2;
                    if (GraphicsColourFlag != 0)
                    {
                      Color1 = 0xC4;
                      Color2 = 0x6A;
                    }
                    else
                    {
                      Color1 = 1;
                      Color2 = 1;
                    }
                    if (DisplayModeFlag == 0)
                    {
                      if (ConditionFactor >= 1.0)
                      {
                        if (StatusColor != 0)
                        {
                          graph::SetFillStyle(1, 3);
                          graph::Bar(0, BaseWord0 + 1, 0x13F, 0x72);
                        }
                        StatusColor = 0;
                      }
                      if ((ConditionFactor < 1.0) && (WeatherFactor <= 0.2))
                      {
                        if (StatusColor != 2)
                        {
                          graph::SetFillStyle(1, Color1);
                          if (GraphicsColourFlag == 0)
                            SetFillPattern(FillPatternData, Color1);
                          graph::Bar(0, BaseWord0 + 1, 0x13F, 0x72);
                        }
                        StatusColor = 2;
                      }
                      if ((ConditionFactor < 1.0) && (WeatherFactor > 0.2))
                      {
                        if (StatusColor != 1)
                        {
                          graph::SetFillStyle(1, Color2);
                          graph::Bar(0, BaseWord0 + 1, 0x13F, 0x72);
                        }
                        StatusColor = 1;
                      }
                    }
                    graph::SetFillStyle(1, 3);
                    graph::Bar(0xA8, 0x80, 0x13F, 0xBC);
                    crt::Delay(50);
                    uui::SetTextAttr(0, 3);
                    CursorY = 0x84;
                    uui::PascalText(0xA8, CursorY, uui::GetDateString());
                    uui::PascalText(CursorX, CursorY, uui::WeatherName());
                    uui::PascalText(CursorX, CursorY, uui::HealthName());
                    Str(Food, NumStr);
                    uui::PascalText(CursorX, CursorY, NumStr + PoundsText);
                    Str(DistanceToNext, NumStr);
                    uui::PascalText(CursorX, CursorY, NumStr + MilesText);
                    Str(TotalMiles, NumStr);
                    uui::PascalText(CursorX, CursorY, NumStr + MilesText);
                    uui::SetTextAttr(3, 0);
                  };

                   // 0x00320:0x0bd4
                    auto DrawStatusPanel = [&]()
                    {
                      Word ImageIndex;

                       // 0x00320:0x0b47
                        auto CenterAtCursor = [&](string S)
                        {
                          CursorX = static_cast<Word>(0xA0 - uui::StringWidth(S));
                          uui::PascalText(CursorX, CursorY, S);
                        };

                        StatusColor = 3;
                        DisplayModeFlag = 0;
                        graph::ClearDevice();
                        if (CurrentLandmark < 5)
                          ImageIndex = 1;
                        else
                          ImageIndex = 2;
                        uimage::DrawImage(SceneryImage, SceneRects[ImageIndex], 0, 0x10);
                        uimage::DrawImage(TravelOxImage, SmallRects[0], BaseWord2, BaseWord0 - BaseWord4);
                        graph::SetFillStyle(1, 3);
                        graph::Bar(0, 0x73, 0x13F, 0xBC);
                        DrawStatusLine();
                        uui::SetTextAttr(0, 3);
                        CursorY = 0x84;
                        CenterAtCursor(DateLabel);
                        CenterAtCursor(WeatherLabel);
                        CenterAtCursor(HealthLabel);
                        CenterAtCursor(FoodLabel);
                        CenterAtCursor(NextLandmarkLabel);
                        CenterAtCursor(MilesTraveledLabel);
                        uui::SetTextAttr(3, 0);

                       };
                       // 0x00320:0x0ccd
                        auto WaitDays = [&](Byte Days)
                        {
                          Byte I;
                          UpdateEnterPrompt(GameTick663);
                          I = 1;
                          crt::Delay(1000);
                          while (I <= Days)
                          {
                            uui::AddDay(0);
                            DrawStatusLine();
                            crt::Delay(650);
                            I = static_cast<Byte>(I + 1);
                          }
                        };

                         // 0x00320:0x27f3
                          auto DailyUpdate = [&]()
                          {
                            Byte EventIndex;
                            Boolean FlagA, FlagB;
                            Byte Spare;
                            Pointer EventImage;

                            (void)Spare;
                            (void)EventImage;

                             // 0x00320:0x0d35
                              auto LoseDays = [&](Byte Count, string Msg)
                              {
                                Integer N;
                                String<10> NumStr;
                                N = static_cast<Integer>(uui::RandomInt(Count)) + 1;
                                Str(N, NumStr);
                                Msg = Msg + LoseText + NumStr + DayText;
                                if (N > 1)
                                  Msg = Msg + DaysText;
                                else
                                  Msg = Msg + DotText;
                                uui::DrawMessagePanel(Msg, 0);
                                WaitDays(static_cast<Byte>(N));
                                UpdateEnterPrompt(GameTick662);
                                uui::WaitEnter();
                                uui::RestorePalette();
                                if (QuitRequested != 0)
                                  return;
                              };

                               // 0x00320:0x0e77
                                auto SnowBoundEvent = [&]()
                                {
                                  uimage::LoadImage(EventsPcc, EventImage);
                                  uimage::DrawImage(EventImage, SmallRects[7], 0x91, BaseWord0 - 0x15);
                                  LoseDays(10, SnowBoundText);
                                  uimage::FreeImage(EventImage);
                                  uui::ClearRegion(0x91, BaseWord0 - 0x15, 0xB5, BaseWord0 - 4);
                                };

                                 // 0x00320:0x0f05
                                  auto SnakebiteEvent = [&]()
                                  {
                                    Byte Person;
                                    String<255> Text;
                                    if (WeatherSeverity > 2)
                                    {
                                      uui::SelectRandomPerson(Person);
                                      Text = PartyNames[Person] + SnakebiteSuffix;
                                      PartyIllness[Person] = 2;
                                      PartyIllnessDays[Person] = 10;
                                      uui::DrawMessagePanel(Text, 0);
                                      uui::WaitEnter();
                                      uui::RestorePalette();
                                    }
                                  };

                                   // 0x00320:0x0fca
                                    auto GravesiteEvent = [&]()
                                    {
                                      Tombstone.F2 = 0;
                                      uui::DrawResultPanel(0x14, BaseWord0 + 2, 0x12B, BaseWord0 + 0x1F);
                                      uui::PascalText(CursorX, CursorY, GravesitePrompt);
                                      crt::GotoXY(0x19, 0x0C);
                                      uui::ReadLine(Answer);
                                      uui::RestorePalette();
                                      if (QuitRequested != 0)
                                        return;
                                      if (Answer == YesAnswer)
                                      {
                                        DisplayModeFlag = 0;
                                        uui::DrawTombstone(Tombstone);
                                        uui::WaitSpace();
                                        if (QuitRequested != 0)
                                          return;
                                        DrawStatusPanel();
                                        UpdateEnterPrompt(GameTick662);
                                        crt::Delay(1000);
                                      }
                                    };

                                     // 0x00320:0x1096
                                      auto IndiansFoodEvent = [&]()
                                      {
                                        Food = Food + 30;
                                        uui::DrawMessagePanel(IndiansFoodText, 0);
                                        uui::WaitEnter();
                                        uui::RestorePalette();
                                        if (QuitRequested != 0)
                                          return;
                                        DrawStatusLine();
                                      };

                                       // 0x00320:0x10f6
                                        auto RoughTrailEvent = [&]()
                                        {
                                          if (Random() < 0.5)
                                          {
                                            TrailDelay = 10;
                                            uui::DrawMessagePanel(RoughTrailText, 0);
                                            uui::WaitEnter();
                                            uui::RestorePalette();
                                            RoughTrailFlag = 1;
                                          }
                                          else
                                            LoseDays(10, ImpassableTrailText);
                                        };

                                         // 0x00320:0x1168
                                          auto LostTrailEvent = [&]()
                                          {
                                            if (Random() < 0.5)
                                              LoseDays(5, LoseTrailText);
                                            else
                                              LoseDays(5, WrongTrailText);
                                          };

                                           // 0x00320:0x145e
                                            auto LoseOxEvent = [&]()
                                            {
                                              Word Choice;

                                               // 0x00320:0x11da
                                                auto FireInWagonEvent = [&]()
                                                {
                                                  Byte Pad[22];
                                                  String<255> Message;
                                                  TSupplyRecord Supplies;
                                                  Integer Amount, I, LostCount;
                                                  (void)Pad;
                                                  LostCount = 2;
                                                  Message = FireInWagonText;
                                                  uui::LoadResourceRecord(Supplies);
                                                  for (I = 1; I <= 6; ++I)
                                                  {
                                                    if (Supplies[I] > 0.0)
                                                    {
                                                      if (Random() < 0.5)
                                                      {
                                                        Amount = static_cast<Integer>(
                                                                     uui::RandomInt(
                                                                         static_cast<Word>(Round(Supplies[I])))) +
                                                                 1;
                                                        Supplies[I] = Supplies[I] - Amount;
                                                        Message = Message + ThreeSpacesBreak +
                                                                  uui::ResourceLossLine(static_cast<Word>(I), Amount);
                                                        LostCount = LostCount + 1;
                                                      }
                                                    }
                                                  }
                                                  uui::StoreResourceRecord(Supplies);
                                                  if (LostCount > 2)
                                                  {
                                                    UpdateEnterPrompt(GameTick663);
                                                    uimage::DrawImage(TravelOxImage, SmallRects[4], BaseWord2,
                                                                      BaseWord0 - SmallRects[4].D);
                                                    uui::DrawResultPanel(0x1E, BaseWord0 + 1, 0x122,
                                                                    BaseWord0 + 0x0C + LostCount * 9);
                                                    uui::PascalText(CursorX, CursorY, Message);
                                                    uui::WaitEnter();
                                                    uui::RestorePalette();
                                                    if ((QuitRequested != 0) || (DialogStopped != 0))
                                                      return;
                                                    DrawStatusPanel();
                                                  }
                                                };

                                                 // 0x00320:0x13e0
                                                  auto OxWandersEvent = [&]()
                                                  {
                                                    LoseDays(3, OxWandersText);
                                                  };

                                                   // 0x00320:0x140b
                                                    auto OxLostEvent = [&]()
                                                    {
                                                      Byte Person;
                                                      uui::SelectRandomPerson(Person);
                                                      LoseDays(5, PartyNames[Person] + IsLostText);
                                                    };

                                                    Choice = static_cast<Word>(uui::RandomInt(3));
                                                    switch (Choice)
                                                    {
                                                      case 0:
                                                        FireInWagonEvent();
                                                        break;
                                                      case 1:
                                                        OxWandersEvent();
                                                        break;
                                                      case 2:
                                                        OxLostEvent();
                                                        break;
                                                    }
                                                

                                              };
                                               // 0x00320:0x1c72
                                                auto InjuryEvent = [&]()
                                                {
                                                  String<255> Msg;

                                                   // 0x00320:0x14cd
                                                    auto OxDiedInjuredEvent = [&]()
                                                    {
                                                      Msg = OneOfTheOxen;
                                                      Oxen = Oxen - 0.5;
                                                      if (Trunc(Oxen) == Oxen)
                                                        Msg = Msg + HasDiedText;
                                                      else
                                                        Msg = Msg + IsInjuredText;
                                                      uui::DrawMessagePanel(Msg, 0);
                                                      uui::WaitEnter();
                                                      if (Oxen == 0.0)
                                                      {
                                                        NoOxenFlag = 1;
                                                        MissingPart = AnOxText;
                                                      }
                                                      uui::RestorePalette();
                                                    };

                                                     // 0x00320:0x1711
                                                      auto BrokenWagonEvent = [&]()
                                                      {
                                                        Word Choice;
                                                        Integer SavedX, SavedY;
                                                        Boolean Success;
                                                        String<10> PartName;
                                                        UpdateEnterPrompt(GameTick663);
                                                        uimage::DrawImage(TravelOxImage, SmallRects[3], BaseWord2,
                                                                          BaseWord0 - SmallRects[3].D);
                                                        if (SoundFlag != 0)
                                                        {
                                                          for (SavedX = 8; SavedX >= 6; --SavedX)
                                                            uui::PlayTone(EventIndex * 100, 50, (11 - SavedX) * 10,
                                                                     false);
                                                        }
                                                        Choice = static_cast<Word>(uui::RandomInt(3));
                                                        switch (Choice)
                                                        {
                                                          case 0:
                                                            PartName = WheelText;
                                                            break;
                                                          case 1:
                                                            PartName = AxleText;
                                                            break;
                                                          case 2:
                                                            PartName = TongueText;
                                                            break;
                                                        }
                                                        uui::DrawResultPanel(8, BaseWord0 + 2, 0x137, BaseWord0 + 0x28);
                                                        SavedX = CursorX;
                                                        SavedY = CursorY;
                                                        uui::PascalText(CursorX, CursorY,
                                                                   uui::WrapText(0x118, BrokenWagonText + PartName +
                                                                                            WouldYouText +
                                                                                            TryRepairText));
                                                        crt::GotoXY(((EditCursorX + 4) / 8) + 1, 0x0C);
                                                        uui::ReadLine(Answer);
                                                        if (QuitRequested != 0)
                                                        {
                                                          uui::RestorePalette();
                                                          return;
                                                        }
                                                        uui::ClearRegion(SavedX, SavedY, 0x132, BaseWord0 + 0x22);
                                                        Success = Random() < 0.5;
                                                        if ((Answer == YesAnswer) && Success)
                                                        {
                                                          uui::PascalText(SavedX, SavedY,
                                                                     uui::WrapText(0x118, RepairedText + PartName +
                                                                                              DotText));
                                                          UpdateEnterPrompt(GameTick662);
                                                          uui::WaitEnter();
                                                        }
                                                        else
                                                        {
                                                          if (!Success)
                                                            Msg = WereUnableText;
                                                          if (Answer != YesAnswer)
                                                            Msg = DidNotText;
                                                          uui::PascalText(SavedX, SavedY,
                                                                     uui::WrapText(
                                                                         0x118, YouText + Msg +
                                                                                    RepairBrokenWagonText +
                                                                                    PartName + MustReplaceText));
                                                          NoOxenFlag = 0;
                                                          switch (Choice)
                                                          {
                                                            case 0:
                                                              if (SpareWheels > 0)
                                                                SpareWheels =
                                                                    static_cast<Byte>(SpareWheels - 1);
                                                              else
                                                              {
                                                                MissingPart = AWheelText;
                                                                NoOxenFlag = 1;
                                                              }
                                                              break;
                                                            case 1:
                                                              if (SpareAxles > 0)
                                                                SpareAxles =
                                                                    static_cast<Byte>(SpareAxles - 1);
                                                              else
                                                              {
                                                                MissingPart = AnAxleText;
                                                                NoOxenFlag = 1;
                                                              }
                                                              break;
                                                            case 2:
                                                              if (SpareTongues > 0)
                                                                SpareTongues =
                                                                    static_cast<Byte>(SpareTongues - 1);
                                                              else
                                                              {
                                                                MissingPart = ATongueText;
                                                                NoOxenFlag = 1;
                                                              }
                                                              break;
                                                          }
                                                          if (NoOxenFlag == 0)
                                                            uui::WaitEnter();
                                                          else
                                                          {
                                                            uui::WaitSpace();
                                                            if (QuitRequested != 0)
                                                            {
                                                              uui::RestorePalette();
                                                              return;
                                                            }
                                                            uui::ClearRegion(SavedX, SavedY, 0x132,
                                                                             SavedY + 0x1A);
                                                            uui::PascalText(
                                                                SavedX, SavedY,
                                                                uui::WrapText(
                                                                    0x118, SinceNoSpareText + PartName +
                                                                               MustTradeForOneText));
                                                            uui::WaitSpace();
                                                          }
                                                        }
                                                        uui::RestorePalette();
                                                        if (QuitRequested != 0)
                                                          return;
                                                        WaitDays(1);
                                                        if (NoOxenFlag == 0)
                                                        {
                                                          uui::ClearRegion(BaseWord2, BaseWord0 - 0x23, 0x13F,
                                                                           BaseWord0 - 0x1E);
                                                          uimage::DrawImage(TravelOxImage, SmallRects[0],
                                                                            BaseWord2,
                                                                            BaseWord0 - SmallRects[0].D);
                                                        }
                                                      };

                                                       // 0x00320:0x1b71
                                                        auto BrokenLimbEvent = [&]()
                                                        {
                                                          Word Limb;
                                                          Byte Person;
                                                          Limb = static_cast<Word>(uui::RandomInt(2));
                                                          uui::SelectRandomPerson(Person);
                                                          PartyIllness[Person] = static_cast<Byte>(Limb);
                                                          PartyIllnessDays[Person] = 30;
                                                          Msg = PartyNames[Person] + HasBrokenText;
                                                          if (Limb == 0)
                                                            Msg = Msg + ArmText;
                                                          else
                                                            Msg = Msg + LegText;
                                                          uui::DrawMessagePanel(Msg, 0);
                                                          uui::WaitEnter();
                                                          uui::RestorePalette();
                                                        };

                                                        if (Random() < 0.33)
                                                          BrokenWagonEvent();
                                                        else if (Random() < 0.5)
                                                          OxDiedInjuredEvent();
                                                        else
                                                          BrokenLimbEvent();
                                                        };

                                               // 0x00320:0x1cdf
                                                auto FogHailEvent = [&]()
                                                {
                                                  String<27> Text;
                                                  if ((CurrentLandmark > 0x0B) && (WeatherSeverity < 5))
                                                  {
                                                    Text = HeavyFogText;
                                                    if (Random() > 0.5)
                                                      LoseDays(1, Text);
                                                    else
                                                    {
                                                      uui::DrawMessagePanel(Text, 0);
                                                      uui::WaitEnter();
                                                      uui::RestorePalette();
                                                    }
                                                  }
                                                  if ((CurrentLandmark < 0x0B) && (WeatherSeverity > 4))
                                                  {
                                                    uimage::LoadImage(EventsPcc, EventImage);
                                                    uimage::DrawImage(EventImage, SmallRects[8], 0x94, 0);
                                                    uimage::FreeImage(EventImage);
                                                    uui::DrawMessagePanel(HailStormText, 0);
                                                    uui::WaitEnter();
                                                    uui::RestorePalette();
                                                    if (QuitRequested != 0)
                                                      return;
                                                    uui::ClearRegion(0x94, 0, 0xBE, 0x11);
                                                  }
                                                };

                                                 // 0x00320:0x1df8
                                                  auto SevereStormEvent = [&]()
                                                  {
                                                    String<27> Text;
                                                    Byte I;
                                                    if ((WeatherSeverity == 2) || (WeatherSeverity == 3))
                                                      return;
                                                    uimage::LoadImage(EventsPcc, EventImage);
                                                    Text = SevereText;
                                                    if (WeatherSeverity < 2)
                                                    {
                                                      Text = Text + BlizzardText;
                                                      ConditionFactor = ConditionFactor + 8.0;
                                                      graph::SetFillStyle(1, 3);
                                                      graph::Bar(0, BaseWord0 + 1, 0x13F, 0x72);
                                                      uimage::DrawImage(EventImage, SmallRects[6], 0x94, 0);
                                                    }
                                                    else
                                                    {
                                                      Text = Text + ThunderstormText;
                                                      WeatherFactor = WeatherFactor + 1.0;
                                                      for (I = 1; I <= 4; ++I)
                                                      {
                                                        uimage::DrawImage(EventImage, SmallRects[9], 0x94, 0);
                                                        if (SoundFlag != 0)
                                                          crt::Sound(static_cast<int>(uui::RandomInt(0x8C)) + 100);
                                                        uui::ClearRegion(0x94, 0, 0xBE, 0x10);
                                                        crt::Delay(20);
                                                        uimage::DrawImage(EventImage, SmallRects[9], 0x94, 0);
                                                        if (SoundFlag != 0)
                                                          crt::Sound(static_cast<int>(uui::RandomInt(0x8C)) + 100);
                                                        crt::Delay(20);
                                                      }
                                                      for (I = 1; I <= 0x50; ++I)
                                                      {
                                                        if (SoundFlag != 0)
                                                          crt::Sound(static_cast<int>(uui::RandomInt(0x82)));
                                                        crt::Delay(5);
                                                      }
                                                      crt::NoSound();
                                                    }
                                                    LoseDays(1, Text);
                                                    uui::ClearRegion(0x94, 0, 0xBE, 0x10);
                                                    uimage::FreeImage(EventImage);
                                                  };

                                                   // 0x00320:0x2046
                                                    auto WildFruitEvent = [&]()
                                                    {
                                                      Word ImageSizeVal;
                                                      Pointer Img;
                                                      if (Food < 0x7BC)
                                                        Food = Food + 20;
                                                      else
                                                        Food = 0x7D0;
                                                      ImageSizeVal = ImageSize(BaseWord2 - 0x2E, BaseWord0 - 0x12,
                                                                               BaseWord2 - 0x11, BaseWord0 - 1);
                                                      GetMem(Img, ImageSizeVal);
                                                      GetImage(BaseWord2 - 0x2E, BaseWord0 - 0x12,
                                                               BaseWord2 - 0x11, BaseWord0 - 1, Img);
                                                      uimage::LoadImage(EventsPcc, EventImage);
                                                      uimage::DrawImage(EventImage, SmallRects[5],
                                                                        BaseWord2 - 0x2E, BaseWord0 - 0x12);
                                                      uimage::FreeImage(EventImage);
                                                      uui::DrawMessagePanel(FindWildFruitText, 0);
                                                      uui::WaitEnter();
                                                      uui::RestorePalette();
                                                      PutImage(BaseWord2 - 0x2E, BaseWord0 - 0x12, Img, 0);
                                                      FreeMem(Img, ImageSizeVal);
                                                      if (QuitRequested != 0)
                                                        return;
                                                      DrawStatusLine();
                                                    };

                                                     // 0x00320:0x267d
                                                      auto NightEvent = [&]()
                                                      {
                                                        Byte Pad[22];
                                                        String<255> Msg2, Msg1;
                                                        TSupplyRecord SupplyRec;
                                                        Integer ItemAmount, ItemKind, ItemCount;
                                                        Byte FoundFlag;
                                                        (void)Pad;

                                                         // 0x00320:0x21a7
                                                          auto AbandonedWagonEvent = [&]()
                                                          {
                                                            Integer I;
                                                            Msg2 = AbandonedWagonText;
                                                            Msg1 = "";
                                                            for (I = 1; I <= 5; ++I)
                                                            {
                                                              if (Random() < 0.5)
                                                              {
                                                                ItemAmount = static_cast<Integer>(uui::RandomInt(3)) + 1;
                                                                if (I == 2)
                                                                  ItemAmount = ItemAmount * 21;
                                                                if ((I < 3) ||
                                                                    (SupplyRec[I] + ItemAmount < 4.0))
                                                                {
                                                                  SupplyRec[I] = SupplyRec[I] + ItemAmount;
                                                                  Msg1 = Msg1 + ThreeSpacesBreak +
                                                                         uui::ResourceLossLine(static_cast<Word>(I),
                                                                                          ItemAmount);
                                                                  ItemCount = ItemCount + 1;
                                                                }
                                                              }
                                                            }
                                                            if (ItemCount == 2)
                                                              Msg2 = Msg2 + ItIsEmptyText + Msg1;
                                                            else
                                                              Msg2 = Msg2 + WithFollowingText + Msg1;
                                                          };

                                                           // 0x00320:0x23fb
                                                            auto ThiefEvent = [&]()
                                                            {
                                                              FoundFlag = 0;
                                                              Msg2 = ThiefText;
                                                              ItemKind = static_cast<Integer>(uui::RandomInt(4));
                                                              if (ItemKind == 3)
                                                                ItemKind = 6;
                                                              if (SupplyRec[ItemKind] <= 0.0)
                                                                return;
                                                              if (SupplyRec[ItemKind] > 100.0)
                                                                ItemAmount = 100;
                                                              else
                                                                ItemAmount = Round(SupplyRec[ItemKind]);
                                                              ItemAmount = static_cast<Integer>(
                                                                               uui::RandomInt(
                                                                                   static_cast<Word>(ItemAmount))) +
                                                                           1;
                                                              SupplyRec[ItemKind] =
                                                                  SupplyRec[ItemKind] - ItemAmount;
                                                              if (SupplyRec[ItemKind] < 0.0)
                                                                SupplyRec[ItemKind] = 0.0;
                                                              Msg2 = Msg2 + uui::ResourceLossLine(
                                                                                static_cast<Word>(ItemKind),
                                                                                ItemAmount) +
                                                                     DotText;
                                                              uimage::LoadImage(EventsPcc, EventImage);
                                                              uimage::DrawImage(EventImage, SmallRects[10],
                                                                                BaseWord2 + 0x56,
                                                                                BaseWord0 - 0x16);
                                                              uimage::FreeImage(EventImage);
                                                              FoundFlag = 1;
                                                            };

                                                            FoundFlag = 1;
                                                            ItemCount = 2;
                                                            uui::LoadResourceRecord(SupplyRec);
                                                            if (Random() < 0.5)
                                                              AbandonedWagonEvent();
                                                            else
                                                              ThiefEvent();
                                                            if (FoundFlag != 0)
                                                            {
                                                              uui::StoreResourceRecord(SupplyRec);
                                                              UpdateEnterPrompt(GameTick663);
                                                              uui::DrawResultPanel(0x1A, BaseWord0 + 1, 0x126,
                                                                              BaseWord0 + 0x0B + ItemCount * 9);
                                                              uui::PascalText(CursorX - 4, CursorY, Msg2);
                                                              uui::WaitEnter();
                                                              uui::RestorePalette();
                                                              if ((QuitRequested != 0) ||
                                                                  (DialogStopped != 0))
                                                                return;
                                                              uui::ClearRegion(BaseWord2 + 0x51, BaseWord0 - 0x17,
                                                                               0x13F, BaseWord0);
                                                            }
                                                        
                                                      };

                                                       // 0x00320:0x2786
                                                        auto FoodWaterGrassEvent = [&]()
                                                        {
                                                          if (Random() < 0.2)
                                                          {
                                                            TrailDelay = 20;
                                                            uui::DrawMessagePanel(BadWaterText, 0);
                                                          }
                                                          else if (Random() < 0.5)
                                                          {
                                                            TrailDelay = 10;
                                                            uui::DrawMessagePanel(VeryLittleWaterText, 0);
                                                          }
                                                          else
                                                            uui::DrawMessagePanel(InadequateGrassText, 0);
                                                        };

                                                        if (ConditionFactor > 30.0)
                                                          EventThreshold[0] = 1.0;
                                                        else
                                                          EventThreshold[0] = 0.0;
                                                        if (WeatherFactor < 0.1)
                                                          EventThreshold[14] = 0.5;
                                                        else
                                                          EventThreshold[14] = 0.0;
                                                        EventThreshold[3] = Health / 1500.0 + 0.01;
                                                        FlagA = (Tombstone.F0 == CurrentLandmark) &&
                                                                (Tombstone.F1 == NextLandmark) &&
                                                                (Tombstone.F2 > DistanceToNext);
                                                        FlagB = (Tombstone.F0 == Tombstone.F1) &&
                                                                (Tombstone.F0 == CurrentLandmark) &&
                                                                (AtLandmarkFlag != 0);
                                                        if ((FlagA || FlagB) && (Length(Tombstone.Name) > 0))
                                                          EventThreshold[4] = 1.0;
                                                        else
                                                          EventThreshold[4] = 0.0;
                                                        if (Food == 0)
                                                          EventThreshold[5] = 0.05;
                                                        else
                                                          EventThreshold[5] = 0.0;
                                                        EventThreshold[6] = 0.0;
                                                        if (WeatherIndex > 7)
                                                          EventThreshold[6] = 1.0;
                                                        else if (WeatherSeverity < 2)
                                                          EventThreshold[6] = 0.15;
                                                        EventIndex = 0;
                                                        do
                                                        {
                                                          if (Random() < EventThreshold[EventIndex])
                                                          {
                                                            switch (EventIndex)
                                                            {
                                                              case 0:
                                                                SnowBoundEvent();
                                                                break;
                                                              case 1:
                                                                SnakebiteEvent();
                                                                break;
                                                              case 2:
                                                                break;
                                                              case 3:
                                                                uui::RandomIllness();
                                                                break;
                                                              case 4:
                                                                GravesiteEvent();
                                                                break;
                                                              case 5:
                                                                IndiansFoodEvent();
                                                                break;
                                                              case 6:
                                                                SevereStormEvent();
                                                                break;
                                                              case 7:
                                                                FogHailEvent();
                                                                break;
                                                              case 8:
                                                                InjuryEvent();
                                                                break;
                                                              case 9:
                                                                LostTrailEvent();
                                                                break;
                                                              case 10:
                                                                RoughTrailEvent();
                                                                break;
                                                              case 11:
                                                                WildFruitEvent();
                                                                break;
                                                              case 12:
                                                                LoseOxEvent();
                                                                break;
                                                              case 13:
                                                                NightEvent();
                                                                break;
                                                              case 14:
                                                                FoodWaterGrassEvent();
                                                                break;
                                                              default:
                                                                break;
                                                            }
                                                          }
                                                          if ((QuitRequested != 0) || (AbortFlag != 0))
                                                            return;
                                                          EventIndex = static_cast<Byte>(EventIndex + 1);
                                                        } while (!((DialogStopped != 0) || (EventIndex == 15)));

                                                      };
                                                       // 0x00320:0x2d16
                                                        auto ShowMap = [&]()
                                                        {
                                                          Word Pad;
                                                          Word Res;
                                                          (void)Pad;

                                                           // 0x00320:0x2ab6
                                                            auto DrawMapRoute = [&]()
                                                            {
                                                              Integer I;
                                                              Integer X1, Y1, X2, Y2;
                                                              Real Scale;
                                                              Word Pad2;
                                                              (void)Pad2;
                                                              graph::SetColor(0);
                                                              if (VisitedCount > 0)
                                                                for (I = 1; I <= VisitedCount - 1; ++I)
                                                                {
                                                                  X1 = Landmarks[VisitedLandmarks[I - 1]].MapX;
                                                                  Y1 = Landmarks[VisitedLandmarks[I - 1]].MapY;
                                                                  X2 = Landmarks[VisitedLandmarks[I]].MapX;
                                                                  Y2 = Landmarks[VisitedLandmarks[I]].MapY;
                                                                  Line(X1, Y1, X2, Y2);
                                                                  Line(X1 - 1, Y1, X2 - 1, Y2);
                                                                }
                                                              if (DistanceToNext + MilesSinceLandmark > 0)
                                                              {
                                                                Scale = static_cast<Real>(MilesSinceLandmark) /
                                                                        (DistanceToNext + MilesSinceLandmark);
                                                                X1 = Landmarks[CurrentLandmark].MapX;
                                                                Y1 = Landmarks[CurrentLandmark].MapY;
                                                                X2 = Landmarks[NextLandmark].MapX;
                                                                Y2 = Landmarks[NextLandmark].MapY;
                                                                X2 = Trunc(X1 + (X2 - X1) * Scale);
                                                                Y2 = Trunc(Y1 + (Y2 - Y1) * Scale);
                                                                Line(X1, Y1, X2, Y2);
                                                                Line(X1 - 1, Y1, X2 - 1, Y2);
                                                              }
                                                            };

                                                             // 0x00320:0x2ca2
                                                              auto SetMapMode = [&](Word Mode)
                                                              {
                                                                Integer GraphMode, Driver, Err;
                                                                String<79> Path;
                                                                (void)Path;
                                                                CloseGraph();
                                                                if (Mode == 1)
                                                                {
                                                                  Driver = 1;
                                                                  GraphMode = 4;
                                                                  InitGraph(Driver, GraphMode, "");
                                                                  Err = GraphResult();
                                                                  (void)Err;
                                                                  Res = Initialize(1);
                                                                  Res = OpenArchive(1);
                                                                }
                                                                else
                                                                  uimage::InitialiseGraphics();
                                                              };

                                                              SetMapMode(1);
                                                              if (QuitRequested != 0)
                                                                return;
                                                              Res = LoadMapScreen(CurrentArchiveName, MapFileName, 0,
                                                                                  0, 0);
                                                              (void)Res;
                                                              DrawMapRoute();
                                                              uui::WaitSpace();
                                                              SetMapMode(2);

                                                            };
                                                           // 0x00320:0x361a
                                                            auto TravelDayOrLandmark = [&]()
                                                            {
                                                              Real MoveReal;
                                                              Integer MilesToMove;
                                                              String<255> InfoText;

                                                               // 0x00320:0x2dbe
                                                                auto TrailDivideMenu = [&]()
                                                                {
                                                                  Byte Choice;
                                                                  if (Landmarks[CurrentLandmark].NextLandmark[1] == 0)
                                                                    Choice = 1;
                                                                  else
                                                                  {
                                                                    do
                                                                    {
                                                                      uui::DrawResultPanel(0x0F, 0x43, 0x130, 0x96);
                                                                      uui::PascalText(
                                                                          CursorX, CursorY,
                                                                          TrailDividesText +
                                                                              Landmarks[Landmarks[CurrentLandmark]
                                                                                            .NextLandmark[0]]
                                                                                  .Name +
                                                                              HeadForText +
                                                                              Landmarks[Landmarks[CurrentLandmark]
                                                                                            .NextLandmark[1]]
                                                                                  .Name +
                                                                              SeeMapText + LocationPrompt);
                                                                      crt::GotoXY(0x19, 0x11);
                                                                      uui::ReadChoice(1, 1, Choices123, Answer);
                                                                      uui::RestorePalette();
                                                                      if (QuitRequested != 0)
                                                                        return;
                                                                      Choice = static_cast<Byte>(uui::ParseChoice(Answer));
                                                                      if (Choice == 3)
                                                                      {
                                                                        ShowMap();
                                                                        if (QuitRequested != 0)
                                                                          return;
                                                                        DrawStatusPanel();
                                                                      }
                                                                    } while (!(Choice < 3));
                                                                  }
                                                                  NextLandmark = Landmarks[CurrentLandmark].NextLandmark
                                                                      [Choice - 1];
                                                                  DistanceToNext = Landmarks[CurrentLandmark].Distance[Choice - 1];
                                                                  MilesSinceLandmark = 0;
                                                                };

                                                                 // 0x00320:0x2ff5
                                                                  auto DallesMenu = [&]()
                                                                  {
                                                                    Real Toll;
                                                                    Boolean Paid;
                                                                    graph::ClearDevice();
                                                                    uui::InitScreen(0x14, HeaderTop);
                                                                    Paid = false;
                                                                    do
                                                                    {
                                                                      uui::HideCursor();
                                                                      uui::PascalText(ScreenMargin - 0x0A, 0x37,
                                                                                 DallesText + LocationPrompt);
                                                                      crt::GotoXY(0x19, 0x12);
                                                                      uui::ReadChoice(1, 1, Choices12, Answer);
                                                                      if (QuitRequested != 0)
                                                                        return;
                                                                      if (Answer == Choice1)
                                                                        DallesRoute = 1;
                                                                      else
                                                                      {
                                                                        DallesRoute = 0;
                                                                        Toll = Trunc(Oxen + 0.5) * 0.5 + 5.0;
                                                                        uui::HideCursor();
                                                                        uui::PascalText(ScreenMargin - 0x0A, 0x4E,
                                                                                   BarlowPayPrefix +
                                                                                       uui::FormatMoney(Toll, false) +
                                                                                       BarlowPaySuffix);
                                                                        crt::GotoXY(0x0A, 0x0D);
                                                                        uui::ReadLine(Answer);
                                                                        if (QuitRequested != 0)
                                                                          return;
                                                                        if (Answer == YesAnswer)
                                                                        {
                                                                          if (Money >= Toll)
                                                                          {
                                                                            Money = Money - Toll;
                                                                            Paid = true;
                                                                          }
                                                                          else
                                                                          {
                                                                            uui::PascalText(CursorX, CursorY,
                                                                                       NotEnoughCashText);
                                                                            uui::WaitSpace();
                                                                            if (QuitRequested != 0)
                                                                              return;
                                                                          }
                                                                        }
                                                                      }
                                                                    } while (!(Paid || (DallesRoute != 0)));
                                                                  };

                                                                   // 0x00320:0x31df
                                                                    auto AnimateOxTeam = [&]()
                                                                    {
                                                                      Integer I;
                                                                      Integer XPos;
                                                                      Integer YPos;
                                                                      Pointer Bmp;
                                                                      Integer StepThreshold;
                                                                      Integer FrameWidth;
                                                                      Integer Pad;
                                                                      Word ImageSizeVal;
                                                                      Byte PadByte;
                                                                      Boolean DustFlag;
                                                                      (void)Pad;
                                                                      (void)PadByte;

                                                                      FrameWidth =
                                                                          SceneRects[SceneTable[NextLandmark].A].C;
                                                                      YPos = BaseWord0 - SceneTable[NextLandmark].B -
                                                                             SceneRects[SceneTable[NextLandmark].A].D;
                                                                      DustFlag = false;
                                                                      TimerState = nullptr;
                                                                      umem::SetInterruptVector(0x1C, NewTimerVector);
                                                                      for (I = 0; I <= MilesToMove; ++I)
                                                                      {
                                                                        StepThreshold =
                                                                            static_cast<Integer>(I < MilesToMove) *
                                                                                (static_cast<Integer>(
                                                                                     CurrentLandmark > 5) *
                                                                                     5 +
                                                                                 RoughTrailFlag * 0x26) +
                                                                            1;
                                                                        uimage::DrawImage(TravelOxImage,
                                                                                          SmallRects[I % 3],
                                                                                          BaseWord2,
                                                                                          BaseWord0 - BaseWord4);
                                                                        graph::SetColor(0);
                                                                        Line(BaseWord2 + 0x20, BaseWord0 - 0x1F,
                                                                             BaseWord2 + 0x50, BaseWord0 - 0x1F);
                                                                        if (DustFlag)
                                                                          crt::Delay(50);
                                                                        DustFlag = false;
                                                                        if ((uui::RandomInt(50) < StepThreshold) &&
                                                                            (I < MilesToMove))
                                                                        {
                                                                          DustFlag = true;
                                                                          ImageSizeVal = ImageSize(
                                                                              BaseWord2 + 0x20, BaseWord0 - 0x1E,
                                                                              BaseWord2 + 0x50, BaseWord0);
                                                                          GetMem(Bmp, ImageSizeVal);
                                                                          GetImage(BaseWord2 + 0x20,
                                                                                   BaseWord0 - 0x1E,
                                                                                   BaseWord2 + 0x50, BaseWord0,
                                                                                   Bmp);
                                                                          Line(BaseWord2 + 0x20, BaseWord0,
                                                                               BaseWord2 + 0x50, BaseWord0);
                                                                          PutImage(BaseWord2 + 0x20,
                                                                                   BaseWord0 - 0x1F, Bmp, 0);
                                                                          FreeMem(Bmp, ImageSizeVal);
                                                                        }
                                                                        uui::PollKeys(KeyChar, KeyScan);
                                                                        if (QuitRequested != 0)
                                                                        {
                                                                          umem::SetInterruptVector(
                                                                              0x1C, OldTimerVector);
                                                                          return;
                                                                        }
                                                                        if (KeyChar == '\r')
                                                                        {
                                                                          DialogStopped = 1;
                                                                          MilesToMove = I;
                                                                          umem::SetInterruptVector(
                                                                              0x1C, OldTimerVector);
                                                                          return;
                                                                        }
                                                                        XPos = BaseWord2 - 8 - FrameWidth -
                                                                               DistanceToNext * 2 + I * 2;
                                                                        XPos = XPos +
                                                                               static_cast<Integer>(Odd(XPos)) +
                                                                               static_cast<Integer>(
                                                                                   SceneTable[NextLandmark].A ==
                                                                                   0x0A);
                                                                        if (XPos >= 0)
                                                                          uimage::DrawImage(
                                                                              SceneryImage,
                                                                              SceneRects[SceneTable[NextLandmark].A],
                                                                              XPos, YPos);
                                                                        crt::Delay(0x3C);
                                                                        TimerState = nullptr;
                                                                      }
                                                                      uimage::DrawImage(TravelOxImage,
                                                                                        SmallRects[0], BaseWord2,
                                                                                        BaseWord0 - BaseWord4);
                                                                      umem::SetInterruptVector(0x1C,
                                                                                               OldTimerVector);
                                                                    };

                                                                     // 0x00320:0x356a
                                                                      auto NoOxenCheck = [&]()
                                                                      {
                                                                        if (Oxen <= 0.0)
                                                                        {
                                                                          NoOxenFlag = 1;
                                                                          MissingPart = AnOxText;
                                                                          uui::DrawResultPanel(0x24, 0x3F, 0x11A, 0x65);
                                                                          uui::PascalText(
                                                                              CursorX, CursorY,
                                                                              uui::WrapText(0xE0,
                                                                                            NoOxenJourneyText));
                                                                          uui::WaitSpace();
                                                                          uui::RestorePalette();
                                                                          return;
                                                                        }
                                                                      };

                                                                      if (AtLandmarkFlag != 0)
                                                                      {
                                                                        TrailDivideMenu();
                                                                        if (QuitRequested != 0)
                                                                          return;
                                                                        if ((Pos(RiverText,
                                                                                 Landmarks[CurrentLandmark].Name) >
                                                                             0) &&
                                                                            (RiverCrossed == 0))
                                                                        {
                                                                          RiverCrossing();
                                                                          RiverCrossed = 1;
                                                                          DistanceToNext =
                                                                              static_cast<Byte>(DistanceToNext - 1);
                                                                          TotalMiles = TotalMiles + 1;
                                                                          MilesSinceLandmark = 1;
                                                                          NextLandmark =
                                                                              static_cast<Byte>(CurrentLandmark + 1);
                                                                          if (QuitRequested != 0)
                                                                            return;
                                                                        }
                                                                        if (CurrentLandmark == 0x10)
                                                                        {
                                                                          DallesMenu();
                                                                          if (QuitRequested != 0)
                                                                            return;
                                                                          if (DallesRoute != 0)
                                                                          {
                                                                            if (QuitRequested != 0)
                                                                              return;
                                                                            graph::ClearDevice();
                                                                            if (GraphicsColourFlag != 0)
                                                                              uimage::LoadAndShowImage(P16File, 0,
                                                                                                       0);
                                                                            else
                                                                              uimage::LoadAndShowImage(P16File,
                                                                                                       0x1E, 0);
                                                                            NextLandmark = 0x11;
                                                                            HandleDalles();
                                                                            return;
                                                                          }
                                                                        }
                                                                        NoOxenCheck();
                                                                        if ((QuitRequested != 0) ||
                                                                            (NoOxenFlag != 0))
                                                                          return;
                                                                        DrawStatusPanel();
                                                                        Str(DistanceToNext, InfoText);
                                                                        InfoText = FromText +
                                                                                   Landmarks[CurrentLandmark].Name +
                                                                                   ItIsText + InfoText +
                                                                                   MilesToText +
                                                                                   Landmarks[NextLandmark].Name +
                                                                                   RiverDot;
                                                                        uui::DrawResultPanel(0x24, BaseWord0 + 1, 0x11A,
                                                                                        BaseWord0 + 0x27);
                                                                        uui::PascalText(
                                                                            CursorX, CursorY,
                                                                            uui::WrapText(0xE0, InfoText));
                                                                        uui::WaitSpace();
                                                                        uui::RestorePalette();
                                                                        if (QuitRequested != 0)
                                                                          return;
                                                                      }
                                                                      else
                                                                        DrawStatusPanel();
                                                                      DialogStopped = 0;
                                                                      UpdateEnterPrompt(GameTick662);
                                                                      do
                                                                      {
                                                                        crt::Delay(300);
                                                                        uui::PollKeys(KeyChar, KeyScan);
                                                                        if (QuitRequested != 0)
                                                                        {
                                                                          if (DisplayModeFlag != 0)
                                                                            uui::RestorePalette();
                                                                          return;
                                                                        }
                                                                        DialogStopped = static_cast<Byte>(KeyChar == '\r');
                                                                        if (DialogStopped == 0)
                                                                        {
                                                                          if (DisplayModeFlag != 0)
                                                                            uui::RestorePalette();
                                                                          DailyUpdate();
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            if (DisplayModeFlag != 0)
                                                                              uui::RestorePalette();
                                                                            return;
                                                                          }
                                                                          AtLandmarkFlag = 0;
                                                                          NoOxenCheck();
                                                                          if ((DialogStopped != 0) ||
                                                                              (NoOxenFlag != 0) ||
                                                                              (AbortFlag != 0) ||
                                                                              (QuitRequested != 0))
                                                                          {
                                                                            if (DisplayModeFlag != 0)
                                                                              uui::RestorePalette();
                                                                            return;
                                                                          }
                                                                          uui::AddDay(1);
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            if (DisplayModeFlag != 0)
                                                                              uui::RestorePalette();
                                                                            return;
                                                                          }
                                                                          MoveReal = 1.0 - ConditionFactor / 40.0;
                                                                          if (MoveReal < 0.0)
                                                                            MoveReal = 0.0;
                                                                          MilesToMove = Trunc(
                                                                              MoveReal *
                                                                              (DailyMiles() *
                                                                               (1.0 - 0.1 * IllnessCount)));
                                                                          if (MilesToMove * 1.1 > DistanceToNext)
                                                                            MilesToMove = DistanceToNext;
                                                                          if (DistanceToNext < MilesToMove)
                                                                            MilesToMove = DistanceToNext;
                                                                          if (PromptShown == 0)
                                                                            UpdateEnterPrompt(GameTick662);
                                                                          AnimateOxTeam();
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            if (DisplayModeFlag != 0)
                                                                              uui::RestorePalette();
                                                                            return;
                                                                          }
                                                                          DistanceToNext =
                                                                              static_cast<Byte>(DistanceToNext -
                                                                                                MilesToMove);
                                                                          TotalMiles = TotalMiles + MilesToMove;
                                                                          MilesSinceLandmark =
                                                                              MilesSinceLandmark + MilesToMove;
                                                                          RoughTrailFlag = 0;
                                                                          DrawStatusLine();
                                                                          if (DialogStopped == 0)
                                                                            crt::Delay(500);
                                                                          MapShownFlag = static_cast<Byte>(
                                                                              DistanceToNext == 0);
                                                                        }
                                                                      } while (!((DialogStopped != 0) ||
                                                                                  (MapShownFlag != 0)));
                                                                      if (DisplayModeFlag != 0)
                                                                        uui::RestorePalette();
                                                                      if (QuitRequested == 0)
                                                                        UpdateEnterPrompt(GameTick663);

                                                                  };
                                                                   // 0x00320:0x3a82
                                                                    auto ShowSuppliesScreen = [&]()
                                                                    {
                                                                      Pointer Img;
                                                                      graph::ClearDevice();
                                                                      uimage::LoadImage(SuppliesFile, Img);
                                                                      uimage::DrawImage(Img, SceneRects[0], 0x0A, 0x1C);
                                                                      uimage::DrawImage(Img, AllRects[3], 0x18, 0x4C);
                                                                      uimage::DrawImage(Img, AllRects[0], 0x1E, 0x83);
                                                                      uimage::DrawImage(Img, AllRects[1], 0x82, 0x72);
                                                                      uimage::DrawImage(Img, AllRects[2], 0xD2, 0x81);
                                                                      uimage::FreeImage(Img);
                                                                      uui::ShowSupplies(ShowSuppliesFlag);
                                                                      uui::WaitSpace();
                                                                    };

                                                                     // 0x00320:0x3b68
                                                                      auto MustTradePrompt = [&]()
                                                                      {
                                                                        uui::ClearRegion(0, 0x49, 0x13F, 0xC7);
                                                                        uui::PascalText(
                                                                            ScreenMargin, 0x69,
                                                                            MustTradePrefix + MissingPart +
                                                                                MustTradeSuffix);
                                                                        uui::WaitSpace();
                                                                      };

                                                                       // 0x00320:0x3cb3
                                                                        auto DrawTravelMenu = [&]()
                                                                        {
                                                                          String<3> Allowed;
                                                                          do
                                                                          {
                                                                            if (FirstMenuFlag == 0)
                                                                            {
                                                                              FirstMenuFlag = 1;
                                                                              TravelDayOrLandmark();
                                                                              if (QuitRequested != 0)
                                                                                return;
                                                                            }
                                                                            else
                                                                            {
                                                                              StatusColor = 3;
                                                                              graph::ClearDevice();
                                                                              uui::SetTextAttr(3, 0);
                                                                              if (AtLandmarkFlag != 0)
                                                                                uui::CenteredText(
                                                                                    uui::GetLocationName(
                                                                                        static_cast<Byte>(
                                                                                            CurrentLandmark)),
                                                                                    0xA0, 0);
                                                                              uui::CenteredText(uui::GetDateString(),
                                                                                                0xA0, 9);
                                                                              graph::SetFillStyle(1, 3);
                                                                              graph::Bar(2, 0x1C, 0x136, 0x48);
                                                                              uui::SetTextAttr(0, 3);
                                                                              uui::PascalText(
                                                                                  0x0E, 0x20,
                                                                                  TravelWeatherLabel +
                                                                                      uui::WeatherName() +
                                                                                      TravelHealthLabel +
                                                                                      uui::HealthName() +
                                                                                      TravelPaceLabel +
                                                                                      uui::PaceName() +
                                                                                      TravelRationsLabel +
                                                                                      uui::RationName());
                                                                              uui::SetTextAttr(3, 0);
                                                                              uui::PascalText(2, 0x4E, YouMayText);
                                                                              uui::PascalText(0x20, CursorY,
                                                                                         TravelMenuItems);
                                                                              Allowed = Choices18;
                                                                              if (AtLandmarkFlag != 0)
                                                                              {
                                                                                uui::PascalText(CursorX, CursorY,
                                                                                           TalkToPeopleText);
                                                                                if (AtFort())
                                                                                {
                                                                                  uui::PascalText(CursorX, CursorY,
                                                                                             BuySuppliesText);
                                                                                  Allowed = Choices19;
                                                                                }
                                                                              }
                                                                              else
                                                                                uui::PascalText(CursorX, CursorY,
                                                                                           HuntForFoodText);
                                                                              uui::PascalText(2, 0xC0,
                                                                                         LocationPrompt);
                                                                              crt::GotoXY(0x16, 0x19);
                                                                              uui::ReadChoice(1, 1, Allowed,
                                                                                              Answer);
                                                                              if (QuitRequested != 0)
                                                                                return;
                                                                              MenuChoice = static_cast<Word>(
                                                                                  uui::ParseChoice(Answer));
                                                                              switch (MenuChoice)
                                                                              {
                                                                                case 1:
                                                                                  if (NoOxenFlag != 0)
                                                                                    MustTradePrompt();
                                                                                  else
                                                                                    TravelDayOrLandmark();
                                                                                  break;
                                                                                case 2:
                                                                                  ShowSuppliesScreen();
                                                                                  break;
                                                                                case 3:
                                                                                  ShowMap();
                                                                                  break;
                                                                                case 4:
                                                                                  ChangePace();
                                                                                  break;
                                                                                case 5:
                                                                                  ChangeFoodRations();
                                                                                  break;
                                                                                case 6:
                                                                                  RestPrompt();
                                                                                  break;
                                                                                case 7:
                                                                                  TradeWithEmigrant();
                                                                                  break;
                                                                                case 8:
                                                                                  if (AtLandmarkFlag != 0)
                                                                                    TalkToPeople();
                                                                                  else
                                                                                  {
                                                                                    uhunt::HuntForFood();
                                                                                    uui::AddDay(0);
                                                                                  }
                                                                                  break;
                                                                                case 9:
                                                                                  FortStore();
                                                                                  break;
                                                                              }
                                                                              if (QuitRequested != 0)
                                                                                return;
                                                                            }
                                                                          } while (!((AbortFlag != 0) ||
                                                                                      (MapShownFlag != 0)));
                                                                        };

                                                                        uimage::LoadImage(TravelOxFile, TravelOxImage);
                                                                        uimage::LoadImage(SceneryFile, SceneryImage);
                                                                        NoOxenFlag = 0;
                                                                        DallesRoute = 0;
                                                                        TrailDelay = 0;
                                                                        StatusColor = 3;
                                                                        RoughTrailFlag = 0;
                                                                        while ((AbortFlag == 0) && (WinFlag == 0))
                                                                        {
                                                                          if ((BetweenLandmarks != 0) ||
                                                                              (CurrentLandmark == 8))
                                                                            uui::ReadWriteTombstone(Tombstone, false);
                                                                          InitialiseTerrain();
                                                                          LandmarkArrivalPrompt();
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            uimage::FreeImage(SceneryImage);
                                                                            uimage::FreeImage(TravelOxImage);
                                                                            return;
                                                                          }
                                                                          if ((BetweenLandmarks != 0) &&
                                                                              (MilesSinceLandmark > 0) &&
                                                                              (NextLandmark != CurrentLandmark))
                                                                            MilesPastLandmarkMessage();
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            uimage::FreeImage(SceneryImage);
                                                                            uimage::FreeImage(TravelOxImage);
                                                                            return;
                                                                          }
                                                                          BetweenLandmarks = 0;
                                                                          DrawTravelMenu();
                                                                          if (QuitRequested != 0)
                                                                          {
                                                                            uimage::FreeImage(SceneryImage);
                                                                            uimage::FreeImage(TravelOxImage);
                                                                            return;
                                                                          }
                                                                          if (AbortFlag != 0)
                                                                            HandleDeath();
                                                                          CurrentLandmark = NextLandmark;
                                                                          WinFlag = static_cast<Byte>(
                                                                              (CurrentLandmark == 0x11) &&
                                                                              (AbortFlag == 0));
                                                                        }
                                                                        uimage::FreeImage(SceneryImage);
                                                                        uimage::FreeImage(TravelOxImage);
                                                                        if (WinFlag != 0)
                                                                        {
                                                                          ShowArrivalPicture();
                                                                          if (QuitRequested != 0)
                                                                            return;
                                                                          ArrivalInOregon();
                                                                        }
                                                                        graph::ClearDevice();
}

} // namespace utravel
