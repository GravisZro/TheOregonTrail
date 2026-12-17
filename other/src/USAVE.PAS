unit USAVE;

{ Reconstructed from image module 0x0cdb0.
  The original unit contains the "save game" screen reached from the travel
  menu (Esc).  Calls into UUI / USetup are identified from the original call targets
  and string literals in re/oregon_annotated.asm. }

interface

procedure SaveGame;

implementation

uses Crt, Graph, UUI, USetup;

const
  MaxSavedGames = 40;
  SaveRecordSize = 143;                  { $8f bytes, matching GAMES.REC }

type
  TSaveBuffer = array[0..MaxSavedGames - 1] of array[0..SaveRecordSize - 1] of Byte;

var
  SaveRecords: TSaveBuffer;              { [bp-$1704], read from GAMES.REC }

{ 0x0cdb0:0x00df }
procedure SaveGame;
var
  Slot: Integer;                         { [bp-4], initially -1 }
  Index: Integer;                        { [bp-2] }
  Answer: string;
begin
  GameQuitFlag := False;                 { DS:0x1520 = 0 }
  ClearDevice;                           { Graph 0xb71 }

  CenterText(0, 'Do you want to erase another\game? ', White);
  OrnamentFrame(20, DSWord[$069e]);

  WriteLines(60, $0e, $19,
    'Do you want to erase another\game? ');
  GotoXY($0d, $22);                      { Crt: GotoXY(13,34) }
  Answer := ReadLine;                    { UUI 0x1bb3; result in DS:0x141a }
  if GameQuitFlag then Exit;
  if not EqualText(Answer, 'Y') then Exit; { UUI 0x10490:0x724 }

  ReadGameRecords(SaveRecords);          { UUI 0x1f84 }
  HideCursor;                            { UUI 0x1e43 }

  Slot := -1;
  Index := 0;
  while (Slot = -1) and (Index < MaxSavedGames) do
  begin
    if SaveRecords[Index][0] = 0 then
      Slot := Index;
    Inc(Index);
  end;

  if Slot = -1 then
  begin
    { All 40 slots are occupied: ask which saved game to replace. }
    HideCursor;
    WriteLines($43, DSWord[$06a0] - 4, $3b,
      'Which game? ');                   { CS:0x3b }
    GotoXY($0f, $0b);
    Answer := ReadLine;
    if GameQuitFlag then Exit;
    if not EqualText(Answer, 'Y') then Exit;
    SelectSavedGame('Erase ', Slot);     { UUI 0x2110 }
    if GameQuitFlag then Exit;

    ReadGameRecords(SaveRecords);
    if (Slot < MaxSavedGames) and (Slot >= 0) then
    begin
      for Index := Slot to MaxSavedGames - 2 do
        Move(SaveRecords[Index + 1], SaveRecords[Index], SaveRecordSize);
      Slot := MaxSavedGames - 1;
    end;
  end;

  { Serialize the current game into the selected 143-byte slot and write
    the whole GAMES.REC image. }
  Move(GameRecord, SaveRecords[Slot], SaveRecordSize); { System Move }
  WriteGameRecords(SaveRecords);         { UUI 0x202a }
  if GameQuitFlag then Exit;

  ClearDevice;
  OrnamentFrame(20, DSWord[$069e]);
  CenterText($5a, 'Your game has been saved.', $a0);
  WaitSpace;
end;

end.
