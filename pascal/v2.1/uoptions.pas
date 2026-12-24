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
    UUI.CenteredText(EraseTopTenListTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    UUI.PascalText($10, $43, EraseTopTenText);
    GotoXY($1B, $0F);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then Exit;
    if Answer = NoAnswer then Exit;
    if QuitRequested <> 0 then Exit;
    CurrentHighScores := UUI.DefaultHighScores;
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
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $30,
      UUI.WrapText($140 - UUI.LocGlobalsVar.ScreenMargin * 2, TombstoneWarning));
    UUI.PascalText(CursorX, CursorY, DoYouWantThis);
    GotoXY($1D, $10);
    UUI.ReadLine(Answer);
    UUI.ClearRegion(0, $17, $13F, $C7);
    if QuitRequested <> 0 then Exit;
    if Answer = YesAnswer then
    begin
      if QuitRequested <> 0 then Exit;
      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $5A, RemovingTombstones);
      Assign(TombFile, TombFileName);
      DiskRetry := 0;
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
    FileInfo: UMem.TSearchRec;
    EraseFile: File;
    Err: Word;
  begin
    UUI.CenteredText(EraseSavedGamesTitle, $A0, 0);
    SetColor(1);
    Line(0, $16, $13F, $16);
    UMem.FindFirst('*.gam', $3F, FileInfo);
    if UMem.DosError > 0 then
    begin
      UUI.CenteredText(NoSavedGamesText, $A0, $5A);
      UUI.WaitSpace;
      Exit;
    end;
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 10, $4B, EraseSavedMenu + UUI.LocGlobalsVar.Prompt);
    GotoXY($19, $10);
    UUI.ReadChoice(1, 1, EraseSavedChoices, Answer);
    UUI.ClearRegion(0, $17, $13F, $C7);
    if QuitRequested <> 0 then Exit;
    Choice := UUI.ParseChoice(Answer);
    case Choice of
      1:
        begin
          UUI.SelectSavedGame(ErasePrefix, Name);
          if (QuitRequested <> 0) or (Name = '') then Exit;
          ClearDevice;
          UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $5A, OneMomentText);
          Assign(EraseFile, Name);
          {$I-}
          Erase(EraseFile);
          {$I+}
          if IOResult > 0 then
          begin
            ClearDevice;
            UUI.CenteredText(CantEraseFileText, $A0, $5F);
            UUI.WaitSpace;
            Exit;
          end;
        end;
      2:
        begin
          UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 4, $4F, EraseAllText);
          GotoXY($16, $0C);
          UUI.ReadLine(Answer);
          if QuitRequested <> 0 then Exit;
          ClearDevice;
          if Answer = SavedNoAnswer then Exit;
          UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin, $5A, RemovingSavedGames);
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
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $35,
      UUI.WrapText($140 - UUI.LocGlobalsVar.ScreenMargin * 2, CalibrateIntro));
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
      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $30,
        UUI.WrapText($140 - UUI.LocGlobalsVar.ScreenMargin * 2, CalibrateExplain1));
      UUI.PascalText(CursorX, CursorY + 9,
        UUI.WrapText($140 - UUI.LocGlobalsVar.ScreenMargin * 2, CalibrateExplain2));
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.ClearRegion(0, $17, $13F, $C7);

      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $30, PositionPrompt + LeftText);
      CursorSave := TextX;
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyLeft := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $3C, PositionPrompt + RightText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyRight := JoyX;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $48, PositionPrompt + UpText);
      UUI.WaitSpace;
      if QuitRequested <> 0 then Exit;
      UUI.GetJoystickPosition(1, JoyX, JoyY, Flag1, Flag2);
      JoyUp := JoyY;
      UUI.PascalText(CursorSave, TextY, OkText);

      UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 2, $54, PositionPrompt + DownText);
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
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - $0A, $35, ManagementMenu);
    if JoystickEnabled then
      UUI.PascalText(TextX, TextY, OnWord)
    else
      UUI.PascalText(TextX, TextY, OffWord);
    UUI.PascalText(UUI.LocGlobalsVar.ScreenMargin - 10, CursorY, ManagementFooter + UUI.LocGlobalsVar.Prompt);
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
