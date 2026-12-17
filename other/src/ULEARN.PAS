unit ULearn;

{ Reconstructed from image module 0x0c6b0 (entry 0x0c6b0:0x051b). }
{ "Learn about the trail" text screens. }

interface

procedure LearnAboutTrail;

implementation

uses UUI;

const
  IntroText = 'Try taking a journey by\covered wagon across 2000\miles of plains, rivers, and\mountains.  Try!  On the\plains, will you slosh your\oxen through mud and\water-filled ruts or will you\plod through dust six inches\deep?';
  RiversText = 'How will you cross the rivers?\If you have money, you might\take a ferry (if there is a\ferry).  Or, you can ford the\river and hope you and your\wagon aren''t swallowed alive!';
  SuppliesText = 'What about supplies?  Well, if\you''re low on food you can\hunt.  You might get a buffalo...\you might.  And there are\bear in the mountains.';
  DallesText = 'At the Dalles, you can try\navigating the Columbia River,\but if running the rapids with\a makeshift raft makes you\queasy, better take the Barlow\Road.';
  SurvivalText = 'If for some reason you don''t\survive -- your wagon burns,\or thieves steal your oxen, or\you run out of provisions, or\you die of cholera -- don''t\give up!  Try again...and\again...until your name is up\with the others on The Oregon\Top Ten.';
  ControlSKey = 'Control-S key';
  ControlSText = 'You may turn the sound on or\off during the program by\pressing Control-S.';
  EscKey = 'Esc key';
  EscText = 'You may want to quit in the\middle of the program.  If so,\press the Escape (Esc) key\twice whenever the computer is\waiting for a response.';
  TeamHeader = 'The software team responsible';
  TeamIntro = 'for creation of this product includes:';
  EdGratz = 'Ed Gratz';
  CharolynKapplinger = 'Charolyn Kapplinger';
  MarkPaquette = 'Mark Paquette';
  LarryPhenow = 'Larry Phenow';
  JulieRedland = 'Julie Redland';

var
  QuitRequested: Byte;  { DS:0x1520 }
  BaseY: Word;          { DS:0x1582 }
  ScreenWidth: Word;    { DS:0x06a0 }

{ 0x0c6b0:0x051b }
procedure LearnAboutTrail;
begin
  { First page }
  UUI.DrawText(0, BaseY + $12, IntroText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Page 2: How will you cross the rivers? }
  UUI.DrawText(0, BaseY + $1c, RiversText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Page 3: What about supplies? }
  UUI.DrawText(0, BaseY + $1c, SuppliesText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Page 4: At the Dalles... }
  UUI.DrawText(0, BaseY + $1c, DallesText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Page 5: If for some reason you do not survive... }
  UUI.DrawText(0, BaseY + $12, SurvivalText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Control-S help page }
  UUI.DrawCenteredText(BaseY + $1e, $a0, ControlSKey);
  UUI.DrawText(0, BaseY + $30, ControlSText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Escape-key help page }
  UUI.DrawCenteredText(BaseY + $1e, $a0, EscKey);
  UUI.DrawText(0, BaseY + $30, EscText, ScreenWidth);
  UUI.WaitSpace;
  UUI.Call1E43;
  if QuitRequested <> 0 then Exit;

  { Credits page }
  UUI.DrawCenteredText($46, $a0, TeamHeader);
  UUI.DrawCenteredText($50, $a0, TeamIntro);
  UUI.DrawCenteredText($64, $a0, EdGratz);
  UUI.DrawCenteredText($70, $a0, CharolynKapplinger);
  UUI.DrawCenteredText($7c, $a0, MarkPaquette);
  UUI.DrawCenteredText($88, $a0, LarryPhenow);
  UUI.DrawCenteredText($94, $a0, JulieRedland);
  UUI.WaitSpace;
  UUI.Call1E43;
end;

end.
