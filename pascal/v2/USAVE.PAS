{$S-}
unit USAVE;

{ Reconstructed from the v2.1 image module at 0x0CC40 (function at 0x00FD).
  v2.1 replaced the v2.0 "erase another game" flow with named save files:
  the player enters a game name, the code checks for an existing .gam file,
  offers to replace it, and reports success or "Error writing file.".

  NOTE: the v2.1 save helpers (`DiskFree` handling, filtered name entry,
  .gam existence check and block write) are inlined here using the standard
  Dos unit and Turbo Pascal file I/O because the reconstructed v2.0 UUI unit
  does not yet expose the v2.1 helper entry points. }

interface
procedure SaveGame;

implementation

uses Crt, Graph, Dos, UUI, UGlobals;

const
  LeavingTitle = 'Leaving the Oregon Trail';
  SaveQuestion = 'Do you want to save your game? ';
  NoAnswer = 'N';
  NoSpaceWarning =
    'There is not enough space on the\disk to save your game.';
  NamePrompt = 'Please enter a name for this\game: ';
  GameExtension = '.gam';
  ReplacePrefix = 'Replace existing game "';
  ReplaceSuffix = '"? ';
  WriteError = 'Error writing file.';
  GameSaved = 'Your game has been saved.';

var
  QuitRequested: Byte absolute UGlobals.G_1693;
  Answer: string absolute UGlobals.G_158C;
  ScreenMargin: Word absolute UGlobals.G_06A0;
  HeaderTop: Word absolute UGlobals.G_069E;

{ 0x0CC40:0x00FD }
procedure SaveGame;
var
  SavedFlag: Byte;              { bp-0x1B1 }
  NamePromptActive: Byte;       { bp-0x12D }
  Space: LongInt;
  Overwrite: Boolean;
  GameFileName: string;
  GameName: string;
  SaveFile: File;
  Found: Boolean;
begin
  SavedFlag := 0;
  QuitRequested := 0;
  ClearDevice;
  UUI.CenteredText(LeavingTitle, $A0, 0);
  UUI.InitScreen($14, HeaderTop);
  UUI.PascalText($0E, $5C, SaveQuestion);
  GotoXY($22, $0D);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = NoAnswer then
    Exit;

  Space := DiskFree(0);
  if (Space <= 0) and (Space >= -$400) then
  begin
    UUI.HideCursor;
    UUI.PascalText(ScreenMargin - 4, $43, NoSpaceWarning);
    UUI.WaitSpace;
    Exit;
  end;

  NamePromptActive := 1;
  while NamePromptActive <> 0 do
  begin
    UUI.HideCursor;
    UUI.PascalText($0E, $5C, NamePrompt);
    GameName := '';
    UUI.ReadLine(GameName);
    if QuitRequested <> 0 then
      Exit;

    GameFileName := GameName + GameExtension;

    Found := False;
    {$I-}
    Assign(SaveFile, GameFileName);
    Reset(SaveFile, 1);
    if IOResult = 0 then
      Found := True;
    {$I+}
    Overwrite := True;
    if Found then
    begin
      {$I-}
      Close(SaveFile);
      {$I+}
      UUI.PascalText($0E, $5C, ReplacePrefix + GameFileName + ReplaceSuffix);
      UUI.ReadLine(Answer);
      if QuitRequested <> 0 then
        Exit;
      if Answer = NoAnswer then
        Overwrite := False;
    end;

    if Overwrite then
    begin
      {$I-}
    Assign(SaveFile, GameFileName);
    Rewrite(SaveFile, 1);
    if IOResult <> 0 then
    begin
      UUI.HideCursor;
      UUI.CenteredText(WriteError, $A0, $5A);
    end
    else
    begin
      BlockWrite(SaveFile, UGlobals.StateBuffer, $90);
      Close(SaveFile);
      SavedFlag := 1;
      UUI.HideCursor;
      UUI.CenteredText(GameSaved, $A0, $5A);
    end;
    {$I+}
      UUI.WaitSpace;
      if SavedFlag <> 0 then
        NamePromptActive := 0;
    end;
  end;
end;

end.
