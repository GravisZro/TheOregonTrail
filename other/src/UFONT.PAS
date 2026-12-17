unit UFONT;

{ Reconstruction of original module 0x150C0..0x182DF: Genus font / GFT
  loader and rasteriser glue.

  The original module is a mixed-language library: the exported entries use
  Pascal calling conventions (arguments pushed left-to-right, callee pops),
  while the internal mode rasterisers and part of the init code were written
  in assembly/C and share the caller's BP frame.  This TP 5.0 version keeps
  every original procedure/function and its order (including the hidden
  functions that were only reachable through the font-mode callback table),
  with the same control flow, tables, literals, error codes and I/O logic. }

interface

function Initialize(Handle: Word): Integer;              { 0x150C0:000B }
function GetCurrentMode: Integer;                        { 0x150C0:0043 }
function SetDisplayMode(Mode: Word): Integer;            { 0x150C0:0072 }
function GetVersionString(var Buffer): Integer;          { 0x150C0:0162 }
function SetPage(Page: Word): Integer;                   { 0x150C0:01E8 }
function SelectFont(Handle: Word): Integer;              { 0x150C0:09AB }
function GetActiveFont: Integer;                         { 0x150C0:09F7 }
function LoadFont(FileName: string; Mode: Word): Integer; { 0x150C0:1155 }
function CreateBuiltinFont(FontType, Mode: Word): Integer; { 0x150C0:1226 }
function UnloadFont(Handle: Word): Integer;              { 0x150C0:13BE }
function SetFontColors(FG, BG: Word): Integer;           { 0x150C0:1427 }
function SetFontStyle(A, B: Word): Integer;              { 0x150C0:1471 }
function SetFontField0C(Value: Word): Integer;           { 0x150C0:14BB }
function SetFontFlags(Value: Word): Integer;             { 0x150C0:14FE }
function SetFontField14(Value: Word): Integer;           { 0x150C0:1541 }
function SetFontSpacing(Value: Word): Integer;           { 0x150C0:1584 }
function SetFontYAdjust(Value: Word): Integer;           { 0x150C0:15C7 }
function SetFontRenderMode(Value: Word): Integer;        { 0x150C0:160A }
function DrawGlyph(Ch, X, Y: Word): Integer;             { 0x150C0:164D }
procedure InstallDrivers;                                { 0x150C0:174A }
function SetFontScale(XScale, YScale: Word): Integer;    { 0x150C0:2FDB }
function DrawString(S: string; X, Y: Word): Integer; { 0x150C0:301F }

implementation

uses Dos;

const
  { Literal returned by 0x150C0:0162 (originally DS:0x0EBA, C string). }
  VersionChars: array[0..4] of Char = ('1', '.', '0', '1', #0);

  EmsId: array[0..7] of Char =
    ('E', 'M', 'M', 'X', 'X', 'X', 'X', '0');

  { Originally written into DS:0x1CB4 by the unit initialisation. }
  ColorExpandTable: array[0..3] of Byte = ($00, $55, $AA, $FF);

  { CRTC tables originally at DS:0x24F4 and DS:0x2500. }
  CrtcTableMode2: array[0..11] of Byte = (
    $35, $2D, $2E, $07, $5B, $02, $57, $57, $02, $03, $00, $00
  );
  CrtcTableOther: array[0..11] of Byte = (
    $61, $50, $52, $0F, $19, $06, $19, $19, $02, $0D, $0B, $0C
  );

  { Error codes used throughout the original module. }
  ErrInvalidMode      = -6;      { $FFFA }
  ErrInvalidPage      = -8;      { $FFF8 }
  ErrInvalidArg       = -7;      { $FFF9 }
  ErrNoEmsDriver      = -21;     { $FFEB }
  ErrEmsStatus        = -22;     { $FFEA }
  ErrEmsNoPages       = -23;     { $FFE9 }
  ErrInvalidMemMode   = -24;     { $FFE8 }
  ErrFreeFailed       = -25;     { $FFE7 }
  ErrOutOfMemory      = -26;     { $FFE6 }
  ErrFontRange        = -999;    { $FC19 }
  ErrBadFontObject    = -2001;   { $F82F }
  ErrNoFontSlot       = -2002;   { $F82E }
  ErrBadChar          = -2003;   { $F82D }
  ErrFileRead         = -2000;   { $F830 }
  ErrReadRow          = -3;      { $FFFD }

type
  { Font object slot, 0x18 bytes (DS:0x1CBC, 51 entries). }
  PSlotRec = ^TSlotRec;
  TSlotRec = record
    Slot: Word;          { +0x00 }
    MemOfs: Word;        { +0x02 }
    MemSeg: Word;        { +0x04 }
    Attr06: Word;        { +0x06 }
    ColorFG: Word;       { +0x08 }
    ColorBG: Word;       { +0x0A }
    Field0C: Word;       { +0x0C }
    Flags: Word;         { +0x0E }
    Style: Word;         { +0x10 }
    YAdjust: Word;       { +0x12 }
    Field14: Word;       { +0x14 }
    Spacing: Word;       { +0x16 }
  end;

  { Display mode record, 0x28 bytes (DS:0x2184, 22 entries). }
  PDriverRec = ^TDriverRec;
  TDriverRec = record
    IndexByte: Byte;     { +0x00 }
    Reserved: array[0..20] of Byte; { +0x01..+0x15 }
    VideoMode: Byte;     { +0x16 }
    Field17: Byte;       { +0x17 }
    Width: Word;         { +0x18 }
    Height: Word;        { +0x1A }
    BitsPerPixel: Byte;  { +0x1C }
    Pages: Byte;         { +0x1D }
    VideoSeg: Word;      { +0x1E }
    PageSize: Word;      { +0x20 }
    ModeKind: Word;      { +0x22 }
    CallbackOfs: Word;   { +0x24 }
    CallbackSeg: Word;   { +0x26 }
  end;

  { Memory block handle stored by 0x0D98 and consumed by 0x0EA4/0x0E55. }
  TMemHandle = record
    Ofs: Word;
    Seg: Word;
  end;

  PByte = ^Byte;
  PWord = ^Word;
  PChar = ^Char;
  PWChar = ^Word;

  TGlyphContext = record
    X, Y, Ch: Word;
    WidthBits: Word;
    BitmapOfs: Word;
    BitmapSeg: Word;
    BaseSeg, BaseOfs: Word;
    RowStride: Word;
    Rows: Word;
    FG, BG: Word;
    Flags: Word;
    Style: Word;
    HeightOffset: Word;
    Slot: Word;
    Page: Word;
    SlotRec: PSlotRec;
    Drv: PDriverRec;
    LastBank: Integer;
  end;

var
  { Original shared data-segment variables (addresses shown for reference). }
  CurrentMode: Word;             { DS:0x189E, init -1 }
  DisplayActive: Word;           { DS:0x18A0, init -1 }
  CurrentPage: Word;             { DS:0x18A2, init 0 }
  EmsSignature: array[0..7] of Char; { DS:0x18A4 }
  FontBuffer: array[0..$3FF] of Byte; { DS:0x18AE, 0x400 bytes }
  ScaleX: Word;                  { DS:0x1CAE, init 1 }
  ScaleY: Word;                  { DS:0x1CB0, init 1 }
  AspectActive: Word;            { DS:0x1CB2, init 0 }
  ColorTable: array[0..3] of Byte; { DS:0x1CB4 }
  ActiveFontHandle: Word;        { DS:0x1CB8, init -1 }
  DriversInstalled: Byte;        { DS:0x1CBA, init 0 }
  FontSlots: array[0..50] of TSlotRec; { DS:0x1CBC }
  ModeTable: array[0..21] of TDriverRec; { DS:0x2184 }

  { Shared interrupt register block for Dos.Intr. }
  Regs: Registers;

{ Forward declarations for the mode-specific rasterisers and helpers.
  They are defined after InstallDrivers, preserving the original order. }
procedure RenderCallback0(var Ctx: TGlyphContext); forward;
procedure RenderCallback1(var Ctx: TGlyphContext); forward;
procedure RenderCallback2(var Ctx: TGlyphContext); forward;
procedure RenderCallback3(var Ctx: TGlyphContext); forward;
procedure RenderCallback4(var Ctx: TGlyphContext); forward;
procedure RenderCallback5(var Ctx: TGlyphContext); forward;
procedure RenderCallback6(var Ctx: TGlyphContext); forward;
procedure RenderCallback7(var Ctx: TGlyphContext); forward;
procedure RenderGeneric(var Ctx: TGlyphContext; Kind: Integer); forward;
function  GetPixelKind(Kind: Integer; var Ctx: TGlyphContext;
                       X, Y: Word): Word; forward;
procedure PutPixelKind(Kind: Integer; var Ctx: TGlyphContext;
                       X, Y: Word; Color: Word); forward;
procedure SwitchTsengBank(Bank: Byte); forward;
procedure InitLibrary; forward;
function ResolveDriverRecord(Index: Word; var Rec: PDriverRec): Integer; forward;
procedure SetMdaCrtcMode(Mode: Byte); forward;
function LockBlock(H: TMemHandle; var OutSeg, OutOfs: Word): Integer; forward;

{ ------------------------------------------------------------------------- }
{ 0x150C0:000B -- Initialise: select the active video/font driver record.   }
{ ------------------------------------------------------------------------- }
function Initialize(Handle: Word): Integer;
begin
  if Handle > $0015 then
    Initialize := ErrInvalidMode
  else
  begin
    CurrentMode := Handle;
    Initialize := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0043 -- Return the selected driver record index.                  }
{ ------------------------------------------------------------------------- }
function GetCurrentMode: Integer;
var
  M: Integer;
