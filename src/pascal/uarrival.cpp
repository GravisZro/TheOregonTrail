#include "uarrival.h"

#include <cstdlib>
#include <fstream>
#include <string>

#include "lib/game.h"
#include "lib/globals.h"
#include "lib/render.h"

namespace uarrival
{

namespace
{

// Pascal System.Random and the Turbo Pascal Graph memory routines used by
// UARRIVAL.PAS but not exposed by bridge.h.
double Random()
{
  return game.rngReal().toDouble();
}

// --- Graph (Turbo Pascal graphics memory routines) -----------------------
int ImageSize(int X1, int Y1, int X2, int Y2)
{
  int W = X2 - X1 + 1;
  int H = Y2 - Y1 + 1;
  if (W < 0)
    W = 0;
  if (H < 0)
    H = 0;
  return 4 + W * H;
}

void GetMem(Pointer& P, long Size)
{
  P = std::malloc(Size > 0 ? static_cast<std::size_t>(Size) : 1);
}

void FreeMem(Pointer P, long Size)
{
  (void)Size;
  std::free(P);
}

void GetImage(int X1, int Y1, int X2, int Y2, Pointer Dest)
{
  // Buffer layout: int16 width, int16 height, then width*height pixels.
  uint8_t* P = static_cast<uint8_t*>(Dest);
  if (!P)
    return;
  int W = X2 - X1 + 1;
  int H = Y2 - Y1 + 1;
  int16_t* Header = reinterpret_cast<int16_t*>(P);
  Header[0] = static_cast<int16_t>(W);
  Header[1] = static_cast<int16_t>(H);
  uint8_t* Pixels = P + 4;
  for (int Y = 0; Y < H; ++Y)
    for (int X = 0; X < W; ++X)
    {
      int SX = X1 + X;
      int SY = Y1 + Y;
      Pixels[Y * W + X] = (SX >= 0 && SX < SCR_W && SY >= 0 && SY < SCR_H) ? render::fb[SY * SCR_W + SX] : 0;
    }
}

void PutImage(int X, int Y, Pointer Source, int Op)
{
  (void)Op;
  const uint8_t* P = static_cast<const uint8_t*>(Source);
  if (!P)
    return;
  const int16_t* Header = reinterpret_cast<const int16_t*>(P);
  int W = Header[0];
  int H = Header[1];
  const uint8_t* Pixels = P + 4;
  for (int Row = 0; Row < H; ++Row)
    for (int Col = 0; Col < W; ++Col)
      render::pixel(X + Col, Y + Row, Pixels[Row * W + Col]);
}

void FillPoly(int Count, const Integer* Points)
{
  if (Count < 3)
    return;
  for (int I = 0; I < Count; ++I)
  {
    int J = (I + 1) % Count;
    graph::Line(Points[I * 2], Points[I * 2 + 1], Points[J * 2], Points[J * 2 + 1]);
  }
}

} // namespace

// ---------------------------------------------------------------------------
// ArrivalInOregon
// ---------------------------------------------------------------------------
void ArrivalInOregon()
{
  using namespace graph;
  using namespace crt;

  string ScoreLines;
  string TmpStr;
  Integer InsertIndex;
  Integer SaveY;
  Integer I, J;
  Integer TotalScore;
  Integer ScoreValues[8];
  Byte Pad8[8];
  TStr6Pack Strs;
  Integer Rank;
  (void)InsertIndex;
  (void)Pad8;

  auto ComputeScore = [&]()
  {
    Word K;
    ScoreLines = "";
    TotalScore = 0;
    for (K = 0; K <= 7; ++K)
    {
      Str(static_cast<int>(ScoreValues[K]), TmpStr, 5);
      ScoreLines = ScoreLines + TmpStr + S_Backslash;
      TotalScore = TotalScore + ScoreValues[K];
    }
    uui::ClearRegion(0x104, 0x1E, 0x13F, SaveY + 8);
    uui::PascalText(0x104, 0x24, ScoreLines);
    Str(static_cast<int>(TotalScore), TmpStr, 5);
    uui::PascalText(0xCE, SaveY, S_Total);
    uui::PascalText(0x104, SaveY, TmpStr);
  };

  uui::DrawResultPanel(0x24, 0x41, 0x11C, 0x73);
  uui::PascalText(CursorX, CursorY, S_Congrats);
  uui::WaitSpace();
  uui::RestorePalette();
  if (QuitRequested != 0)
    return;
  ClearDevice();
  ScoreLines = S_PointsTitle;
  SaveY = static_cast<Integer>(Trunc(uui::StringWidth(ScoreLines) / 2.0));
  SetFillStyle(1, 15);
  Bar(0x9C - SaveY, 2, SaveY + 0xA4, 0xD);
  uui::SetTextAttr(0, 3);
  uui::PascalText(0xA0 - SaveY, 4, ScoreLines);
  uui::SetTextAttr(3, 0);

  Str(static_cast<int>(uui::AliveCount()), Strs.PeopleStr, 5);
  ScoreValues[0] = static_cast<Integer>(uui::AliveCount() * (500 - Trunc(Health / 35.0) * 100));
  ScoreValues[1] = 50;
  Str(static_cast<int>(Trunc(Oxen + 0.5)), Strs.OxenStr, 5);
  ScoreValues[2] = static_cast<Integer>(Trunc(Oxen + 0.5) * 4);
  Str(static_cast<int>(SpareWheel + SpareAxle + SpareTongue), Strs.PartsStr, 5);
  ScoreValues[3] = static_cast<Integer>((SpareWheel + SpareAxle + SpareTongue) * 2);
  Str(static_cast<int>(ClothingCount), Strs.ClothesStr, 5);
  ScoreValues[4] = static_cast<Integer>(ClothingCount * 2);
  Str(static_cast<int>(Bullets), Strs.BulletsStr, 5);
  ScoreValues[5] = static_cast<Integer>(Trunc(Bullets / 50.0));
  Str(static_cast<int>(Food), Strs.FoodStr, 5);
  ScoreValues[6] = static_cast<Integer>(Trunc(Food / 25.0));
  ScoreValues[7] = static_cast<Integer>(Trunc(Money / 5.0));

  if (uui::AliveCount() > 1)
    TmpStr = S_People;
  else
    TmpStr = S_Person;
  ScoreLines = Strs.PeopleStr + TmpStr + S_In + uui::HealthName() + S_HealthWagon;

  if (Oxen > 1.0)
    TmpStr = S_Oxen;
  else
    TmpStr = S_Ox;
  ScoreLines = ScoreLines + Strs.OxenStr + TmpStr + S_Backslash;

  TmpStr = S_SparePart;
  if (ScoreValues[3] != 2)
    TmpStr = TmpStr + S_S;
  ScoreLines = ScoreLines + Strs.PartsStr + TmpStr + S_Backslash;

  if (ScoreValues[4] != 2)
    TmpStr = S_Sets;
  else
    TmpStr = S_Set;
  ScoreLines = ScoreLines + Strs.ClothesStr + TmpStr + S_OfClothing;

  TmpStr = S_Bullet;
  if (Strs.BulletsStr != S_FiveSpaces)
    TmpStr = TmpStr + S_S;
  ScoreLines = ScoreLines + Strs.BulletsStr + TmpStr + S_Backslash;

  TmpStr = S_Pound;
  if (Strs.FoodStr != S_FiveSpaces)
    TmpStr = TmpStr + S_S;
  ScoreLines = ScoreLines + Strs.FoodStr + TmpStr + S_OfFood;

  ScoreLines = ScoreLines + S_SixSpaces + uui::FormatMoney(Money, false) + S_Cash;

  uui::PascalText(0, 0x24, ScoreLines);
  SaveY = CursorY;
  ComputeScore();

  if (Occupation > 1)
  {
    switch (Occupation)
    {
      case 2:
        ScoreLines = S_Carpenter;
        TmpStr = S_Doubled;
        break;
      case 3:
        ScoreLines = S_Farmer;
        TmpStr = S_Tripled;
        break;
    }
    uui::PascalText(0x1E, SaveY + 0x1B,
                    uui::WrapText(0x104, S_ForGoingAs + ScoreLines + S_Your + S_PointsAre + TmpStr + S_Period));
    uui::WaitSpace();
    if (QuitRequested != 0)
      return;
    for (I = 0; I <= 7; ++I)
      ScoreValues[I] = static_cast<Integer>(ScoreValues[I] * Occupation);
    ComputeScore();
  }

  uui::WaitSpace();
  if (QuitRequested != 0)
    return;

  Rank = 0;
  for (I = 1; I <= 10; ++I)
    if (Rank == 0)
      if (HighScores[I].Score < TotalScore)
      {
        for (J = 10; J >= I + 1; --J)
          HighScores[J] = HighScores[J - 1];
        HighScores[I] = EmptyScore;
        Rank = I;
      }

  ClearDevice();
  uui::CenteredText(S_TopTen, 0xA0, 0xA);
  uui::DrawTopTenTable(S_Empty, HighScores, Rank);
  if (Rank > 0)
  {
    uui::PascalText(0x18, 0xA0, S_TypeName);
    do
    {
      PrevCursorX = 8;
      PrevCursorY = static_cast<Integer>(Rank * 8 + 0x30);
      uui::ReadChoice(1, 15, S_NameChars, Answer);
      if (QuitRequested != 0)
        return;
      HighScores[Rank].Name = Answer;
      HighScores[Rank].Score = TotalScore;
      uui::ClearRegion(0, 0x14, 0x13F, 0xC7);
      uui::DrawTopTenTable(S_Empty, HighScores, Rank);
      GotoXY(4, 0x15);
      uui::PascalText(0x20, 0xA8, S_MakeChanges);
      uui::ReadLine(Answer);
      if (QuitRequested != 0)
        return;
      if (Answer == S_Y)
      {
        HighScores[Rank].Name = "";
        HighScores[Rank].Score = 0x7FFF;
        uui::ClearRegion(0, 0x14, 0x13F, 0xC7);
        uui::DrawTopTenTable(S_Empty, HighScores, Rank);
      }
    } while (Answer != S_N);
    uui::WriteHighScores();
  }
  else
  {
    uui::SetTextMode(1);
    Str(static_cast<int>(TotalScore), TmpStr);
    uui::PascalText(0x18, 0xA0,
                    uui::WrapText(0x10E, S_Accumulated + TmpStr + S_PointsTwo + S_NotEnough));
    uui::WaitSpace();
  }
  uui::SetTextMode(1);
}

// ---------------------------------------------------------------------------
// HandleDeath
// ---------------------------------------------------------------------------
void HandleDeath()
{
  using namespace graph;
  using namespace crt;

  TTombstone Tomb;

  auto PressSpaceBar = [&]()
  {
    Pointer Bitmap;
    Word Size;
    Size = static_cast<Word>(ImageSize(1, 0xBE, 0x13E, 0xC7));
    GetMem(Bitmap, Size);
    GetImage(1, 0xBE, 0x13E, 0xC7, Bitmap); // Pascal: Bitmap^
    uui::ClearRegion(1, 0xBE, 0x13E, 0xC6);
    GotoXY(1, 0x19);
    uui::PascalTextXY(0x37, 0xC0, S_PressSpace);
    uui::PlayMusicAndWait(KeyWaitText, S_CrSpace, KeyResult);
    if (KeyResult == 0)
      uui::WaitSpace();
    PutImage(1, 0xBE, Bitmap, 0); // Pascal: Bitmap^
    FreeMem(Bitmap, Size);
  };

  Tomb.F0 = static_cast<Byte>(CurrentLandmark & 0xFF);
  Tomb.F1 = DeathPlaceByte;
  Tomb.F2 = DeathDateByte;
  Tomb.Name = LeaderName;
  Tomb.Epitaph = "";
  ClearDevice();
  uui::DrawTombstone(Tomb);
  PressSpaceBar();
  if (QuitRequested != 0)
    return;
  uui::ClearRegion(0, 0xAA, 0x13F, 0xC7);
  uui::PascalText(0, 0xAF, S_EpitaphQ);
  GotoXY(0xD, 0x18);
  uui::ReadLine(Answer);
  if (QuitRequested != 0)
    return;
  if (Answer == S_Y)
  {
    do
    {
      uui::ClearRegion(0, 0xAA, 0x13F, 0xC7);
      uui::PascalText(0, 0xAD, S_TombstoneQ);
      GotoXY(1, 0x19);
      uui::ReadChoice(0, 39, S_TombChars, Answer);
      if (QuitRequested != 0)
        return;
      Tomb.Epitaph = Answer;
      if (Answer == "")
        Answer = S_N;
      else
      {
        uui::DrawTombstone(Tomb);
        uui::ClearRegion(0, 0xAA, 0x13F, 0xC7);
        uui::PascalText(0, 0xAF, S_Changes);
        GotoXY(0xA, 0x18);
        uui::ReadLine(Answer);
        if (QuitRequested != 0)
          return;
      }
    } while (Answer != S_N);
  }
  uui::ReadWriteTombstone(Tomb, true);
  uui::ClearRegion(0, 0xAC, 0x13F, 0xC7);
  uui::CenteredText(S_AllPeople, 0xA0, 0xAC);
  uui::CenteredText(S_PartyDied, 0xA0, 0xB5);
  PressSpaceBar();
}

// ---------------------------------------------------------------------------
// TradeWithEmigrant
// ---------------------------------------------------------------------------
void TradeWithEmigrant()
{
  using namespace graph;
  using namespace crt;

  TResourceRecord Supplies;
  String<7> Pad10;
  String<6> SexStr;
  Integer RType, GType;
  Integer Factor;
  Integer HaveCount;
  Integer Want, Give;
  Integer Pad2;
  Real PriceR, PriceG;
  Real Ratio;
  Boolean AcceptFlag;
  Byte Pad1;
  string MessageText;
  Boolean SpecialFlag;
  Byte Pad1b;
  Pointer ImageData;
  (void)Pad10;
  (void)Pad2;
  (void)Pad1;
  (void)Pad1b;

  uui::LoadResourceRecord(Supplies);
  ClearDevice();
  uimage::LoadImage(S_SuppliesPcc, ImageData);
  uimage::DrawImage(ImageData, TradeRect1, 0x0A, 0x26);
  uimage::DrawImage(ImageData, TradeRect2, 0x18, 0x56);
  uimage::DrawImage(ImageData, TradeRect3, 0x64, 0x60);
  uimage::DrawImage(ImageData, TradeRect4, 0xC8, 0x5E);
  uimage::FreeImage(ImageData);
  uui::ShowSupplies(ShowSuppliesFlag);
  uui::AddDay(0);
  if ((AbortFlag != 0) || (QuitRequested != 0))
    return;

  RType = uui::RandomInt(7);
  GType = uui::RandomInt(7);
  if (GType == RType)
    GType = (RType + 1) % 7;

  if (RType == 2)
    Factor = 0x14;
  else
    Factor = 1;
  PriceR = BasePrices[RType] / Factor;

  if (GType == 2)
    Factor = 0x14;
  else
    Factor = 1;
  PriceG = BasePrices[GType] / Factor;

  Ratio = Random() * 1.2 + 1.0;
  Ratio = PriceR / (PriceG * Ratio);

  HaveCount = Trunc(Supplies[RType] + 0.5);
  if (Ratio < 1.0)
  {
    Want = Trunc(1.0 / Ratio);
    Give = 1;
  }
  else
  {
    Want = 1;
    Give = Trunc(Ratio);
  }
  if (((RType == 6) && (GType == 2)) || ((RType == 2) && (GType == 6)))
  {
    Want = Want * 0x32;
    Give = Give * 0x32;
  }

  AcceptFlag = ((GType > 2) && (GType < 6) && (Give + Supplies[GType] > 3.0)) ||
               ((GType == 6) && (Give + Supplies[6] > 2000.0)) ||
               ((GType == 0) && (Give + Supplies[0] > 20.0));
  if (AcceptFlag || (Random() > 0.95))
  {
    uui::CenteredText(S_NoWant, 0xA0, 0xA0);
    uui::CenteredText(S_TradeToday, 0xA0, 0xA9);
    uui::WaitSpace();
    return;
  }

  MessageText = S_Meet + uui::ResourceLossLine(RType, Want) + S_DotTwo;
  if (HaveCount < Want)
  {
    MessageText = MessageText + S_DontHave;
    uui::PascalText(0x0E, 0x9B, uui::WrapText(0x114, MessageText));
    uui::WaitSpace();
    return;
  }

  if (Random() > 0.67)
    SexStr = S_She;
  else
    SexStr = S_He;
  MessageText = MessageText + SexStr + S_WillTrade + uui::ResourceLossLine(GType, Give) + S_Dot;
  uui::PascalText(0x0E, 0x9B, uui::WrapText(0x112, MessageText));
  uui::PascalText(0x0E, 0xC0, S_Willing);
  GotoXY(0x1C, 0x19);
  uui::ReadLine(Answer);
  if (QuitRequested != 0)
    return;
  if (Answer != S_Y)
    return;

  SpecialFlag = ((Pos(S_Wh, EventItem) > 0) && (GType == 3)) ||
                ((Pos(S_Ax, EventItem) > 0) && (GType == 4)) ||
                ((Pos(S_To, EventItem) > 0) && (GType == 5));

  Supplies[GType] = Give + Supplies[GType] - (SpecialFlag ? 1 : 0);
  Supplies[RType] = HaveCount - Want;
  uui::StoreResourceRecord(Supplies);
  if (EventFlag != 0)
    if (((Pos(S_OxItem, EventItem) > 0) && (GType == 0)) || SpecialFlag)
    {
      EventFlag = 0;
      EventItem = "";
    }
  uui::ShowSupplies(ShowSuppliesFlag);
  Delay(1000);
}

// ---------------------------------------------------------------------------
// TalkToPeople
// ---------------------------------------------------------------------------
void TalkToPeople()
{
  using namespace graph;
  using namespace crt;

  struct TDialogRec
  {
    String<29> Speaker;
    String<255> Message;
  };

  TDialogRec DialogBuf;
  std::ifstream DlgFile;
  Integer DialogIndex;
  Integer WrapWidth;
  Word IOResultCode;

  if (QuitRequested != 0)
    return;
  // Assign(DlgFile, S_DialogsRec);
  // {$I-}
  do
  {
    DlgFile.close();
    DlgFile.clear();
    DlgFile.open(S_DialogsRec, std::ios::binary);
    if (DlgFile)
      IOResultCode = 1;
    else
    {
      IOResultCode = uui::HandleDiskError();
      // A retry cannot succeed while the file is still missing; report the
      // Pascal abort code so the repeat/until terminates.
      if (IOResultCode != 3)
        IOResultCode = 3;
    }
  } while (!(IOResultCode == 1 || IOResultCode == 3));
  // {$I+}
  if (IOResultCode == 3)
    return;

  DialogIndex = static_cast<Integer>(CurrentLandmark * 3 + TalkCounter);
  TalkCounter = (TalkCounter + 1) % 3;
  DlgFile.seekg(static_cast<std::streamoff>(DialogIndex) * static_cast<std::streamoff>(sizeof(TDialogRec)));
  DlgFile.read(reinterpret_cast<char*>(&DialogBuf), sizeof(TDialogRec));
  DlgFile.close();

  ClearDevice();
  uui::InitScreen(ScreenZero, HeaderTop);
  WrapWidth = 0x140 - 2 * ScreenMargin;
  uui::PascalText(ScreenMargin, 0x2D,
                  uui::WrapText(WrapWidth, DialogBuf.Speaker + S_TellsYou) + S_Backslash);
  uui::PascalText(CursorX, CursorY,
                  uui::WrapText(WrapWidth, S_Quote + DialogBuf.Message + S_Quote));
  uui::WaitSpace();
}

// ---------------------------------------------------------------------------
// FortStore
// ---------------------------------------------------------------------------
void FortStore()
{
  using namespace graph;
  using namespace crt;

  TResourceRecord Supplies;
  Real Prices[7];
  Integer LoopI;
  Integer SavedX, SavedY;
  String<6> SuffixStr;
  Real PriceMult;
  Integer ItemIndex;
  Integer Amount;
  Integer Pad2;
  (void)Pad2;

  auto ValidatePurchase = [&]() -> Boolean
  {
    Boolean Result;
    Result = false;
    if (Amount * Prices[ItemIndex] > Money)
    {
      uui::ClearRegion(0, SavedY, 0x13F, 0xC7);
      uui::PascalText(0, SavedY, S_CannotAfford + SuffixStr + S_Period);
      uui::WaitSpace();
      return Result;
    }
    if (ItemIndex == 0)
      if (Supplies[0] + Amount > 20.0)
      {
        uui::ClearRegion(0, SavedY, 0x13F, 0xC7);
        uui::PascalText(0, SavedY, S_MaxOxen);
        uui::WaitSpace();
        return Result;
      }
    if (ItemIndex == 6)
      if (Supplies[6] + Amount > 2000.0)
      {
        uui::ClearRegion(0, SavedY, 0x13F, 0xC7);
        uui::PascalText(0, SavedY, uui::WrapText(0x10E, S_MaxFood));
        uui::WaitSpace();
        return Result;
      }
    if ((ItemIndex > 2) && (ItemIndex < 6))
      if (Supplies[ItemIndex] + Amount > 3.0)
      {
        uui::ClearRegion(0, SavedY, 0x13F, 0xC7);
        Answer = uui::ResourceLossLine(ItemIndex, 3);
        Delete(Answer, 1, 2);
        uui::PascalText(0, SavedY, uui::WrapText(0x10E, S_MaxParts + Answer + S_Period));
        uui::WaitSpace();
        return Result;
      }
    Result = true;
    return Result;
  };

  uui::LoadResourceRecord(Supplies);
  if (CurrentLandmark >= 0 && CurrentLandmark <= 2)
    PriceMult = 1.0;
  else if (CurrentLandmark >= 3 && CurrentLandmark <= 4)
    PriceMult = 1.25;
  else if (CurrentLandmark >= 5 && CurrentLandmark <= 7)
    PriceMult = 1.5;
  else if (CurrentLandmark >= 8 && CurrentLandmark <= 10)
    PriceMult = 1.75;
  else if (CurrentLandmark >= 11 && CurrentLandmark <= 12)
    PriceMult = 2.0;
  else if (CurrentLandmark == 13)
    PriceMult = 2.25;
  else if (CurrentLandmark >= 14 && CurrentLandmark <= 17)
    PriceMult = 2.5;
  else
    PriceMult = 1.0;

  ClearDevice();
  SetFillStyle(1, 3);
  Bar(0x56, 0, 0xEA, 0x17);
  FortFlag = 0;
  uui::SetTextAttr(0, 3);
  uui::CenteredText(uui::GetLocationName(static_cast<Integer>(CurrentLandmark & 0xFF)), 0xA0, 3);
  uui::CenteredText(uui::GetDateString(), 0xA0, 0xC);
  uui::SetTextAttr(3, 0);
  FortFlag = 3;
  uui::PascalText(0, 0x26, S_YouMayBuy);
  uui::PascalText(CursorX + 0x14, CursorY, S_OxenLine);
  SavedX = PrevCursorX;
  SavedY = PrevCursorY;
  uui::PascalText(CursorX, CursorY, S_Menu2);
  CursorX = SavedX;
  CursorY = SavedY;

  for (LoopI = 0; LoopI <= 6; ++LoopI)
  {
    Prices[LoopI] = BasePrices[LoopI] * PriceMult;
    Str(Prices[LoopI], SuffixStr, 5, 2);
    uui::PascalText(CursorX, CursorY, SuffixStr + S_Per + ItemNames[LoopI]);
  }

  while (true)
  {
    uui::ClearRegion(0, 0x85, 0x13F, 0xC7);
    uui::PascalText(0, 0x87, S_YouHave + uui::FormatMoney(Money, false) + S_ToSpend);
    GotoXY(0x0F, 0x13);
    uui::ReadChoice(1, 1, S_Choices18, Answer);
    if (QuitRequested != 0)
      return;
    if (Answer == S_Choice8)
    {
      uui::StoreResourceRecord(Supplies);
      return;
    }
    ItemIndex = uui::ParseChoice(Answer) - 1;
    Amount = 1;
    SuffixStr = "";
    SavedX = CursorX;
    SavedY = CursorY + 7;
    if (ValidatePurchase())
    {
      uui::PascalText(0, SavedY, S_HowMany + ItemNames[ItemIndex] + ItemSuffix[ItemIndex] + S_QSpace);
      GotoXY((PrevCursorX + 4) / 8 + 1, 0x15);
      if (ItemIndex == 6)
        Amount = 4;
      else
        Amount = 3;
      uui::ReadChoice(1, Amount, S_Digits, Answer);
      if (QuitRequested != 0)
        return;
      Amount = uui::ParseChoice(Answer);
      SuffixStr = S_Many;
      SavedX = 0;
      if (ValidatePurchase())
      {
        if (ItemIndex == 2)
          Supplies[2] = Supplies[2] + Amount * 20;
        else
          Supplies[ItemIndex] = Supplies[ItemIndex] + Amount;
        Money = Money - Amount * Prices[ItemIndex];
      }
    }
    if (QuitRequested != 0)
      return;
  }
}

// ---------------------------------------------------------------------------
// ChangePace
// ---------------------------------------------------------------------------
void ChangePace()
{
  using namespace graph;
  using namespace crt;

  Integer Choice;

  do
  {
    ClearDevice();
    uui::InitScreen(ScreenZero, HeaderTop);
    uui::CenteredText(S_ChangePace, 0xA0, 0x1B);
    uui::CenteredText(S_Currently + uui::PaceName() + S_QuoteClose, 0xA0, 0x24);
    uui::PascalText(ScreenMargin, 0x37, S_PaceMenu);
    uui::PascalText(PrevCursorX, PrevCursorY, S_PaceFind);
    uui::PascalText(ScreenMargin, CursorY, LocationPrompt);
    GotoXY(0x1A, 0x12);
    uui::ReadChoice(0, 1, S_Choices14, Answer);
    ClearDevice();
    if (QuitRequested != 0)
      return;
    if (Answer == "")
      return;
    Choice = uui::ParseChoice(Answer);
    switch (Choice)
    {
      case 1:
        Pace = 0;
        break;
      case 2:
        Pace = 1;
        break;
      case 3:
        Pace = 2;
        break;
      case 4:
      {
        SetColor(1);
        Line(0x0A, 0x12, 0x38, 0x12);
        uui::PascalText(0x0A, 0x0A, uui::WrapText(0x12C, S_Steady));
        Line(0x0A, CursorY + 8, 0x50, CursorY + 8);
        uui::PascalText(0x0A, CursorY, uui::WrapText(0x12C, S_Strenuous));
        Line(0x0A, CursorY + 8, 0x44, CursorY + 8);
        uui::PascalText(0x0A, CursorY, uui::WrapText(0x12C, S_Grueling));
        uui::WaitSpace();
        ClearDevice();
        if (QuitRequested != 0)
          return;
        break;
      }
    }
  } while (Choice >= 4);
}

// ---------------------------------------------------------------------------
// ChangeFoodRations
// ---------------------------------------------------------------------------
void ChangeFoodRations()
{
  using namespace graph;
  using namespace crt;

  Word SavedX;

  ClearDevice();
  uui::InitScreen(ScreenZero, 0xB6);
  uui::CenteredText(S_ChangeRations, 0xA0, 0x18);
  uui::CenteredText(S_Currently + uui::RationName() + S_QuoteClose, 0xA0, 0x21);
  uui::PascalText(ScreenMargin, 0x33, S_RationMenu);
  SavedX = static_cast<Word>(PrevCursorX);
  uui::PascalText(SavedX, PrevCursorY, S_Filling);
  uui::PascalText(ScreenMargin, CursorY, S_TwoDot);
  uui::PascalText(SavedX, PrevCursorY, S_Meager);
  uui::PascalText(ScreenMargin, CursorY, S_ThreeDot);
  uui::PascalText(SavedX, PrevCursorY, S_BareBones);
  uui::PascalText(ScreenMargin, CursorY, LocationPrompt);
  GotoXY(0x1A, 0x16);
  uui::ReadChoice(0, 1, S_Choices13, Answer);
  ClearDevice();
  if ((QuitRequested != 0) || (Answer == ""))
    return;
  MenuChoice = static_cast<Word>(uui::ParseChoice(Answer));
  switch (MenuChoice)
  {
    case 1:
      Rations = 0;
      break;
    case 2:
      Rations = 1;
      break;
    case 3:
      Rations = 2;
      break;
  }
}

// ---------------------------------------------------------------------------
// RestPrompt
// ---------------------------------------------------------------------------
void RestPrompt()
{
  using namespace crt;

  Integer Days, I;

  uui::DrawResultPanel(0x37, 0x40, 0x108, 0x5D);
  uui::PascalText(CursorX, CursorY, S_RestQ);
  GotoXY(0x17, 0x0B);
  uui::ReadChoice(1, 1, S_Digits, Answer);
  Days = uui::ParseChoice(Answer);
  I = 0;
  while ((I < Days) && (AbortFlag == 0))
  {
    Delay(0x2BC);
    uui::AddDay(0);
    uui::ClearRegion(0, 9, 0x13F, 0x13);
    uui::CenteredText(uui::GetDateString(), 0xA0, 9);
    I = I + 1;
  }
  uui::RestorePalette();
}

// ---------------------------------------------------------------------------
// HandleDalles
// ---------------------------------------------------------------------------
void HandleDalles()
{
  using namespace graph;
  using namespace crt;

  constexpr Integer MAX_RECT = 18;
  using TImagePtr = Pointer;

  Char Ch;
  TObstacle Obstacles[9];
  Integer RightBase, MidB, MidA, LeftBase;
  Integer Speed, Direction;
  Byte Pad130[130];
  Integer FrameCounter, Timer;
  Integer OutF8, OutFA;
  Byte FlagFB, FlagFC, FlagFD, FlagFE;
  Pointer FloatImage;
  LongInt SizeSaved;
  LongInt Size1, Size2, Size3;
  Pointer SavedImage;
  Pointer Frame1, Frame2, Frame3, Frame4;
  Word FillColor, LineColor;
  (void)MAX_RECT;
  (void)Ch;
  (void)Pad130;

  auto RectIntersect = [&](TObstacle& R1, TObstacle& R2) -> Boolean
  {
    Boolean Hit;
    Boolean Result;
    Hit = (R1.A > R2.C) || (R1.D > R2.B) || (R2.A > R1.C) || (R2.D > R1.B);
    Result = !Hit;
    return Result;
  };

  auto DrawScene = [&]()
  {
    Integer Count, I, X, Y;
    TObstacle* P;
    (void)P;
    // with Obstacles[0] do
    for (I = 0; I <= 9; ++I)
    {
      X = Obstacles[0].A + WaveX[I] - 2;
      Y = Obstacles[0].B - 0x1A + WaveY[I] - AnimRects[I].D;
      uimage::DrawImage(FloatImage, AnimRects[I], X, Y);
    }
    if (Y < 0x32)
    {
      SetColor(LineColor);
      for (I = 0x35 - Y; I >= 0; --I)
        Line(Obstacles[0].A - 4, LeftBase - Trunc((Obstacles[0].A - 4) * 0.5) - I, Obstacles[0].C,
             LeftBase - Trunc(Obstacles[0].C * 0.5) - I - 1);
      if (Y < 0x26)
      {
        Count = static_cast<Integer>(Round((0x26 - Y) * 0.5));
        if (GraphicsColourFlag != 0)
          Y = Y + 1;
        for (I = Count; I >= 1; --I)
          uimage::DrawImage(FloatImage, AnimRectsTail[Count], X, Y);
      }
    }
    if (Obstacles[0].B + 9 > 0x84)
    {
      SetColor(LineColor);
      for (I = Obstacles[0].B + 9 - 0x84; I >= 0; --I)
        Line(Obstacles[0].A - 0xC, I + 0xC7 - Trunc((Obstacles[0].A - 0xC - RightBase) * 0.5),
             Obstacles[0].C + 8, I + 0xC7 - Trunc((Obstacles[0].C + 8 - RightBase) * 0.5));
      // Pascal's for-loop leaves I = 0 for the following Line.
      I = 0;
      Line(Obstacles[0].A - 0xA, I + 0xC7 - Trunc((Obstacles[0].A - 0xC - RightBase) * 0.5),
           Obstacles[0].C + 6, I + 0xC7 - Trunc((Obstacles[0].C + 8 - RightBase) * 0.5));
    }
  };

  auto MoveRaft = [&](Integer Delta)
  {
    if (Abs(Delta) > 1)
      Delta = Trunc(Delta / 2.0);
    // with Obstacles[0] do
    Obstacles[0].B = Obstacles[0].B + Delta;
    Obstacles[0].D = Obstacles[0].D + Delta;
    Obstacles[0].A = Obstacles[0].A + Delta * 2;
    Obstacles[0].C = Obstacles[0].C + Delta * 2;
    if (Delta != 0)
      DrawScene();
    else
      Delay(6);
  };

  auto BuildDamage = [&](Integer SlotIndex)
  {
    Integer Pad2;
    Integer LineCount;
    string MessageText;
    string LossText;
    (void)Pad2;
    if (SlotIndex != 8)
      uui::LossAnimation();
    if ((SlotIndex >= 2) && (SlotIndex <= 5))
    {
      MessageText = S_Rock;
      LossText = uui::DrownPeople(0.6) + uui::LoseOxen(0.6) + uui::LoseSupplies(0.7);
    }
    if (SlotIndex == 9)
    {
      MessageText = S_Shore;
      LossText = uui::DrownPeople(0.15) + uui::LoseOxen(0.3) + uui::LoseSupplies(0.5);
    }
    if (SlotIndex == 8)
    {
      MessageText = S_Missed;
      LossText = uui::LoseSupplies(0.5);
      if (Length(LossText) == 0)
        LossText = S_Backslash;
    }
    if (DrownedCount > 9)
    {
      MessageText = MessageText + S_Destroyed;
      LossText = S_Backslash;
      AbortFlag = 1;
    }
    else if (Length(LossText) > 0)
      MessageText = MessageText + S_YouLost;

    MessageText = uui::WrapText(0xF0, MessageText);
    LineCount = uui::CountLines(MessageText + LossText);
    if (LineCount == 0)
      LineCount = 1;
    uui::DrawResultPanel(0x1E, 0x32, 0x122, LineCount * 9 + 0x3D);
    uui::PascalText(CursorX, CursorY, MessageText);
    uui::PascalText(CursorX + 0x18, PrevCursorY, LossText);
    uui::WaitSpace();
    uui::RestorePalette();
    if (QuitRequested != 0)
      return;
    Delay(0x1F4);
    if (AbortFlag != 0)
    {
      uui::DrawResultPanel(0x3E, 0x50, 0x102, 0x6D);
      uui::PascalText(CursorX, CursorY, S_EveryoneDied);
      uui::WaitSpace();
      uui::RestorePalette();
      if (QuitRequested != 0)
        return;
      Delay(0x1F4);
    }
  };

  auto UpdateSpecials = [&]()
  {
    auto UpdateSpecial = [&](Integer Index)
    {
      Pointer Image;
      if (Index == 8)
        Image = Frame4;
      else
        Image = Frame3;
      // with Obstacles[Index] do
      if (Obstacles[Index].C > 0x13D)
      {
        Obstacles[Index].Active = 0;
        SetFillStyle(1, LineColor);
        Bar(Obstacles[Index].A, Obstacles[Index].D, 0x13F, Obstacles[Index].B);
      }
      else
      {
        PutImage(Obstacles[Index].A, Obstacles[Index].B - AnimRects[Obstacles[Index].Kind].D, Image, 0);
        Obstacles[Index].A = Obstacles[Index].A + 2;
        Obstacles[Index].C = Obstacles[Index].C + 2;
        Obstacles[Index].D = Obstacles[Index].D - 1;
        Obstacles[Index].B = Obstacles[Index].B - 1;
      }
    };

    // with Obstacles[7] do
    if (Obstacles[7].Active == 0)
      Delay(6);
    else
    {
      UpdateSpecial(7);
      if (Obstacles[7].Active == 0)
      {
        Obstacles[7].A = RightBase + 0x2E;
        Obstacles[7].B = 0xC7;
        Obstacles[7].C = Obstacles[7].A + 0x17;
        Obstacles[7].D = Obstacles[7].B - 0x16;
      }
    }
    if (Obstacles[8].Active != 0)
      UpdateSpecial(8);
    else
      Delay(6);
  };

  auto UpdateObstacles = [&]()
  {
    Integer I, J, EmptySlot;
    Boolean Ok;
    Pointer Image;

    auto CollisionGeometry = [&](Integer Index, Integer& HitType, Integer& HitFlag)
    {
      Integer RelX, RelY;
      Boolean Cond1, Cond2, Cond3, Cond4;
      HitType = 0;
      HitFlag = 0;
      RelX = Obstacles[Index].A + 0x13 - Obstacles[0].A;
      RelY = Obstacles[0].B - Obstacles[Index].B + 8;
      if ((RelX < 0) || (RelX > 0x32) || (RelY < 0) || (RelY > 0x24))
        return;
      HitType = 1;
      Cond1 = RelY + 5 > Trunc((RelX - 0x13) / 2.0);
      Cond2 = RelY * 2 + RelX > 0xB;
      Cond3 = RelY - 0xB < Trunc(RelX / 2.0);
      Cond4 = RelY - 0xA < 0x10 - Trunc((RelX - 0x1B) / 2.0);
      if (!(Cond1 && Cond2 && Cond3 && Cond4))
        return;
      HitType = 2;
      if (RelY <= RelX / 2.0)
        HitFlag = 1;
    };

    auto RemoveObstacle = [&](Integer Index)
    {
      // with Obstacles[Index] do
      SetFillStyle(1, FillColor);
      if (Obstacles[Index].C > 0x13F)
        Obstacles[Index].C = 0x13F;
      if (Obstacles[Index].D < 0)
        Obstacles[Index].D = 0;
      Bar(Obstacles[Index].A, Obstacles[Index].D, Obstacles[Index].C, Obstacles[Index].B);
      Obstacles[Index].C = 0;
      Obstacles[Index].A = 0;
      Obstacles[Index].D = 0;
      Obstacles[Index].B = 0;
    };

    EmptySlot = 0;
    for (I = 2; I <= 5; ++I)
      if (Obstacles[I].C == 0)
        EmptySlot = I;
    if ((Random() < 0.04) && (EmptySlot > 0))
    {
      // with Obstacles[EmptySlot] do
      do
      {
        Ok = true;
        Obstacles[EmptySlot].Kind = uui::RandomInt(2) + 10;
        I = uui::RandomInt(2);
        switch (I)
        {
          case 0:
            Obstacles[EmptySlot].A = 0;
            Obstacles[EmptySlot].C = 0x14;
            Obstacles[EmptySlot].B = uui::RandomInt(0xB4 - LeftBase) + LeftBase + 0x14;
            Obstacles[EmptySlot].D = Obstacles[EmptySlot].B - 0x13;
            break;
          case 1:
            Obstacles[EmptySlot].A = uui::RandomInt(RightBase - 0x14);
            Obstacles[EmptySlot].C = Obstacles[EmptySlot].A + 0x14;
            Obstacles[EmptySlot].B = 0xC7;
            Obstacles[EmptySlot].D = Obstacles[EmptySlot].B - 0x13;
            break;
        }
        for (J = 2; J <= 5; ++J)
          if (J != EmptySlot)
            if (RectIntersect(Obstacles[EmptySlot], Obstacles[J]))
              Ok = false;
      } while (!Ok);
    }
    DrownedCount = 0;
    for (I = 2; I <= 5; ++I)
    {
      if (Obstacles[I].C > 0)
      {
        // with Obstacles[I] do
        Obstacles[I].A = Obstacles[I].A + 2;
        Obstacles[I].C = Obstacles[I].C + 2;
        Obstacles[I].D = Obstacles[I].D - 1;
        Obstacles[I].B = Obstacles[I].B - 1;
        if ((Obstacles[I].C > 0x13F) || (Obstacles[I].D < 0))
          RemoveObstacle(I);
        else
        {
          CollisionGeometry(I, OutF8, OutFA);
          if (Obstacles[I].Kind == 10)
            Image = Frame1;
          else
            Image = Frame2;
          PutImage(Obstacles[I].A, Obstacles[I].B - AnimRects[Obstacles[I].Kind].D, Image, 0);
          if (OutF8 > 0)
            if (OutFA == 0)
              DrawScene();
          if (OutF8 == 2)
          {
            BuildDamage(I);
            if ((AbortFlag != 0) || (QuitRequested != 0))
              return;
            RemoveObstacle(I);
            DrawScene();
          }
        }
      }
    }
  };

  auto CaptureFrames = [&](Boolean Save)
  {
    if (Save == true)
    {
      Size1 = ImageSize(AnimRects[11].A, AnimRects[11].B, AnimRects[11].A + AnimRects[11].C,
                        AnimRects[11].B + AnimRects[11].D);
      GetMem(Frame1, Size1);
      GetMem(Frame2, Size1);
      Size2 = ImageSize(AnimRects[12].A, AnimRects[12].B, AnimRects[12].A + AnimRects[12].C,
                        AnimRects[12].B + AnimRects[12].D);
      GetMem(Frame3, Size2);
      Size3 = ImageSize(AnimRects[13].A, AnimRects[13].B, AnimRects[13].A + AnimRects[13].C,
                        AnimRects[13].B + AnimRects[13].D);
      GetMem(Frame4, Size3);

      uimage::DrawImage(FloatImage, AnimRects[10], 0, 0);
      GetImage(0, 0, AnimRects[10].C - 1, AnimRects[10].D, Frame1);
      uimage::DrawImage(FloatImage, AnimRects[11], 0, 0);
      GetImage(0, 0, AnimRects[11].C - 1, AnimRects[11].D, Frame2);
      uimage::DrawImage(FloatImage, AnimRects[12], 0, 0);
      GetImage(0, 0, AnimRects[12].C - 1, AnimRects[12].D, Frame3);
      uimage::DrawImage(FloatImage, AnimRects[13], 0, 0);
      GetImage(0, 0, AnimRects[13].C - 1, AnimRects[13].D, Frame4);
    }
    else
    {
      FreeMem(Frame4, Size3);
      FreeMem(Frame3, Size2);
      FreeMem(Frame2, Size1);
      FreeMem(Frame1, Size1);
    }
  };

  auto InitSimulation = [&]()
  {
    Integer I;
    Char Ch;
    (void)Ch;
    SetFillStyle(1, FillColor);
    Bar(0, 0, 0x13F, 0xC7);
    for (I = 2; I <= 5; ++I)
    {
      Obstacles[I].D = 0;
      Obstacles[I].B = 0;
      Obstacles[I].A = 0;
      Obstacles[I].C = 0;
      Obstacles[I].Kind = 0;
      Obstacles[I].Active = 0;
    }
    RightBase = 0x64;
    MidB = 0x59;
    MidA = 0xBE;
    LeftBase = 0x5F;
    SetFillStyle(1, LineColor);
    SetColor(LineColor);
    FillPoly(3, PatternA);
    FillPoly(3, PatternB);
    while (KeyPressed())
      Ch = ReadKey();
    Speed = 0;
    Direction = -1;
    // with Obstacles[0] do
    Obstacles[0].Kind = 0;
    Obstacles[0].A = 0xBE;
    Obstacles[0].B = 0x73;
    Obstacles[0].C = Obstacles[0].A + 0x23;
    Obstacles[0].D = Obstacles[0].B - 0x1A;
    // with Obstacles[8] do
    Obstacles[8].Kind = 0xD;
    Obstacles[8].A = RightBase + 0x3E;
    Obstacles[8].B = 0xC7;
    Obstacles[8].C = Obstacles[8].A + 0x21;
    Obstacles[8].D = Obstacles[8].B - 0x1F;
    Obstacles[8].Active = 0;
    // with Obstacles[7] do
    Obstacles[7].Kind = 0xC;
    Obstacles[7].A = RightBase + 0x2E;
    Obstacles[7].B = 0xC7;
    Obstacles[7].C = Obstacles[7].A + 0x19;
    Obstacles[7].D = Obstacles[7].B - 0x16;
    Obstacles[7].Active = 0;
    DrawScene();
    Timer = -12;
    FrameCounter = 1;
    FlagFD = 0;
    FlagFE = 0;
    TickCount = 0;
  };

  auto HandleKey = [&]()
  {
    Char Key;
    Integer PadKey;
    Integer OldSpeed;
    (void)PadKey;
    OldSpeed = Speed;
    uui::GetKey(Key);
    if (QuitRequested != 0)
      return;
    switch (static_cast<unsigned char>(Key))
    {
      case 0xC8:
      case 0x38:
      case 0xC7:
      case 0x37:
      case 0xCB:
      case 0x34:
      case 0x3C:
      case 0x2C:
        Direction = Direction - 1;
        if (Direction < -1)
          Direction = -1;
        if (Direction != Speed)
          Timer = 0;
        break;
      case 0xD0:
      case 0x32:
      case 0xD1:
      case 0x33:
      case 0xCD:
      case 0x36:
      case 0x3E:
      case 0x2E:
        Direction = Direction + 1;
        if (Direction > 1)
          Direction = 1;
        if (Direction != Speed)
          Timer = 0;
        break;
    }
    (void)OldSpeed;
  };

  auto FrameStep = [&]()
  {
    while (true)
    {
      if (QuitRequested != 0)
        return;
      if (AbortFlag != 0)
        return;
      if (FlagFD != 0)
        return;
      HandleKey();
      if (QuitRequested != 0)
        return;
      if (Odd(Timer) || (Timer > 6))
      {
        MoveRaft(Speed + Direction);
        FlagFB = static_cast<Byte>(Obstacles[0].B > 0x82);
        FlagFC = static_cast<Byte>(Obstacles[0].D + 0xE < 0x32);
        if ((FlagFC != 0) || ((FlagFB != 0) && (FlagFE == 0)))
        {
          BuildDamage(9);
          Speed = -Speed;
          if (FlagFB != 0)
            Direction = -1;
          else
            Direction = 1;
        }
        if ((FlagFB != 0) && (FlagFE != 0))
          FlagFD = 1;
      }
      UpdateObstacles();
      if ((AbortFlag != 0) || (QuitRequested != 0))
        return;
      UpdateSpecials();
      if (Timer == 6)
        Speed = Direction;
      if (FrameCounter % 0x258 == 0)
        Obstacles[7].Active = 1;
      if (FrameCounter == 0x7D0)
        Obstacles[8].Active = 1;
      if (FrameCounter == 0x7DF)
        FlagFE = 1;
      if (FrameCounter == 0x834)
      {
        BuildDamage(8);
        FlagFD = 1;
      }
      do
      {
      } while (TickCount < 1);
      TickCount = 0;
      Timer = Timer + 1;
      FrameCounter = FrameCounter + 1;
    }
  };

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
  SizeSaved = ImageSize(0x26, 0x31, 0x11A, 0x52);
  GetMem(SavedImage, SizeSaved);
  GetImage(0x26, 0x31, 0x11A, 0x52, SavedImage);
  uui::ClearRegion(0x26, 0x31, 0x11A, 0x52);
  uui::PascalText(0x2C, 0x35, S_RaftInstr1);
  uui::WaitSpace();
  if (QuitRequested != 0)
    return;
  FreeMem(SavedImage, SizeSaved);
  Delay(0x12C);
  SizeSaved = ImageSize(0x22, 0x31, 0x11C, 0x5C);
  GetMem(SavedImage, SizeSaved);
  GetImage(0x22, 0x31, 0x11C, 0x5C, SavedImage);
  uui::ClearRegion(0x22, 0x31, 0x11C, 0x5C);
  uui::PascalText(0x28, 0x35, uui::WrapText(0xF0, S_RaftInstr2));
  uui::WaitSpace();
  if (QuitRequested != 0)
    return;
  FreeMem(SavedImage, SizeSaved);
  Delay(0x258);
  uimage::LoadImage(S_FloatPcc, FloatImage);
  CaptureFrames(true);
  InitSimulation();
  umem::SetInterruptVector(0x1C, uui::TimerVector);
  FrameStep();
  umem::SetInterruptVector(0x1C, uui::OldTimerVector);
  CaptureFrames(false);
  uimage::FreeImage(FloatImage);
  if ((AbortFlag != 0) || (QuitRequested != 0))
    return;
  Delay(0x3E8);
  ClearDevice();
  DeathDateByte = 0;
  TravelFlag1 = 1;
}

} // namespace uarrival
