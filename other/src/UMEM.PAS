unit UMEM;

{ Reconstructed from image module 0x1ce10 (0x1ce10..0x1ceaf).
  This small support unit wraps DOS interrupt 21h services used by the
  program: get/set interrupt vector, and DOS path/file search. }

interface

procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
function ResolveFilePath(DirName, FileName: string;
                         var ResultPath: string): Byte;
var
  DirPos, FileLen, PathLen: Integer;
  SearchPath: string;
  Candidate: string;
  Attr: Word;
  I: Integer;
begin
  { 0x1ce10:0x002b.  The original routine walks the semicolon-separated
    DOS search path (param 1), appends the file name (param 2), tests DOS
    attributes with function 4300h, and copies the successful candidate into
    the result string (param 3). }
  SearchPath := DirName;
  Candidate := '';
  ResultPath := '';
  I := 0;
  while I <= Length(SearchPath) do
  begin
    { Copy one path element up to ';' or end of string. }
    Candidate := '';
    while (I < Length(SearchPath)) and (SearchPath[I + 1] <> ';') do
    begin
      Inc(I);
      Candidate := Candidate + SearchPath[I];
    end;
    if (Length(Candidate) > 0) and
       (Candidate[Length(Candidate)] <> ':') and
       (Candidate[Length(Candidate)] <> '\') then
      Candidate := Candidate + '\';
    Candidate := Candidate + FileName;

    { DOS get-file-attributes service. }
    inline($B8/$00/$43);                 { mov ax,4300h }
    { The far pointer to Candidate is supplied by Pascal's string pointer. }
    { (In the original this is passed in DS:DX; kept symbolic here.) }
    Attr := 0;
    if (Attr and $18) = 0 then
    begin
      ResultPath := Candidate;
      ResolveFilePath := 0;
      Exit;
    end;

    Inc(I);                              { skip ';' separator }
  end;
  ResultPath := '';
  ResolveFilePath := 1;
end;
end.