begin
  M := Integer(CurrentMode);
  if (M < 0) or (M > $15) then
    GetCurrentMode := ErrInvalidMode
  else
    GetCurrentMode := M;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0072 -- Set graphics/text display state (0 = text/disable,        }
{ 1 = graphics/enable).  Uses the private mode record and INT 10h.          }
{ ------------------------------------------------------------------------- }
function SetDisplayMode(Mode: Word): Integer;
var
  Err: Integer;
  Drv: PDriverRec;
begin
  SetDisplayMode := 0;
  Err := ResolveDriverRecord(CurrentMode, Drv);
  if Err <> 0 then
  begin
    SetDisplayMode := Err;
    Exit;
  end;

  if Mode = 1 then
  begin
    DisplayActive := 1;
    if Drv^.IndexByte = 9 then
      SetMdaCrtcMode(2)
    else
    begin
      Regs.ax := $0F00;                 { INT 10h AH=0Fh: get video mode }
      Intr($10, Regs);
      if Lo(Regs.ax) <> Drv^.VideoMode then
      begin
        Regs.ax := Drv^.VideoMode;      { INT 10h AH=00h: set video mode }
        Intr($10, Regs);
      end;
    end;
  end
  else if Mode = 0 then
  begin
    DisplayActive := 0;
    if Drv^.IndexByte = 9 then
      SetMdaCrtcMode($20)
    else
    begin
      Regs.ax := $0003;                 { 80x25 colour text mode }
      Intr($10, Regs);
    end;
  end
  else
    SetDisplayMode := ErrInvalidArg;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:010A -- Resolve driver index to its mode record pointer.           }
{ ------------------------------------------------------------------------- }
function ResolveDriverRecord(Index: Word; var Rec: PDriverRec): Integer;
var
  P: PDriverRec;
begin
  if Index > $0015 then
    ResolveDriverRecord := ErrInvalidMode
  else
  begin
    P := @ModeTable[Index];
    if P^.IndexByte <> Index then
      ResolveDriverRecord := ErrFontRange
    else
    begin
      Rec := P;
      ResolveDriverRecord := 0;
    end;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0162 -- Copy the library version string "1.01" + NUL.             }
{ ------------------------------------------------------------------------- }
function GetVersionString(var Buffer): Integer;
begin
  Move(VersionChars, Buffer, 5);
  GetVersionString := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:019D -- Resolve font object slot (0..50) to its record pointer.   }
{ ------------------------------------------------------------------------- }
function ResolveFontSlot(Slot: Word; var Rec: PSlotRec): Integer;
begin
  if Slot > $0032 then
    ResolveFontSlot := ErrBadFontObject
  else
  begin
    Rec := @FontSlots[Slot];
    ResolveFontSlot := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:01E8 -- Select the current video page.                            }
{ ------------------------------------------------------------------------- }
function SetPage(Page: Word): Integer;
var
  Err: Integer;
  Drv: PDriverRec;
begin
  Err := ResolveDriverRecord(CurrentMode, Drv);
  if Err <> 0 then
  begin
    SetPage := Err;
    Exit;
  end;
  if Page > Drv^.Pages then
    SetPage := ErrInvalidPage
  else
  begin
    CurrentPage := Page;
    SetPage := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0237 -- Unit initialisation / table setup.                        }
{ ------------------------------------------------------------------------- }
procedure InitLibrary;
var
  I: Integer;
  P: PSlotRec;
  D: PDriverRec;
begin
  CurrentMode := $FFFF;
  DisplayActive := $FFFF;
  CurrentPage := 0;
  ActiveFontHandle := $FFFF;
  DriversInstalled := 0;

  { Slot 0 is the template object; slots 1..50 start free. }
  P := @FontSlots[0];
  P^.Slot := 0;
  P^.MemOfs := 0;
  P^.MemSeg := 0;
  P^.Attr06 := $0102;
  P^.ColorFG := $000F;
  P^.ColorBG := 0;
  P^.Field0C := 4;
  P^.Flags := 0;
  P^.Style := 0;
  P^.YAdjust := 0;
  P^.Field14 := 0;
  P^.Spacing := 0;

  for I := 1 to $32 do
    FontSlots[I].Slot := $FFFF;

  ScaleX := 1;
  ScaleY := 1;
  AspectActive := 0;

  ColorTable[0] := ColorExpandTable[0];
  ColorTable[1] := ColorExpandTable[1];
  ColorTable[2] := ColorExpandTable[2];
  ColorTable[3] := ColorExpandTable[3];

  { Mode records 0..21 (everything except CallbackOfs/Seg is initialised
    here; the callback pointers are installed by InstallDrivers). }
  for I := 0 to $15 do
  begin
    D := @ModeTable[I];
    D^.IndexByte := I;
    D^.CallbackOfs := 0;
    D^.CallbackSeg := 0;
  end;

  D := @ModeTable[0];
  D^.VideoMode := $04; D^.Field17 := 2; D^.Width := $0140; D^.Height := $00C8;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $B800;
  D^.PageSize := 0; D^.ModeKind := 1;

  D := @ModeTable[1];
  D^.VideoMode := $06; D^.Field17 := 1; D^.Width := $0280; D^.Height := $00C8;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $B800;
  D^.PageSize := 0; D^.ModeKind := 2;

  D := @ModeTable[2];
  D^.VideoMode := $0D; D^.Field17 := 1; D^.Width := $0140; D^.Height := $00C8;
  D^.BitsPerPixel := 4; D^.Pages := 8; D^.VideoSeg := $A000;
  D^.PageSize := $2000; D^.ModeKind := 3;

  D := @ModeTable[3];
  D^.VideoMode := $0E; D^.Field17 := 1; D^.Width := $0280; D^.Height := $00C8;
  D^.BitsPerPixel := 4; D^.Pages := 4; D^.VideoSeg := $A000;
  D^.PageSize := $4000; D^.ModeKind := 3;

  D := @ModeTable[4];
  D^.VideoMode := $0F; D^.Field17 := 1; D^.Width := $0280; D^.Height := $015E;
  D^.BitsPerPixel := 1; D^.Pages := 2; D^.VideoSeg := $A000;
  D^.PageSize := $8000; D^.ModeKind := 0;

  D := @ModeTable[5];
  D^.VideoMode := $10; D^.Field17 := 1; D^.Width := $0280; D^.Height := $015E;
  D^.BitsPerPixel := 4; D^.Pages := 2; D^.VideoSeg := $A000;
  D^.PageSize := $8000; D^.ModeKind := 3;

  D := @ModeTable[6];
  D^.VideoMode := $11; D^.Field17 := 1; D^.Width := $0280; D^.Height := $01E0;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 0;

  D := @ModeTable[7];
  D^.VideoMode := $12; D^.Field17 := 1; D^.Width := $0280; D^.Height := $01E0;
  D^.BitsPerPixel := 4; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 4;

  D := @ModeTable[8];
  D^.VideoMode := $13; D^.Field17 := 8; D^.Width := $0140; D^.Height := $00C8;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[9];
  D^.VideoMode := $00; D^.Field17 := 1; D^.Width := $02D0; D^.Height := $015C;
  D^.BitsPerPixel := 1; D^.Pages := 2; D^.VideoSeg := $B000;
  D^.PageSize := $8000; D^.ModeKind := 0;

  D := @ModeTable[$0A];
  D^.VideoMode := $29; D^.Field17 := 1; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 4; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 4;

  D := @ModeTable[$0B];
  D^.VideoMode := $2D; D^.Field17 := 8; D^.Width := $0280; D^.Height := $015E;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$0C];
  D^.VideoMode := $2E; D^.Field17 := 8; D^.Width := $0280; D^.Height := $01E0;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$0D];
  D^.VideoMode := $30; D^.Field17 := 8; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$0E];
  D^.VideoMode := $58; D^.Field17 := 1; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 4; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 4;

  D := @ModeTable[$0F];
  D^.VideoMode := $59; D^.Field17 := 1; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 0;

  D := @ModeTable[$10];
  D^.VideoMode := $5E; D^.Field17 := 8; D^.Width := $0280; D^.Height := $0190;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$11];
  D^.VideoMode := $5F; D^.Field17 := 8; D^.Width := $0280; D^.Height := $01E0;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$12];
  D^.VideoMode := $16; D^.Field17 := 1; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 4; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 4;

  D := @ModeTable[$13];
  D^.VideoMode := $1A; D^.Field17 := 8; D^.Width := $0280; D^.Height := $0190;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$14];
  D^.VideoMode := $1B; D^.Field17 := 8; D^.Width := $0280; D^.Height := $01E0;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  D := @ModeTable[$15];
  D^.VideoMode := $1D; D^.Field17 := 8; D^.Width := $0320; D^.Height := $0258;
  D^.BitsPerPixel := 1; D^.Pages := 1; D^.VideoSeg := $A000;
  D^.PageSize := 0; D^.ModeKind := 5;

  { EMS signature buffer at DS:0x18A4. }
  for I := 0 to 7 do
    EmsSignature[I] := EmsId[I];
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0922 -- Program the MDA/Hercules CRTC and clear/fill B000 VRAM.   }
{ ------------------------------------------------------------------------- }
procedure SetMdaCrtcMode(Mode: Byte);
var
  I: Word;
  Cnt: Word;
  FillValue: Word;
