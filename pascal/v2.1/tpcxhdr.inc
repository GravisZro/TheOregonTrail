  TPCXHeader = record
    Reserved: array[0..3] of Byte;
    XMin, YMin, XMax, YMax: Word;
    Rest: array[0..115] of Byte;
  end;
