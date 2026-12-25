{$I ver.inc}
unit UMGMT;

{ Reconstructed from image module 0x0C000.
  The Oregon Top Ten display and the "how points are earned" pages. }

interface
procedure ShowTopTenScreen;

implementation

uses Crt, Graph, UPCX, UInit, UUI;

{$I umgtdat.inc}

procedure ShowTopTenScreen;
var
  Y: Integer;               { bp-2 }

  { 0x0C000:0x0000 -- draw a two-line heading box. }
  procedure DrawHeading(S1, S2: string; X, Y: Integer);
  var
    HalfWidth: Integer;       { bp-0x202 }
  begin
    HalfWidth := Trunc(UUI.StringWidth(S1) / 2.0) + 4;
    SetFillStyle(1, 15);
    Bar(X - HalfWidth, Y - 2, X + HalfWidth, Y + 19);
    UUI.SetTextAttr(0, 3);
    UUI.CenteredText(S1, X, Y);
    UUI.CenteredText(S2, X, Y + 9);
    UUI.SetTextAttr(3, 0);
  end;
begin
  ClearDevice;
  SetColor(1);
  Line(0, 0, UUI.ScreenWidth - 1, 0);
  Line(0, 20, UUI.ScreenWidth - 1, 20);
  UUI.CenteredText(TopTenTitle, UUI.ScreenCenterX, 7);
  UUI.ReadHighScores;
  UUI.DrawTopTenTable(EmptyTitle, UUI.HighScores, 9);
  UUI.DrawRiverShape(28, 152, 254, 181, 3);
  UUI.PascalText(CursorX, CursorY, PointsQuestion);
  GotoXY(25, 22);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = NoAnswer then
    Exit;

  ClearDevice;
  SetColor(1);
  Line(0, 0, UUI.ScreenWidth - 1, 0);
  Line(0, 20, UUI.ScreenWidth - 1, 20);
  UUI.CenteredText(OnArrivingTitle, UUI.ScreenCenterX, 7);
  UUI.PascalText(20, 30, PeoplePointsText);
  Y := CursorY + 4;
  DrawHeading(HealthOf, PartyWord, 76, Y);
  DrawHeading(PointsPer, PersonWord, 210, Y);
  UUI.PascalText(40, Y + 30, HealthValues);
  UUI.PascalText(198, Y + 30, HealthPoints);
  UUI.WaitSpace;
  UUI.ClearRegion(0, 29, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(20, 30, ResourcesText);
  Y := CursorY + 4;
  DrawHeading(ResourcesOf, PartyWord, 78, Y);
  DrawHeading(PointsPer, ItemWord, 230, Y);
  UUI.PascalText(28, Y + 30, ResourceItems);
  UUI.PascalText(222, Y + 30, ResourcePoints);
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  UUI.ClearRegion(0, 19, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);

  SetColor(0);
  Line(0, 0, UUI.ScreenWidth - 1, 0);
  UUI.InitScreen(24, PositionedText.HeaderTop - 6);
  UUI.PascalText(PositionedText.ScreenMargin, 64, OccupationText);
  UUI.WaitSpace;
end;

end.