begin
  if Mode = 2 then
  begin
    Cnt := $4000;
    FillValue := 0;
  end
  else
  begin
    Cnt := $07D0;
    FillValue := $0720;
  end;

  Port[$03B8] := Mode;
  for I := 0 to 11 do
  begin
    Port[$03B4] := Byte(I);
    if Mode = 2 then
      Port[$03B5] := CrtcTableMode2[I]
    else
      Port[$03B5] := CrtcTableOther[I];
  end;

  for I := 0 to Cnt - 1 do
    PWord(Ptr($B000, I * 2))^ := FillValue;

  Port[$03B8] := Mode + 8;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0976 -- Video output control register (port 3BFh).                }
{ ------------------------------------------------------------------------- }
function SetVideoControl(Value: Word): Integer;
var
  V: Word;
begin
  V := Value;
  if (V <> 3) and (V <> 1) then
    V := 1;
  Port[$03BF] := Lo(V);
  SetVideoControl := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:09AB -- Select/activate an already registered font object.        }
{ ------------------------------------------------------------------------- }
function SelectFont(Handle: Word): Integer;
var
  Err: Integer;
  Rec: PSlotRec;
begin
  Err := ResolveFontSlot(Handle, Rec);
  if Err <> 0 then
  begin
    SelectFont := Err;
    Exit;
  end;
  if Rec^.Slot <> Handle then
    SelectFont := ErrBadFontObject
  else
  begin
    ActiveFontHandle := Handle;
    SelectFont := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:09F7 -- Return currently active font handle.                      }
{ ------------------------------------------------------------------------- }
function GetActiveFont: Integer;
var
  H: Integer;
begin
  H := Integer(ActiveFontHandle);
  if (H < 0) or (H > $32) then
    GetActiveFont := ErrBadFontObject
  else
    GetActiveFont := H;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0A26 -- Copy a font slot record to caller buffer.                 }
{ ------------------------------------------------------------------------- }
function CopyFontRecord(Slot: Word; var Dest): Integer;
var
  Err: Integer;
  Rec: PSlotRec;
begin
  Err := ResolveFontSlot(Slot, Rec);
  if Err <> 0 then
  begin
    CopyFontRecord := Err;
    Exit;
  end;
  Move(Rec^, Dest, SizeOf(TSlotRec));
  CopyFontRecord := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0A6E -- Find first free font object slot (1..50).                 }
{ ------------------------------------------------------------------------- }
function FindFreeFontSlot: Integer;
var
  I: Integer;
begin
  for I := 1 to $32 do
    if FontSlots[I].Slot = $FFFF then
    begin
      FindFreeFontSlot := I;
      Exit;
    end;
  FindFreeFontSlot := ErrNoFontSlot;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0AAD -- Register a decoded font memory block as a font object.    }
{ ------------------------------------------------------------------------- }
function RegisterFont(H: TMemHandle): Integer;
var
  Slot, Err: Integer;
  Rec: PSlotRec;
  Dummy: PSlotRec;
  BaseSeg, BaseOfs: Word;
begin
  Slot := FindFreeFontSlot;
  if Slot <= 0 then
  begin
    RegisterFont := ErrNoFontSlot;
    Exit;
  end;

  Err := ResolveFontSlot(Word(Slot), Rec);
  if Err <> 0 then
  begin
    RegisterFont := Err;
    Exit;
  end;

  Err := ResolveFontSlot(0, Dummy);
  if Err <> 0 then
  begin
    RegisterFont := Err;
    Exit;
  end;

  Move(Dummy^, Rec^, SizeOf(TSlotRec));
  Rec^.Slot := Word(Slot);
  Rec^.MemSeg := H.Seg;
  Rec^.MemOfs := H.Ofs;

  Err := LockBlock(H, BaseSeg, BaseOfs);
  if Err <> 0 then
  begin
    RegisterFont := Err;
    Exit;
  end;

  Rec^.Field14 := PWord(Ptr(BaseSeg, BaseOfs + $32))^;
  Rec^.YAdjust := 0;
  Rec^.Spacing := 0;
  RegisterFont := Slot;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0B3F -- Clone an existing font object slot.                       }
{ ------------------------------------------------------------------------- }
function CloneFontSlot(SourceSlot: Word): Integer;
var
  NewSlot, Err: Integer;
  Dst, Src: PSlotRec;
begin
  NewSlot := FindFreeFontSlot;
  if NewSlot <= 0 then
  begin
    CloneFontSlot := ErrNoFontSlot;
    Exit;
  end;

  Err := ResolveFontSlot(Word(NewSlot), Dst);
  if Err <> 0 then
  begin
    CloneFontSlot := Err;
    Exit;
  end;

  Err := ResolveFontSlot(SourceSlot, Src);
  if Err <> 0 then
  begin
    CloneFontSlot := Err;
    Exit;
  end;

  Move(Src^, Dst^, SizeOf(TSlotRec));
  Dst^.Slot := Word(NewSlot);
  CloneFontSlot := NewSlot;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0BA8 -- Unregister/release a font object slot.                    }
{ ------------------------------------------------------------------------- }
function UnregisterFont(Handle: Word): Integer;
var
  Err: Integer;
  Rec: PSlotRec;
begin
  Err := ResolveFontSlot(Handle, Rec);
  if Err <> 0 then
  begin
    UnregisterFont := Err;
    Exit;
  end;
  Rec^.Slot := $FFFF;
  UnregisterFont := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0BE7 -- Check for an EMS driver (INT 67h vector + "EMMXXXX0").    }
{ ------------------------------------------------------------------------- }
function CheckEmsDriver: Integer;
var
  I: Integer;
  Same: Boolean;
begin
  for I := 0 to 7 do
    EmsSignature[I] := EmsId[I];

  Regs.ax := $3567;                    { DOS get interrupt vector 67h }
  Intr($21, Regs);
  Same := True;
  for I := 0 to 7 do
    if PByte(Ptr(Regs.es, $000A + I))^ <> Ord(EmsId[I]) then
      Same := False;
  if Same then
    CheckEmsDriver := 0
  else
    CheckEmsDriver := ErrNoEmsDriver;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0C44 -- Open a GFT font file, validate/read its header and table, }
{ and return the decoded size in bytes (or negative error code).            }
{ ------------------------------------------------------------------------- }
function CalcFontFileSize(FileName: string): LongInt;
label
  CloseFile;
var
  NameBuf: array[0..$89] of Char;
  Handle: Word;
  Len, I: Integer;
  Cnt: Word;
  Rows, RowBytes, Diff, Bytes: Word;
  Total: LongInt;
  SeekLo, SeekHi: Word;
begin
  Len := Length(FileName);
  if Len > $89 then
    Len := $89;
  for I := 1 to Len do
    NameBuf[I - 1] := FileName[I];
  NameBuf[Len] := #0;

  Regs.ax := $3D00;                    { open read-only }
  Regs.ds := Seg(NameBuf);
  Regs.dx := Ofs(NameBuf);
  Intr($21, Regs);
  Handle := Regs.ax;
  if (Regs.Flags and 1) <> 0 then
  begin
    CalcFontFileSize := -1;
    Exit;
  end;

  { Read 0x54-byte GFT header into the shared scratch buffer (DS:0x18AE). }
  Regs.ax := $3F00;
  Regs.bx := Handle;
  Regs.cx := $0054;
  Regs.ds := Seg(FontBuffer);
  Regs.dx := Ofs(FontBuffer);
  Intr($21, Regs);
  if Regs.ax <> $0054 then
  begin
    CalcFontFileSize := ErrFileRead;
    goto CloseFile;
  end;

  Cnt := PWord(@FontBuffer[$24])^;     { first char (word) }
  Rows := PWord(@FontBuffer[$52])^;    { row passes }
  SeekLo := PWord(@FontBuffer[$48])^;
  SeekHi := PWord(@FontBuffer[$4A])^;

  Regs.ax := $4200;                    { seek to bit-offset table }
  Regs.bx := Handle;
  Regs.cx := SeekHi;
  Regs.dx := SeekLo;
  Intr($21, Regs);

  Regs.ax := $3F00;                    { read 0x202 bytes of table }
  Regs.bx := Handle;
  Regs.cx := $0202;
  Regs.ds := Seg(FontBuffer);
  Regs.dx := Ofs(FontBuffer);
  Intr($21, Regs);

  Cnt := PWord(@FontBuffer[$26])^ - PWord(@FontBuffer[$24])^ + 1;
  RowBytes := 0;
  for I := 0 to Cnt - 1 do
  begin
    Diff := PWord(@FontBuffer[$02 + I * 2])^ -
            PWord(@FontBuffer[I * 2])^;
    Bytes := Diff shr 3;
    if (Diff and 7) <> 0 then
      Inc(Bytes);
    RowBytes := RowBytes + Bytes;
  end;

  Total := LongInt(Rows) * LongInt(RowBytes) + $0456;
  CalcFontFileSize := Total;

CloseFile:
  Regs.ax := $3E00;                    { close file handle }
  Regs.bx := Handle;
  Intr($21, Regs);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0D3D -- Query available memory size (0 = EMS, 1 = conventional).  }
{ ------------------------------------------------------------------------- }
function GetAvailableMemory(Mode: Word): LongInt;
begin
  if Mode = 0 then
  begin
    Regs.ax := $4200;                  { EMS: unallocated page count -> BX }
    Intr($67, Regs);
    if Regs.ah <> 0 then
      GetAvailableMemory := ErrEmsStatus
    else
      GetAvailableMemory := LongInt(Regs.bx) * $4000;
  end
  else if Mode = 1 then
  begin
    Regs.bx := $FFFF;
    Regs.ax := $4800;                  { DOS allocate (probe largest block) }
    Intr($21, Regs);
    GetAvailableMemory := LongInt(Regs.bx) * $0010;
  end
  else
    GetAvailableMemory := ErrInvalidMemMode;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0D98 -- Allocate an EMS (mode 0) or conventional (mode 1) block.  }
{ ------------------------------------------------------------------------- }
function AllocateBlock(Size: LongInt; var H: TMemHandle;
                       Mode: Word): Integer;
