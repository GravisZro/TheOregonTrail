#include "oregon.h"
#include "lib/render.h"

// uses
//   Crt, Graph, UMem, UPCX, UFont, UUI, UImage, UOptions, USetup,
//   USave, ULearn, UMgmt, UArrival, UHunt, URiver, UTravel, UGlobals;
//
// The sibling units are translated one-for-one in their own namespaces; only
// the entry points OREGON.PAS calls are declared here.

namespace usetup
{
void StartNewTravel();
}
namespace utravel
{
void TravelTheTrail();
}
namespace usave
{
void SaveGame();
}
namespace ulearn
{
void LearnAboutTrail();
}
namespace umgmt
{
void ShowTopTenScreen();
}
namespace uoptions
{
void ManagementOptions();
}

namespace oregon
{

namespace
{

// UUI.ReadInput (0x10490:0x0c12).
void ReadInput(Byte a, Byte b, const string& Choices, string& S)
{
  uui::ReadInput(a, b, Choices, S);
}

// UUI.ParseChoice (0x10490:0x1a??).
Integer ParseChoice(const string& S)
{
  return uui::ParseChoice(S);
}

} // namespace

// { 0x00000:0x010a }
void main()
{
  uui::InitializeProgram();
  uui::ShowLogo();
  do
  {
    if (render::quit)
      break;
    QuitRequested = 0;
    EscapeCount = 0;

    render::beginTransition();
    uui::DrawMainMenu();
    uui::SetTextMode(1);
    uui::PascalText(ScreenMargin, 0x3F, MainMenuText);
    if (SoundEnabled)
      uui::PascalTextXY(EndCursorX, EndCursorY, SoundOffText);
    else
      uui::PascalTextXY(EndCursorX, EndCursorY, SoundOnText);
    uui::PascalText(CursorX, CursorY, MenuFooter + LocationPrompt);
    render::presentReveal();

    crt::GotoXY(0x1A, 0x13);
    ReadInput(1, 1, ChoiceChars, Answer);
    if (render::quit)
      break;
    if (Length(Answer) > 0)
      Choice = static_cast<Word>(ParseChoice(Answer));
    else
      Choice = 10;
    if ((Choice == 1) || (Choice == 2) || (Choice == 4))
      uui::HideCursor();

    if (QuitRequested == 0)
    {
      switch (Choice)
      {
        case 1:
          usetup::StartNewTravel();
          if (QuitRequested == 0)
          {
            utravel::TravelTheTrail();
            if (QuitRequested != 0)
              if ((WaitAbortFlag == 0) && (Flag1587 == 0))
              {
                QuitRequested = 0;
                usave::SaveGame();
              }
          }
          break;
        case 2:
          ulearn::LearnAboutTrail();
          break;
        case 3:
          umgmt::ShowTopTenScreen();
          break;
        case 4:
        {
          SoundEnabled = !SoundEnabled;
          if (SoundEnabled)
            StatusText = TurnedOnText;
          else
            StatusText = TurnedOffText;
          uui::PascalText(ScreenMargin, 0x50, SoundPrefix + StatusText);
          uui::PascalText(CursorX, CursorY + 9, SoundHelp);
          uui::WaitSpace();
          uui::HideCursor();
          break;
        }
        case 5:
          uoptions::ManagementOptions();
          break;
      }
    }
  } while (Choice != 6);

  uui::ShutdownProgram();
}

} // namespace oregon
