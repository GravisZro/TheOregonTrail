unit USAVE;

{ Reconstructed from image module 0x0CDB0 (function at 0x00DF).
  Save-game flow: confirm saving, find a free slot (or erase another
  game), copy the current game record, and write GAMES.REC. }

interface

procedure SaveGame;

implementation

uses Crt, Graph, UUI;

type
  TSaveRecord = array[0..142] of Byte;   { 0x8F bytes }
  TSaveArray = array[0..39] of TSaveRecord;

const
  LeavingTitle = 'Leaving the Oregon Trail';
  SaveQuestion = 'Do you want to save your game? ';
  NoAnswer = 'N';
  NoSpaceWarning = 'There is not enough space on the\disk to save your game, ' +
    'unless\another game is erased first.\\Do you want to ' +
    'erase another\game? ';
  ErasePrefix = 'Erase ';
  GameSaved = 'Your game has been saved.';

var
  QuitRequested: Byte;      { DS:0x1520 }
  Answer: string;           { DS:0x141A }
  ScreenMargin: Word;       { DS:0x06A0 }
  HeaderTop: Word;          { DS:0x069E }
  CurrentGameRecord: TSaveRecord; { DS:0x1588 }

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
  UUI.CenteredText(LeavingTitle, $A0, 0);
  UUI.InitScreen($14, HeaderTop);
  UUI.PascalText($0E, $60, SaveQuestion);
  GotoXY($22, $0D);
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
    if Records[Index][0] = 0 then
      Slot := Index;
    Index := Index + 1;
  end;

  if Slot = -1 then
  begin
    UUI.HideCursor;
    UUI.PascalText(ScreenMargin - 4, $43, NoSpaceWarning);
    GotoXY($0B, $0F);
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
        Move(Records[Index + 1], Records[Index], $8F);
    Slot := 39;
  end;

  Move(CurrentGameRecord, Records[Slot], $8F);
  UUI.WriteGameRecords(Records);
  if QuitRequested <> 0 then
    Exit;

  ClearDevice;
  UUI.InitScreen($14, HeaderTop);
  UUI.CenteredText(GameSaved, $A0, $5A);
  UUI.WaitSpace;
end;

end.