var
  Pages, Paras: Word;
begin
  if Mode = 0 then
  begin
    Pages := Word(Size div $4000);
    if (Size mod $4000) <> 0 then
      Inc(Pages);

    Regs.ax := $4200;                  { EMS available pages -> BX }
    Intr($67, Regs);
    if Regs.ah <> 0 then
    begin
      AllocateBlock := ErrEmsStatus;
      Exit;
    end;
    if Pages > Regs.bx then
    begin
      AllocateBlock := ErrEmsNoPages;
      Exit;
    end;

    Regs.bx := Pages;
    Regs.ax := $4300;                  { EMS allocate pages -> DX handle }
    Intr($67, Regs);
    if Regs.ah <> 0 then
      AllocateBlock := ErrEmsStatus
    else
    begin
      H.Ofs := Regs.dx;
      H.Seg := 0;
      AllocateBlock := 0;
    end;
  end
  else if Mode = 1 then
  begin
    if Size >= $100000 then
    begin
      AllocateBlock := ErrOutOfMemory;
      Exit;
    end;
    Paras := Word(Size div 16 + 1);
    Regs.bx := Paras;
    Regs.ax := $4800;                  { DOS allocate paragraphs -> AX seg }
    Intr($21, Regs);
    if (Regs.Flags and 1) <> 0 then
      AllocateBlock := ErrOutOfMemory
    else
    begin
      H.Ofs := 0;
      H.Seg := Regs.ax;
      AllocateBlock := 0;
    end;
  end
  else
    AllocateBlock := ErrInvalidMemMode;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0E55 -- Free an EMS or conventional memory block.                 }
{ ------------------------------------------------------------------------- }
function FreeBlock(H: TMemHandle): Integer;
begin
  if H.Seg = 0 then
  begin
    Regs.dx := H.Ofs;
    Regs.ax := $4500;                  { EMS release handle }
    Intr($67, Regs);
    if Regs.ah <> 0 then
      FreeBlock := ErrEmsStatus
    else
      FreeBlock := 0;
  end
  else
  begin
    Regs.es := H.Seg;
    Regs.ax := $4900;                  { DOS free memory }
    Intr($21, Regs);
    if (Regs.Flags and 1) <> 0 then
      FreeBlock := ErrFreeFailed
    else
      FreeBlock := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0EA4 -- Map/lock a memory block; returns its real segment:offset. }
{ ------------------------------------------------------------------------- }
function LockBlock(H: TMemHandle; var OutSeg, OutOfs: Word): Integer;
var
  Handle, Count, Limit: Word;
  I: Integer;
  Failed: Boolean;
begin
  if H.Seg = 0 then
  begin
    Handle := H.Ofs;
    Regs.dx := Handle;
    Regs.ax := $4C00;                  { EMS: get handle page count -> BX }
    Intr($67, Regs);
    if Regs.ah <> 0 then
    begin
      LockBlock := ErrEmsStatus;
      Exit;
    end;

    Count := Regs.bx;
    Limit := Count;
    if Limit > 4 then
      Limit := 4;

    Failed := False;
    I := 0;
    while (Word(I) < Limit) and (Failed = False) do
    begin
      Regs.dx := Handle;
      Regs.bx := Word(I);
      Regs.ax := $4400 or Word(I);     { map logical page I to physical I }
      Intr($67, Regs);
      if Regs.ah <> 0 then
        Failed := True
      else
        Inc(I);
    end;
    if Failed then
    begin
      LockBlock := ErrEmsStatus;
      Exit;
    end;

    Regs.ax := $4100;                  { EMS get page frame segment -> BX }
    Intr($67, Regs);
    if Regs.ah <> 0 then
    begin
      LockBlock := ErrEmsStatus;
      Exit;
    end;
    OutSeg := Regs.bx;
    OutOfs := 0;
    LockBlock := 0;
  end
  else
  begin
    OutSeg := H.Seg;
    OutOfs := H.Ofs;
    LockBlock := 0;
  end;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:0F32 -- Load/decode a GFT file into an allocated memory block.    }
{ ------------------------------------------------------------------------- }
function LoadFontData(H: TMemHandle;
                      FileName: string): Integer;
label
  CloseFile;
var
  NameBuf: array[0..$95] of Char;
  Len, I, GlyphIndex: Integer;
  Handle: Word;
  BaseSeg, BaseOfs: Word;
  FirstChar, LastChar, RowCount, GlyphCount: Word;
  RowReadSize: Word;
  TableBase: Word;
  BitmapOfs: Word;
  BitOfs, WidthDiff, BitStart: Word;
  ByteCount, ShiftCl, SrcCl: Word;
  MaskCh: Byte;
  SrcIdx: Word;
  Di, Bx: Word;
  W: Word;
  Dx: Word;
  LockErr: Integer;
begin
  Len := Length(FileName);
  if Len > $95 then
    Len := $95;
  for I := 1 to Len do
    NameBuf[I - 1] := FileName[I];
  NameBuf[Len] := #0;

  Regs.ax := $3D00;
  Regs.ds := Seg(NameBuf);
  Regs.dx := Ofs(NameBuf);
  Intr($21, Regs);
  Handle := Regs.ax;
  if (Regs.Flags and 1) <> 0 then
  begin
    LoadFontData := -1;
    Exit;
  end;

  LoadFontData := 0;
  LockErr := LockBlock(H, BaseSeg, BaseOfs);
  if LockErr <> 0 then
  begin
    LoadFontData := LockErr;
    goto CloseFile;
  end;

  { Read the 0x54-byte header directly into the block. }
  Regs.ax := $3F00;
  Regs.bx := Handle;
  Regs.cx := $0054;
  Regs.ds := BaseSeg;
  Regs.dx := BaseOfs;
  Intr($21, Regs);

  RowReadSize := PWord(Ptr(BaseSeg, BaseOfs + $50))^;
  PWord(Ptr(BaseSeg, BaseOfs + $44))^ := $0054;
  PWord(Ptr(BaseSeg, BaseOfs + $46))^ := 0;

  { Seek to and read the 0x202-byte bit-offset table. }
  Regs.ax := $4200;
  Regs.bx := Handle;
  Regs.cx := 0;
  Regs.dx := PWord(Ptr(BaseSeg, BaseOfs + $48))^;
  Intr($21, Regs);

  PWord(Ptr(BaseSeg, BaseOfs + $48))^ := $0254;
  Bx := $0254;
  Regs.ax := $3F00;
  Regs.bx := Handle;
  Regs.cx := $0202;
  Regs.ds := BaseSeg;
  Regs.dx := BaseOfs + Bx;
  Intr($21, Regs);

  { Seek to compressed bitmap stream. }
  Regs.ax := $4200;
  Regs.bx := Handle;
  Regs.cx := 0;
  Regs.dx := PWord(Ptr(BaseSeg, BaseOfs + $4C))^;
  Intr($21, Regs);

  Bx := $0254 + $0202;
  PWord(Ptr(BaseSeg, BaseOfs + $4E))^ := BaseSeg;
  PWord(Ptr(BaseSeg, BaseOfs + $4C))^ := Bx;

  FirstChar := PWord(Ptr(BaseSeg, BaseOfs + $24))^;
  LastChar := PWord(Ptr(BaseSeg, BaseOfs + $26))^;
  GlyphCount := LastChar - FirstChar + 1;

  { Convert bit-offset differences into per-glyph width table at +0x54. }
  Di := BaseOfs + PWord(Ptr(BaseSeg, BaseOfs + $44))^;
  for GlyphIndex := 0 to GlyphCount - 1 do
  begin
    WidthDiff := PWord(Ptr(BaseSeg, BaseOfs + $254 + 2 * GlyphIndex + 2))^ -
                 PWord(Ptr(BaseSeg, BaseOfs + $254 + 2 * GlyphIndex))^;
    PWord(Ptr(BaseSeg, Di))^ := WidthDiff;
    Inc(Di, 2);
  end;

  BitmapOfs := PWord(Ptr(BaseSeg, BaseOfs + $4C))^;
  RowCount := PWord(Ptr(BaseSeg, BaseOfs + $52))^;
  TableBase := PWord(Ptr(BaseSeg, BaseOfs + $48))^;

  while RowCount > 0 do
  begin
    Regs.ax := $3F00;
    Regs.bx := Handle;
    Regs.cx := RowReadSize;
    Regs.ds := Seg(FontBuffer);
    Regs.dx := Ofs(FontBuffer);
    Intr($21, Regs);
    if (Regs.Flags and 1) <> 0 then
    begin
      LoadFontData := ErrReadRow;
      goto CloseFile;
    end;

    Bx := BitmapOfs;
    Di := BaseOfs + TableBase;
    for GlyphIndex := 0 to GlyphCount - 1 do
    begin
      BitOfs := PWord(Ptr(BaseSeg, Di))^;
      BitStart := BitOfs and 7;
      SrcIdx := BitOfs shr 3;
      WidthDiff := PWord(Ptr(BaseSeg, Di + 2))^ - BitOfs;
      if WidthDiff <> 0 then
      begin
        ByteCount := WidthDiff shr 3;
        if (WidthDiff and 7) <> 0 then
          Inc(ByteCount);
        ShiftCl := ((WidthDiff and 7) xor 7);
        Inc(ShiftCl);
        ShiftCl := ShiftCl and 7;
        MaskCh := Byte($FF shl ShiftCl);
        SrcCl := BitStart;

        Dx := ByteCount;
        if Dx <> 0 then
        begin
          while Dx > 1 do
          begin
            W := (Word(FontBuffer[SrcIdx]) shl 8) or FontBuffer[SrcIdx + 1];
            W := Word(W shl SrcCl);
            PByte(Ptr(BaseSeg, Bx))^ := Byte(W shr 8);
            Inc(Bx);
            Inc(SrcIdx);
            Dec(Dx);
          end;
          W := (Word(FontBuffer[SrcIdx]) shl 8) or FontBuffer[SrcIdx + 1];
          W := Word(W shl SrcCl);
          PByte(Ptr(BaseSeg, Bx))^ := Byte((W shr 8) and MaskCh);
          Inc(Bx);
          Inc(SrcIdx);
        end;
      end;
      Inc(Di, 2);
    end;

    Dec(RowCount);
    if RowCount > 0 then
    begin
      BitmapOfs := Bx;
      TableBase := PWord(Ptr(BaseSeg, BaseOfs + $48))^;
    end;
  end;

  { Convert glyph offset table (+0x254) to cumulative byte offsets and
    store the row stride in header field +0x50. }
  PWord(Ptr(BaseSeg, BaseOfs + $50))^ := 0;
  Di := BaseOfs + PWord(Ptr(BaseSeg, BaseOfs + $48))^;
  Dx := 0;
  Bx := PWord(Ptr(BaseSeg, Di))^;
  for GlyphIndex := 0 to GlyphCount - 1 do
  begin
    W := PWord(Ptr(BaseSeg, Di + 2))^ - Bx;
    ByteCount := W shr 3;
    if (W and 7) <> 0 then
      Inc(ByteCount);
    Dx := Dx + ByteCount;
    Bx := PWord(Ptr(BaseSeg, Di + 2))^;
    PWord(Ptr(BaseSeg, Di + 2))^ := Dx;
    Inc(Di, 2);
  end;
  PWord(Ptr(BaseSeg, BaseOfs + $50))^ := Dx;
  LoadFontData := 0;

