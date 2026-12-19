{$S-}
{$F+}
unit UMEM;

{ Turbo Pascal 5.0 interface wrapper for the low-level UMEM helper object at
  image base 0x1ce10.  The implementation is assembled from umem/UMEM.ASM. }

interface

procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer);
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer);
function ResolveFilePath(FileName: string; SearchPath: string): string;
procedure GetVerifyFlag(var Flag: Byte);
procedure SetVerifyFlag(Flag: Byte);

implementation

{$L UMEM.OBJ}

procedure GetInterruptVector(IntNo: Byte; var Vector: Pointer); external;
procedure SetInterruptVector(IntNo: Byte; Vector: Pointer); external;
function ResolveFilePath(FileName: string; SearchPath: string): string; external;
procedure GetVerifyFlag(var Flag: Byte); external;
procedure SetVerifyFlag(Flag: Byte); external;

end.
