type
  TClipRect = UImage.TClipRect;

  TObstacle = record
    A, B, C, D: Integer;
    Kind: Integer;
    Active: Byte;
  end;

  TStr6Pack = packed record
    PeopleStr, OxenStr, PartsStr, ClothesStr, BulletsStr, FoodStr: string[6];
  end;

const
  S_Congrats = 'Congratulations!  You have\made it to Oregon!  Let''s\see how many points you have\received.';
  S_PointsTitle = 'Points for arriving in Oregon';
  S_People = ' people';
  S_Person = ' person';
  S_In = ' in ';
  S_HealthWagon = ' health\    1 wagon\';
  S_Oxen = ' oxen';
  S_Ox = ' ox';
  S_Backslash = '\';
  S_SparePart = ' spare wagon part';
  S_S = 's';
  S_Sets = ' sets';
  S_Set = ' set';
  S_OfClothing = ' of clothing\';
  S_Bullet = ' bullet';
  S_FiveSpaces = '    1';
  S_Pound = ' pound';
  S_OfFood = ' of food\';
  S_SixSpaces = '      ';
  S_Cash = ' cash\';
  S_Carpenter = 'carpenter';
  S_Doubled = 'doubled';
  S_Farmer = 'farmer';
  S_Tripled = 'tripled';
  S_ForGoingAs = 'For going as a ';
  S_Your = ', your ';
  S_PointsAre = ' points are ';
  S_Period = '.';
  S_TopTen = 'The Oregon Top Ten';
  S_Empty = '';
  S_TypeName = 'Congratulations!  Type your\name as you would like to see\it on the Oregon Top Ten list.';
  S_NameChars = 'A-Za-z ''.-';
  S_MakeChanges = 'Would you like to make any\   changes? ';
  S_Y = 'Y';
  S_N = 'N';
  S_Accumulated = 'You have accumulated ';
  S_PointsTwo = ' points.  ';
  S_NotEnough = 'This is not enough to qualify for the Oregon Top Ten.';
  S_Total = 'Total:';
  S_PressSpace = 'Press SPACE BAR to continue';
  S_CrSpace = #13' ';
  S_EpitaphQ = 'Would you like to write\an epitaph? ';
  S_TombstoneQ = 'What would you like on the\tombstone?\';
  S_TombChars = '0-9A-Za-z ,!?$@#%^&*()"''.-';
  S_Changes = 'Would you like to make\changes? ';
  S_AllPeople = 'All of the people';
  S_PartyDied = 'in your party have died.';
  S_SuppliesPcc = 'supplies.pcc';
  S_NoWant = 'No one wants to';
  S_TradeToday = 'trade with you today.';
  S_Meet = 'You meet another emigrant who wants ';
  S_DotTwo = '.  ';
  S_DontHave = 'You don''t have this.';
  S_She = 'She';
  S_He = 'He';
  S_WillTrade = ' will trade you ';
  S_Dot = '.';
  S_Willing = 'Are you willing to trade? ';
  S_Wh = 'wh';
  S_Ax = 'ax';
  S_To = 'to';
  S_OxItem = 'ox';
  S_DialogsRec = 'DIALOGS.REC';
  S_TellsYou = ' tells you:';
  S_Quote = '"';
  S_Per = ' per ';
  S_CannotAfford = 'You cannot afford that';
  S_MaxOxen = 'You may only take 20 oxen.';
  S_MaxFood = 'Your wagon may only carry 2000 pounds of food.';
  S_MaxParts = 'Your wagon may only carry 3 ';
  S_YouMayBuy = 'You may buy:\';
  S_OxenLine = '1. Oxen           ';
  S_Menu2 = '2. Clothing\3. Ammunition\4. Wagon wheels\5. Wagon axles\6. Wagon tongues\7. Food\8. Leave store';
  S_YouHave = 'You have ';
  S_ToSpend = ' to spend.\Which number? ';
  S_Choices18 = '1-8';
  S_Choice8 = '8';
  S_HowMany = 'How many ';
  S_QSpace = '? ';
  S_Digits = '0-9';
  S_Many = ' many';
  S_ChangePace = 'Change pace';
  S_Currently = '(currently "';
  S_QuoteClose = '")';
  S_PaceMenu = 'The pace at which you travel\can change.  Your choices are:\\  1. a st' +
    'eady pace\  2. a strenuous pace\  3. a grueling pace\  4. ';
  S_PaceFind = 'find out what these\different paces mean\';
  S_Choices14 = '1-4';
  S_Steady = 'steady - You travel about 8 hours a day, taking frequent rests.  You take care not to get too tired.\';
  S_Strenuous = 'strenuous - You travel about 12 hours a day, starting just after sunri' +
    'se and stopping shortly before sunset.  You stop to rest only when nec' +
    'essary.  You finish each day feeling very tired.\';
  S_Grueling = 'grueling - You travel about 16 hours a day, starting before sunrise an' +
    'd continuing until dark.  You almost never stop to rest.  You do not g' +
    'et enough sleep at night.  You finish each day feeling absolutely exha' +
    'usted, and your health suffers.';
  S_ChangeRations = 'Change food rations';
  S_RationMenu = 'The amount of food the people in\your party eat each day can\change.  These amounts are:\\  1. ';
  S_Filling = 'filling - meals are large and\generous.\';
  S_TwoDot = '  2. ';
  S_Meager = 'meager - meals are small, but\adequate.\';
  S_ThreeDot = '  3. ';
  S_BareBones = 'bare bones - meals are very\small; everyone stays hungry.\';
  S_Choices13 = '1-3';
  S_RestQ = 'How many days would you\like to rest? ';
  S_Rock = 'The raft has hit a rock.';
  S_Shore = 'The raft has hit the shore.';
  S_Missed = 'The raft has missed the landing.';
  S_Destroyed = '  The raft is destroyed; everything has been lost.';
  S_YouLost = '  You have lost:\';
  S_EveryoneDied = 'Everyone in the party\has died.';
  S_RaftInstr1 = 'Use the arrow keys to guide\your raft through the rushing\waters of the Columbia River.';
  S_RaftInstr2 = 'After passing the third direction sign, land your raft at the trail to the Willamette Valley.';
  S_FloatPcc = 'float.pcc';

  ArrivalPad: TScoreRecord = (Name: ''; Score: $7FFF);
  KeyWaitTextInit: array[0..255] of Byte = (
    $60,$74,$39,$30,$6F,$35,$6C,$38,$63,$2E,$6C,$31,$36,$63,$6C,$32,
    $66,$2E,$6C,$38,$63,$2E,$6C,$31,$36,$66,$6C,$32,$61,$2E,$6C,$38,
    $63,$2E,$6C,$31,$36,$66,$6C,$34,$61,$6C,$38,$63,$2E,$6C,$31,$36,
    $66,$6C,$34,$61,$6C,$38,$63,$2E,$6C,$31,$36,$66,$6C,$32,$61,$2E,
    $6C,$38,$66,$2E,$6C,$31,$36,$61,$6C,$32,$3E,$63,$6C,$34,$3C,$61,
    $66,$6C,$32,$63,$2E,$6C,$38,$63,$2E,$6C,$31,$36,$63,$6C,$32,$66,
    $2E,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00
  );

  ShowSuppliesFlag: Byte = 0;

  ItemNames: array[0..6] of string[6] = (
    'ox', 'set', 'box', 'wheel', 'axle', 'tongue', 'pound'
  );
  ItemSuffix: array[0..6] of string[2] = (
    'en', 's', 'es', 's', 's', 's', 's'
  );
  AnimRects: array[0..13] of TClipRect = (
    (A: 148; B: 85; C: 20; D: 1),
    (A: 140; B: 83; C: 32; D: 1),
    (A: 140; B: 81; C: 36; D: 1),
    (A: 140; B: 79; C: 40; D: 1),
    (A: 144; B: 77; C: 40; D: 1),
    (A: 148; B: 75; C: 36; D: 1),
    (A: 148; B: 73; C: 36; D: 1),
    (A: 148; B: 66; C: 32; D: 6),
    (A: 148; B: 64; C: 32; D: 1),
    (A: 152; B: 60; C: 24; D: 3),
    (A: 188; B: 59; C: 20; D: 9),
    (A: 188; B: 70; C: 20; D: 9),
    (A: 80; B: 68; C: 24; D: 23),
    (A: 108; B: 67; C: 28; D: 31)
  );
  AnimRectsTail: array[0..4] of TClipRect = (
    (A: 188; B: 83; C: 12; D: 5),
    (A: 188; B: 83; C: 16; D: 9),
    (A: 188; B: 83; C: 20; D: 13),
    (A: 188; B: 83; C: 20; D: 17),
    (A: 180; B: 83; C: 28; D: 22)
  );

  WaveX: array[0..9] of Integer = (8, 0, 0, 0, 4, 8, 8, 8, 8, 12);
  WaveY: array[0..9] of Integer = (23, 21, 19, 17, 15, 13, 11, 9, 2, 0);
  PatternB: array[0..5] of Integer = (98, 200, 319, 89, 319, 200);


  PatternA: array[0..5] of Integer = (0, 95, 190, 0, 0, 0);