CloseFile:
  Regs.ax := $3E00;
  Regs.bx := Handle;
  Intr($21, Regs);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1155 -- High-level LoadFont: pick free slot, get size, allocate,  }
{ decode the GFT and register the font object.                              }
{ ------------------------------------------------------------------------- }
function LoadFont(FileName: string; Mode: Word): Integer;
var
  Slot, Err: Integer;
  Avail, Size: LongInt;
  H: TMemHandle;
begin
  Slot := FindFreeFontSlot;
  if Slot <= 0 then
  begin
    LoadFont := ErrNoFontSlot;
    Exit;
  end;

  Avail := GetAvailableMemory(Mode);
  Size := CalcFontFileSize(FileName);
  if Size < 0 then
  begin
    LoadFont := Integer(Size);
    Exit;
  end;

  if Size > Avail then
  begin
    if Mode = 0 then
      LoadFont := ErrEmsNoPages
    else
      LoadFont := ErrOutOfMemory;
    Exit;
  end;

  Err := AllocateBlock(Size, H, Mode);
  if Err <> 0 then
  begin
    LoadFont := Err;
    Exit;
  end;

  Err := LoadFontData(H, FileName);
  if Err <> 0 then
  begin
    LoadFont := Err;
    Exit;
  end;

  Slot := RegisterFont(H);
  LoadFont := Slot;
  if Slot < 0 then
    Err := FreeBlock(H);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1226 -- Create a built-in ROM/BIOS font object (8x8/8x14/8x16).   }
{ ------------------------------------------------------------------------- }
function CreateBuiltinFont(FontType, Mode: Word): Integer;
var
  Slot, Err: Integer;
  H: TMemHandle;
  BaseSeg, BaseOfs: Word;
  WidthVal, OffsetStep: Word;
  I: Integer;
  NewAx: Word;
begin
  Slot := FindFreeFontSlot;
  if Slot <= 0 then
  begin
    CreateBuiltinFont := ErrNoFontSlot;
    Exit;
  end;

  Err := AllocateBlock($0456, H, Mode);
  if Err <> 0 then
  begin
    CreateBuiltinFont := Err;
    Exit;
  end;

  Err := LockBlock(H, BaseSeg, BaseOfs);
  if Err <> 0 then
  begin
    CreateBuiltinFont := Err;
    Exit;
  end;

  PWord(Ptr(BaseSeg, BaseOfs + $46))^ := 0;
  PWord(Ptr(BaseSeg, BaseOfs + $44))^ := $0054;
  PWord(Ptr(BaseSeg, BaseOfs + $4A))^ := 0;
  PWord(Ptr(BaseSeg, BaseOfs + $48))^ := $0254;

  if FontType = 3 then
  begin
    WidthVal := 8;
    OffsetStep := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $24))^ := 0;
    PWord(Ptr(BaseSeg, BaseOfs + $26))^ := $007F;
    PWord(Ptr(BaseSeg, BaseOfs + $2A))^ := 6;
    PWord(Ptr(BaseSeg, BaseOfs + $2E))^ := 2;
    PWord(Ptr(BaseSeg, BaseOfs + $32))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $34))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $50))^ := 1;
    PWord(Ptr(BaseSeg, BaseOfs + $52))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $4E))^ := $F000;
    PWord(Ptr(BaseSeg, BaseOfs + $4C))^ := $FA6E;
  end
  else if FontType = 2 then
  begin
    WidthVal := 8;
    OffsetStep := $0E;
    PWord(Ptr(BaseSeg, BaseOfs + $24))^ := 0;
    PWord(Ptr(BaseSeg, BaseOfs + $26))^ := $00FF;
    PWord(Ptr(BaseSeg, BaseOfs + $2A))^ := $000A;
    PWord(Ptr(BaseSeg, BaseOfs + $2E))^ := 4;
    PWord(Ptr(BaseSeg, BaseOfs + $32))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $34))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $50))^ := 1;
    PWord(Ptr(BaseSeg, BaseOfs + $52))^ := $000E;
    Regs.ax := $1130;
    Regs.bx := $0200;                  { BH=2: 8x14 ROM font pointer }
    Intr($10, Regs);
    PWord(Ptr(BaseSeg, BaseOfs + $4E))^ := Regs.es;
    PWord(Ptr(BaseSeg, BaseOfs + $4C))^ := Regs.bp;
  end
  else if FontType = 6 then
  begin
    WidthVal := 8;
    OffsetStep := $10;
    PWord(Ptr(BaseSeg, BaseOfs + $24))^ := 0;
    PWord(Ptr(BaseSeg, BaseOfs + $26))^ := $00FF;
    PWord(Ptr(BaseSeg, BaseOfs + $2A))^ := $000C;
    PWord(Ptr(BaseSeg, BaseOfs + $2E))^ := 4;
    PWord(Ptr(BaseSeg, BaseOfs + $32))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $34))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $50))^ := 1;
    PWord(Ptr(BaseSeg, BaseOfs + $52))^ := $0010;
    Regs.ax := $1130;
    Regs.bx := $0600;                  { BH=6: 8x16 ROM font pointer }
    Intr($10, Regs);
    PWord(Ptr(BaseSeg, BaseOfs + $4E))^ := Regs.es;
    PWord(Ptr(BaseSeg, BaseOfs + $4C))^ := Regs.bp;
  end
  else
  begin
    { The original falls through to the 8x8 BIOS font branch for any
      other font type. }
    WidthVal := 8;
    OffsetStep := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $24))^ := 0;
    PWord(Ptr(BaseSeg, BaseOfs + $26))^ := $007F;
    PWord(Ptr(BaseSeg, BaseOfs + $2A))^ := 6;
    PWord(Ptr(BaseSeg, BaseOfs + $2E))^ := 2;
    PWord(Ptr(BaseSeg, BaseOfs + $32))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $34))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $50))^ := 1;
    PWord(Ptr(BaseSeg, BaseOfs + $52))^ := 8;
    PWord(Ptr(BaseSeg, BaseOfs + $4E))^ := $F000;
    PWord(Ptr(BaseSeg, BaseOfs + $4C))^ := $FA6E;
  end;

  { Default width table (+0x54): 256 words all WidthVal. }
  for I := 0 to $FF do
    PWord(Ptr(BaseSeg, BaseOfs + $54 + I * 2))^ := WidthVal;

  { Initial glyph byte offset table (+0x254): 0, step, 2*step, ... }
  NewAx := 0;
  for I := 0 to $FF do
  begin
    PWord(Ptr(BaseSeg, BaseOfs + $254 + I * 2))^ := NewAx;
    NewAx := NewAx + OffsetStep;
  end;

  Slot := RegisterFont(H);
  CreateBuiltinFont := Slot;
  if Slot < 0 then
    Err := FreeBlock(H);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:13BE -- Unload a font object: free its block and release slot.    }
{ ------------------------------------------------------------------------- }
function UnloadFont(Handle: Word): Integer;
var
  Err: Integer;
  Rec: PSlotRec;
  H: TMemHandle;
