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
    Bar(X - HalfWidth, Y - 2, X + HalfWidth, Y + $13);
    UUI.SetTextAttr(0, 3);
    UUI.CenteredText(S1, X, Y);
    UUI.CenteredText(S2, X, Y + 9);
    UUI.SetTextAttr(3, 0);
  end;
begin
  ClearDevice;
  SetColor(1);
  Line(0, 0, $13F, 0);
  Line(0, $14, $13F, $14);
  UUI.CenteredText(TopTenTitle, $A0, 7);
  UUI.ReadHighScores;
  UUI.DrawTopTenTable(EmptyTitle, UUI.HighScores, 9);
  UUI.DrawRiverShape($1C, $98, $FE, $B5, 3);
  UUI.PascalText(CursorX, CursorY, PointsQuestion);
  GotoXY($19, $16);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = NoAnswer then
    Exit;

  ClearDevice;
  SetColor(1);
  Line(0, 0, $13F, 0);
  Line(0, $14, $13F, $14);
  UUI.CenteredText(OnArrivingTitle, $A0, 7);
  UUI.PascalText($14, $1E, PeoplePointsText);
  Y := CursorY + 4;
  DrawHeading(HealthOf, PartyWord, $4C, Y);
  DrawHeading(PointsPer, PersonWord, $D2, Y);
  UUI.PascalText($28, Y + $1E, HealthValues);
  UUI.PascalText($C6, Y + $1E, HealthPoints);
  UUI.WaitSpace;
  UUI.ClearRegion(0, $1D, $13F, $C7);
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText($14, $1E, ResourcesText);
  Y := CursorY + 4;
  DrawHeading(ResourcesOf, PartyWord, $4E, Y);
  DrawHeading(PointsPer, ItemWord, $E6, Y);
  UUI.PascalText($1C, Y + $1E, ResourceItems);
  UUI.PascalText($DE, Y + $1E, ResourcePoints);
  UUI.WaitSpace;
  if QuitRequested <> 0 then
    Exit;
  UUI.ClearRegion(0, $13, $13F, $C7);

  SetColor(0);
  Line(0, 0, $13F, 0);
  UUI.InitScreen($18, UUI.LocGlobalsVar.HeaderTop - 6);
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $40, OccupationText);
  UUI.WaitSpace;
end;

end.
