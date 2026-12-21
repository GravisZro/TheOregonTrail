{$S-}
{$F+}
unit UMEM;

{ Turbo Pascal 5.0 interface wrapper for the v2.1 UMEM helper object at
  image base 0x1DB80.  UMEM also supplies the DOS find/free-space helpers
  that the v2.1 game uses instead of the Turbo Pascal Dos unit. }

interface


type
  TSearchRec = record
    Fill: array[1..21] of Byte;
    Attr: Byte;
    Time: LongInt;
    Size: LongInt;
    Name: string[12];
  end;

var
  DosError: Integer;
  BssPad: array[0..$89] of Byte;

function DiskFree(Drive: Byte): LongInt;
procedure GetVerifyFlag(var Flag: Byte);
procedure SetVerifyFlag(Flag: Byte);
procedure FindFirst(Path: string; Attr: Word; var Rec: TSearchRec);
procedure FindNext(var Rec: TSearchRec);
procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
function ResolveFilePath(FileName: string; SearchPath: string): string;

implementation

{$L UMEM.OBJ}

function DiskFree(Drive: Byte): LongInt; external;
procedure GetVerifyFlag(var Flag: Byte); external;
procedure SetVerifyFlag(Flag: Byte); external;
procedure FindFirst(Path: string; Attr: Word; var Rec: TSearchRec); external;
procedure FindNext(var Rec: TSearchRec); external;
procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer); external;
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer); external;
function ResolveFilePath(FileName: string; SearchPath: string): string; external;

end.
