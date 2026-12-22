#include "pascal/umgmt.h"

#include "pascal/uui.h"

namespace umgmt
{

// 0x0C000:0x0433 -- display Top Ten and points explanation screens.
void ShowTopTenScreen()
{
  using namespace graph;
  using namespace crt;

  Integer Y; // bp-2

  // 0x0C000:0x0000 -- draw a two-line heading box.
  auto DrawHeading = [&](string S1, string S2, Integer X, Integer Y)
  {
    Integer HalfWidth; // bp-0x202
    HalfWidth = static_cast<Integer>(Trunc(uui::StringWidth(S1) / 2.0) + 4);
    SetFillStyle(1, 15);
    Bar(X - HalfWidth, Y - 2, X + HalfWidth, Y + 0x13);
    uui::SetTextAttr(0, 3);
    uui::CenteredText(S1, X, Y);
    uui::CenteredText(S2, X, Y + 9);
    uui::SetTextAttr(3, 0);
  };

  ClearDevice();
  SetColor(1);
  Line(0, 0, 0x13F, 0);
  Line(0, 0x14, 0x13F, 0x14);
  uui::CenteredText(TopTenTitle, 0xA0, 7);
  uui::DrawTopTenTable(EmptyTitle, uui::HighScores, 9);
  uui::DrawRiverShape(0x1C, 0x98, 0xFE, 0xB5, 3);
  uui::PascalText(CursorX, CursorY, PointsQuestion);
  GotoXY(0x19, 0x16);
  uui::ReadLine(Answer);
  if (QuitRequested != 0)
    return;
  if (Answer == NoAnswer)
    return;

  ClearDevice();
  SetColor(1);
  Line(0, 0, 0x13F, 0);
  Line(0, 0x14, 0x13F, 0x14);
  uui::CenteredText(OnArrivingTitle, 0xA0, 7);
  uui::PascalText(0x14, 0x1E, PeoplePointsText);
  Y = CursorY + 4;
  DrawHeading(HealthOf, PartyWord, 0x4C, Y);
  DrawHeading(PointsPer, PersonWord, 0xD2, Y);
  uui::PascalText(0x28, Y + 0x1E, HealthValues);
  uui::PascalText(0xC6, Y + 0x1E, HealthPoints);
  uui::WaitSpace();
  uui::ClearRegion(0, 0x1D, 0x13F, 0xC7);
  if (QuitRequested != 0)
    return;

  uui::PascalText(0x14, 0x1E, ResourcesText);
  Y = CursorY + 4;
  DrawHeading(ResourcesOf, PartyWord, 0x4E, Y);
  DrawHeading(PointsPer, ItemWord, 0xE6, Y);
  uui::PascalText(0x1C, Y + 0x1E, ResourceItems);
  uui::PascalText(0xDE, Y + 0x1E, ResourcePoints);
  uui::WaitSpace();
  if (QuitRequested != 0)
    return;
  uui::ClearRegion(0, 0x13, 0x13F, 0xC7);

  SetColor(0);
  Line(0, 0, 0x13F, 0);
  uui::InitScreen(0x18, HeaderTop - 6);
  uui::PascalText(ScreenMargin, 0x40, OccupationText);
  uui::WaitSpace();
}

} // namespace umgmt
