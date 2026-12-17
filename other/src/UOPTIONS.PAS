unit UOPTIONS;

{ Reconstructed from image module 0x0f340. }
{ Management Options: Top Ten lists, tombstones, saved games, joystick. }

interface

procedure ManagementOptions;

implementation

uses Crt, Graph, UUI, UMGMT;

const
  EraseTopTenText = 'If you erase the current Top Ten\list, the names and scores will be\replaced by thos' +
    'e on the original\list.\\Do you want to do this? ';
  NoAnswer = 'N';
  EraseTombstoneTitle = 'Erase tombstone messages';
  TombstoneWarning = 'There may be one tombstone on the first half of the trail and one tombstone on the s' +
    'econd half.  If you erase the tombstone messages, they will not be replaced until te' +
    'am leaders die along the trail.';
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
  RemovingSavedGames = 'Removing saved games...';
  JoyCalFileName = 'JOYCAL.REC';
  CalibrateTitle = 'Calibrate joystick';
  CalibrateIntro = 'You may calibrate joystick "A" for use with this program.';
  DoYouWantCalibrate = '\Do you want to do this? ';
  CantDetectJoystick = 'Can''t detect joystick "A".';
  CalibrateExplain1 = 'You will be asked to position the joystick, and the computer will take readings when' +
    ' you press the Space Bar.';
  CalibrateExplain2 = 'If you want more sensitivity (that is, less joystick movement for the same effect), ' +
    'use positions close to the center. If you want less sensitivity, use positions farth' +
    'er away from the center.';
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
  ManagementMenu = 'You may:\\  1. See the current Top Ten list\  2. See the original Top Ten list\  3. ' +
    'Erase the current Top Ten list\  4. Erase the tombstone messages\  5. Erase saved ga' +
    'mes\  6. Turn joystick ';
  OnWord = 'on';
  OffWord = 'off';
  ManagementFooter = '  7. Calibrate joystick\  8. Return to the main menu\\';
  ManagementChoices = '1-8';
  CurrentTopTenTitle = 'Current Top Ten list';
  OriginalTopTenTitle = 'Original Top Ten list';

var
  QuitRequested: Byte;      { DS:0x1520 }
  Answer: string;           { DS:0x141a }
  Choice: Word;             { DS:0x1554 }
  JoystickEnabled: Boolean; { DS:0x1410 }

{ 0x0f340:0x009b -- erase current Top Ten list and restore original list. }
procedure EraseTopTenList;
begin
  ClearDevice;
  UUI.CenteredText(0, 0, CurrentTopTenTitle);
  UUI.PascalText(0, 22, EraseTopTenText);
  GotoXY(15, 27);
  Answer := UUI.ReadLine;
  if QuitRequested <> 0 then Exit;
  if not UUI.TextEqual(Answer, NoAnswer) then
  begin
    if QuitRequested <> 0 then Exit;
    Move(DefaultHighScores, CurrentHighScores, $b4);
    WriteHighScores;
  end;
end;

{ 0x0f340:0x0264 -- erase tombstone messages. }
procedure EraseTombstoneMessages;
var
  WrapBuf: string[255];
begin
  ClearDevice;
  UUI.CenteredText(0, 0, EraseTombstoneTitle);
  UUI.PascalText(0, 22, TombstoneWarning);
  UUI.PascalText(0, 0, DoYouWantThis);
  GotoXY(15, 27);
  Answer := UUI.ReadLine;
  UUI.Call155E(0, 0x16, 0);
  if UUI.TextEqual(Answer, YesAnswer) then
  begin
    UUI.PascalText(0, 0, RemovingTombstones);
    ZeroTombstoneFile(TombFileName);
    { clear the two TOMB.REC records in memory }
    FillChar(TombstoneRecords, SizeOf(TombstoneRecords), 0);
  end;
end;

{ 0x0f340:0x04b3 -- erase one or all saved games. }
procedure EraseSavedGames;
var
  Selection: Word;
begin
  ClearDevice;
  UUI.CenteredText(0, 0, EraseSavedGamesTitle);
  UUI.PascalText(0, 22, EraseSavedMenu);
  if not ReadGameRecords then
  begin
    UUI.CenteredText(0, 0, NoSavedGamesText);
    UUI.WaitSpace;
    Exit;
  end;
  GotoXY(15, 75);
  UUI.ReadChoice(ManagementChoices, Selection);
  UUI.Call155E(0, 0x16, 0);
  if Selection = 1 then
  begin
    SelectSavedGame(ErasePrefix, Selection);
    if QuitRequested <> 0 then Exit;
    { Mark selected record empty and write GAMES.REC. }
    GameRecords[Selection][0] := 0;
    WriteGameRecords;
  end
  else if Selection = 2 then
  begin
    ClearDevice;
    UUI.PascalText(0, 0, OneMomentText);
    UUI.PascalText(0, 0, EraseAllText);
    GotoXY(22, 25);
    Answer := UUI.ReadLine;
    if UUI.TextEqual(Answer, NoAnswer) then Exit;
    ClearDevice;
    UUI.PascalText(0, 0, RemovingSavedGames);
    { clear all 40 GAMES.REC records }
    FillChar(GameRecords, SizeOf(GameRecords), 0);
    WriteGameRecords;
  end;
