unit UTypes;
interface
type
  TScoreRecord = record
    Name: string[15];
    Score: Word;
  end;
  TScoreTable = array[0..9] of TScoreRecord;
  TTombstone = record
    F0, F1, F2: Byte;
    Name: string[10];
    Epitaph: string[40];
  end;
implementation
end.
