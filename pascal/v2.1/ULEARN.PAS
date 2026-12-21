{$S-}
unit ULEARN;

{ Reconstructed from image module 0x0C6B0 (function at 0x051B).
  "Learn about the trail" text pages shown from the options screen. }

interface
procedure LearnAboutTrail;

implementation

uses UUI, UGlobals;

const
  IntroText = 'Try taking a journey by\covered wagon across 2000\miles of plains, rivers, and\mounta' +
    'ins.  Try!  On the\plains, will you slosh your\oxen through mud and\water-filled ruts' +
    ' or will you\plod through dust six inches\deep?';
  RiversText = 'How will you cross the rivers?\If you have money, you might\take a ferry (if there is' +
    ' a\ferry).  Or, you can ford the\river and hope you and your\wagon aren''t swallowed ' +
    'alive!';
  SuppliesText = 'What about supplies?  Well, if\you''re low on food you can\hunt.  You might get a buf' +
    'falo...\you might.  And there are\bear in the mountains.';
  DallesText = 'At the Dalles, you can try\navigating the Columbia River,\but if running the rapids w' +
    'ith\a makeshift raft makes you\queasy, better take the Barlow\Road.';
  SurvivalText = 'If for some reason you don''t\survive -- your wagon burns,\or thieves steal your oxen' +
    ', or\you run out of provisions, or\you die of cholera -- don''t\give up!  Try again..' +
    '.and\again...until your name is up\with the others on The Oregon\Top Ten.';
  ControlSKey = 'Control-S key';
  ControlSText = 'You may turn the sound on or\off during the program by\pressing Control-S.';
  EscKey = 'Esc key';
  EscText = 'You may want to quit in the\middle of the program.  If so,\press the Escape (Esc) key' +
    '\twice whenever the computer is\waiting for a response.';
  TeamHeader = 'The software team responsible';
  TeamIntro = 'for creation of this product includes:';
  EdGratz = 'Ed Gratz';
  CharolynKapplinger = 'Charolyn Kapplinger';
  MarkPaquette = 'Mark Paquette';
  LarryPhenow = 'Larry Phenow';
  JulieRedland = 'Julie Redland';

var
  QuitRequested: Byte absolute UGlobals.G_1693;
  BaseY: Word absolute UGlobals.G_17F6;

{ 0x0C6B0:0x051B }
procedure LearnAboutTrail;
var
  Spare1, Spare2: Word;
begin
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $12, IntroText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, RiversText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, SuppliesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $1C, DallesText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $12, SurvivalText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(ControlSKey, $A0, BaseY + $1E);
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $30, ControlSText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(EscKey, $A0, BaseY + $1E);
  UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, BaseY + $30, EscText);
  UUI.WaitSpace;
  UUI.HideCursor;
  if QuitRequested <> 0 then
    Exit;

  UUI.CenteredText(TeamHeader, $A0, $46);
  UUI.CenteredText(TeamIntro, $A0, $50);
  UUI.CenteredText(EdGratz, $A0, $64);
  UUI.CenteredText(CharolynKapplinger, $A0, $70);
  UUI.CenteredText(MarkPaquette, $A0, $7C);
  UUI.CenteredText(LarryPhenow, $A0, $88);
  UUI.CenteredText(JulieRedland, $A0, $94);
  UUI.WaitSpace;
  UUI.HideCursor;
end;

end.
