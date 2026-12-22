#include "pascal/ulearn.h"

namespace ulearn
{

// 0x0C6B0:0x051B
void LearnAboutTrail()
{
  Word Spare1, Spare2;
  (void)Spare1;
  (void)Spare2;

  uui::PascalText(ScreenMargin, BaseY + 0x12, IntroText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::PascalText(ScreenMargin, BaseY + 0x1C, RiversText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::PascalText(ScreenMargin, BaseY + 0x1C, SuppliesText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::PascalText(ScreenMargin, BaseY + 0x1C, DallesText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::PascalText(ScreenMargin, BaseY + 0x12, SurvivalText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::CenteredText(ControlSKey, 0xA0, BaseY + 0x1E);
  uui::PascalText(ScreenMargin, BaseY + 0x30, ControlSText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::CenteredText(EscKey, 0xA0, BaseY + 0x1E);
  uui::PascalText(ScreenMargin, BaseY + 0x30, EscText);
  uui::WaitSpace();
  uui::HideCursor();
  if (QuitRequested != 0)
    return;

  uui::CenteredText(TeamHeader, 0xA0, 0x46);
  uui::CenteredText(TeamIntro, 0xA0, 0x50);
  uui::CenteredText(EdGratz, 0xA0, 0x64);
  uui::CenteredText(CharolynKapplinger, 0xA0, 0x70);
  uui::CenteredText(MarkPaquette, 0xA0, 0x7C);
  uui::CenteredText(LarryPhenow, 0xA0, 0x88);
  uui::CenteredText(JulieRedland, 0xA0, 0x94);
  uui::WaitSpace();
  uui::HideCursor();
}

} // namespace ulearn
