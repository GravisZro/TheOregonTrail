unit UMGMT;

{ Reconstructed from image module 0x0C000.
  The Oregon Top Ten display and the "how points are earned" pages. }

interface
procedure ShowTopTenScreen;

implementation

uses UPCX, Crt, Graph, UUI, UGlobals, UD02, UD09, UD00, UD01, UD03, UD04, UD05, UD06, UD07, UD08,
  UD10, UD11, UD12, UD13, UD14, UD15, UD16;

const
  TopTenTitle = 'The Oregon Top Ten';
  EmptyTitle = '';
  PointsQuestion = 'Would you like to see how\points are earned? ';
  NoAnswer = 'N';
  OnArrivingTitle = 'On Arriving in Oregon';
  PeoplePointsText = 'Your most important resource is the\people you have with you.  You\receive point' +
    's for each member of\your party who arrives safely; you\receive more points if t' +
    'hey arrive\in good health!\';
  HealthOf = 'Health of';
  PartyWord = 'Party';
  PointsPer = 'Points per';
  PersonWord = 'Person';
  HealthValues = 'good\fair\poor\very poor';
  HealthPoints = '500\400\300\200';
  ResourcesText = 'The resources you arrive with will\help you get started in the new\land.  You re' +
    'ceive points for each\item you bring safely to Oregon.\';
  ResourcesOf = 'Resources of';
  ItemWord = 'Item';
  ResourceItems = 'wagon\ox\spare wagon part\set of clothing\bullets (each 50)\food (each 25 pounds' +
    ')\cash (each 5 dollars)';
  ResourcePoints = '50\ 4\ 2\ 2\ 1\ 1\ 1';
  OccupationText = 'You receive points for your\occupation in the new land.\Because more farmers and' +
    '\carpenters were needed than\bankers, you receive double\points upon arriving in' +
    ' Oregon\as a carpenter, and triple\points for arriving as a farmer.';

var
  QuitRequested: Byte absolute UD02.D_G_1520;
  Answer: string absolute UD02.D_G_141A;
  CursorX: Word absolute UD09.D_G_157A;
  CursorY: Word absolute UD09.D_G_157C;
  ScreenMargin: Word absolute UPCX.G_06A0;
  HeaderTop: Word absolute UPCX.G_069E;


{ 0x0C000:0x0433 -- display Top Ten and points explanation screens. }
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
  UUI.InitScreen($18, HeaderTop - 6);
  UUI.PascalText(ScreenMargin, $40, OccupationText);
  UUI.WaitSpace;
end;

end.