begin
  Err := ResolveFontSlot(Handle, Rec);
  if Err <> 0 then
  begin
    UnloadFont := Err;
    Exit;
  end;
  if Rec^.Slot <> Handle then
  begin
    UnloadFont := ErrBadFontObject;
    Exit;
  end;

  H.Ofs := Rec^.MemOfs;
  H.Seg := Rec^.MemSeg;
  Err := FreeBlock(H);
  if Err <> 0 then
  begin
    UnloadFont := Err;
    Exit;
  end;
  UnloadFont := UnregisterFont(Handle);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1427 -- Set font foreground/background colour indices.            }
{ ------------------------------------------------------------------------- }
function SetFontColors(FG, BG: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then
  begin
    SetFontColors := H;
    Exit;
  end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then
  begin
    SetFontColors := Err;
    Exit;
  end;
  Rec^.ColorFG := FG;
  Rec^.ColorBG := BG;
  SetFontColors := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1471 -- Set packed attribute word (byte-swapped A OR B).          }
{ ------------------------------------------------------------------------- }
function SetFontStyle(A, B: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then
  begin
    SetFontStyle := H;
    Exit;
  end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then
  begin
    SetFontStyle := Err;
    Exit;
  end;
  Rec^.Attr06 := Word((A shl 8) or (A shr 8)) or B;
  SetFontStyle := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:14BB -- Store font object field +0x0C.                            }
{ ------------------------------------------------------------------------- }
function SetFontField0C(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontField0C := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontField0C := Err; Exit; end;
  Rec^.Field0C := Value;
  SetFontField0C := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:14FE -- Store font object flag field +0x0E.                       }
{ ------------------------------------------------------------------------- }
function SetFontFlags(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontFlags := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontFlags := Err; Exit; end;
  Rec^.Flags := Value;
  SetFontFlags := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1541 -- Store font object field +0x14 (fixed advance / width).    }
{ ------------------------------------------------------------------------- }
function SetFontField14(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontField14 := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontField14 := Err; Exit; end;
  Rec^.Field14 := Value;
  SetFontField14 := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1584 -- Store font object inter-character spacing field +0x16.   }
{ ------------------------------------------------------------------------- }
function SetFontSpacing(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontSpacing := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontSpacing := Err; Exit; end;
  Rec^.Spacing := Value;
  SetFontSpacing := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:15C7 -- Store font object vertical adjustment field +0x12.       }
{ ------------------------------------------------------------------------- }
function SetFontYAdjust(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontYAdjust := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontYAdjust := Err; Exit; end;
  Rec^.YAdjust := Value;
  SetFontYAdjust := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:160A -- Store font object render mode/style field +0x10.          }
{ ------------------------------------------------------------------------- }
function SetFontRenderMode(Value: Word): Integer;
var
  H, Err: Integer;
  Rec: PSlotRec;
begin
  H := GetActiveFont;
  if H < 0 then begin SetFontRenderMode := H; Exit; end;
  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then begin SetFontRenderMode := Err; Exit; end;
  Rec^.Style := Value;
  SetFontRenderMode := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:164D -- Draw a single glyph via the selected mode rasteriser.     }
{ ------------------------------------------------------------------------- }
function DrawGlyph(Ch, X, Y: Word): Integer;
var
  Slot, Err: Integer;
  Rec: PSlotRec;
  Drv: PDriverRec;
  H: TMemHandle;
  BaseSeg, BaseOfs: Word;
  FirstChar, LastChar: Word;
  WidthTableOfs, OffsetTableOfs, GlyphOffs: Word;
  GlyphWidth: Word;
  BitmapSeg: Word;
  Ctx: TGlyphContext;
begin
  if DriversInstalled <> 1 then
    InstallDrivers;

  Slot := GetActiveFont;
  if Slot <= 0 then
  begin
    DrawGlyph := Slot;
    Exit;
  end;

  Err := ResolveFontSlot(Word(Slot), Rec);
  if Err <> 0 then
  begin
    DrawGlyph := Err;
    Exit;
  end;

  H.Ofs := Rec^.MemOfs;
  H.Seg := Rec^.MemSeg;
  Err := LockBlock(H, BaseSeg, BaseOfs);
  if Err <> 0 then
  begin
    DrawGlyph := Err;
    Exit;
  end;

  FirstChar := PWord(Ptr(BaseSeg, BaseOfs + $24))^;
  LastChar := PWord(Ptr(BaseSeg, BaseOfs + $26))^;
  if (Ch < FirstChar) or (Ch > LastChar) then
  begin
    DrawGlyph := ErrBadChar;
    Exit;
  end;

  WidthTableOfs := PWord(Ptr(BaseSeg, BaseOfs + $44))^;
  OffsetTableOfs := PWord(Ptr(BaseSeg, BaseOfs + $48))^;
  GlyphOffs := (Ch - FirstChar) * 2;
  GlyphWidth := PWord(Ptr(BaseSeg, BaseOfs + WidthTableOfs + GlyphOffs))^;
  GlyphOffs := PWord(Ptr(BaseSeg, BaseOfs + OffsetTableOfs + GlyphOffs))^;
  GlyphOffs := PWord(Ptr(BaseSeg, BaseOfs + $4C))^ + GlyphOffs;
  if (GlyphWidth = 0) or (GlyphWidth >= $8000) then
  begin
    DrawGlyph := ErrBadChar;
    Exit;
  end;

  Err := GetCurrentMode;
  if Err < 0 then
  begin
    DrawGlyph := Err;
    Exit;
  end;
  Err := ResolveDriverRecord(Word(Err), Drv);
  if Err <> 0 then
  begin
    DrawGlyph := ErrFontRange;
    Exit;
  end;

  BitmapSeg := PWord(Ptr(BaseSeg, BaseOfs + $4E))^;

  { Populate the shared glyph context with the same values the original
    routine left in its stack frame for the rasteriser callbacks. }
  Ctx.X := X;
  Ctx.Y := Y;
  Ctx.Ch := Ch;
  Ctx.WidthBits := GlyphWidth;
  Ctx.BitmapOfs := GlyphOffs;
  Ctx.BitmapSeg := BitmapSeg;
  Ctx.BaseSeg := BaseSeg;
  Ctx.BaseOfs := BaseOfs;
  Ctx.RowStride := PWord(Ptr(BaseSeg, BaseOfs + $50))^;
  Ctx.Rows := PWord(Ptr(BaseSeg, BaseOfs + $52))^;
  Ctx.FG := Rec^.ColorFG;
  Ctx.BG := Rec^.ColorBG;
  Ctx.Flags := Rec^.Flags;
  Ctx.Style := Rec^.Style;
  Ctx.HeightOffset := Word(PWord(Ptr(BaseSeg, BaseOfs + $52))^ -
                           PWord(Ptr(BaseSeg, BaseOfs + $2E))^ +
                           Rec^.YAdjust);
  Ctx.Slot := Word(Slot);
  Ctx.Page := CurrentPage;
  Ctx.SlotRec := Rec;
  Ctx.Drv := Drv;
  Ctx.LastBank := -1;

  case Drv^.CallbackOfs of
    $191E: RenderCallback0(Ctx);
    $1CDE: RenderCallback1(Ctx);
    $1F7C: RenderCallback2(Ctx);
    $224E: RenderCallback3(Ctx);
    $2416: RenderCallback4(Ctx);
    $26FD: RenderCallback5(Ctx);
    $2A29: RenderCallback6(Ctx);
    $2CD7: RenderCallback7(Ctx);
  end;
  DrawGlyph := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:174A -- Install the mode-specific rasteriser callback pointers.   }
{ ------------------------------------------------------------------------- }
procedure InstallDrivers;
begin
  ModeTable[0].CallbackOfs := $191E;  ModeTable[0].CallbackSeg := $251C;
  ModeTable[1].CallbackOfs := $1CDE;  ModeTable[1].CallbackSeg := $251C;
  ModeTable[2].CallbackOfs := $1F7C;  ModeTable[2].CallbackSeg := $251C;
  ModeTable[3].CallbackOfs := $1F7C;  ModeTable[3].CallbackSeg := $251C;
  ModeTable[4].CallbackOfs := $1F7C;  ModeTable[4].CallbackSeg := $251C;
  ModeTable[5].CallbackOfs := $1F7C;  ModeTable[5].CallbackSeg := $251C;
  ModeTable[6].CallbackOfs := $1F7C;  ModeTable[6].CallbackSeg := $251C;
  ModeTable[7].CallbackOfs := $1F7C;  ModeTable[7].CallbackSeg := $251C;
  ModeTable[8].CallbackOfs := $224E;  ModeTable[8].CallbackSeg := $251C;
  ModeTable[9].CallbackOfs := $2416;  ModeTable[9].CallbackSeg := $251C;
  ModeTable[$0A].CallbackOfs := $1F7C; ModeTable[$0A].CallbackSeg := $251C;
  ModeTable[$0B].CallbackOfs := $26FD; ModeTable[$0B].CallbackSeg := $251C;
  ModeTable[$0C].CallbackOfs := $26FD; ModeTable[$0C].CallbackSeg := $251C;
  ModeTable[$0D].CallbackOfs := $26FD; ModeTable[$0D].CallbackSeg := $251C;
  ModeTable[$0E].CallbackOfs := $1F7C; ModeTable[$0E].CallbackSeg := $251C;
  ModeTable[$0F].CallbackOfs := $1F7C; ModeTable[$0F].CallbackSeg := $251C;
  ModeTable[$10].CallbackOfs := $2A29; ModeTable[$10].CallbackSeg := $251C;
  ModeTable[$11].CallbackOfs := $2A29; ModeTable[$11].CallbackSeg := $251C;
  ModeTable[$12].CallbackOfs := $1F7C; ModeTable[$12].CallbackSeg := $251C;
  ModeTable[$13].CallbackOfs := $2CD7; ModeTable[$13].CallbackSeg := $251C;
  ModeTable[$14].CallbackOfs := $2CD7; ModeTable[$14].CallbackSeg := $251C;
  ModeTable[$15].CallbackOfs := $2CD7; ModeTable[$15].CallbackSeg := $251C;
  DriversInstalled := 1;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:191E -- 320x200 4-colour CGA rasteriser (mode record 0).          }
{ ------------------------------------------------------------------------- }
procedure RenderCallback0(var Ctx: TGlyphContext);
begin
  RenderGeneric(Ctx, 0);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1CDE -- 640x200 2-colour CGA rasteriser (mode record 1).          }
{ ------------------------------------------------------------------------- }
procedure RenderCallback1(var Ctx: TGlyphContext);
begin
  RenderGeneric(Ctx, 1);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:1F7C -- EGA/VGA planar rasteriser (records 2..7,10,14,15,18).     }
{ ------------------------------------------------------------------------- }
procedure RenderCallback2(var Ctx: TGlyphContext);
begin
  { Original sets the sequencer map mask and graphics controller mode. }
  PortW[$03C4] := $0F02;
  PortW[$03CE] := Word(Ctx.Style shl 11) or $0003; { GC3 = style << 3 }
  PortW[$03CE] := $0A05;                            { GC5 mode }
  PortW[$03CE] := $0007;                            { GC7 }
  RenderGeneric(Ctx, 2);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:224E -- 320x200 256-colour linear rasteriser (mode record 8).     }
{ ------------------------------------------------------------------------- }
procedure RenderCallback3(var Ctx: TGlyphContext);
begin
  RenderGeneric(Ctx, 3);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:2416 -- Hercules 720x348 mono rasteriser (mode record 9).         }
{ ------------------------------------------------------------------------- }
procedure RenderCallback4(var Ctx: TGlyphContext);
begin
  RenderGeneric(Ctx, 4);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:26FD -- Banked 256-colour rasteriser via port 3CDh (modes 11-13). }
{ ------------------------------------------------------------------------- }
procedure RenderCallback5(var Ctx: TGlyphContext);
begin
  RenderGeneric(Ctx, 5);
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:2A29 -- Banked 256x? rasteriser via GC reg 9 (modes 16/17).       }
{ ------------------------------------------------------------------------- }
procedure RenderCallback6(var Ctx: TGlyphContext);
begin
  PortW[$03CE] := $050F;
  RenderGeneric(Ctx, 6);
  PortW[$03CE] := $0009;
  PortW[$03CE] := $000F;
