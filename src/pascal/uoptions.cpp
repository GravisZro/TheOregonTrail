#include "pascal/uoptions.h"

#include <cstdio>

namespace uoptions
{

namespace
{

// --- Minimal `file of record` support -----------------------------------
// The Pascal unit rewrites TOMB.REC / JOYCAL.REC directly.  UUI has no
// generic file-of-record helper, so these keep the Assign/Rewrite/Write/
// Close shape over stdio.
struct TBinaryFile
{
  string Name;
  std::FILE* Handle;

  TBinaryFile() : Handle(nullptr) {}
};

void Assign(TBinaryFile& F, const string& Name)
{
  F.Name = Name;
  F.Handle = nullptr;
}

void Rewrite(TBinaryFile& F)
{
  if (F.Handle)
    std::fclose(F.Handle);
  F.Handle = std::fopen(F.Name.toStd().c_str(), "wb");
}

template <typename T>
void Write(TBinaryFile& F, const T& Rec)
{
  if (F.Handle)
    std::fwrite(&Rec, sizeof Rec, 1, F.Handle);
}

// TJoyCalRecord is 4 Words + 1 Boolean = 9 bytes on disk (no tail padding).
void Write(TBinaryFile& F, const TJoyCalRecord& Rec)
{
  Byte Enabled;
  if (!F.Handle)
    return;
  std::fwrite(&Rec.Left, sizeof(Word), 1, F.Handle);
  std::fwrite(&Rec.Right, sizeof(Word), 1, F.Handle);
  std::fwrite(&Rec.Up, sizeof(Word), 1, F.Handle);
  std::fwrite(&Rec.Down, sizeof(Word), 1, F.Handle);
  Enabled = Rec.Enabled ? 1 : 0;
  std::fwrite(&Enabled, 1, 1, F.Handle);
}

void Close(TBinaryFile& F)
{
  if (F.Handle)
  {
    std::fclose(F.Handle);
    F.Handle = nullptr;
  }
}

} // namespace

void ManagementOptions()
{
  using namespace graph;
  using namespace crt;

  Word Choice;

  // 0x0F340:0x009B -- erase current Top Ten list and restore original list.
  auto EraseTopTenList = [&]()
  {
    String<127> Buf; // reserved local: original frame is 0x80
    (void)Buf;

    ClearDevice();
    uui::CenteredText(EraseTopTenListTitle, 0xA0, 0);
    SetColor(1);
    Line(0, 0x16, 0x13F, 0x16);
    uui::PascalText(0x10, 0x43, EraseTopTenText);
    GotoXY(0x1B, 0x0F);
    uui::ReadLine(Answer);
    if (QuitRequested != 0)
      return;
    if (Answer == NoAnswer)
      return;
    if (QuitRequested != 0)
      return;
    CurrentHighScores = DefaultHighScores;
    uui::WriteHighScores();
  };

  // 0x0F340:0x0264 -- erase tombstone messages.
  auto EraseTombstoneMessages = [&]()
  {
    TBinaryFile TombFile; // file of TTombRecord
    TTombRecord TombBuf;
    Word Err;

    TombBuf[0] = 0;
    TombBuf[1] = 0;
    TombBuf[2] = 0;
    TombBuf[3] = 0;
    TombBuf[14] = 0;
    uui::CenteredText(EraseTombstoneTitle, 0xA0, 0);
    SetColor(1);
    Line(0, 0x16, 0x13F, 0x16);
    uui::PascalText(ScreenMargin - 2, 0x30, uui::WrapText(0x140 - ScreenMargin * 2, TombstoneWarning));
    uui::PascalText(CursorX, CursorY, DoYouWantThis);
    GotoXY(0x1D, 0x10);
    uui::ReadLine(Answer);
    uui::ClearRegion(0, 0x17, 0x13F, 0xC7);
    if (QuitRequested != 0)
      return;
    if (Answer == YesAnswer)
    {
      if (QuitRequested != 0)
        return;
      uui::PascalText(ScreenMargin, 0x5A, RemovingTombstones);
      Assign(TombFile, TombFileName);
      do
      {
        Rewrite(TombFile);
        Err = uui::HandleDiskError();
      } while (!((Err == 1) || (Err == 3)));
      if (Err != 3)
      {
        Write(TombFile, TombBuf);
        Write(TombFile, TombBuf);
        Close(TombFile);
      }
    }
  };

  // 0x0F340:0x04B3 -- erase one or all saved games.
  auto EraseSavedGames = [&]()
  {
    Integer Index;
    Integer Slot;
    uui::TSaveArray GameRecords;

    uui::CenteredText(EraseSavedGamesTitle, 0xA0, 0);
    SetColor(1);
    Line(0, 0x16, 0x13F, 0x16);
    uui::ReadGameRecords(GameRecords);
    if (GameRecords[0].Valid == 0)
    {
      uui::CenteredText(NoSavedGamesText, 0xA0, 0x5A);
      uui::WaitSpace();
      return;
    }
    uui::PascalText(ScreenMargin - 10, 0x4B, EraseSavedMenu + ChoicePrompt);
    GotoXY(0x19, 0x10);
    uui::ReadChoice(1, 1, EraseSavedChoices, Answer);
    uui::ClearRegion(0, 0x17, 0x13F, 0xC7);
    if (QuitRequested != 0)
      return;
    Choice = static_cast<Word>(uui::ParseChoice(Answer));
    switch (Choice)
    {
      case 1:
      {
        uui::SelectSavedGame(ErasePrefix, Slot);
        uui::ReadGameRecords(GameRecords);
        if (Slot < 39)
          for (Index = Slot; Index <= 38; ++Index)
            GameRecords[Index] = GameRecords[Index + 1];
        GameRecords[39] = EmptyGameRecord;
        ClearDevice();
        uui::PascalText(ScreenMargin, 0x5A, OneMomentText);
        uui::WriteGameRecords(GameRecords);
      }
      break;
      case 2:
      {
        uui::PascalText(ScreenMargin - 4, 0x4F, EraseAllText);
        GotoXY(0x16, 0x0C);
        uui::ReadLine(Answer);
        if (QuitRequested != 0)
          return;
        ClearDevice();
        if (Answer == SavedNoAnswer)
          return;
        uui::PascalText(ScreenMargin, 0x5A, RemovingSavedGames);
        for (Index = 0; Index <= 39; ++Index)
          GameRecords[Index] = EmptyGameRecord;
        uui::WriteGameRecords(GameRecords);
      }
      break;
    }
  };

  // 0x0F340:0x06EC -- save joystick calibration/state to JOYCAL.REC.
  auto SaveJoystickCalibration = [&]()
  {
    TJoyCalRecord Cal;
    TBinaryFile JoyFile; // file of TJoyCalRecord
    Word Err;

    Cal.Left = JoyLeft;
    Cal.Right = JoyRight;
    Cal.Up = JoyUp;
    Cal.Down = JoyDown;
    Cal.Enabled = JoystickEnabled;
    if (QuitRequested != 0)
      return;
    Assign(JoyFile, JoyCalFileName);
    do
    {
      Rewrite(JoyFile);
      Err = uui::HandleDiskError();
    } while (!((Err == 1) || (Err == 3)));
    if (Err != 3)
    {
      Write(JoyFile, Cal);
      Close(JoyFile);
    }
  };

  // 0x0F340:0x0980 -- calibrate joystick "A".
  auto CalibrateJoystick = [&]()
  {
    Word Reserved;   // original frame is 0x10A
    Word CursorSave;
    Integer JoyX;
    Integer JoyY;
    Byte Flag1;
    Byte Flag2;
    (void)Reserved;

    uui::CenteredText(CalibrateTitle, 0xA0, 0);
    SetColor(1);
    Line(0, 0x16, 0x13F, 0x16);
    uui::PascalText(ScreenMargin - 2, 0x35, uui::WrapText(0x140 - ScreenMargin * 2, CalibrateIntro));
    uui::PascalText(CursorX, CursorY, DoYouWantCalibrate);
    GotoXY(0x1D, 0x0B);
    uui::ReadLine(Answer);
    uui::ClearRegion(0, 0x17, 0x13F, 0xC7);
    if (QuitRequested != 0)
      return;
    if (Answer == CalNoAnswer)
      return;
    if (!uui::DetectJoystick())
    {
      uui::CenteredText(CantDetectJoystick, 0xA0, 0x5A);
      uui::WaitSpace();
    }
    else
    {
      uui::PascalText(ScreenMargin - 2, 0x30, uui::WrapText(0x140 - ScreenMargin * 2, CalibrateExplain1));
      uui::PascalText(CursorX, CursorY + 9, uui::WrapText(0x140 - ScreenMargin * 2, CalibrateExplain2));
      uui::WaitSpace();
      if (QuitRequested != 0)
        return;
      uui::ClearRegion(0, 0x17, 0x13F, 0xC7);

      uui::PascalText(ScreenMargin - 2, 0x30, PositionPrompt + LeftText);
      CursorSave = TextX;
      uui::WaitSpace();
      if (QuitRequested != 0)
        return;
      uui::GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyLeft = JoyX;
      uui::PascalText(CursorSave, TextY, OkText);

      uui::PascalText(ScreenMargin - 2, 0x3C, PositionPrompt + RightText);
      uui::WaitSpace();
      if (QuitRequested != 0)
        return;
      uui::GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyRight = JoyX;
      uui::PascalText(CursorSave, TextY, OkText);

      uui::PascalText(ScreenMargin - 2, 0x48, PositionPrompt + UpText);
      uui::WaitSpace();
      if (QuitRequested != 0)
        return;
      uui::GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyUp = JoyY;
      uui::PascalText(CursorSave, TextY, OkText);

      uui::PascalText(ScreenMargin - 2, 0x54, PositionPrompt + DownText);
      uui::WaitSpace();
      if (QuitRequested != 0)
        return;
      uui::GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyDown = JoyY;
      uui::PascalText(CursorSave, TextY, OkText);

      SaveJoystickCalibration();
      uui::ClearRegion(0, 0x17, 0x13F, 0xC7);
      uui::CenteredText(JoystickReady, 0xA0, 0x5A);
      uui::WaitSpace();
    }
  };

  // 0x0F340:0x0D54 -- toggle joystick use and display message.
  auto ToggleJoystickMessage = [&]()
  {
    String<10> State1;
    String<10> State2;

    JoystickEnabled = !JoystickEnabled;
    SaveJoystickCalibration();
    if (QuitRequested != 0)
      return;
    if (JoystickEnabled)
    {
      State1 = OffText;
      State2 = IgnoreText;
    }
    else
    {
      State1 = OnText;
      State2 = UseText;
    }
    uui::ClearRegion(0, 0x17, 0x13F, 0xC7);
    uui::PascalText(0x0A, 0x4B, JoystickNow + State1 + ComputerWill + State2 + InputFrom + JoystickDuring +
                                       FloatingGames);
    uui::WaitSpace();
  };

  do
  {
    ClearDevice();
    uui::CenteredText(OregonTrailTitle, 0xA0, 0);
    uui::CenteredText(VersionText, 0xA0, 0x0A);
    SetColor(1);
    Line(0, 0x16, 0x13F, 0x16);
    uui::CenteredText(ManagementTitle, 0xA0, 0x1B);
    uui::PascalText(ScreenMargin - 10, 0x35, ManagementMenu);
    if (JoystickEnabled)
      uui::PascalText(TextX, TextY, OnWord);
    else
      uui::PascalText(TextX, TextY, OffWord);
    uui::PascalText(ScreenMargin - 10, CursorY, ManagementFooter + ChoicePrompt);
    GotoXY(0x19, 0x14);
    uui::ReadChoice(1, 1, ManagementChoices, Answer);
    ClearDevice();
    if (QuitRequested != 0)
      return;
    Choice = static_cast<Word>(uui::ParseChoice(Answer));
    switch (Choice)
    {
      case 1:
      {
        uui::DrawTopTenTable(CurrentTopTenTitle, CurrentHighScores, 5);
        uui::WaitSpace();
      }
      break;
      case 2:
      {
        uui::DrawTopTenTable(OriginalTopTenTitle, DefaultHighScores, 5);
        uui::WaitSpace();
      }
      break;
      case 3:
        EraseTopTenList();
        break;
      case 4:
        EraseTombstoneMessages();
        break;
      case 5:
        EraseSavedGames();
        break;
      case 6:
        ToggleJoystickMessage();
        break;
      case 7:
        CalibrateJoystick();
        break;
      case 8:
        return;
    }
    ClearDevice();
  } while (QuitRequested == 0);
}

} // namespace uoptions