end;

{ 0x0f340:0x06ec -- read/apply JOYCAL.REC calibration data. }
procedure LoadJoystickCalibration;
begin
  ReadJoyCalFile(JoyCalFileName);
end;

{ 0x0f340:0x0980 -- calibrate joystick "A". }
procedure CalibrateJoystick;
var
  Buf: string[255];
begin
  ClearDevice;
  UUI.CenteredText(0, 0, CalibrateTitle);
  UUI.PascalText(0, 22, CalibrateIntro);
  UUI.PascalText(0, 0, DoYouWantCalibrate);
  GotoXY(15, 27);
  Answer := UUI.ReadLine;
  UUI.Call155E(0, 0x16, 0);
  if not UUI.TextEqual(Answer, NoAnswer) then
  begin
    if not DetectJoystick then
    begin
      UUI.CenteredText(0, 0, CantDetectJoystick);
      UUI.WaitSpace;
    end
    else
    begin
      UUI.PascalText(0, 20, CalibrateExplain1);
      UUI.PascalText(0, 20, CalibrateExplain2);
      UUI.WaitSpace;
      UUI.Call155E(0, 0x16, 0);
      { read and record each joystick direction }
      CalibrateDirection(LeftText);
      WaitSpace;
      UUI.GetJoystickPosition;
      UUI.PascalText(0, 0, LeftText + OkText);
      WaitSpace;
      CalibrateDirection(RightText);
      WaitSpace;
      UUI.GetJoystickPosition;
      UUI.PascalText(0, 0, RightText + OkText);
      WaitSpace;
      CalibrateDirection(UpText);
      WaitSpace;
      UUI.GetJoystickPosition;
      UUI.PascalText(0, 0, UpText + OkText);
      WaitSpace;
      CalibrateDirection(DownText);
      WaitSpace;
      UUI.GetJoystickPosition;
      UUI.PascalText(0, 0, DownText + OkText);
      WaitSpace;
      UUI.Call155E(0, 0x16, 0);
      UUI.CenteredText(0, 0, JoystickReady);
      UUI.WaitSpace;
      WriteJoyCalFile(JoyCalFileName);
    end;
  end;
end;

{ 0x0f340:0x0d54 -- toggle joystick use and display message. }
procedure ToggleJoystickMessage;
var
  State1, State2, State3, State4: string;
begin
  JoystickEnabled := not JoystickEnabled;
  if JoystickEnabled then
  begin
    State1 := OffText; State2 := IgnoreText;
    State3 := OnText;  State4 := UseText;
  end
  else
  begin
    State1 := OffText; State2 := IgnoreText;
    State3 := OnText;  State4 := UseText;
  end;
  CalibrateText := JoystickNow + State1 + ComputerWill + State2 + InputFrom +
                   JoystickDuring + FloatingGames;
  UUI.Call155E(0, 0x16, 0);
  UUI.PascalText(0, 0, CalibrateText);
  UUI.WaitSpace;
end;

{ 0x0f340:0x0fad -- Management Options menu and dispatcher. }
procedure ManagementOptions;
begin
  while not QuitRequested do
  begin
    ClearDevice;
    UUI.CenteredText(0, 0, OregonTrailTitle);
    UUI.CenteredText(0, 0, VersionText);
    UUI.PascalText(0, 0, ManagementTitle);
    UUI.PascalText(0, 0, ManagementMenu);
    if JoystickEnabled then
      UUI.PascalText(0, 0, OnWord)
    else
      UUI.PascalText(0, 0, OffWord);
    UUI.PascalText(0, 0, ManagementFooter);
    GotoXY(27, 15);
    UUI.ReadChoice(ManagementChoices, Choice);
    ClearDevice;
    case Choice of
      1: UUI.ShowTopTenList(CurrentTopTenTitle);
      2: UUI.ShowTopTenList(OriginalTopTenTitle);
      3: EraseTopTenList;
      4: EraseTombstoneMessages;
      5: EraseSavedGames;
      6: ToggleJoystickMessage;
      7: CalibrateJoystick;
      8: Exit;
    end;
  end;
end;

end.
