type
  TLocGlobals = packed record
    X: Word;
    Y: Word;
    Prompt: string[21];
    Pad: Word;
    SecondMargin: Word;
    HeaderTop: Word;
    ScreenMargin: Word;
  end;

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
  QuitRequested: Byte absolute UInit.QuitRequested;
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  BaseY: Word absolute UInit.TextTop;

{ 0x0C6B0:0x051B }
