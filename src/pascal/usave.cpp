#include "pascal/usave.h"

namespace usave
{

// 0x0CDB0:0x00DF
void SaveGame()
{
  using namespace graph;
  using namespace crt;

  Integer Index;             // bp-2
  Integer Slot;              // bp-4
  Byte Unused[168];          // reserved original locals
  uui::TSaveArray Records;   // array data at bp-0x1704
  (void)Unused;

  QuitRequested = 0;
  ClearDevice();
  uui::CenteredText(LeavingTitle, 0xA0, 0);
  uui::InitScreen(0x14, HeaderTop);
  uui::PascalText(0x0E, 0x60, SaveQuestion);
  GotoXY(0x22, 0x0D);
  uui::ReadLine(Answer);
  if (QuitRequested != 0)
    return;
  if (Answer == NoAnswer)
    return;

  uui::ReadGameRecords(Records);
  uui::HideCursor();

  Slot = -1;
  Index = 0;
  while ((Slot == -1) && (Index < 40))
  {
    if (Records[Index].Valid == 0)
      Slot = Index;
    Index = Index + 1;
  }

  if (Slot == -1)
  {
    uui::HideCursor();
    uui::PascalText(ScreenMargin - 4, 0x43, NoSpaceWarning);
    GotoXY(0x0B, 0x0F);
    uui::ReadLine(Answer);
    if (QuitRequested != 0)
      return;
    if (Answer == NoAnswer)
      return;
    uui::SelectSavedGame(ErasePrefix, Slot);
    if (QuitRequested != 0)
      return;
    uui::ReadGameRecords(Records);
    if (Slot < 39)
      for (Index = Slot; Index <= 38; ++Index)
        Records[Index] = Records[Index + 1];
    Slot = 39;
  }

  Records[Slot] = CurrentSaveRecord;
  uui::WriteGameRecords(Records);
  if (QuitRequested != 0)
    return;

  ClearDevice();
  uui::InitScreen(0x14, HeaderTop);
  uui::CenteredText(GameSaved, 0xA0, 0x5A);
  uui::WaitSpace();
}

} // namespace usave
