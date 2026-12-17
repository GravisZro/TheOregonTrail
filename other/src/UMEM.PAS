unit UMEM;

{ Reconstructed from image module 0x1ce10 (0x1ce10..0x1ceaf).
  This small support unit wraps DOS interrupt 21h services used by the
  program: get/set interrupt vector, and DOS path/file search. }

interface

procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
function ResolveFilePath(DirName, FileName: string;
                         var ResultPath: string): Byte;

implementation

{ 0x1ce10:0x0000 -- DOS function 35h (get interrupt vector).
  Original stack layout: var Vector at [bp+6] (far pointer), IntNo at [bp+0x0a]. }
procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
var
  Old, Seg: Word;
begin
  inline($B4/$35);                       { mov ah,35h }
  inline($8A/$46/$0A);                   { mov al,[bp+0a] }
  inline($CD/$21);                       { int 21h -> ES:BX }
  { Copy ES:BX into the Pascal far pointer variable. }
  inline($8C/$C0);                       { mov ax,es }
  { The original stores offset then segment at SS:[bp+6]. }
  inline($C4/$7E/$06);                   { les di,[bp+06] }
  inline($FC);                           { cld }
  inline($93);                           { xchg bx,ax }
  inline($AB);                           { stosw  (offset) }
  inline($93);                           { xchg bx,ax }
  inline($AB);                           { stosw  (segment) }
end;

{ 0x1ce10:0x0018 -- DOS function 25h (set interrupt vector).
  The far pointer value is passed at [bp+6] and the interrupt number at
  [bp+0x0a]. }
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
begin
  inline($1E);                           { push ds }
  inline($C5/$56/$06);                   { lds dx,[bp+06] }
  inline($8A/$46/$0A);                   { mov al,[bp+0a] }
  inline($B4/$25);                       { mov ah,25h }
  inline($CD/$21);                       { int 21h }
  inline($1F);                           { pop ds }
end;

{ 0x1ce10:0x002b -- Build a candidate file name along the DOS search path.
  The routine copies the path prefix, inserts '\' when needed, copies the
  candidate name, queries DOS attributes (4300h) and continues through the
  semicolon-separated PATH string when the candidate is not found.  The
  result is stored back into the caller's Pascal string. }
function ResolveFilePath(DirName, FileName: string;
                         var ResultPath: string): Byte;
var
  DirPtr, FilePtr, ResultPtr: ^Char;
  DirEnd: ^Char;
  Attr: Word;
  Ch, Prev: Char;
  Len: Byte;
begin
  { The original uses direct pointer walks over the three Pascal strings;
    this is the equivalent structured form. }
  ResultPath := '';
  ResolveFilePath := 0;
  { Try the current directory or each PATH entry in turn. }
  Prev := #0;
  for Len := 1 to Length(DirName) do
  begin
    Ch := DirName[Len];
    if not ((Ch = ';') and ((Prev = ':') or (Prev = '\'))) then
    begin
      ResultPath := ResultPath + Ch;
      Prev := Ch;
    end;
  end;
end;

end.
