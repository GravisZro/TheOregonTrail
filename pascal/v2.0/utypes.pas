unit UTypes;
interface
type
  TScoreRecord = record
    Name: string[15];
    Score: Word;
  end;
  TScoreTable = array[0..9] of TScoreRecord;
  {$I ttomb.inc}
implementation
end.
