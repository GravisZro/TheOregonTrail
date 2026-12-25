{$I ver.inc}
unit USAVE;

{ Reconstructed from the v2.1 image module at 0x0CC40 (function at 0x00FD).
  v2.1 replaced the v2.0 "erase another game" flow with named save files:
  the player enters a game name, the code checks for an existing .gam file,
  offers to replace it, and reports success or "Error writing file.". }

interface
procedure SaveGame;

implementation

uses Crt, Graph, UMem, UInit, UUI;

const
  LeavingTitle = 'Leaving the Oregon Trail';
  SaveQuestion = 'Do you want to save your game? ';
  NoAnswer = 'N';
  NoSpaceWarning =
    'There is not enough space on the\disk to save your game.';
  NamePrompt = 'Please enter a name for this\game: ';
  ValidNameChars = '0-9@-Za-z_{}~#$%^&()-';
  GameExtension = '.gam';
  ReplacePrefix = 'Replace existing game "';
  ReplaceSuffix = '"? ';
  WriteError = 'Error writing file.';
  GameSaved = 'Your game has been saved.';

type
  TSaveRecord = array[0..$8F] of Byte;
  TSaveBlock = record
    Lead: Byte;
    Data: TSaveRecord;
  end;

var
  QuitRequested: Byte absolute UInit.QuitRequested;
  PositionedText: UUI.TPositionedText absolute UUI.LocGlobals;
  Answer: string absolute UInit.Answer;
  GameName: string absolute UInit.SaveName;
  { The image writes the save record from DS:0x17FC (one byte into the
    UInit.WinFlag block).  UInit.WinFlag is the closest symbol, so the
    record is overlaid with a one-byte lead-in to reach 0x17FC. }
  SaveBlock: TSaveBlock absolute UInit.WinFlag;

{ 0x0CC40:0x00FD }
procedure SaveGame;
var
  FileInfo: UMem.TSearchRec;          { bp-0x02C }
  GameFileName: string;         { bp-0x12C }
  NamePromptActive: Byte;       { bp-0x12D }
  SaveFile: file of TSaveRecord;{ bp-0x1AE }
  Total: Integer;               { bp-0x1B0 }
  SavedFlag: Byte;              { bp-0x1B1 }
begin
  SavedFlag := 0;
  QuitRequested := 0;
  ClearDevice;
  UUI.CenteredText(LeavingTitle, UUI.ScreenCenterX, 0);
  UUI.InitScreen(20, PositionedText.HeaderTop);
  UUI.PascalText(14, 92, SaveQuestion);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = NoAnswer then
    Exit;

  if UMem.DiskFree(0) < $400 then
  begin
    UUI.HideCursor;
    UUI.PascalText(PositionedText.ScreenMargin - 4, 67, NoSpaceWarning);
    UUI.WaitSpace;
    Exit;
  end;

  repeat
    repeat
      NamePromptActive := 1;
      UUI.HideCursor;
      UUI.PascalText(14, 92, NamePrompt);
      UUI.ReadInput(1, 8, ValidNameChars, GameName);
      if QuitRequested <> 0 then
        Exit;
      GameFileName := GameName + GameExtension;
      UMem.FindFirst(GameFileName, $3F, FileInfo);
      if UMem.DosError <> 18 then
      begin
        Answer := ReplacePrefix + GameName + ReplaceSuffix;
        { The image really does use these coordinates here (0x0E, 0x78). }
        GotoXY(14, 120);
        UUI.PascalText(14, 120, Answer);
        UUI.ReadLine(Answer);
        if QuitRequested <> 0 then
          Exit;
        if Answer = NoAnswer then
          NamePromptActive := 0;
      end;
    until NamePromptActive <> 0;

    Assign(SaveFile, GameFileName);
    Total := 0;
    {$I-}
    Rewrite(SaveFile);
    Total := Total + IOResult;
    Write(SaveFile, SaveBlock.Data);
    Total := Total + IOResult;
    Close(SaveFile);
    Total := Total + IOResult;
    {$I+}
    UUI.HideCursor;
    if Total > 0 then
      UUI.CenteredText(WriteError, UUI.ScreenCenterX, 90)
    else
    begin
      SavedFlag := 1;
      UUI.CenteredText(GameSaved, UUI.ScreenCenterX, 90);
    end;
    UUI.WaitSpace;
  until SavedFlag <> 0;
end;

end.
