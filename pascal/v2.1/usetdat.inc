type
  TClipRect = UImage.TClipRect;

  TLocGlobals = packed record
    X: Word;
    Y: Word;
    Prompt: string[21];
    Pad: Word;
    SecondMargin: Word;
    HeaderTop: Word;
    ScreenMargin: Word;
  end;
  TName18 = string[18];
  TSaveState = array[0..143] of Byte;

const
  OccupationMenuText =
    'Many kinds of people made the\trip to Oregon.\\You may:\\  1. Be a banker from Boston\' +
    '  2. Be a carpenter from Ohio\  3. Be a farmer from Illinois\  4. ';
  FindOutDifferencesText = 'Find out the differences\between these choices\';
  OccupationsChoices = '1-4';
  BankerDescription =
    'Traveling to Oregon isn''t easy!\But if you''re a banker, you''ll\have more money for supplies\' +
    'and services than a carpenter\or a farmer.\';
  OccupationPointsText =
    'However, the harder you have\to try, the more points you\deserve!  Therefore, the\' +
    'farmer earns the greatest\number of points and the\banker earns the least.';
  NameChars = 'A-Za-z ''.-';
  FamilyImageFile = 'family.pcc';
  WagonLeaderPrompt = 'What is the first name of the\wagon leader? ';
  PartyPrompt = 'What are the first names of the\four other members in your party?\\';
  NumberedLines = '1. \2. \3. \4. \5. ';
  BackslashOnly = '\';
  EnterNamesHint = '(Enter names or press Enter)';
  AreNamesCorrect = 'Are these names correct? ';
  NoAnswer = 'N';
  ChangeWhichName = 'Change which name? ';
  NameChoices = '1-5';
  BlankName = '          ';
  YesAnswer = 'Y';
  MonthIntroText =
    'It is 1848.  Your jumping off\place for Oregon is Independence,\Missouri.  You must decide which\' +
    'month to leave Independence.\\';
  MonthMenuText = '   1. March\   2. April\   3. May\   4. June\   5. July\   6. Ask for advice\\\';
  MonthChoices = '1-6';
  PublicMeetingText =
    'You attend a public meeting held\for "folks with the California - \Oregon fever."  You''re told:\';
  MonthAdviceText =
    'If you leave too early, there\won''t be any grass for your\oxen to eat.  If you leave too\' +
    'late, you may not get to Oregon\before winter comes.  If you\leave at just the right time,\' +
    'there will be green grass and\the weather will still be cool.';
  StoreIntroText =
    'Before leaving Independence you should buy equipment and supplies.  You have ';
  StoreIntroCashText = ' in cash, but you don''t have';
  StoreIntroEndText = ' to spend it all now.';
  StoreMessageText = 'You can buy whatever you need at Matt''s General Store.';
  MattGreetingText =
    'Hello, I''m Matt.  So you''re going\to Oregon!  I can fix you up with\what you need:';
  MattList1Text = '- a team of oxen to pull\  your wagon\\- clothing for both\  summer and winter';
  MattList2Text =
    '- plenty of food for the\  trip\\- ammunition for your\  rifles\\- spare parts for your\  wagon';
  BillSoFarText = 'Bill so far: ';
  OxenPromptText =
    'There are 2 oxen in a yoke;\I recommend at least 3 yoke.\I charge $40 a yoke.\\How many yoke do you\want? ';
  OxenChoices = '1-9';
  FoodPromptText =
    'I recommend you take at\least 200 pounds of food\for each person in your\family.  I see that you have\' +
    '5 people in all.  You''ll need\flour, sugar, bacon, and\coffee.  My price is 20\cents a pound.';
  FoodQuestionText = '\How many pounds of food do\you want? ';
  DigitChoices = '0-9';
  FoodLimitText = 'Your wagon may only carry\2000 pounds of food.';
  OxenLimitText = 'You may only take 20 oxen.';
  ClothingPromptText =
    'You''ll need warm clothing in\the mountains.  I recommend\taking at least 2 sets of\' +
    'clothes per person.  Each\set is $10.00.\\How many sets of clothes do\you want? ';
  AmmoPromptText =
    'I sell ammunition in boxes\of 20 bullets.  Each box\costs $2.00.\\How many boxes do you\want? ';
  SparePartPrompt = 'How many wagon ';
  QuestionMark = '? ';
  SparePartLimitText = 'Your wagon may only carry 3\wagon ';
  PeriodText = '.';
  SparePartsIntroText =
    'It''s a good idea to have a\few spare parts for your\wagon.  Here are the prices:\';
  WagonWheelLabel = '  wagon wheel  ';
  WagonAxleLabel = '  wagon axle\  wagon tongue\';
  SparePartsPrices = '- $10 each\- $10 each\- $10 each\';
  WheelsText = 'wheels';
  AxlesText = 'axles';
  TonguesText = 'tongues';
  StoreTitleText = 'Matt''s General Store\Independence, Missouri\';
  StoreMenuText = '1. Oxen\2. Food\3. Clothing\4. Ammunition\5. Spare parts';
  TotalsSeparator = '\\\';
  TotalsLabelsText = '      Total bill:\\\Amount you have:';
  WhichItemText = '\Which item would you\like to ';
  LeaveStoreText = '\\Press SPACE BAR to\leave store';
  StoreChoices = '1-5';
  NeedOxenWarning = 'Don''t forget, you''ll need\oxen to pull your wagon.';
  ChangePrompt = 'change?';
  TooExpensiveText = 'Okay, that comes to a total\of ';
  TooExpensiveMidText = '.  But I see that';
  TooExpensiveHaveText = '\you only have ';
  TooExpensiveEndText = '.\We''d better go over the\list again.';
  SuppliesImageFile = 'supplies.pcc';
  BuyPromptText = 'buy?';
  ReadyText =
    'Well then, you''re ready\to start.  Good luck!\You have a long and\difficult journey ahead\of you.';
  ContinueSavedPrompt = 'Would you like to continue\a saved game? ';
  YesChoice = 'Y';
  EmptyPrefix = '';
  SavedGamePattern = '*.gam';
  ReadErrorText = 'Error reading file.';

  SuggestedNames: array[0..9] of string[5] = (
    'Zeke', 'Jed', 'Anna', 'Mary', 'Joey',
    'Beth', 'John', 'Sara', 'Henry', 'Emily'
  );

  StoreX: Word = 75;  { DS:0x0636 }


