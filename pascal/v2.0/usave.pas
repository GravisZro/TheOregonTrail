{$I ver.inc}
unit USAVE;

{ Reconstructed from image module 0x0CDB0 (function at 0x00DF).
  Save-game flow: confirm saving, find a free slot (or erase another
  game), copy the current game record, and write GAMES.REC. }

interface
procedure SaveGame;

implementation

uses UPCX, Crt, Graph, UUI, UInit;

const
  LeavingTitle = 'Leaving the Oregon Trail';
  SaveQuestion = 'Do you want to save your game? ';
  NoAnswer = 'N';
  NoSpaceWarning = 'There is not enough space on the\disk to save your game, ' +
    'unless\another game is erased first.\\Do you want to ' +
    'erase another\game? ';
  ErasePrefix = 'Erase ';
  GameSaved = 'Your game has been saved.';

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

var
  QuitRequested: Byte absolute UInit.QuitRequested;
  Answer: string absolute UInit.Answer;
  LocGlobalsVar: TLocGlobals absolute UPCX.PcxLocGlobals;
  CurrentSaveRecord: TSaveRecord absolute UInit.Occupation;

{ 0x0CDB0:0x00DF }
procedure SaveGame;
var
  Index: Integer;            { bp-2 }
  Slot: Integer;            { bp-4 }
  Unused: array[0..167] of Byte; { reserved original locals }
  Records: TSaveArray;      { array data at bp-0x1704 }
begin
  QuitRequested := 0;
  ClearDevice;
  UUI.CenteredText(LeavingTitle, UUI.ScreenCenterX, 0);
  UUI.InitScreen(20, LocGlobalsVar.HeaderTop);
  UUI.PascalText(14, 96, SaveQuestion);
  GotoXY(34, 13);
  UUI.ReadLine(Answer);
  if QuitRequested <> 0 then
    Exit;
  if Answer = NoAnswer then
    Exit;

  UUI.ReadGameRecords(Records);
  UUI.HideCursor;

  Slot := -1;
  Index := 0;
  while (Slot = -1) and (Index < 40) do
  begin
    if Records[Index].Valid = 0 then
      Slot := Index;
    Index := Index + 1;
  end;

  if Slot = -1 then
  begin
    UUI.HideCursor;
    UUI.PascalText(LocGlobalsVar.ScreenMargin - 4, 67, NoSpaceWarning);
    GotoXY(11, 15);
    UUI.ReadLine(Answer);
    if QuitRequested <> 0 then
      Exit;
    if Answer = NoAnswer then
      Exit;
    UUI.SelectSavedGame(ErasePrefix, Slot);
    if QuitRequested <> 0 then
      Exit;
    UUI.ReadGameRecords(Records);
    if Slot < 39 then
      for Index := Slot to 38 do
        Records[Index] := Records[Index + 1];
    Slot := 39;
  end;

  Records[Slot] := CurrentSaveRecord;
  UUI.WriteGameRecords(Records);
  if QuitRequested <> 0 then
    Exit;

  ClearDevice;
  UUI.InitScreen(20, LocGlobalsVar.HeaderTop);
  UUI.CenteredText(GameSaved, UUI.ScreenCenterX, 90);
  UUI.WaitSpace;
end;

end.
