{$I ver.inc}
unit UOPTIONS;

{ Reconstructed from image module 0x0F340.
  Management Options: erase Top Ten, erase tombstones, erase saved games,
  joystick toggle and calibration. }

interface
procedure ManagementOptions;

implementation

uses Crt, Graph, UPCX, UMem, UInit, UUI;

{$I uoptdat.inc}

procedure ManagementOptions;
var
  Choice: Word;

  { 0x0F340:0x009B -- erase current Top Ten list and restore original list. }
  procedure EraseTopTenList;
  var
    Buf: string[127];  { reserved local: original frame is 0x80 }
  begin
    ClearDevice;
    UUI.CenteredText(EraseTopTenListTitle, UUI.ScreenCenterX, 0);
    SetColor(1);
    Line(0, 22, UUI.ScreenWidth - 1, 22);
    UUI.PascalText(16, 67, EraseTopTenText);
    GotoXY(27, 15);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then Exit;
    if Answer = NoAnswer then Exit;
    if QuitRequested <> 0 then Exit;
    CurrentHighScores := DefaultHighScores;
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
    UUI.CenteredText(EraseTombstoneTitle, UUI.ScreenCenterX, 0);
    SetColor(1);
    Line(0, 22, UUI.ScreenWidth - 1, 22);
    UUI.PascalText(PositionedText.ScreenMargin - 2, 48,
      UUI.WrapText(UUI.ScreenWidth - PositionedText.ScreenMargin * 2, TombstoneWarning));
    UUI.PascalText(CursorX, CursorY, DoYouWantThis);
    GotoXY(29, 16);
    UUI.ReadLine(Answer);
    UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    if QuitRequested <> 0 then Exit;
    if Answer = YesAnswer then
    begin
      if QuitRequested <> 0 then Exit;
      UUI.PascalText(PositionedText.ScreenMargin, 90, RemovingTombstones);
      Assign(TombFile, TombFileName);
      DiskRetry := 0;
      repeat
        {$I-}
        Rewrite(TombFile);
        {$I+}
        Err := UUI.HandleDiskError;
      until (Err = UUI.DiskErrorRetry) or (Err = UUI.DiskErrorFatal);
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
    FileInfo: UMem.TSearchRec;
    EraseFile: File;
    Err: Word;
  begin
    UUI.CenteredText(EraseSavedGamesTitle, UUI.ScreenCenterX, 0);
    SetColor(1);
    Line(0, 22, UUI.ScreenWidth - 1, 22);
    UMem.FindFirst('*.gam', $3F, FileInfo);
    if UMem.DosError > 0 then
    begin
      UUI.CenteredText(NoSavedGamesText, UUI.ScreenCenterX, 90);
      UUI.WaitSpace;
      Exit;
    end;
    UUI.PascalText(PositionedText.ScreenMargin - 10, 75, EraseSavedMenu + PositionedText.Prompt);
    GotoXY(25, 16);
    UUI.ReadChoice(1, 1, EraseSavedChoices, Answer);
    UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    if QuitRequested <> 0 then Exit;
    Choice := UUI.ParseChoice(Answer);
    case Choice of
      1:
        begin
          UUI.SelectSavedGame(ErasePrefix, Name);
          if (QuitRequested <> 0) or (Name = '') then Exit;
          ClearDevice;
          UUI.PascalText(PositionedText.ScreenMargin, 90, OneMomentText);
          Assign(EraseFile, Name);
          {$I-}
          Erase(EraseFile);
          {$I+}
          if IOResult > 0 then
          begin
            ClearDevice;
            UUI.CenteredText(CantEraseFileText, UUI.ScreenCenterX, 95);
            UUI.WaitSpace;
            Exit;
          end;
        end;
      2:
        begin
          UUI.PascalText(PositionedText.ScreenMargin - 4, 79, EraseAllText);
          GotoXY(22, 12);
          UUI.ReadLine(Answer);
          if QuitRequested <> 0 then Exit;
          ClearDevice;
          if Answer = SavedNoAnswer then Exit;
          UUI.PascalText(PositionedText.ScreenMargin, 90, RemovingSavedGames);
          while UMem.DosError = 0 do
          begin
            Name := FileInfo.Name;
            Assign(EraseFile, Name);
            {$I-}
            Erase(EraseFile);
            Err := IOResult;  { kept to match the image's store }
            {$I+}
            UMem.FindNext(FileInfo);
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
    DiskRetry := 0;
    repeat
      {$I-}
      Rewrite(JoyFile);
      {$I+}
      Err := UUI.HandleDiskError;
    until (Err = UUI.DiskErrorRetry) or (Err = UUI.DiskErrorFatal);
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
    UUI.CenteredText(CalibrateTitle, UUI.ScreenCenterX, 0);
    SetColor(1);
    Line(0, 22, UUI.ScreenWidth - 1, 22);
    UUI.PascalText(PositionedText.ScreenMargin - 2, 53,
      UUI.WrapText(UUI.ScreenWidth - PositionedText.ScreenMargin * 2, CalibrateIntro));
    UUI.PascalText(CursorX, CursorY, DoYouWantCalibrate);
    GotoXY(29, 11);
    UUI.ReadLine(Answer);
    UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    if QuitRequested <> 0 then Exit;
    if Answer = CalNoAnswer then Exit;
    if not UUI.DetectJoystick then
    begin
      UUI.CenteredText(CantDetectJoystick, UUI.ScreenCenterX, 90);
      UUI.WaitSpace;
    end
    else
    begin
      UUI.PascalText(PositionedText.ScreenMargin - 2, 48,
        UUI.WrapText(UUI.ScreenWidth - PositionedText.ScreenMargin * 2, CalibrateExplain1));
      UUI.PascalText(CursorX, CursorY + 9,
        UUI.WrapText(UUI.ScreenWidth - PositionedText.ScreenMargin * 2, CalibrateExplain2));
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);

      UUI.PascalText(PositionedText.ScreenMargin - 2, 48, PositionPrompt + LeftText);
      CursorSave := TextX;
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyLeft := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(PositionedText.ScreenMargin - 2, 60, PositionPrompt + RightText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyRight := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(PositionedText.ScreenMargin - 2, 72, PositionPrompt + UpText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyUp := JoyY;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(PositionedText.ScreenMargin - 2, 84, PositionPrompt + DownText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyDown := JoyY;
      UUI.PascalText(CursorSave, TextY, OkText);

      SaveJoystickCalibration;
      UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
      UUI.CenteredText(JoystickReady, UUI.ScreenCenterX, 90);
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
    UUI.ClearRegion(0, 23, UUI.ScreenWidth - 1, UUI.ScreenHeight - 1);
    UUI.PascalText(10, 75,
      JoystickNow + State1 + ComputerWill + State2 + InputFrom +
      JoystickDuring + FloatingGames);
    UUI.WaitSpace;
  end;

begin
  repeat
    ClearDevice;
    UUI.CenteredText(OregonTrailTitle, UUI.ScreenCenterX, 0);
    SetColor(1);
    Line(0, 12, UUI.ScreenWidth - 1, 12);
    UUI.CenteredText(ManagementTitle, UUI.ScreenCenterX, 26);
    UUI.PascalText(PositionedText.ScreenMargin - 10, 53, ManagementMenu);
    if JoystickEnabled then
      UUI.PascalText(TextX, TextY, OnWord)
    else
      UUI.PascalText(TextX, TextY, OffWord);
    UUI.PascalText(PositionedText.ScreenMargin - 10, CursorY, ManagementFooter + PositionedText.Prompt);
    GotoXY(25, 20);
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
