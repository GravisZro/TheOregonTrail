unit UMGMT;

{ Reconstructed from image module 0x0c000. }
{ Top Ten display and "how points are earned" explanation pages. }

interface

procedure ShowTopTenScreen;

implementation

uses Crt, Graph, UUI;

const
  TopTenTitle = 'The Oregon Top Ten';
  PointsQuestion = 'Would you like to see how\points are earned? ';
  AnswerNo = 'N';
  OnArrivingTitle = 'On Arriving in Oregon';
  PeoplePointsText = 'Your most important resource is the\people you have with you.  You\receive points for each' +
    ' member of\your party who arrives safely; you\receive more points if they arrive\in good h' +
    'ealth!\';
  HealthOf = 'Health of';
  PartyWord = 'Party';
  PointsPer = 'Points per';
  PersonWord = 'Person';
  HealthValues = 'good\fair\poor\very poor';
  HealthPoints = '500\400\300\200';
  ResourcesText = 'The resources you arrive with will\help you get started in the new\land.  You receive poin' +
    'ts for each\item you bring safely to Oregon.\';
  ResourcesOf = 'Resources of';
  ItemWord = 'Item';
  ResourceItems = 'wagon\ox\spare wagon part\set of clothing\bullets (each 50)\food (each 25 pounds)\cash (ea' +
    'ch 5 dollars)';
  ResourcePoints = '50\ 4\ 2\ 2\ 1\ 1\ 1';
  OccupationText = 'You receive points for your\occupation in the new land.\Because more farmers and\carpenter' +
    's were needed than\bankers, you receive double\points upon arriving in Oregon\as a carpent' +
    'er, and triple\points for arriving as a farmer.';

var
  QuitRequested: Byte;   { DS:0x1520 }
  Answer: string;        { DS:0x141a }

{ 0x0c000:0x0000 -- draw a filled explanation-table heading. }
{ Arguments on the original stack are X, Y and two heading strings. }
procedure DrawExplanationHeading(X, Y: Integer; Line1, Line2: string);
var
  Heading1, Heading2: string[255];
  TextWidthValue: Word;
begin
  Heading1 := Line1;
  Heading2 := Line2;
  { 0x10490:0x0e17 returns pixel width; reserve 4 pixels for padding. }
  TextWidthValue := UUI.StringWidth(Heading1) + 4;
  SetFillStyle(1, 15);
  Bar(X - 2, Y - TextWidthValue, X + 19, Y + TextWidthValue);
  UUI.SetTextAttr(0, 3);
  UUI.CenteredText(X, Y, Heading1);
  UUI.CenteredText(X, Y + 9, Heading2);
  UUI.SetTextAttr(3, 0);
end;

{ 0x0c000:0x0433 }
procedure ShowTopTenScreen;
var
  Y: Integer;
begin
  ClearDevice;
  SetColor(1);
  Line(0, 0, 319, 0);
  Line(0, 20, 319, 20);
  UUI.CenteredText(7, 160, TopTenTitle);
  UUI.DrawTopTenTable(DSAddr($1674), 9);
  { Framed prompt box at (181,152), then question at saved cursor. }
  UUI.DrawFrame(3, 181, $b5, $fe, $98, $1c);
  UUI.PascalTextAtCursor(PointsQuestion);
  GotoXY(22, 25);
  Answer := UUI.ReadLine;
  if QuitRequested <> 0 then Exit;
  if not UUI.TextEqual(Answer, AnswerNo) then
  begin
    { Explanation page: On Arriving in Oregon }
    ClearDevice;
    SetColor(1);
    Line(0, 0, 319, 0);
    Line(0, 20, 319, 20);
    UUI.CenteredText(7, 160, OnArrivingTitle);
    UUI.PascalText(30, 20, PeoplePointsText);
    Y := DSWord[$157c] + 4;
    DrawExplanationHeading(76, Y, HealthOf, PartyWord);
    DrawExplanationHeading(210, Y, PointsPer, PersonWord);
    UUI.PascalText(Y + $1e, 40, HealthValues);
    UUI.PascalText(Y + $1e, $c6, HealthPoints);
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    { 0x10490:0x155e draws a separator/clear bar before the next page. }
    UUI.Call155E($c7, $1d, 0);
    if QuitRequested <> 0 then Exit;

    { Explanation page: Resources of Party }
    UUI.PascalText(30, 20, ResourcesText);
    Y := DSWord[$157c] + 4;
    DrawExplanationHeading(78, Y, ResourcesOf, PartyWord);
    DrawExplanationHeading(230, Y, PointsPer, ItemWord);
    UUI.PascalText(Y + $1e, 28, ResourceItems);
    UUI.PascalText(Y + $1e, $de, ResourcePoints);
    UUI.WaitSpace;
    if QuitRequested <> 0 then Exit;
    UUI.Call155E($c7, $13, 0);

    { Explanation page: occupation multiplier }
    SetColor(0);
    Line(0, 0, 0, 0);
    UUI.DrawFrame(24, DSWord[$069e] - 6, $3f, 0, 0, 0);
    UUI.PascalText(64, ScreenWidth, OccupationText);
    UUI.WaitSpace;
  end;
end;

end.
