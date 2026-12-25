const
  PositionPromptInit: array[0..41] of Byte = (
    $18,$50,$6F,$73,$69,$74,$69,$6F,$6E,$20,$79,$6F,$75,$72,$20,$6A,
    $6F,$79,$73,$74,$69,$63,$6B,$3A,$20,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00
  );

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
  CantEraseFileText = 'Can''t erase file.';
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

type
  TGameName = TStr12;

var
  DefaultHighScores: TScoreTable absolute UUI.DefaultHighScores;
  PositionedText: UUI.TPositionedText absolute UUI.LocGlobals;
  QuitRequested: Byte absolute UInit.QuitRequested;
  Answer: string absolute UInit.Answer;
  JoystickEnabled: Boolean absolute UInit.JoystickEnabled;
  CursorX: Word absolute UInit.CursorX;
  CursorY: Word absolute UInit.CursorY;
  TextX: Word absolute UInit.EditCursorX;
  TextY: Word absolute UInit.PrevCursorY;
  JoyLeft: Word absolute UInit.JoyLeft;
  JoyRight: Word absolute UInit.JoyRight;
  JoyUp: Word absolute UInit.JoyUp;
  JoyDown: Word absolute UInit.JoyDown;
  CurrentHighScores: TScoreTable absolute UInit.HighScores;
  GraphicsColorFlag: Byte absolute UInit.GraphicsColorFlag;
  DiskRetry: Integer absolute UInit.DiskRetry;
var
  PositionPrompt: string absolute PositionPromptInit;
