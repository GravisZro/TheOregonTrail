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

type
  TTombRecord = array[0..$36] of Byte;
  TJoyCalRecord = record
    Left: Word;
    Right: Word;
    Up: Word;
    Down: Word;
    Enabled: Boolean;
  end;

const
  EraseTopTenListTitle = 'Erase Top Ten list';
  EraseTopTenText = 'If you erase the current Top Ten\list, the names and scores will be\re' +
    'placed by those on the original\list.\\Do you want to do this? ';
  NoAnswer = 'N';
  EraseTombstoneTitle = 'Erase tombstone messages';
  TombstoneWarning = 'There may be one tombstone on the first half of the trail and one tomb' +
    'stone on the second half.  If you erase the tombstone messages, they w' +
    'ill not be replaced until team leaders die along the trail.';
  DoYouWantThis = '\Do you want to do this? ';
  YesAnswer = 'Y';
  RemovingTombstones = 'Removing tombstones...';
  TombFileName = 'TOMB.REC';
  EraseSavedGamesTitle = 'Erase saved games';
  NoSavedGamesText = 'There are no saved games.';
  EraseSavedMenu = 'You may:\\  1. Erase a single game\  2. Erase all saved games\\';
  EraseSavedChoices = '1-2';
  ErasePrefix = 'Erase ';
  OneMomentText = 'One moment please...';
  EraseAllText = 'Are you sure you want to erase\ALL saved games? ';
  SavedNoAnswer = 'N';
  RemovingSavedGames = 'Removing saved games...';
  JoyCalFileName = 'JOYCAL.REC';
  CalibrateTitle = 'Calibrate joystick';
  CalibrateIntro = 'You may calibrate joystick "A" for use with this program.';
  DoYouWantCalibrate = '\Do you want to do this? ';
  CalNoAnswer = 'N';
  CantDetectJoystick = 'Can''t detect joystick "A".';
  CalibrateExplain1 = 'You will be asked to position the joystick, and the computer will take' +
    ' readings when you press the Space Bar.';
  CalibrateExplain2 = 'If you want more sensitivity (that is, less joystick movement for the ' +
    'same effect), use positions close to the center. If you want less sens' +
    'itivity, use positions farther away from the center.';
  LeftText = 'left  ';
  OkText = 'OK.';
  RightText = 'right ';
  UpText = 'up    ';
  DownText = 'down  ';
  JoystickReady = 'Your joystick is ready for use.';
  OffText = 'off.';
  IgnoreText = 'ignore';
  OnText = 'on.';
  UseText = 'use';
  JoystickNow = 'The joystick is now turned ';
  ComputerWill = '\\The computer will ';
  InputFrom = ' input from';
  JoystickDuring = '\your joystick during hunting and ';
  FloatingGames = '\floating games.';
  OregonTrailTitle = 'The Oregon Trail';
  VersionText = 'Version 2.0';
  ManagementTitle = 'Management Options';
  ManagementMenu = 'You may:\\  1. See the current Top Ten list\  2. See the original Top ' +
    'Ten list\  3. Erase the current Top Ten list\  4. Erase the tombstone ' +
    'messages\  5. Erase saved games\  6. Turn joystick ';
  OnWord = 'on';
  OffWord = 'off';
  ManagementFooter = '  7. Calibrate joystick\  8. Return to the main menu\\';
  ManagementChoices = '1-8';
  CurrentTopTenTitle = 'Current Top Ten list';
  OriginalTopTenTitle = 'Original Top Ten list';

var
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  QuitRequested: Byte absolute UInit.QuitRequested;
  Answer: string absolute UInit.Answer;
  JoystickEnabled: Boolean absolute UInit.JoystickSaved;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  TextX: Word absolute UInit.EditCursorX;
  TextY: Word absolute UInit.PrevCursorY;
  JoyLeft: Word absolute UInit.JoyXMin;
  JoyRight: Word absolute UInit.JoyXMax;
  JoyUp: Word absolute UInit.JoyYMin;
  JoyDown: Word absolute UInit.JoyYMax;
  DefaultHighScores: TScoreTable absolute UPCX.PcxDefaultHighScores;
  CurrentHighScores: TScoreTable absolute UInit.HighScores;
  EmptyGameRecord: TSaveRecord absolute UPCX.PcxEmptySaveRecord;
  PositionPrompt: string absolute UPCX.PcxPositionPrompt;