var
  LocGlobalsVar: UUI.TLocGlobals absolute UUI.LocGlobals;
  ImageRects: array[0..5] of TClipRect absolute UImage.ImageRects;
  { Shared data-segment state. }
  FamilyNames: array[0..4] of string[10] absolute UInit.PartyNames;
  KeyState: Word absolute UInit.KeyState;
  Answer: string absolute UInit.Answer;
  QuitRequested: Byte absolute UInit.QuitRequested;
  SetupStarted: Byte absolute UInit.BetweenLandmarks;
  MenuChoice: Integer absolute UInit.MenuChoice;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  EndCursorX: Word absolute UInit.EditCursorX;
  EndCursorY: Word absolute UInit.PrevCursorY;
  BaseY: Word absolute UInit.BaseY;
  WaitAbortFlag: Byte absolute UInit.AbortFlag;
  Flag1587: Byte absolute UInit.WinFlag;
  Occupation: Byte absolute UInit.Occupation;
  CurrentDay: Byte absolute UInit.CurrentDay;
  StartingMonth: Byte absolute UInit.Month;
  StartYear: Word absolute UInit.StartYear;
  OxenCount: Real absolute UInit.Oxen;
  FoodPounds: Word absolute UInit.Food;
  ClothingCount: Byte absolute UInit.ClothingCount;
  Ammunition: Word absolute UInit.Ammo;
  WheelParts: Byte absolute UInit.SpareWheels;
  AxleParts: Byte absolute UInit.SpareAxles;
  TongueParts: Byte absolute UInit.SpareTongues;
  Money: Real absolute UInit.Money;
  Real15D8: Real absolute UInit.Health;
  Byte15DE: array[0..4] of Byte absolute UInit.PartyIllness;
  Byte15E3: array[0..4] of Byte absolute UInit.PartyIllnessDays;
  Byte15E8: Byte absolute UInit.Pace;
  Byte15E9: Byte absolute UInit.Rations;
  CurrentLandmark: Word absolute UInit.CurrentLandmark;
  RiverVariation: Real absolute UInit.WeatherFactor;
  RiverSeasonBase: Real absolute UInit.ConditionFactor;
  Byte15F8: array[0..17] of Byte absolute UInit.VisitedLandmarks;
  Byte160A: Byte absolute UInit.VisitedCount;
  Word160B: Word absolute UInit.TotalMiles;
  TravelProgressFlag: Word absolute UInit.MilesSinceLandmark;
  Byte1610: Byte absolute UInit.NextLandmark;
  Real1611: Real absolute UInit.Real1611;
  InputChar: Byte absolute UInit.InputChar;
  GraphicsColourFlag: Byte absolute UInit.GraphicsColourFlag;
  SaveName: string absolute UInit.SaveName;
  SaveState: TSaveState absolute UInit.Pad_17FC;
  Thresholds: array[0..14] of Real absolute UInit.EventThreshold;
  SavedY: Word absolute UInit.SavedY;
