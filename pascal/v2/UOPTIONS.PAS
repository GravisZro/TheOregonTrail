{$S-}
unit UOPTIONS;

{ Reconstructed from image module 0x0F340.
  Management Options: erase Top Ten, erase tombstones, erase saved games,
  joystick toggle and calibration. }

interface
procedure ManagementOptions;

implementation

uses Crt, Graph, Dos, UUI, UGlobals;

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
  TGameName = string[12];

var
  SelectPrefix: string;
  QuitRequested: Byte absolute UGlobals.G_1693;
  Answer: string absolute UGlobals.G_158C;
  JoystickEnabled: Boolean absolute UGlobals.G_1583;
  ScreenMargin: Word absolute UGlobals.G_06A0;
  CursorX: Word absolute UGlobals.G_17EE;
  CursorY: Word absolute UGlobals.G_17F0;
  TextX: Word absolute UGlobals.G_17F2;
  TextY: Word absolute UGlobals.G_17F4;
  JoyLeft: Word absolute UGlobals.G_16B6;
  JoyRight: Word absolute UGlobals.G_16B8;
  JoyUp: Word absolute UGlobals.G_16BA;
  JoyDown: Word absolute UGlobals.G_16BC;
  DefaultHighScores: TScoreTable absolute UGlobals.G_0750;
  CurrentHighScores: TScoreTable absolute UGlobals.G_18E8;
  EmptyGameRecord: TSaveRecord absolute UGlobals.G_0BC0;
  GraphicsColourFlag: Word absolute UGlobals.G_1A0E;
  ChoicePrompt: string absolute UGlobals.G_0684;
  PositionPrompt: string absolute UGlobals.G_0638;

{ Local *.gam selector.  The v2.1 UUI.SelectSavedGame helper is not
  reconstructed yet, so enumerate the save files here and return the
  selected file name. }
procedure SelectSavedGameFile(var Prefix: string; var Name: TGameName);
var
  Rec: SearchRec;
  Names: array[0..39] of string[12];
  Count, I, Pick: Integer;
  Menu: string;
  PickStr: string;
begin
  Name := '';
  Count := 0;
  FindFirst('*.gam', $3F, Rec);
  while (DosError = 0) and (Count < 40) do
  begin
    Names[Count] := Rec.Name;
    Count := Count + 1;
    FindNext(Rec);
  end;
  if Count = 0 then
    Exit;
  Menu := '';
  for I := 0 to Count - 1 do
    Menu := Menu + Names[I] + '\';
  ClearDevice;
  UUI.CenteredText(Prefix + 'Saved Games', $A0, 0);
  UUI.PascalText($10, $20, Menu);
  UUI.PascalText($10, $C0, 'Enter the number of the game: ');
  UUI.ReadInput(1, 2, '1-9', PickStr);
  Pick := UUI.ParseChoice(PickStr);
  if (Pick >= 1) and (Pick <= Count) then
    Name := Names[Pick - 1];
end;