end;

{ 0x150C0:2C87 -- Helper: switch bank through sequencer regs F9/F6. }
procedure SwitchTsengBank(Bank: Byte);
var
  Bh, Bl, Al: Byte;
begin
  Bh := Bank;
  Bl := Bh and 1;
  PortW[$03C4] := (Word(Bl) shl 8) or $00F9;

  Bl := (Bh and 2);
  Bl := Bl shl 4;
  Al := Port[$03CC];
  Al := (Al and $DF) or Bl;
  Port[$03C2] := Al;

  Port[$03C4] := $00F6;
  Al := Port[$03C5];
  Bl := Byte((Bh shr 2) + 7);
  Bl := (not Bl) and 5;
  Al := (Al and $F0) or Bl;
  Port[$03C5] := Al;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:2CD7 -- Banked 256-colour rasteriser via Tseng sequencer (19-21). }
{ ------------------------------------------------------------------------- }
procedure RenderCallback7(var Ctx: TGlyphContext);
begin
  PortW[$03C4] := $EA06;
  RenderGeneric(Ctx, 8);
  PortW[$03C4] := $AE06;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:2FDB -- Set optional aspect scaling for text coordinates.         }
{ ------------------------------------------------------------------------- }
function SetFontScale(XScale, YScale: Word): Integer;
begin
  ScaleX := XScale;
  ScaleY := YScale;
  AspectActive := 1;
  if (XScale = 1) and (YScale = 1) then
    AspectActive := 0;
  SetFontScale := 0;
end;

{ ------------------------------------------------------------------------- }
{ 0x150C0:301F -- Draw a string using the currently active font.            }
{ ------------------------------------------------------------------------- }
function DrawString(S: string; X, Y: Word): Integer;
var
  Buf: array[0..$FF] of Char;
  Len, I: Integer;
  H, Err: Integer;
  Rec: PSlotRec;
  Drv: PDriverRec;
  MemHandle: TMemHandle;
  BaseSeg, BaseOfs: Word;
  FirstChar, LastChar: Word;
  WidthTableOfs: Word;
  Attr06, Field0C: Word;
  FixedAdvance, Spacing: Word;
  TotalWidth, Adv: Word;
  Ch: Word;
  HeightRows, AscentRows: Word;
  GlyphErr: Integer;
