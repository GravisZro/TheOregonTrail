{$S-}
unit UMEM;

{ Reconstructed from image module 0x1ce10 (0x1ce10..0x1ceAF). }
{ Low-level DOS interrupt vector and file lookup helpers. }

interface

procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
function ResolveFilePath(FileName: string; SearchPath: string): string;

implementation

{ 0x1ce10:0x0000 -- read interrupt vector ES:BX via INT 21h/AH=35h. }
procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
begin
  inline($8A/$46/$0A/$B4/$35/$CD/$21/$8C/$C0/$C4/$7E/$06/$FC/$93/$AB/$93/$AB);
end;

{ 0x1ce10:0x0018 -- set interrupt vector DS:DX via INT 21h/AH=25h. }
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
begin
  inline($1E/$C5/$56/$06/$8A/$46/$0A/$B4/$25/$CD/$21/$1F);
end;

{ 0x1ce10:0x002B -- search SearchPath for FileName; returns the found
  path, or an empty string if not found. }
function ResolveFilePath(FileName: string; SearchPath: string): string;
begin
  inline($1E/$FC/$C5/$76/$06/$AC/$8A/$D8/$32/$FF/$03/$DE/$C4/$7E/$0E/$47/$56/$1E);
  inline($C5/$76/$0A/$AC/$8A/$C8/$32/$ED/$F3/$A4/$32/$C0/$AA/$4F/$B8/$00/$43/$C5);
  inline($56/$0E/$42/$CD/$21/$1F/$5E/$72/$06/$F7/$C1/$18/$00/$74/$25/$C4/$7E/$0E);
  inline($47/$3B/$F3/$74/$1D/$32/$C0/$8A/$E0/$AC/$3C/$3B/$74/$05/$AA/$3B/$F3/$75);
  inline($F4/$80/$FC/$3A/$74/$C2/$80/$FC/$5C/$74/$BD/$B0/$5C/$AA/$EB/$B8/$8B/$C7);
  inline($C4/$7E/$0E/$2B/$C7/$48/$AA/$1F);
end;

end.