procedure ManagementOptions;
var
  Choice: Word;

  { 0x0F340:0x009B -- erase current Top Ten list and restore original list. }
  procedure EraseTopTenList;
  var
    Buf: string[127];  { reserved local: original frame is 0x80 }
  begin
    ClearDevice;
    UUI.CenteredText(EraseTopTenListTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    UUI.PascalText($10, $43, EraseTopTenText);
    GotoXY($1B, $0F);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then Exit;
    if Answer = NoAnswer then Exit;
    if QuitRequested <> 0 then Exit;
    Move(DefaultHighScores, CurrentHighScores, $B4);
    UUI.WriteHighScores;
  end;

  { 0x0F340:0x0264 -- erase tombstone messages. }
  procedure EraseTombstoneMessages;
  var
    TombFile: file of TTombRecord;
    TombBuf: TTombRecord;
    Err: Word;
  begin
    TombBuf[0] := 0;
    TombBuf[1] := 0;
    TombBuf[2] := 0;
    TombBuf[3] := 0;
    TombBuf[14] := 0;
    UUI.CenteredText(EraseTombstoneTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    UUI.PascalText(ScreenMargin - 2, $30,
      UUI.WrapText($140 - ScreenMargin * 2, TombstoneWarning));
    UUI.PascalText(CursorX, CursorY, DoYouWantThis);
    GotoXY($1D, $10);
    UUI.ReadLine(Answer);
    UUI.ClearRegion(0, $17, $13F, $C7);
    if QuitRequested <> 0 then Exit;
    if Answer = YesAnswer then
    begin
      if QuitRequested <> 0 then Exit;
      UUI.PascalText(ScreenMargin, $5A, RemovingTombstones);
      Assign(TombFile, TombFileName);
      GraphicsColourFlag := 0;
      repeat
        {$I-}
        Rewrite(TombFile);
        {$I+}
        Err := UUI.HandleDiskError;
      until (Err = 1) or (Err = 3);
      if Err <> 3 then
      begin
        Write(TombFile, TombBuf);
        Write(TombFile, TombBuf);
        Close(TombFile);
      end;
    end;
  end;

  { 0x0F300:0x04C0 -- erase one or all saved games. }
  procedure EraseSavedGames;
  var
    Name: TGameName;
    FileInfo: SearchRec;
    EraseFile: File;
    Err: Word;
  begin
    UUI.CenteredText(EraseSavedGamesTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    FindFirst('*.gam', $3F, FileInfo);
    if DosError > 0 then
    begin
      UUI.CenteredText(NoSavedGamesText, $A0, $5A);
      UUI.WaitSpace;
      Exit;
    end;
    UUI.PascalText(ScreenMargin - 10, $4B, EraseSavedMenu + ChoicePrompt);
    GotoXY($19, $10);
    UUI.ReadChoice(1, 1, EraseSavedChoices, Answer);
    UUI.ClearRegion(0, $17, $13F, $C7);
    if QuitRequested <> 0 then Exit;
    Choice := UUI.ParseChoice(Answer);
    case Choice of
      1:
        begin
          SelectPrefix := ErasePrefix;
          SelectSavedGameFile(SelectPrefix, Name);
          if QuitRequested <> 0 then Exit;
          if Name = '' then Exit;
          ClearDevice;
          UUI.PascalText(ScreenMargin, $5A, OneMomentText);
          Assign(EraseFile, Name);
          {$I-}
          Erase(EraseFile);
          {$I+}
          if IOResult > 0 then
          begin
            ClearDevice;
            UUI.CenteredText(CantEraseFileText, $A0, $5F);
            UUI.WaitSpace;
          end;
        end;
      2:
        begin
          UUI.PascalText(ScreenMargin - 4, $4F, EraseAllText);
          GotoXY($16, $0C);
          UUI.ReadLine(Answer);
          if QuitRequested <> 0 then Exit;
          ClearDevice;
          if Answer = SavedNoAnswer then Exit;
          UUI.PascalText(ScreenMargin, $5A, RemovingSavedGames);
          while DosError = 0 do
          begin
            Name := FileInfo.Name;
            Assign(EraseFile, Name);
            {$I-}
            Erase(EraseFile);
            Err := IOResult;  { kept to match the image's store }
            {$I+}
            FindNext(FileInfo);
          end;
        end;
    end;
  end;

  { 0x0F340:0x06EC -- save joystick calibration/state to JOYCAL.REC. }
  procedure SaveJoystickCalibration;
  var
    Cal: TJoyCalRecord;
    JoyFile: file of TJoyCalRecord;
    Err: Word;
  begin
    Cal.Left := JoyLeft;
    Cal.Right := JoyRight;
    Cal.Up := JoyUp;
    Cal.Down := JoyDown;
    Cal.Enabled := JoystickEnabled;
    if QuitRequested <> 0 then Exit;
    Assign(JoyFile, JoyCalFileName);
    GraphicsColourFlag := 0;
    repeat
      {$I-}
      Rewrite(JoyFile);
      {$I+}
      Err := UUI.HandleDiskError;
    until (Err = 1) or (Err = 3);
    if Err <> 3 then
    begin
      Write(JoyFile, Cal);
      Close(JoyFile);
    end;
  end;

  { 0x0F340:0x0980 -- calibrate joystick "A". }
  procedure CalibrateJoystick;
  var
    Reserved: Word;         { original frame is 0x10A }
    CursorSave: Word;
    JoyX: Integer;
    JoyY: Integer;
    Flag1: Byte;
    Flag2: Byte;
  begin
    UUI.CenteredText(CalibrateTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    UUI.PascalText(ScreenMargin - 2, $35,
      UUI.WrapText($140 - ScreenMargin * 2, CalibrateIntro));
    UUI.PascalText(CursorX, CursorY, DoYouWantCalibrate);
    GotoXY($1D, $0B);
    UUI.ReadLine(Answer);
    UUI.ClearRegion(0, $17, $13F, $C7);
    if QuitRequested <> 0 then Exit;
    if Answer = CalNoAnswer then Exit;
    if not UUI.DetectJoystick then
    begin
      UUI.CenteredText(CantDetectJoystick, $A0, $5A);
      UUI.WaitSpace;
    end
    else
    begin
      UUI.PascalText(ScreenMargin - 2, $30,
        UUI.WrapText($140 - ScreenMargin * 2, CalibrateExplain1));
      UUI.PascalText(CursorX, CursorY + 9,
        UUI.WrapText($140 - ScreenMargin * 2, CalibrateExplain2));
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.ClearRegion(0, $17, $13F, $C7);

      UUI.PascalText(ScreenMargin - 2, $30, PositionPrompt + LeftText);
      CursorSave := TextX;
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyLeft := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(ScreenMargin - 2, $3C, PositionPrompt + RightText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyRight := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(ScreenMargin - 2, $48, PositionPrompt + UpText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyUp := JoyY;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(ScreenMargin - 2, $54, PositionPrompt + DownText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyDown := JoyY;
      UUI.PascalText(CursorSave, TextY, OkText);

      SaveJoystickCalibration;
      UUI.ClearRegion(0, $17, $13F, $C7);
      UUI.CenteredText(JoystickReady, $A0, $5A);
      UUI.WaitSpace;
    end;
  end;

  { 0x0F340:0x0D54 -- toggle joystick use and display message. }
  procedure ToggleJoystickMessage;
  var
    State1: string[10];
    State2: string[10];
  begin
    JoystickEnabled := not JoystickEnabled;
    SaveJoystickCalibration;
    if QuitRequested <> 0 then Exit;
    if JoystickEnabled then
    begin
      State1 := OffText;
      State2 := IgnoreText;
    end
    else
    begin
      State1 := OnText;
      State2 := UseText;
    end;
    UUI.ClearRegion(0, $17, $13F, $C7);
    UUI.PascalText($0A, $4B,
      JoystickNow + State1 + ComputerWill + State2 + InputFrom +
      JoystickDuring + FloatingGames);
    UUI.WaitSpace;
  end;

begin
  repeat
    ClearDevice;
    UUI.CenteredText(OregonTrailTitle, $A0, 0);
    SetColor(1);
    Line(0, $0C, $13F, $0C);
    UUI.CenteredText(ManagementTitle, $A0, $1A);
    UUI.PascalText($35, ScreenMargin - $0A, ManagementMenu);
    if JoystickEnabled then
      UUI.PascalText(TextX, TextY, OnWord)
    else
      UUI.PascalText(TextX, TextY, OffWord);
    UUI.PascalText(ScreenMargin - 10, CursorY, ManagementFooter + ChoicePrompt);
    GotoXY($19, $14);
    UUI.ReadChoice(1, 1, ManagementChoices, Answer);
    ClearDevice;
    if QuitRequested <> 0 then Exit;
    Choice := UUI.ParseChoice(Answer);
    case Choice of
      1:
        begin
          UUI.DrawTopTenTable(CurrentTopTenTitle, CurrentHighScores, 5);
          UUI.WaitSpace;
        end;
      2:
        begin
          UUI.DrawTopTenTable(OriginalTopTenTitle, DefaultHighScores, 5);
          UUI.WaitSpace;
        end;
      3: EraseTopTenList;
      4: EraseTombstoneMessages;
      5: EraseSavedGames;
      6: ToggleJoystickMessage;
      7: CalibrateJoystick;
      8: Exit;
    end;
    ClearDevice;
  until QuitRequested <> 0;
end;

end.