begin
  Len := Length(S);
  if Len > $FF then
    Len := $FF;
  for I := 1 to Len do
    Buf[I - 1] := S[I];
  Buf[Len] := #0;

  { The original scans the copied C string up to 0x80 bytes. }
  Len := 0;
  while (Len < $80) and (Buf[Len] <> #0) do
    Inc(Len);
  if Len = 0 then
  begin
    DrawString := 0;
    Exit;
  end;

  H := GetActiveFont;
  if H < 0 then
  begin
    DrawString := H;
    Exit;
  end;

  Err := ResolveFontSlot(Word(H), Rec);
  if Err <> 0 then
  begin
    DrawString := Err;
    Exit;
  end;

  MemHandle.Ofs := Rec^.MemOfs;
  MemHandle.Seg := Rec^.MemSeg;
  Err := LockBlock(MemHandle, BaseSeg, BaseOfs);
  if Err <> 0 then
  begin
    DrawString := Err;
    Exit;
  end;

  FirstChar := PWord(Ptr(BaseSeg, BaseOfs + $24))^;
  LastChar := PWord(Ptr(BaseSeg, BaseOfs + $26))^;
  HeightRows := PWord(Ptr(BaseSeg, BaseOfs + $52))^;
  AscentRows := PWord(Ptr(BaseSeg, BaseOfs + $2A))^;

  Attr06 := Rec^.Attr06;
  Field0C := Rec^.Field0C;
  if (Rec^.Flags and $10) = 0 then
    FixedAdvance := 0
  else
    FixedAdvance := Rec^.Field14;
  Spacing := Rec^.Spacing;

  if AspectActive <> 0 then
  begin
    X := X * ScaleX;
    Y := Y * ScaleY;
  end;

  { Copy the 0x200-byte glyph width table into the global font buffer. }
  WidthTableOfs := PWord(Ptr(BaseSeg, BaseOfs + $44))^;
  Move(PWChar(Ptr(BaseSeg, BaseOfs + WidthTableOfs))^, FontBuffer[0], $200);

  { First pass: measure total width. }
  TotalWidth := 0;
  for I := 0 to Len - 1 do
  begin
    Ch := Ord(Buf[I]);
    if (Ch >= FirstChar) and (Ch <= LastChar) then
    begin
      if FixedAdvance <> 0 then
        Adv := FixedAdvance
      else
      begin
        Adv := PWord(@FontBuffer[(Ch - FirstChar) * 2])^;
        if I < Len - 1 then
          Adv := Adv + Spacing;
      end;
      TotalWidth := TotalWidth + Adv;
    end;
  end;

  { Apply alignment encoded in Attr06 (high byte = X align, low = Y). }
  if Attr06 <> $0108 then
  begin
    if Hi(Attr06) = 2 then
      X := X - (TotalWidth shr 1)
    else if Hi(Attr06) = 4 then
      X := X - TotalWidth;

    if Lo(Attr06) = 1 then
      Y := Y - HeightRows
    else if Lo(Attr06) = 2 then
      Y := Y - AscentRows
    else if Lo(Attr06) = 4 then
      Y := Y - (HeightRows shr 1);
  end;

  { Second pass: render each glyph and advance the cursor. }
  for I := 0 to Len - 1 do
  begin
    Ch := Ord(Buf[I]);
    if (Ch >= FirstChar) and (Ch <= LastChar) then
    begin
      GlyphErr := DrawGlyph(Ch, X, Y);
      if (Field0C and 8) <> 0 then
        Y := Y + HeightRows
      else
      begin
        if FixedAdvance <> 0 then
          Adv := FixedAdvance
        else
          Adv := PWord(@FontBuffer[(Ch - FirstChar) * 2])^ + Spacing;
        X := X + Adv;
      end;
    end;
  end;
  DrawString := 0;
end;

{ ========================================================================= }
{ Shared pixel / glyph rendering engine used by the mode callbacks.         }
{ It preserves the original per-pixel control flow: glyph rows/columns are  }
{ read from the decoded bitmap and painted with the four original write     }
{ modes (0 set, 1 AND, 2 OR, 3 XOR), transparent bit, underline and bold.   }
{ ========================================================================= }

function GetGlyphBit(Ctx: TGlyphContext; Row, Col: Word): Byte;
var
  RowStart: Word;
  B: Byte;
begin
  RowStart := Ctx.BitmapOfs + Row * Ctx.RowStride + (Col shr 3);
  B := PByte(Ptr(Ctx.BitmapSeg, RowStart))^;
  GetGlyphBit := (B shr (7 - (Col and 7))) and 1;
end;

function GetPixelKind(Kind: Integer; var Ctx: TGlyphContext;
                      X, Y: Word): Word;
var
  Seg, Off, Bit: Word;
  B: Byte;
  Plane: Integer;
  Color: Word;
begin
  Color := 0;
  case Kind of
    0:
      begin
        Off := (Y shr 1) * $50 + (X shr 2);
        if (Y and 1) <> 0 then
          Inc(Off, $2000);
        B := PByte(Ptr($B800, Off))^;
        Color := (B shr (6 - ((X and 3) * 2))) and 3;
      end;
    1:
      begin
        Off := (Y shr 1) * $50 + (X shr 3);
        if (Y and 1) <> 0 then
          Inc(Off, $2000);
        B := PByte(Ptr($B800, Off))^;
        Bit := $80 shr (X and 7);
        if (B and Bit) <> 0 then Color := 1;
      end;
    2:
      begin
        Off := Ctx.Drv^.PageSize * Ctx.Page +
               Y * (Ctx.Drv^.Width shr 3) + (X shr 3);
        Bit := $80 shr (X and 7);
        for Plane := 0 to Ctx.Drv^.BitsPerPixel - 1 do
        begin
          Port[$03CE] := 4;
          Port[$03CF] := Byte(Plane);
          B := PByte(Ptr(Ctx.Drv^.VideoSeg, Off))^;
          if (B and Bit) <> 0 then
            Color := Color or (1 shl Plane);
        end;
      end;
    3:
      begin
        Off := Y * 320 + X;
        Color := PByte(Ptr($A000, Off))^;
      end;
    4:
      begin
        Off := (Ctx.Page * $8000) + (Y div 4) * $5A +
               (Y mod 4) * $2000 + (X shr 3);
        B := PByte(Ptr($B000, Off))^;
        Bit := $80 shr (X and 7);
        if (B and Bit) <> 0 then Color := 1;
      end;
    5:
      begin
        Off := (LongInt(Y) * Ctx.Drv^.Width + X) and $FFFF;
        Color := PByte(Ptr($A000, Off))^;
      end;
    6:
      begin
        Off := ((Y mod 32) * 640 + X) and $FFFF;
        Color := PByte(Ptr($A000, Off))^;
      end;
    8:
      begin
        Off := (LongInt(Y) * Ctx.Drv^.Width + X) and $FFFF;
        Color := PByte(Ptr($A000, Off))^;
      end;
  end;
  GetPixelKind := Color;
end;

procedure PutPixelKind(Kind: Integer; var Ctx: TGlyphContext;
                       X, Y: Word; Color: Word);
var
  Off, Bit, Mask, V, Plane, Bank, RegVal: Word;
  Seg: Word;
  B: Byte;
  Addr: LongInt;
begin
  case Kind of
    0:
      begin
        Seg := $B800;
        Off := (Y shr 1) * $50 + (X shr 2);
        if (Y and 1) <> 0 then
          Inc(Off, $2000);
        Bit := 6 - ((X and 3) * 2);
        Mask := Word(3 shl Bit);
        B := PByte(Ptr(Seg, Off))^;
        B := Byte((B and not Lo(Mask)) or ((Color and 3) shl Bit));
        PByte(Ptr(Seg, Off))^ := B;
      end;
    1:
      begin
        Seg := $B800;
        Off := (Y shr 1) * $50 + (X shr 3);
        if (Y and 1) <> 0 then
          Inc(Off, $2000);
        Bit := $80 shr (X and 7);
        B := PByte(Ptr(Seg, Off))^;
        if (Color and 1) <> 0 then
          B := B or Lo(Bit)
        else
          B := B and not Lo(Bit);
        PByte(Ptr(Seg, Off))^ := B;
      end;
    2:
      begin
        Off := Ctx.Drv^.PageSize * Ctx.Page +
               Y * (Ctx.Drv^.Width shr 3) + (X shr 3);
        Bit := $80 shr (X and 7);
        for Plane := 0 to Ctx.Drv^.BitsPerPixel - 1 do
        begin
          Port[$03CE] := 4;
          Port[$03CF] := Byte(Plane);
          B := PByte(Ptr(Ctx.Drv^.VideoSeg, Off))^;
          if (Color and (1 shl Plane)) <> 0 then
            B := B or Lo(Bit)
          else
            B := B and not Lo(Bit);
          Port[$03C4] := 2;
          Port[$03C5] := Byte(1 shl Plane);
          Port[$03CE] := 0; Port[$03CF] := 0;
          Port[$03CE] := 1; Port[$03CF] := 0;
          Port[$03CE] := 5; Port[$03CF] := 0;
          Port[$03CE] := 8; Port[$03CF] := $FF;
          PByte(Ptr(Ctx.Drv^.VideoSeg, Off))^ := B;
        end;
      end;
    3:
      begin
        Off := Y * 320 + X;
        PByte(Ptr($A000, Off))^ := Byte(Color and $FF);
      end;
    4:
      begin
        Off := (Ctx.Page * $8000) + (Y div 4) * $5A +
               (Y mod 4) * $2000 + (X shr 3);
        Bit := $80 shr (X and 7);
        B := PByte(Ptr($B000, Off))^;
        if (Color and 1) <> 0 then
          B := B or Lo(Bit)
        else
          B := B and not Lo(Bit);
        PByte(Ptr($B000, Off))^ := B;
      end;
    5:
      begin
        Addr := LongInt(Y) * Ctx.Drv^.Width + X;
        Off := Word(Addr and $FFFF);
        Bank := Word((Addr shr 16) and $FF);
        if Ctx.LastBank <> Integer(Bank) then
        begin
          Ctx.LastBank := Integer(Bank);
          Port[$03CD] := Byte(((Bank * 9) or $0040) and $FF);
        end;
        PByte(Ptr($A000, Off))^ := Byte(Color and $FF);
      end;
    6:
      begin
        Bank := Y div 32;
        RegVal := Word((Bank * 5) and $FF);
        if Ctx.LastBank <> Integer(Bank) then
        begin
          Ctx.LastBank := Integer(Bank);
          PortW[$03CE] := (RegVal shl 8) or $0009;
        end;
        Off := ((Y mod 32) * 640 + X) and $FFFF;
        PByte(Ptr($A000, Off))^ := Byte(Color and $FF);
      end;
    8:
      begin
        Addr := LongInt(Y) * Ctx.Drv^.Width + X;
        Off := Word(Addr and $FFFF);
        Bank := Word((Addr shr 16) and $FF);
        if Ctx.LastBank <> Integer(Bank) then
        begin
          Ctx.LastBank := Integer(Bank);
          SwitchTsengBank(Byte(Bank));
        end;
        PByte(Ptr($A000, Off))^ := Byte(Color and $FF);
      end;
  end;
end;

procedure RenderGeneric(var Ctx: TGlyphContext; Kind: Integer);
var
  Row, Col: Word;
  GlyphBit: Byte;
  FGVal, BGVal: Word;
  OldVal, Pattern, NewVal: Word;
  Transparent: Boolean;
  BoldErr: Integer;
begin
  if (Kind = 1) or (Kind = 4) then
  begin
    if Ctx.FG <> 0 then
    begin
      FGVal := 1;
      BGVal := 0;
    end
    else
    begin
      FGVal := 0;
      BGVal := 1;
    end;
  end
  else if Kind = 0 then
  begin
    FGVal := Ctx.FG and 3;
    BGVal := Ctx.BG and 3;
  end
  else if Kind = 2 then
  begin
    FGVal := Ctx.FG and $0F;
    BGVal := Ctx.BG and $0F;
  end
  else
  begin
    FGVal := Ctx.FG and $FF;
    BGVal := Ctx.BG and $FF;
  end;

  Transparent := (Ctx.Flags and $20) <> 0;

  for Row := 0 to Ctx.Rows - 1 do
  begin
    for Col := 0 to Ctx.WidthBits - 1 do
    begin
      GlyphBit := GetGlyphBit(Ctx, Row, Col);
      case Ctx.Style of
        0:
          if GlyphBit <> 0 then
            PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row, FGVal)
          else if not Transparent then
            PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row, BGVal);
        1:
          begin
            if GlyphBit <> 0 then
              Pattern := FGVal
            else if Transparent then
              Pattern := 0
            else
              Pattern := BGVal;
            OldVal := GetPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row);
            NewVal := OldVal and Pattern;
            PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row, NewVal);
          end;
        2:
          begin
            if GlyphBit <> 0 then
              Pattern := FGVal
            else if Transparent then
              Pattern := 0
            else
              Pattern := BGVal;
            OldVal := GetPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row);
            NewVal := OldVal or Pattern;
            PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row, NewVal);
          end;
        3:
          begin
            if GlyphBit <> 0 then
              Pattern := FGVal
            else if Transparent then
              Pattern := 0
            else
              Pattern := BGVal;
            OldVal := GetPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row);
            NewVal := OldVal xor Pattern;
            PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Row, NewVal);
          end;
      end;
    end;
  end;

  { Underline flag (bit 2): draw a line WidthBits long at Y+HeightOffset. }
  if (Ctx.Flags and 4) <> 0 then
    for Col := 0 to Ctx.WidthBits - 1 do
      PutPixelKind(Kind, Ctx, Ctx.X + Col, Ctx.Y + Ctx.HeightOffset, FGVal);

  { Bold flag (bit 0): redraw the glyph one pixel right with transparency. }
  if (Ctx.Flags and 1) <> 0 then
  begin
    Ctx.SlotRec^.Flags := $0020;
    BoldErr := DrawGlyph(Ctx.Ch, Ctx.X + 1, Ctx.Y);
    Ctx.SlotRec^.Flags := Ctx.Flags;
  end;
end;

begin
  InitLibrary;
end.
