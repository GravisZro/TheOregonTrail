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
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  QuitRequested: Byte absolute UInit.QuitRequested;
  Answer: string absolute UInit.Answer;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;


{ 0x0C000:0x0433 -- display Top Ten and points explanation screens. }