var
  PositionedText: UUI.TPositionedText absolute UUI.LocGlobals;
  TradeRect1: TClipRect absolute UImage.TradeRect1;
  TradeRect2: TClipRect absolute UImage.TradeRect2;
  TradeRect3: TClipRect absolute UImage.TradeRect3;
  TradeRect4: TClipRect absolute UImage.TradeRect4;
  BasePrices: array[0..6] of Real absolute UUI.BasePrices;
  GraphicsColorFlag: Byte absolute UInit.GraphicsColorFlag;
  DiskRetry: Integer absolute UInit.DiskRetry;
  Answer: string absolute UInit.Answer;
  FortFlag: Word absolute UInit.FortFlag;
  QuitRequested: Byte absolute UInit.QuitRequested;
  TickCount: LongInt absolute UInit.TimerState;
  MenuChoice: Word absolute UInit.MenuChoice;
  CursorX: Integer absolute UInit.CursorX;
  CursorY: Integer absolute UInit.CursorY;
  PrevCursorX: Integer absolute UInit.EditCursorX;
  PrevCursorY: Integer absolute UInit.PrevCursorY;
  AbortFlag: Byte absolute UInit.AbortFlag;
  Occupation: Byte absolute UInit.Occupation;
  LeaderName: string[10] absolute UInit.PartyNames;
  Oxen: Real absolute UInit.Oxen;
  Food: Integer absolute UInit.Food;
  ClothingCount: Byte absolute UInit.ClothingCount;
  Bullets: Integer absolute UInit.Ammo;
  SpareWheel: Byte absolute UInit.SpareWheels;
  SpareAxle: Byte absolute UInit.SpareAxles;
  SpareTongue: Byte absolute UInit.SpareTongues;
  Money: Real absolute UInit.Money;
  Health: Real absolute UInit.Health;
  Pace: Byte absolute UInit.Pace;
  Rations: Byte absolute UInit.Rations;
  CurrentLandmark: Integer absolute UInit.CurrentLandmark;
  DeathDateByte: Byte absolute UInit.DistanceToNext;
  DeathPlaceByte: Byte absolute UInit.NextLandmark;
  TravelFlag1: Byte absolute UInit.MapShownFlag;
  DrownedCount: Integer absolute UInit.DrownedCount;
  EventFlag: Byte absolute UInit.NoOxenFlag;
  EventItem: string[10] absolute UInit.MissingPart;
  HighScores: TScoreTable absolute UInit.HighScores;
  KeyWaitText: string absolute KeyWaitTextInit;
  KeyResult: Char absolute UInit.SongKey;
  TalkCounter: Integer absolute UInit.EventRandom;
