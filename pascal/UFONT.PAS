unit UFONT;

{ Reconstruction of original module 0x150C0..0x182DF: Genus font / GFT
  loader and rasteriser glue.  Compiled with Turbo Pascal 5.0 (TPC.EXE),
  with stack checking disabled and force-far calls enabled, matching the original
  module conventions.  Function order and local frame sizes follow the
  original disassembly in re/oregon_annotated.asm.  Hardware/raw routines
  and the shared-BP rasteriser callbacks are emitted verbatim with inline()
  using the original code offsets/relocations from re/oregon_unpacked.bin. }

{$S-}
{$F+}

interface

function Initialize(Handle: Word): Integer;              { 0x150C0:000B }
function GetCurrentMode: Integer;                        { 0x150C0:0043 }
function SetDisplayMode(Mode: Word): Integer;            { 0x150C0:0072 }
function GetVersionString(var Buffer): Integer;          { 0x150C0:0162 }
function SetPage(Page: Word): Integer;                   { 0x150C0:01E8 }
function SelectFont(Handle: Word): Integer;              { 0x150C0:09AB }
function GetActiveFont: Integer;                         { 0x150C0:09F7 }
function LoadFont(Mode: Word; var FileName: string): Integer; { 0x150C0:1155 }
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
function DrawString(var S: string; X, Y: Word): Integer; { 0x150C0:301F }

implementation

const
  VersionChars: array[0..4] of Char = ('1', '.', '0', '1', #0);

type
  PSlotRec = ^TSlotRec;
  TSlotRec = record
    Slot: Word;
    MemOfs: Word;
    MemSeg: Word;
    Attr06: Word;
    ColorFG: Word;
    ColorBG: Word;
    Field0C: Word;
    Flags: Word;
    Style: Word;
    YAdjust: Word;
    Field14: Word;
    Spacing: Word;
  end;
  PDriverRec = ^TDriverRec;
  TDriverRec = record
    IndexByte: Byte;
    Reserved: array[0..20] of Byte;
    VideoMode: Byte;
    Field17: Byte;
    Width: Word;
    Height: Word;
    BitsPerPixel: Byte;
    Pages: Byte;
    VideoSeg: Word;
    PageSize: Word;
    ModeKind: Word;
    CallbackOfs: Word;
    CallbackSeg: Word;
  end;

var
  CurrentMode: Word;
  DisplayActive: Word;
  CurrentPage: Word;
  EmsSignature: array[0..7] of Char;
  Pad18AC: Word;
  FontBuffer: array[0..$3FF] of Byte;
  ScaleX: Word;
  ScaleY: Word;
  AspectActive: Word;
  ColorTable: array[0..3] of Byte;
  ActiveFontHandle: Word;
  DriversInstalled: Byte;
  Pad1CBB: Byte;
  FontSlots: array[0..50] of TSlotRec;
  ModeTable: array[0..21] of TDriverRec;
  CrtcTableMode2: array[0..11] of Byte;
  CrtcTableOther: array[0..11] of Byte;
  KeepAlivePtr: Pointer;

procedure InitLibrary; forward;

{ 0x150C0:0000 -- unit initialisation stub (calls InitLibrary) }
procedure UnitInitStub;
begin
  InitLibrary;
end;

{ 0x150C0:000B -- Initialize (frame 2 bytes) }
function Initialize(Handle: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $3D / $00 / $00 / $72);
  inline($05 / $3D / $15 / $00 / $76 / $07 / $C7 / $46 / $FE / $FA / $FF / $EB / $08 / $A3 / CurrentMode);
  inline($C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0043 -- GetCurrentMode (frame 2 bytes) }
function GetCurrentMode: Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $A1 / CurrentMode / $89 / $46 / $FE / $3D);
  inline($00 / $00 / $7C / $05 / $3D / $15 / $00 / $7E / $05 / $C7 / $46 / $FE / $FA / $FF / $5F / $5E);
  inline($07 / $1F);
end;

{ 0x150C0:0072 -- SetDisplayMode (frame 2 bytes) }
function SetDisplayMode(Mode: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $C7 / $46 / $FE / $00 / $00 / $A1 / CurrentMode);
  inline($50 / $9A / $0A / $01 / $1C / $25 / $3D / $00 / $00 / $73 / $05 / $89 / $46 / $FE / $EB / $64);
  inline($8B / $F8 / $8B / $C2 / $8E / $C0 / $8B / $5E / $06 / $83 / $FB / $01 / $75 / $2E / $89 / $1E);
  inline(DisplayActive / $26 / $80 / $3D / $09 / $74 / $1A / $53 / $55 / $B4 / $0F / $CD / $10 / $5D / $5B);
  inline($26 / $3A / $45 / $16 / $74 / $3E / $26 / $8A / $45 / $16 / $55 / $B4 / $00 / $CD / $10 / $5D);
  inline($EB / $32 / $B8 / $02 / $00 / $9A / $22 / $09 / $1C / $25 / $EB / $28 / $83 / $FB / $00 / $75);
  inline($1E / $89 / $1E / DisplayActive / $26 / $80 / $3D / $09 / $74 / $0A / $B0 / $03 / $55 / $B4 / $00);
  inline($CD / $10 / $5D / $EB / $0F / $B8 / $20 / $00 / $9A / $22 / $09 / $1C / $25 / $EB / $05 / $C7);
  inline($46 / $FE / $F9 / $FF / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:010A -- ResolveDriverRecord (frame 2 bytes) }
function ResolveDriverRecord(P1: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $3D / $00 / $00 / $72);
  inline($05 / $3D / $15 / $00 / $76 / $07 / $C7 / $46 / $FE / $FA / $FF / $EB / $28 / $BF / ModeTable);
  inline($B8 / $28 / $00 / $8B / $4E / $06 / $F7 / $E1 / $03 / $F8 / $2E / $8C / $D8 / $8E / $C0 / $8B);
  inline($C7 / $8C / $C2 / $26 / $8A / $1D / $3A / $5E / $06 / $74 / $07 / $C7 / $46 / $FE / $19 / $FC);
  inline($EB / $03 / $89 / $46 / $FE / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0162 -- GetVersionString (frame 2 bytes) }
function GetVersionString(var Buffer): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $08 / $8E / $C0 / $8B / $7E);
  inline($06 / $2E / $8C / $D8 / $8E / $D8 / $BE / VersionChars / $B9 / $04 / $00 / $FC / $F3 / $A4 / $26);
  inline($C6 / $05 / $00 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:019D -- ResolveFontSlot (frame 2 bytes) }
function ResolveFontSlot(P1: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $3D / $00 / $00 / $72);
  inline($05 / $3D / $32 / $00 / $76 / $07 / $C7 / $46 / $FE / $2F / $F8 / $EB / $1B / $BF / FontSlots);
  inline($B8 / $18 / $00 / $8B / $4E / $06 / $F7 / $E1 / $03 / $F8 / $2E / $8C / $D8 / $8E / $C0 / $8B);
  inline($DF / $8C / $C2 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:01E8 -- SetPage (frame 2 bytes) }
function SetPage(Page: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $A1 / CurrentMode / $50 / $9A / $0A / $01);
  inline($1C / $25 / $3D / $00 / $00 / $73 / $05 / $89 / $46 / $FE / $EB / $20 / $8B / $F8 / $8B / $C2);
  inline($8E / $C0 / $8B / $46 / $06 / $32 / $E4 / $26 / $3A / $45 / $1D / $76 / $07 / $C7 / $46 / $FE);
  inline($F8 / $FF / $EB / $08 / $A3 / CurrentPage / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0237 -- InitLibrary (frame 2 bytes) }
procedure InitLibrary;
  var Dummy: array[0..1] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $C7 / $46 / $FE / $00 / $00 / $C7 / $06);
  inline(CurrentMode / $FF / $FF / $C7 / $06 / DisplayActive / $FF / $FF / $C7 / $06 / CurrentPage / $00 / $00);
  inline($C7 / $06 / ActiveFontHandle / $FF / $FF / $BE / FontSlots / $C7 / $04 / $00 / $00 / $C7 / $44 / $06);
  inline($02 / $01 / $C7 / $44 / $08 / $0F / $00 / $C7 / $44 / $0A / $00 / $00 / $C7 / $44 / $0C / $04);
  inline($00 / $C7 / $44 / $0E / $00 / $00 / $C7 / $44 / $10 / $00 / $00 / $C7 / $44 / $12 / $00 / $00);
  inline($C7 / $44 / $14 / $00 / $00 / $C7 / $44 / $16 / $00 / $00 / $B9 / $32 / $00 / $83 / $C6 / $18);
  inline($C7 / $04 / $FF / $FF / $E2 / $F7 / $C7 / $06 / ScaleX / $01 / $00 / $C7 / $06 / ScaleY);
  inline($01 / $00 / $C7 / $06 / AspectActive / $00 / $00 / $C6 / $06 / DriversInstalled / $00 / $BE / ColorTable);
  inline($C6 / $04 / $00 / $C6 / $44 / $01 / $55 / $C6 / $44 / $02 / $AA / $C6 / $44 / $03 / $FF / $BB);
  inline(ModeTable / $B8 / $28 / $00 / $B9 / $00 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $00 / $C6);
  inline($47 / $16 / $04 / $C6 / $47 / $17 / $02 / $C7 / $47 / $18 / $40 / $01 / $C7 / $47 / $1A / $C8);
  inline($00 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $B8 / $C7 / $47);
  inline($20 / $00 / $00 / $C7 / $47 / $22 / $01 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26);
  inline($00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $01 / $00 / $F7 / $E1 / $03 / $D8 / $C6);
  inline($07 / $01 / $C6 / $47 / $16 / $06 / $C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $80 / $02 / $C7);
  inline($47 / $1A / $C8 / $00 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00);
  inline($B8 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $02 / $00 / $C7 / $47 / $24 / $00 / $00);
  inline($C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $02 / $00 / $F7 / $E1);
  inline($03 / $D8 / $C6 / $07 / $02 / $C6 / $47 / $16 / $0D / $C6 / $47 / $17 / $01 / $C7 / $47 / $18);
  inline($40 / $01 / $C7 / $47 / $1A / $C8 / $00 / $C6 / $47 / $1C / $04 / $C6 / $47 / $1D / $08 / $C7);
  inline($47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $20 / $C7 / $47 / $22 / $03 / $00 / $C7 / $47);
  inline($24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $03);
  inline($00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $03 / $C6 / $47 / $16 / $0E / $C6 / $47 / $17 / $01);
  inline($C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $C8 / $00 / $C6 / $47 / $1C / $04 / $C6 / $47);
  inline($1D / $04 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $40 / $C7 / $47 / $22 / $03);
  inline($00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28);
  inline($00 / $B9 / $04 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $04 / $C6 / $47 / $16 / $0F / $C6);
  inline($47 / $17 / $01 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $5E / $01 / $C6 / $47 / $1C);
  inline($01 / $C6 / $47 / $1D / $02 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $80 / $C7);
  inline($47 / $22 / $00 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable);
  inline($B8 / $28 / $00 / $B9 / $05 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $05 / $C6 / $47 / $16);
  inline($10 / $C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $5E / $01 / $C6);
  inline($47 / $1C / $04 / $C6 / $47 / $1D / $02 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00);
  inline($80 / $C7 / $47 / $22 / $03 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00);
  inline($BB / ModeTable / $B8 / $28 / $00 / $B9 / $06 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $06);
  inline($C6 / $47 / $16 / $11 / $C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A);
  inline($E0 / $01 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7);
  inline($47 / $20 / $00 / $00 / $C7 / $47 / $22 / $00 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47);
  inline($26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $07 / $00 / $F7 / $E1 / $03 / $D8);
  inline($C6 / $07 / $07 / $C6 / $47 / $16 / $12 / $C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $80 / $02);
  inline($C7 / $47 / $1A / $E0 / $01 / $C6 / $47 / $1C / $04 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E);
  inline($00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $04 / $00 / $C7 / $47 / $24 / $00);
  inline($00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $08 / $00 / $F7);
  inline($E1 / $03 / $D8 / $C6 / $07 / $08 / $C6 / $47 / $16 / $13 / $C6 / $47 / $17 / $08 / $C7 / $47);
  inline($18 / $40 / $01 / $C7 / $47 / $1A / $C8 / $00 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01);
  inline($C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7);
  inline($47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9);
  inline($09 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $09 / $C6 / $47 / $16 / $00 / $C6 / $47 / $17);
  inline($01 / $C7 / $47 / $18 / $D0 / $02 / $C7 / $47 / $1A / $5C / $01 / $C6 / $47 / $1C / $01 / $C6);
  inline($47 / $1D / $02 / $C7 / $47 / $1E / $00 / $B0 / $C7 / $47 / $20 / $00 / $80 / $C7 / $47 / $22);
  inline($00 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8);
  inline($28 / $00 / $B9 / $0A / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $0A / $C6 / $47 / $16 / $29);
  inline($C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $20 / $03 / $C7 / $47 / $1A / $58 / $02 / $C6 / $47);
  inline($1C / $04 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00);
  inline($C7 / $47 / $22 / $04 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB);
  inline(ModeTable / $B8 / $28 / $00 / $B9 / $0B / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $0B / $C6);
  inline($47 / $16 / $2D / $C6 / $47 / $17 / $08 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $5E);
  inline($01 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47);
  inline($20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26);
  inline($00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $0C / $00 / $F7 / $E1 / $03 / $D8 / $C6);
  inline($07 / $0C / $C6 / $47 / $16 / $2E / $C6 / $47 / $17 / $08 / $C7 / $47 / $18 / $80 / $02 / $C7);
  inline($47 / $1A / $E0 / $01 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00);
  inline($A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7 / $47 / $24 / $00 / $00);
  inline($C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $0D / $00 / $F7 / $E1);
  inline($03 / $D8 / $C6 / $07 / $0D / $C6 / $47 / $16 / $30 / $C6 / $47 / $17 / $08 / $C7 / $47 / $18);
  inline($20 / $03 / $C7 / $47 / $1A / $58 / $02 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7);
  inline($47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7 / $47);
  inline($24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $0E);
  inline($00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $0E / $C6 / $47 / $16 / $58 / $C6 / $47 / $17 / $01);
  inline($C7 / $47 / $18 / $20 / $03 / $C7 / $47 / $1A / $58 / $02 / $C6 / $47 / $1C / $04 / $C6 / $47);
  inline($1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $04);
  inline($00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28);
  inline($00 / $B9 / $0F / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $0F / $C6 / $47 / $16 / $59 / $C6);
  inline($47 / $17 / $01 / $C7 / $47 / $18 / $20 / $03 / $C7 / $47 / $1A / $58 / $02 / $C6 / $47 / $1C);
  inline($01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7);
  inline($47 / $22 / $00 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable);
  inline($B8 / $28 / $00 / $B9 / $10 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $10 / $C6 / $47 / $16);
  inline($5E / $C6 / $47 / $17 / $08 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $90 / $01 / $C6);
  inline($47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00);
  inline($00 / $C7 / $47 / $22 / $05 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00);
  inline($BB / ModeTable / $B8 / $28 / $00 / $B9 / $11 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $11);
  inline($C6 / $47 / $16 / $5F / $C6 / $47 / $17 / $08 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A);
  inline($E0 / $01 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7);
  inline($47 / $20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47);
  inline($26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $12 / $00 / $F7 / $E1 / $03 / $D8);
  inline($C6 / $07 / $12 / $C6 / $47 / $16 / $16 / $C6 / $47 / $17 / $01 / $C7 / $47 / $18 / $20 / $03);
  inline($C7 / $47 / $1A / $58 / $02 / $C6 / $47 / $1C / $04 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E);
  inline($00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $04 / $00 / $C7 / $47 / $24 / $00);
  inline($00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9 / $13 / $00 / $F7);
  inline($E1 / $03 / $D8 / $C6 / $07 / $13 / $C6 / $47 / $16 / $1A / $C6 / $47 / $17 / $08 / $C7 / $47);
  inline($18 / $80 / $02 / $C7 / $47 / $1A / $90 / $01 / $C6 / $47 / $1C / $01 / $C6 / $47 / $1D / $01);
  inline($C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22 / $05 / $00 / $C7);
  inline($47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8 / $28 / $00 / $B9);
  inline($14 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $14 / $C6 / $47 / $16 / $1B / $C6 / $47 / $17);
  inline($08 / $C7 / $47 / $18 / $80 / $02 / $C7 / $47 / $1A / $E0 / $01 / $C6 / $47 / $1C / $01 / $C6);
  inline($47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00 / $C7 / $47 / $22);
  inline($05 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BB / ModeTable / $B8);
  inline($28 / $00 / $B9 / $15 / $00 / $F7 / $E1 / $03 / $D8 / $C6 / $07 / $15 / $C6 / $47 / $16 / $1D);
  inline($C6 / $47 / $17 / $08 / $C7 / $47 / $18 / $20 / $03 / $C7 / $47 / $1A / $58 / $02 / $C6 / $47);
  inline($1C / $01 / $C6 / $47 / $1D / $01 / $C7 / $47 / $1E / $00 / $A0 / $C7 / $47 / $20 / $00 / $00);
  inline($C7 / $47 / $22 / $05 / $00 / $C7 / $47 / $24 / $00 / $00 / $C7 / $47 / $26 / $00 / $00 / $BE);
  inline(EmsSignature / $C6 / $04 / $45 / $46 / $C6 / $04 / $4D / $46 / $C6 / $04 / $4D / $46 / $C6 / $04);
  inline($58 / $46 / $C6 / $04 / $58 / $46 / $C6 / $04 / $58 / $46 / $C6 / $04 / $58 / $46 / $C6 / $04);
  inline($00 / $46 / $BE / CrtcTableMode2 / $C6 / $04 / $35 / $46 / $C6 / $04 / $2D / $46 / $C6 / $04 / $2E);
  inline($46 / $C6 / $04 / $07 / $46 / $C6 / $04 / $5B / $46 / $C6 / $04 / $02 / $46 / $C6 / $04 / $57);
  inline($46 / $C6 / $04 / $57 / $46 / $C6 / $04 / $02 / $46 / $C6 / $04 / $03 / $46 / $C6 / $04 / $00);
  inline($46 / $C6 / $04 / $00 / $46 / $BE / CrtcTableOther / $C6 / $04 / $61 / $46 / $C6 / $04 / $50 / $46);
  inline($C6 / $04 / $52 / $46 / $C6 / $04 / $0F / $46 / $C6 / $04 / $19 / $46 / $C6 / $04 / $06 / $46);
  inline($C6 / $04 / $19 / $46 / $C6 / $04 / $19 / $46 / $C6 / $04 / $02 / $46 / $C6 / $04 / $0D / $46);
  inline($C6 / $04 / $0B / $46 / $C6 / $04 / $0C / $46 / $8B / $46 / $FE / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0922 -- SetMdaCrtcMode (raw machine-code routine, 84 bytes) }
procedure SetMdaCrtcMode;
begin
  inline($5D / $50 / $3C / $02 / $74 / $0D / $BE / CrtcTableOther / $BB / $20 / $07 / $53 / $BB / $D0 / $07);
  inline($53 / $EB / $0B / $BE / CrtcTableMode2 / $BB / $00 / $00 / $53 / $BB / $00 / $40 / $53 / $8A / $E0);
  inline($8A / $C4 / $BA / $B8 / $03 / $EE / $B9 / $0C / $00 / $32 / $E4 / $FC / $8A / $C4 / $BA / $B4);
  inline($03 / $EE / $AC / $8A / $D8 / $8A / $C3 / $BA / $B5 / $03 / $EE / $FE / $C4 / $E2 / $ED / $59);
  inline($B8 / $00 / $B0 / $8E / $C0 / $33 / $FF / $58 / $F3 / $AB / $5B / $80 / $C3 / $08 / $8A / $C3);
  inline($BA / $B8 / $03 / $EE / $CB);
end;

{ 0x150C0:0976 -- SetVideoControl (frame 2 bytes) }
function SetVideoControl(P1: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $3D / $03 / $00 / $74);
  inline($08 / $3D / $01 / $00 / $74 / $03 / $B8 / $01 / $00 / $BA / $BF / $03 / $EE / $C7 / $46 / $FE);
  inline($00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:09AB -- SelectFont (frame 2 bytes) }
function SelectFont(Handle: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $50 / $9A / $9D / $01);
  inline($1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $1D / $8B / $FB / $8B / $C2);
  inline($8E / $C0 / $8B / $46 / $06 / $26 / $39 / $05 / $74 / $07 / $C7 / $46 / $FE / $2F / $F8 / $EB);
  inline($08 / $A3 / ActiveFontHandle / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:09F7 -- GetActiveFont (frame 2 bytes) }
function GetActiveFont: Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $A1 / ActiveFontHandle / $89 / $46 / $FE / $3D);
  inline($00 / $00 / $7C / $05 / $3D / $32 / $00 / $7E / $05 / $C7 / $46 / $FE / $2F / $F8 / $5F / $5E);
  inline($07 / $1F);
end;

{ 0x150C0:0A26 -- CopyFontRecord (frame 2 bytes) }
function CopyFontRecord(P1: Word; P2: Word; P3: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $0A / $50 / $9A / $9D / $01);
  inline($1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $19 / $8B / $F3 / $8B / $C2);
  inline($8E / $D8 / $8B / $46 / $08 / $8E / $C0 / $8B / $7E / $06 / $B9 / $18 / $00 / $FC / $F3 / $A4);
  inline($C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0A6E -- FindFreeFontSlot (frame 2 bytes) }
function FindFreeFontSlot: Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $33 / $C0 / $50 / $9A / $9D / $01 / $1C);
  inline($25 / $8B / $F3 / $BB / $01 / $00 / $B9 / $32 / $00 / $83 / $C6 / $18 / $83 / $3C / $FF / $74);
  inline($0A / $43 / $E2 / $F5 / $C7 / $46 / $FE / $2E / $F8 / $EB / $03 / $89 / $5E / $FE / $5F / $5E);
  inline($07 / $1F);
end;

{ 0x150C0:0AAD -- RegisterFont (frame 4 bytes) }
function RegisterFont(P1: Word; P2: Word): Integer;
  var Dummy: array[0..1] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $76 / $0A / $1C / $25 / $3D / $00);
  inline($00 / $7F / $07 / $C7 / $46 / $FE / $2E / $F8 / $EB / $65 / $89 / $46 / $FC / $50 / $9A / $9D);
  inline($01 / $1C / $25 / $53 / $8B / $FB / $8B / $C2 / $8E / $C0 / $33 / $C0 / $50 / $9A / $9D / $01);
  inline($1C / $25 / $8B / $F3 / $B9 / $18 / $00 / $FC / $F3 / $A4 / $5F / $8B / $46 / $FC / $26 / $89);
  inline($05 / $8B / $46 / $08 / $26 / $89 / $45 / $04 / $8B / $5E / $06 / $26 / $89 / $5D / $02 / $50);
  inline($53 / $9A / $AC / $0E / $1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $1F);
  inline($8B / $C2 / $8E / $D8 / $8B / $F3 / $8B / $44 / $32 / $26 / $89 / $45 / $14 / $26 / $C7 / $45);
  inline($12 / $00 / $00 / $26 / $C7 / $45 / $16 / $00 / $00 / $8B / $46 / $FC / $89 / $46 / $FE / $5F);
  inline($5E / $07 / $1F);
end;

{ 0x150C0:0B3F -- CloneFontSlot (frame 4 bytes) }
function CloneFontSlot(P1: Word): Integer;
  var Dummy: array[0..1] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $76 / $0A / $1C / $25 / $3D / $00);
  inline($00 / $7F / $07 / $C7 / $46 / $FE / $2E / $F8 / $EB / $3C / $89 / $46 / $FC / $50 / $9A / $9D);
  inline($01 / $1C / $25 / $53 / $8B / $FB / $8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $50 / $9A / $9D);
  inline($01 / $1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $19 / $8B / $F3 / $8B);
  inline($C2 / $8E / $D8 / $B9 / $18 / $00 / $FC / $F3 / $A4 / $5F / $8B / $46 / $FC / $26 / $89 / $05);
  inline($8B / $46 / $FC / $89 / $46 / $FE / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0BA8 -- UnregisterFont (frame 2 bytes) }
function UnregisterFont(P1: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $50 / $9A / $9D / $01);
  inline($1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $10 / $8B / $FB / $8B / $C2);
  inline($8E / $C0 / $26 / $C7 / $05 / $FF / $FF / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0BE7 -- CheckEmsDriver (frame 2 bytes) }
function CheckEmsDriver: Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $BE / EmsSignature / $C6 / $04 / $45 / $46);
  inline($C6 / $04 / $4D / $46 / $C6 / $04 / $4D / $46 / $C6 / $04 / $58 / $46 / $C6 / $04 / $58 / $46);
  inline($C6 / $04 / $58 / $46 / $C6 / $04 / $58 / $46 / $C6 / $04 / $30 / $46 / $BE / EmsSignature / $B0);
  inline($67 / $B4 / $35 / $CD / $21 / $BF / $0A / $00 / $FC / $B9 / $08 / $00 / $F3 / $A6 / $74 / $07);
  inline($C7 / $46 / $FE / $EB / $FF / $EB / $05 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0C44 -- CalcFontFileSize (frame 138 bytes) }
function CalcFontFileSize(P1: Word; P2: Word): Integer;
  var Dummy: array[0..135] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $1E / $FC / $8B / $46 / $08 / $8E / $D8);
  inline($8C / $D0 / $8E / $C0 / $8B / $76 / $06 / $8A / $0C / $32 / $ED / $46 / $8B / $FD / $81 / $EF);
  inline($8A / $00 / $8C / $46 / $08 / $89 / $7E / $06 / $F3 / $A4 / $26 / $C6 / $05 / $00 / $1F / $1E);
  inline($8B / $56 / $06 / $8B / $46 / $08 / $8E / $D8 / $B0 / $00 / $B4 / $3D / $CD / $21 / $1F / $89);
  inline($46 / $FC / $73 / $0B / $C7 / $46 / $FE / $FF / $FF / $BA / $FF / $FF / $E9 / $96 / $00 / $BE);
  inline(FontBuffer / $1E / $8B / $5E / $FC / $B9 / $54 / $00 / $8B / $D6 / $8C / $D8 / $8E / $D8 / $B4);
  inline($3F / $CD / $21 / $1F / $3D / $54 / $00 / $74 / $0A / $C7 / $46 / $FE / $30 / $F8 / $BA / $FF);
  inline($FF / $EB / $67 / $8B / $44 / $24 / $89 / $46 / $FA / $8B / $44 / $26 / $89 / $46 / $F8 / $8B);
  inline($44 / $52 / $89 / $46 / $F6 / $8B / $54 / $4A / $8B / $44 / $48 / $8B / $5E / $FC / $8B / $CA);
  inline($8B / $D0 / $B0 / $00 / $B4 / $42 / $CD / $21 / $1E / $8B / $5E / $FC / $B9 / $02 / $02 / $8B);
  inline($D6 / $8C / $D8 / $8E / $D8 / $B4 / $3F / $CD / $21 / $1F / $8B / $4E / $F8 / $2B / $4E / $FA);
  inline($41 / $33 / $D2 / $8B / $44 / $02 / $2B / $04 / $8B / $D8 / $D1 / $E8 / $D1 / $E8 / $D1 / $E8);
  inline($83 / $E3 / $07 / $74 / $01 / $40 / $03 / $D0 / $46 / $46 / $E2 / $E7 / $8B / $46 / $F6 / $F7);
  inline($E2 / $05 / $56 / $04 / $83 / $D2 / $00 / $89 / $46 / $FE / $52 / $53 / $8B / $5E / $FC / $B4);
  inline($3E / $CD / $21 / $5B / $5A / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0D3D -- GetAvailableMemory (frame 2 bytes) }
function GetAvailableMemory(P1: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $5E / $06 / $83 / $FB / $00 / $74);
  inline($0F / $83 / $FB / $01 / $74 / $23 / $C7 / $46 / $FE / $E8 / $FF / $BA / $FF / $FF / $EB / $28);
  inline($B4 / $42 / $CD / $67 / $0A / $E4 / $74 / $0A / $C7 / $46 / $FE / $EA / $FF / $BA / $FF / $FF);
  inline($EB / $16 / $B8 / $00 / $40 / $F7 / $E3 / $EB / $0C / $BB / $FF / $FF / $B4 / $48 / $CD / $21);
  inline($B8 / $10 / $00 / $F7 / $E3 / $89 / $46 / $FE / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0D98 -- AllocateBlock (frame 4 bytes) }
function AllocateBlock(P1: Word; P2: Word; P3: Word; P4: Word; P5: Word): Integer;
  var Dummy: array[0..1] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $56 / $08 / $8B / $46 / $06 / $8B);
  inline($5E / $0E / $83 / $FB / $00 / $74 / $0D / $83 / $FB / $01 / $74 / $55 / $C7 / $46 / $FE / $E8);
  inline($FF / $E9 / $86 / $00 / $BB / $00 / $40 / $F7 / $F3 / $0B / $D2 / $74 / $01 / $40 / $89 / $46);
  inline($FC / $B4 / $42 / $CD / $67 / $0A / $E4 / $74 / $07 / $C7 / $46 / $FE / $EA / $FF / $EB / $6A);
  inline($39 / $5E / $FC / $76 / $07 / $C7 / $46 / $FE / $E9 / $FF / $EB / $5E / $8B / $5E / $FC / $B4);
  inline($43 / $CD / $67 / $0A / $E4 / $74 / $07 / $C7 / $46 / $FE / $EA / $FF / $EB / $4C / $8B / $46);
  inline($0C / $8E / $C0 / $8B / $7E / $0A / $26 / $89 / $15 / $26 / $C7 / $45 / $02 / $00 / $00 / $EB);
  inline($34 / $83 / $FA / $10 / $72 / $07 / $C7 / $46 / $FE / $E6 / $FF / $EB / $2D / $BB / $10 / $00);
  inline($F7 / $F3 / $40 / $8B / $D8 / $B4 / $48 / $CD / $21 / $73 / $07 / $C7 / $46 / $FE / $E6 / $FF);
  inline($EB / $18 / $8B / $D0 / $8B / $46 / $0C / $8E / $C0 / $8B / $7E / $0A / $26 / $C7 / $05 / $00);
  inline($00 / $26 / $89 / $55 / $02 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0E55 -- FreeBlock (frame 2 bytes) }
function FreeBlock(P1: Word; P2: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $08 / $3D / $00 / $00 / $74);
  inline($02 / $EB / $12 / $8B / $56 / $06 / $B4 / $45 / $CD / $67 / $0A / $E4 / $74 / $19 / $C7 / $46);
  inline($FE / $EA / $FF / $EB / $17 / $8B / $46 / $08 / $8E / $C0 / $B4 / $49 / $CD / $21 / $73 / $07);
  inline($C7 / $46 / $FE / $E7 / $FF / $EB / $05 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0EA4 -- LockBlock (frame 8 bytes) }
function LockBlock(P1: Word; P2: Word): Integer;
  var Dummy: array[0..5] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $08 / $3D / $00 / $00 / $74);
  inline($02 / $EB / $5D / $8B / $56 / $06 / $89 / $56 / $FC / $B4 / $4C / $CD / $67 / $0A / $E4 / $74);
  inline($07 / $C7 / $46 / $FE / $EA / $FF / $EB / $53 / $89 / $5E / $FA / $33 / $C0 / $89 / $46 / $F8);
  inline($8B / $4E / $FA / $B8 / $FF / $FF / $83 / $F9 / $04 / $76 / $03 / $B9 / $04 / $00 / $8B / $56);
  inline($FC / $8B / $5E / $F8 / $FF / $46 / $F8 / $40 / $50 / $B4 / $44 / $CD / $67 / $0A / $E4 / $58);
  inline($E1 / $EC / $74 / $07 / $C7 / $46 / $FE / $EA / $FF / $EB / $20 / $B4 / $41 / $CD / $67 / $0A);
  inline($E4 / $74 / $07 / $C7 / $46 / $FE / $EA / $FF / $EB / $11 / $8B / $D3 / $33 / $DB / $EB / $06);
  inline($8B / $56 / $08 / $8B / $5E / $06 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:0F32 -- LoadFontData (frame 150 bytes) }
function LoadFontData(P1: Word; P2: Word; P3: Word; P4: Word): Integer;
  var Dummy: array[0..147] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $1E / $FC / $8B / $46 / $0C / $8E / $D8);
  inline($8C / $D0 / $8E / $C0 / $8B / $76 / $0A / $8A / $0C / $32 / $ED / $46 / $8B / $FD / $81 / $EF);
  inline($96 / $00 / $8C / $46 / $0C / $89 / $7E / $0A / $F3 / $A4 / $26 / $C6 / $05 / $00 / $1F / $1E);
  inline($8B / $56 / $0A / $8B / $46 / $0C / $8E / $D8 / $B0 / $00 / $B4 / $3D / $CD / $21 / $1F / $89);
  inline($46 / $FC / $73 / $08 / $C7 / $46 / $FE / $FF / $FF / $E9 / $C3 / $01 / $8B / $46 / $08 / $50);
  inline($8B / $46 / $06 / $50 / $9A / $AC / $0E / $1C / $25 / $3D / $00 / $00 / $74 / $06 / $89 / $46);
  inline($FE / $E9 / $A4 / $01 / $89 / $56 / $08 / $89 / $5E / $06 / $8B / $C2 / $8E / $C0 / $8B / $FB);
  inline($8B / $F7 / $1E / $8B / $5E / $FC / $B9 / $54 / $00 / $8B / $D6 / $8C / $C0 / $8E / $D8 / $B4);
  inline($3F / $CD / $21 / $1F / $26 / $8B / $45 / $50 / $89 / $46 / $F2 / $BB / $54 / $00 / $26 / $89);
  inline($5D / $44 / $26 / $C7 / $45 / $46 / $00 / $00 / $53 / $26 / $8B / $45 / $48 / $8B / $5E / $FC);
  inline($B9 / $00 / $00 / $8B / $D0 / $B0 / $00 / $B4 / $42 / $CD / $21 / $5B / $81 / $C3 / $00 / $02);
  inline($26 / $89 / $5D / $48 / $03 / $F3 / $53 / $1E / $8B / $5E / $FC / $B9 / $02 / $02 / $8B / $D6);
  inline($8C / $C0 / $8E / $D8 / $B4 / $3F / $CD / $21 / $1F / $26 / $8B / $45 / $4C / $8B / $5E / $FC);
  inline($B9 / $00 / $00 / $8B / $D0 / $B0 / $00 / $B4 / $42 / $CD / $21 / $5B / $81 / $C3 / $02 / $02);
  inline($8C / $C0 / $26 / $89 / $45 / $4E / $26 / $89 / $5D / $4C / $56 / $57 / $8C / $C0 / $8E / $D8);
  inline($26 / $8B / $4D / $26 / $26 / $2B / $4D / $24 / $41 / $89 / $4E / $EE / $26 / $8B / $7D / $44);
  inline($46 / $46 / $AD / $2B / $44 / $FC / $AB / $E2 / $F9 / $5F / $5E / $26 / $8B / $45 / $4C / $89);
  inline($46 / $EA / $26 / $8B / $45 / $52 / $89 / $46 / $F4 / $26 / $8B / $7D / $48 / $89 / $7E / $EC);
  inline($2E / $8C / $D8 / $8E / $D8 / $BE / FontBuffer / $1E / $8B / $5E / $FC / $8B / $4E / $F2 / $8B);
  inline($D6 / $8C / $D8 / $8E / $D8 / $B4 / $3F / $CD / $21 / $1F / $73 / $08 / $C7 / $46 / $FE / $FD);
  inline($FF / $E9 / $C4 / $00 / $8B / $4E / $EE / $8B / $5E / $EA / $51 / $26 / $8B / $05 / $25 / $07);
  inline($00 / $89 / $46 / $F0 / $26 / $8B / $35 / $D1 / $EE / $D1 / $EE / $D1 / $EE / $81 / $C6 / FontBuffer);
  inline($26 / $8B / $45 / $02 / $26 / $2B / $05 / $74 / $46 / $8B / $D0 / $B1 / $03 / $D3 / $E8 / $83);
  inline($E2 / $07 / $74 / $01 / $40 / $8A / $CA / $80 / $F1 / $07 / $FE / $C1 / $80 / $E1 / $07 / $B5);
  inline($FF / $D2 / $E5 / $32 / $C9 / $0B / $4E / $F0 / $8B / $D0 / $83 / $FA / $00 / $74 / $20 / $4A);
  inline($74 / $0F / $8A / $24 / $8A / $44 / $01 / $46 / $D3 / $E0 / $26 / $88 / $27 / $43 / $4A / $75);
  inline($F1 / $8A / $24 / $8A / $44 / $01 / $46 / $D3 / $E0 / $22 / $E5 / $26 / $88 / $27 / $43 / $47);
  inline($47 / $59 / $E2 / $95 / $FF / $4E / $F4 / $74 / $09 / $89 / $5E / $EA / $8B / $7E / $EC / $E9);
  inline($62 / $FF / $8B / $46 / $08 / $8E / $C0 / $8B / $76 / $06 / $33 / $D2 / $26 / $C7 / $44 / $50);
  inline($00 / $00 / $26 / $8B / $7C / $48 / $8B / $4E / $EE / $26 / $8B / $1D / $26 / $8B / $45 / $02);
  inline($2B / $C3 / $8B / $D8 / $D1 / $E8 / $D1 / $E8 / $D1 / $E8 / $83 / $E3 / $07 / $74 / $01 / $40);
  inline($03 / $D0 / $26 / $8B / $5D / $02 / $26 / $89 / $55 / $02 / $47 / $47 / $E2 / $DE / $26 / $89);
  inline($54 / $50 / $C7 / $46 / $FE / $00 / $00 / $8B / $5E / $FC / $B4 / $3E / $CD / $21 / $5F / $5E);
  inline($07 / $1F);
end;

{ 0x150C0:1155 -- LoadFont (frame 16 bytes) }
function LoadFont(Mode: Word; var FileName: string): Integer;
  var Dummy: array[0..13] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $76 / $0A / $1C / $25 / $3D / $00);
  inline($00 / $7F / $08 / $C7 / $46 / $FE / $2E / $F8 / $E9 / $A3 / $00 / $8B / $46 / $0A / $50 / $9A);
  inline($45 / $0D / $1C / $25 / $89 / $56 / $FA / $89 / $46 / $F8 / $8B / $46 / $08 / $50 / $8B / $46);
  inline($06 / $50 / $9A / $4C / $0C / $1C / $25 / $8B / $F0 / $8B / $FA / $83 / $FA / $FF / $75 / $05);
  inline($89 / $46 / $FE / $EB / $79 / $3B / $56 / $FA / $72 / $19 / $77 / $05 / $3B / $5E / $F8 / $76);
  inline($12 / $C7 / $46 / $FE / $E6 / $FF / $83 / $7E / $0A / $00 / $75 / $05 / $C7 / $46 / $FE / $E9);
  inline($FF / $EB / $5B / $8B / $46 / $0A / $50 / $8D / $46 / $F0 / $16 / $50 / $57 / $56 / $9A / $A0);
  inline($0D / $1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $41 / $8B / $46 / $08);
  inline($50 / $8B / $46 / $06 / $50 / $8B / $46 / $F2 / $50 / $8B / $46 / $F0 / $50 / $9A / $3A / $0F);
  inline($1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $22 / $8B / $46 / $F2 / $50);
  inline($8B / $46 / $F0 / $50 / $9A / $B5 / $0A / $1C / $25 / $89 / $46 / $FE / $3D / $00 / $00 / $7D);
  inline($0D / $8B / $46 / $F2 / $50 / $8B / $46 / $F0 / $50 / $9A / $5D / $0E / $1C / $25 / $5F / $5E);
  inline($07 / $1F);
end;

{ 0x150C0:1226 -- CreateBuiltinFont (frame 12 bytes) }
function CreateBuiltinFont(FontType, Mode: Word): Integer;
  var Dummy: array[0..9] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $76 / $0A / $1C / $25 / $3D / $00);
  inline($00 / $7F / $08 / $C7 / $46 / $FE / $2E / $F8 / $E9 / $6A / $01 / $8B / $46 / $08 / $50 / $8D);
  inline($46 / $F4 / $16 / $50 / $33 / $C0 / $50 / $B8 / $56 / $04 / $50 / $9A / $A0 / $0D / $1C / $25);
  inline($3D / $00 / $00 / $74 / $06 / $89 / $46 / $FE / $E9 / $4A / $01 / $8B / $46 / $F6 / $50 / $8B);
  inline($46 / $F4 / $50 / $9A / $AC / $0E / $1C / $25 / $8B / $C2 / $8E / $D8 / $8B / $F3 / $C7 / $44);
  inline($46 / $00 / $00 / $C7 / $44 / $44 / $54 / $00 / $C7 / $44 / $4A / $00 / $00 / $C7 / $44 / $48);
  inline($54 / $02 / $8B / $46 / $06 / $3D / $03 / $00 / $75 / $3F / $C7 / $46 / $FA / $08 / $00 / $C7);
  inline($46 / $F8 / $08 / $00 / $C7 / $44 / $24 / $00 / $00 / $C7 / $44 / $26 / $7F / $00 / $C7 / $44);
  inline($2A / $06 / $00 / $C7 / $44 / $2E / $02 / $00 / $C7 / $44 / $32 / $08 / $00 / $C7 / $44 / $34);
  inline($08 / $00 / $C7 / $44 / $50 / $01 / $00 / $C7 / $44 / $52 / $08 / $00 / $C7 / $44 / $4E / $00);
  inline($F0 / $C7 / $44 / $4C / $6E / $FA / $E9 / $99 / $00 / $3D / $02 / $00 / $75 / $46 / $C7 / $46);
  inline($FA / $08 / $00 / $C7 / $46 / $F8 / $0E / $00 / $C7 / $44 / $24 / $00 / $00 / $C7 / $44 / $26);
  inline($FF / $00 / $C7 / $44 / $2A / $0A / $00 / $C7 / $44 / $2E / $04 / $00 / $C7 / $44 / $32 / $08);
  inline($00 / $C7 / $44 / $34 / $08 / $00 / $C7 / $44 / $50 / $01 / $00 / $C7 / $44 / $52 / $0E / $00);
  inline($55 / $B7 / $02 / $B0 / $30 / $B4 / $11 / $CD / $10 / $8B / $FD / $5D / $8C / $44 / $4E / $89);
  inline($7C / $4C / $EB / $4E / $3D / $06 / $00 / $75 / $46 / $C7 / $46 / $FA / $08 / $00 / $C7 / $46);
  inline($F8 / $10 / $00 / $C7 / $44 / $24 / $00 / $00 / $C7 / $44 / $26 / $FF / $00 / $C7 / $44 / $2A);
  inline($0C / $00 / $C7 / $44 / $2E / $04 / $00 / $C7 / $44 / $32 / $08 / $00 / $C7 / $44 / $34 / $08);
  inline($00 / $C7 / $44 / $50 / $01 / $00 / $C7 / $44 / $52 / $10 / $00 / $55 / $B7 / $06 / $B0 / $30);
  inline($B4 / $11 / $CD / $10 / $8B / $FD / $5D / $8C / $44 / $4E / $89 / $7C / $4C / $EB / $03 / $E9);
  inline($28 / $FF / $8C / $D8 / $8E / $C0 / $8B / $FE / $83 / $C7 / $54 / $FC / $8B / $46 / $FA / $B9);
  inline($00 / $01 / $F3 / $AB / $33 / $C0 / $B9 / $00 / $01 / $26 / $89 / $05 / $03 / $46 / $F8 / $47);
  inline($47 / $E2 / $F6 / $8B / $46 / $F6 / $50 / $8B / $46 / $F4 / $50 / $9A / $B5 / $0A / $1C / $25);
  inline($89 / $46 / $FE / $3D / $00 / $00 / $7D / $0D / $8B / $46 / $F6 / $50 / $8B / $46 / $F4 / $50);
  inline($9A / $5D / $0E / $1C / $25 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:13BE -- UnloadFont (frame 2 bytes) }
function UnloadFont(Handle: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $06 / $50 / $9A / $9D / $01);
  inline($1C / $25 / $3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $3A / $8B / $FB / $8B / $C2);
  inline($8E / $C0 / $8B / $46 / $06 / $26 / $39 / $05 / $74 / $07 / $C7 / $46 / $FE / $2F / $F8 / $EB);
  inline($25 / $26 / $8B / $45 / $04 / $50 / $26 / $8B / $45 / $02 / $50 / $9A / $5D / $0E / $1C / $25);
  inline($3D / $00 / $00 / $74 / $05 / $89 / $46 / $FE / $EB / $0C / $8B / $46 / $06 / $50 / $9A / $B0);
  inline($0B / $1C / $25 / $89 / $46 / $FE / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:1427 -- SetFontColors (frame 2 bytes) }
function SetFontColors(FG, BG: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $1F / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $08 / $26 / $89 / $45 / $08 / $8B / $46 / $06 / $26 / $89);
  inline($45 / $0A / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:1471 -- SetFontStyle (frame 2 bytes) }
function SetFontStyle(A, B: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $1F / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $08 / $8B / $5E / $06 / $86 / $E0 / $0B / $C3 / $26 / $89);
  inline($45 / $06 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:14BB -- SetFontField0C (frame 2 bytes) }
function SetFontField0C(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $0C / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:14FE -- SetFontFlags (frame 2 bytes) }
function SetFontFlags(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $0E / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:1541 -- SetFontField14 (frame 2 bytes) }
function SetFontField14(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $14 / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:1584 -- SetFontSpacing (frame 2 bytes) }
function SetFontSpacing(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $16 / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:15C7 -- SetFontYAdjust (frame 2 bytes) }
function SetFontYAdjust(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $12 / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:160A -- SetFontRenderMode (frame 2 bytes) }
function SetFontRenderMode(Value: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $9A / $FF / $09 / $1C / $25 / $3D / $00);
  inline($00 / $73 / $05 / $89 / $46 / $FE / $EB / $18 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $FB);
  inline($8B / $C2 / $8E / $C0 / $8B / $46 / $06 / $26 / $89 / $45 / $10 / $C7 / $46 / $FE / $00 / $00);
  inline($5F / $5E / $07 / $1F);
end;

{ 0x150C0:164D -- DrawGlyph (frame 54 bytes) }
function DrawGlyph(Ch, X, Y: Word): Integer;
  var Dummy: array[0..51] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $80 / $3E / DriversInstalled / $01 / $74 / $05);
  inline($9A / $52 / $17 / $1C / $25 / $9A / $FF / $09 / $1C / $25 / $3D / $00 / $00 / $77 / $06 / $89);
  inline($46 / $FE / $E9 / $C5 / $00 / $89 / $46 / $D8 / $8B / $1E / CurrentPage / $89 / $5E / $CA / $50);
  inline($9A / $9D / $01 / $1C / $25 / $8B / $FB / $8B / $C2 / $8E / $C0 / $26 / $8B / $45 / $04 / $50);
  inline($26 / $8B / $45 / $02 / $50 / $9A / $AC / $0E / $1C / $25 / $3D / $00 / $00 / $74 / $06 / $89);
  inline($46 / $FE / $E9 / $95 / $00 / $8B / $C2 / $8E / $D8 / $8B / $F3 / $8B / $5E / $0A / $3B / $5C);
  inline($24 / $72 / $05 / $3B / $5C / $26 / $76 / $07 / $C7 / $46 / $FE / $2D / $F8 / $EB / $7B / $2B);
  inline($5C / $24 / $D1 / $E3 / $53 / $03 / $5C / $44 / $8B / $07 / $89 / $46 / $DC / $5B / $03 / $5C);
  inline($48 / $8B / $44 / $4C / $03 / $07 / $89 / $46 / $DE / $83 / $7E / $DC / $00 / $7F / $07 / $C7);
  inline($46 / $FE / $2D / $F8 / $EB / $54 / $26 / $8B / $45 / $08 / $89 / $46 / $D4 / $26 / $8B / $45);
  inline($0A / $89 / $46 / $D2 / $26 / $8B / $45 / $0E / $89 / $46 / $D0 / $26 / $8B / $45 / $10 / $89);
  inline($46 / $D6 / $8B / $44 / $52 / $2B / $44 / $2E / $26 / $03 / $45 / $12 / $89 / $46 / $CE / $9A);
  inline($43 / $00 / $1C / $25 / $3D / $00 / $00 / $7D / $05 / $89 / $46 / $FE / $EB / $1C / $50 / $9A);
  inline($0A / $01 / $1C / $25 / $3D / $00 / $00 / $73 / $07 / $C7 / $46 / $FE / $19 / $FC / $EB / $0A);
  inline($8B / $F8 / $8B / $C2 / $8E / $C0 / $26 / $FF / $6D / $24 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:174A -- InstallDrivers (raw machine-code routine, 6289 bytes) }
procedure InstallDrivers;
begin
  inline($5D / $B8 / $00 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $2A);
  inline($19 / $C7 / $47 / $26 / $1C / $25 / $B8 / $01 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B);
  inline($D8 / $C7 / $47 / $24 / $EA / $1C / $C7 / $47 / $26 / $1C / $25 / $B8 / $02 / $00 / $50 / $9A);
  inline($0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25);
  inline($B8 / $03 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F);
  inline($C7 / $47 / $26 / $1C / $25 / $B8 / $04 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8);
  inline($C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25 / $B8 / $05 / $00 / $50 / $9A / $0A);
  inline($01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25 / $B8);
  inline($06 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7);
  inline($47 / $26 / $1C / $25 / $B8 / $07 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7);
  inline($47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25 / $B8 / $08 / $00 / $50 / $9A / $0A / $01);
  inline($1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $5A / $22 / $C7 / $47 / $26 / $1C / $25 / $B8 / $09);
  inline($00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $22 / $24 / $C7 / $47);
  inline($26 / $1C / $25 / $B8 / $0A / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47);
  inline($24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25 / $B8 / $0B / $00 / $50 / $9A / $0A / $01 / $1C);
  inline($25 / $8B / $D8 / $C7 / $47 / $24 / $09 / $27 / $C7 / $47 / $26 / $1C / $25 / $B8 / $0C / $00);
  inline($50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $09 / $27 / $C7 / $47 / $26);
  inline($1C / $25 / $B8 / $0D / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24);
  inline($09 / $27 / $C7 / $47 / $26 / $1C / $25 / $B8 / $0E / $00 / $50 / $9A / $0A / $01 / $1C / $25);
  inline($8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25 / $B8 / $0F / $00 / $50);
  inline($9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C);
  inline($25 / $B8 / $10 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $35);
  inline($2A / $C7 / $47 / $26 / $1C / $25 / $B8 / $11 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B);
  inline($D8 / $C7 / $47 / $24 / $35 / $2A / $C7 / $47 / $26 / $1C / $25 / $B8 / $12 / $00 / $50 / $9A);
  inline($0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $88 / $1F / $C7 / $47 / $26 / $1C / $25);
  inline($B8 / $13 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $E3 / $2C);
  inline($C7 / $47 / $26 / $1C / $25 / $B8 / $14 / $00 / $50 / $9A / $0A / $01 / $1C / $25 / $8B / $D8);
  inline($C7 / $47 / $24 / $E3 / $2C / $C7 / $47 / $26 / $1C / $25 / $B8 / $15 / $00 / $50 / $9A / $0A);
  inline($01 / $1C / $25 / $8B / $D8 / $C7 / $47 / $24 / $E3 / $2C / $C7 / $47 / $26 / $1C / $25 / $C6);
  inline($06 / DriversInstalled / $01 / $CB / $1E / $2E / $8C / $D8 / $8E / $D8 / $BB / ColorTable / $8A / $46);
  inline($D4 / $D7 / $8A / $E0 / $89 / $46 / $D4 / $8A / $46 / $D2 / $D7 / $8A / $E0 / $89 / $46 / $D2);
  inline($1F / $C7 / $46 / $F0 / $50 / $00 / $8B / $56 / $08 / $B1 / $02 / $D3 / $EA / $8B / $46 / $06);
  inline($D1 / $E8 / $B1 / $04 / $D3 / $E0 / $03 / $D0 / $D1 / $E0 / $D1 / $E0 / $03 / $D0 / $BB / $00);
  inline($20 / $8B / $46 / $06 / $A9 / $01 / $00 / $74 / $05 / $03 / $D3 / $BB / $50 / $E0 / $89 / $5E);
  inline($FC / $89 / $56 / $CC / $8B / $46 / $DC / $D1 / $E0 / $B1 / $07 / $32 / $C8 / $FE / $C1 / $80);
  inline($E1 / $07 / $B5 / $FF / $D2 / $E5 / $32 / $C9 / $89 / $4E / $F6 / $8B / $46 / $DC / $8B / $D8);
  inline($B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74 / $03 / $FF / $46 / $F2);
  inline($8B / $44 / $52 / $89 / $46 / $F4 / $8B / $46 / $08 / $D1 / $E0 / $32 / $E4 / $24 / $07 / $09);
  inline($46 / $F6 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $7E / $CC / $8B / $44 / $50 / $2B / $46);
  inline($F2 / $89 / $46 / $E4 / $8B / $44 / $4E / $8E / $D8 / $8B / $76 / $DE / $8B / $4E / $F6 / $FC);
  inline($8B / $46 / $D6 / $3D / $00 / $00 / $74 / $13 / $3D / $03 / $00 / $75 / $03 / $E9 / $FD / $00);
  inline($3D / $01 / $00 / $75 / $03 / $E9 / $62 / $01 / $E9 / $CB / $01 / $81 / $F9 / $00 / $FF / $75);
  inline($58 / $8B / $4E / $F2 / $57 / $51 / $8A / $04 / $33 / $D2 / $B4 / $08 / $D0 / $E8 / $D1 / $DA);
  inline($D1 / $FA / $FE / $CC / $75 / $F6 / $F7 / $46 / $D0 / $20 / $00 / $74 / $11 / $8B / $C2 / $F7);
  inline($D2 / $26 / $21 / $15 / $23 / $46 / $D4 / $86 / $E0 / $26 / $09 / $05 / $EB / $11 / $8B / $C2);
  inline($23 / $46 / $D4 / $F7 / $D2 / $23 / $56 / $D2 / $0B / $C2 / $86 / $E0 / $26 / $89 / $05 / $46);
  inline($47 / $47 / $E2 / $C2 / $59 / $5F / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $03 / $76);
  inline($E4 / $FF / $4E / $F4 / $75 / $AE / $E9 / $E1 / $01 / $8B / $5E / $F2 / $57 / $53 / $8A / $04);
  inline($33 / $D2 / $B4 / $08 / $D0 / $E8 / $D1 / $DA / $D1 / $FA / $FE / $CC / $75 / $F6 / $F7 / $46);
  inline($D0 / $20 / $00 / $74 / $2F / $8A / $C6 / $32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $05);
  inline($8A / $C2 / $32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $45 / $01 / $23 / $56 / $D4 / $8A);
  inline($C6 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $09);
  inline($45 / $01 / $EB / $2B / $B8 / $00 / $FF / $D3 / $C8 / $26 / $21 / $05 / $26 / $21 / $45 / $01);
  inline($8B / $C2 / $23 / $46 / $D4 / $F7 / $D2 / $23 / $56 / $D2 / $0B / $D0 / $8A / $C6 / $32 / $E4);
  inline($D3 / $C8 / $26 / $09 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $45 / $01 / $46);
  inline($47 / $47 / $4B / $75 / $89 / $5B / $5F / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $03);
  inline($76 / $E4 / $FF / $4E / $F4 / $74 / $03 / $E9 / $72 / $FF / $E9 / $4D / $01 / $8B / $5E / $F2);
  inline($57 / $53 / $8A / $04 / $33 / $D2 / $B4 / $08 / $D0 / $E8 / $D1 / $DA / $D1 / $FA / $FE / $CC);
  inline($75 / $F6 / $F7 / $46 / $D0 / $20 / $00 / $74 / $18 / $23 / $56 / $D4 / $8A / $C6 / $32 / $E4);
  inline($D3 / $C8 / $26 / $31 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $31 / $45 / $01 / $EB);
  inline($1F / $8B / $C2 / $23 / $46 / $D4 / $F7 / $D2 / $23 / $56 / $D2 / $0B / $D0 / $8A / $C6 / $32);
  inline($E4 / $D3 / $C8 / $26 / $31 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $31 / $45 / $01);
  inline($47 / $47 / $4B / $75 / $AD / $5B / $5F / $03 / $76 / $E4 / $03 / $7E / $FC / $81 / $76 / $FC);
  inline($50 / $C0 / $FF / $4E / $F4 / $75 / $99 / $E9 / $E0 / $00 / $8B / $5E / $F2 / $57 / $53 / $8A);
  inline($04 / $33 / $D2 / $B4 / $08 / $D0 / $E8 / $D1 / $DA / $D1 / $FA / $FE / $CC / $75 / $F6 / $F7);
  inline($46 / $D0 / $20 / $00 / $74 / $18 / $23 / $56 / $D4 / $8A / $C6 / $32 / $E4 / $D3 / $C8 / $26);
  inline($21 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $21 / $45 / $01 / $EB / $1F / $8B / $C2);
  inline($23 / $46 / $D4 / $F7 / $D2 / $23 / $56 / $D2 / $0B / $D0 / $8A / $C6 / $32 / $E4 / $D3 / $C8);
  inline($26 / $21 / $05 / $8A / $C2 / $32 / $E4 / $D3 / $C8 / $26 / $21 / $45 / $01 / $47 / $47 / $4B);
  inline($75 / $AD / $5B / $5F / $03 / $76 / $E4 / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $FF);
  inline($4E / $F4 / $75 / $99 / $EB / $74 / $8B / $5E / $F2 / $57 / $53 / $8A / $04 / $33 / $D2 / $B4);
  inline($08 / $D0 / $E8 / $D1 / $DA / $D1 / $FA / $FE / $CC / $75 / $F6 / $F7 / $46 / $D0 / $20 / $00);
  inline($74 / $18 / $23 / $56 / $D4 / $8A / $C6 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $8A / $C2);
  inline($32 / $E4 / $D3 / $C8 / $26 / $09 / $45 / $01 / $EB / $1F / $8B / $C2 / $23 / $46 / $D4 / $F7);
  inline($D2 / $23 / $56 / $D2 / $0B / $D0 / $8A / $C6 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $8A);
  inline($C2 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $45 / $01 / $47 / $47 / $4B / $75 / $AD / $5B / $5F);
  inline($03 / $76 / $E4 / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $FF / $4E / $F4 / $75 / $99);
  inline($F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9 / $A9 / $00 / $8B / $46 / $D8 / $50 / $9A / $9D);
  inline($01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E / $D8 / $F7 / $46 / $D0 / $04 / $00 / $74 / $6F);
  inline($8B / $56 / $08 / $B1 / $02 / $D3 / $EA / $8B / $46 / $06 / $03 / $46 / $CE / $50 / $D1 / $E8);
  inline($B1 / $04 / $D3 / $E0 / $03 / $D0 / $D1 / $E0 / $D1 / $E0 / $03 / $D0 / $58 / $A9 / $01 / $00);
  inline($74 / $04 / $81 / $C2 / $00 / $20 / $8B / $FA / $81 / $F9 / $00 / $FF / $75 / $12 / $8B / $4E);
  inline($F2 / $B8 / $FF / $FF / $23 / $46 / $D4 / $26 / $89 / $05 / $47 / $47 / $E2 / $F3 / $EB / $2F);
  inline($8B / $5E / $F2 / $8B / $4E / $F6 / $BA / $00 / $FF / $D3 / $CA / $B8 / $00 / $FF / $D3 / $C8);
  inline($26 / $21 / $05 / $26 / $21 / $45 / $01 / $BA / $FF / $FF / $23 / $56 / $D4 / $8A / $C6 / $32);
  inline($E4 / $D3 / $C8 / $26 / $09 / $05 / $26 / $09 / $45 / $01 / $47 / $47 / $4B / $75 / $DC / $F7);
  inline($46 / $D0 / $01 / $00 / $74 / $1D / $C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B);
  inline($46 / $08 / $40 / $50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0);
  inline($89 / $44 / $0E / $C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B);
  inline($E5 / $5D / $CA / $06 / $00 / $C7 / $46 / $F8 / $FF / $FF / $83 / $7E / $D4 / $00 / $74 / $0A);
  inline($C7 / $46 / $F8 / $00 / $00 / $C7 / $46 / $D4 / $FF / $FF / $C7 / $46 / $F0 / $50 / $00 / $8B);
  inline($56 / $08 / $B1 / $03 / $D3 / $EA / $8B / $46 / $06 / $D1 / $E8 / $B1 / $04 / $D3 / $E0 / $03);
  inline($D0 / $D1 / $E0 / $D1 / $E0 / $03 / $D0 / $BB / $00 / $20 / $8B / $46 / $06 / $A9 / $01 / $00);
  inline($74 / $05 / $03 / $D3 / $BB / $50 / $E0 / $89 / $5E / $FC / $89 / $56 / $CC / $8B / $46 / $DC);
  inline($B1 / $07 / $32 / $C8 / $FE / $C1 / $80 / $E1 / $07 / $B5 / $FF / $D2 / $E5 / $32 / $C9 / $89);
  inline($4E / $F6 / $8B / $D8 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74);
  inline($03 / $FF / $46 / $F2 / $8B / $44 / $52 / $89 / $46 / $F4 / $8B / $46 / $08 / $32 / $E4 / $24);
  inline($07 / $09 / $46 / $F6 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $7E / $CC / $8B / $44 / $50);
  inline($2B / $46 / $F2 / $89 / $46 / $E4 / $8B / $44 / $4E / $8E / $D8 / $8B / $76 / $DE / $8B / $4E);
  inline($F6 / $FC / $8B / $46 / $D6 / $3D / $00 / $00 / $74 / $13 / $3D / $03 / $00 / $75 / $03 / $E9);
  inline($A6 / $00 / $3D / $01 / $00 / $75 / $03 / $E9 / $C6 / $00 / $E9 / $FF / $00 / $81 / $F9 / $00);
  inline($FF / $75 / $40 / $8B / $4E / $F2 / $57 / $51 / $F7 / $46 / $D0 / $20 / $00 / $74 / $13 / $8A);
  inline($04 / $8A / $E0 / $F6 / $D4 / $26 / $20 / $25 / $32 / $46 / $F8 / $22 / $04 / $26 / $08 / $05);
  inline($EB / $08 / $8A / $04 / $32 / $46 / $F8 / $26 / $88 / $05 / $46 / $47 / $E2 / $DA / $59 / $5F);
  inline($03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $03 / $76 / $E4 / $FF / $4E / $F4 / $75 / $C6);
  inline($E9 / $E9 / $00 / $8B / $5E / $F2 / $BA / $00 / $FF / $D3 / $CA / $57 / $53 / $F7 / $46 / $D0);
  inline($20 / $00 / $74 / $1B / $8A / $04 / $32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $05 / $8A);
  inline($04 / $32 / $46 / $F8 / $22 / $04 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $EB / $0F / $26);
  inline($21 / $15 / $8A / $04 / $32 / $46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $46 / $47);
  inline($4B / $75 / $CA / $5B / $5F / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $03 / $76 / $E4);
  inline($FF / $4E / $F4 / $75 / $B6 / $E9 / $94 / $00 / $8B / $5E / $F2 / $57 / $53 / $AC / $32 / $46);
  inline($F8 / $32 / $E4 / $D3 / $C8 / $26 / $31 / $05 / $47 / $4B / $75 / $F1 / $5B / $5F / $03 / $76);
  inline($E4 / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $FF / $4E / $F4 / $75 / $DD / $EB / $6C);
  inline($F6 / $D5 / $8B / $5E / $F2 / $4B / $57 / $85 / $DB / $74 / $11 / $53 / $AC / $32 / $46 / $F8);
  inline($B4 / $FF / $D3 / $C8 / $26 / $21 / $05 / $47 / $4B / $75 / $F1 / $5B / $AC / $32 / $46 / $F8);
  inline($22 / $C5 / $B4 / $FF / $D3 / $C8 / $26 / $21 / $05 / $03 / $76 / $E4 / $5F / $03 / $7E / $FC);
  inline($81 / $76 / $FC / $50 / $C0 / $FF / $4E / $F4 / $75 / $CC / $EB / $30 / $8B / $5E / $F2 / $57);
  inline($53 / $AC / $32 / $46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $47 / $4B / $75 / $F1);
  inline($03 / $76 / $E4 / $5B / $5F / $03 / $7E / $FC / $81 / $76 / $FC / $50 / $C0 / $FF / $4E / $F4);
  inline($75 / $DD / $F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9 / $A5 / $00 / $8B / $46 / $D8 / $50);
  inline($9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E / $D8 / $F7 / $46 / $D0 / $04 / $00);
  inline($74 / $6B / $8B / $56 / $08 / $B1 / $03 / $D3 / $EA / $8B / $46 / $06 / $03 / $46 / $CE / $50);
  inline($D1 / $E8 / $B1 / $04 / $D3 / $E0 / $03 / $D0 / $D1 / $E0 / $D1 / $E0 / $03 / $D0 / $58 / $A9);
  inline($01 / $00 / $74 / $04 / $81 / $C2 / $00 / $20 / $8B / $FA / $81 / $F9 / $00 / $FF / $75 / $17);
  inline($8B / $4E / $F2 / $B0 / $FF / $8A / $E0 / $F6 / $D4 / $26 / $20 / $25 / $32 / $46 / $F8 / $26);
  inline($08 / $05 / $47 / $E2 / $EE / $EB / $26 / $8B / $5E / $F2 / $8B / $4E / $F6 / $BA / $00 / $FF);
  inline($D3 / $CA / $B0 / $FF / $32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $05 / $B0 / $FF / $32);
  inline($46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $47 / $4B / $75 / $E5 / $F7 / $46 / $D0);
  inline($01 / $00 / $74 / $1D / $C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46 / $08);
  inline($40 / $50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89 / $44);
  inline($0E / $C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B / $E5 / $5D);
  inline($CA / $06 / $00 / $26 / $8B / $45 / $18 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F0 / $B0 / $02);
  inline($B4 / $0F / $BA / $C4 / $03 / $EF / $26 / $8B / $45 / $20 / $8B / $5E / $CA / $F7 / $E3 / $8B);
  inline($D0 / $8B / $46 / $08 / $B1 / $03 / $D3 / $E8 / $03 / $D0 / $8B / $46 / $06 / $83 / $7E / $F0);
  inline($50 / $74 / $14 / $83 / $7E / $F0 / $64 / $74 / $1C / $B1 / $03 / $D3 / $E0 / $03 / $D0 / $D1);
  inline($E0 / $D1 / $E0 / $03 / $D0 / $EB / $20 / $B1 / $04 / $D3 / $E0 / $03 / $D0 / $D1 / $E0 / $D1);
  inline($E0 / $03 / $D0 / $EB / $12 / $D1 / $E0 / $D1 / $E0 / $03 / $D0 / $D1 / $E0 / $D1 / $E0 / $D1);
  inline($E0 / $03 / $D0 / $D1 / $E0 / $03 / $D0 / $89 / $56 / $CC / $8B / $46 / $DC / $B1 / $07 / $32);
  inline($C8 / $FE / $C1 / $80 / $E1 / $07 / $B5 / $FF / $D2 / $E5 / $32 / $C9 / $89 / $4E / $F6 / $8B);
  inline($D8 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74 / $03 / $FF / $46);
  inline($F2 / $8B / $44 / $50 / $89 / $46 / $EE / $2B / $46 / $F2 / $89 / $46 / $E4 / $8B / $44 / $52);
  inline($89 / $46 / $F4 / $8B / $46 / $08 / $32 / $E4 / $34 / $07 / $FE / $C0 / $24 / $07 / $09 / $46);
  inline($F6 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $7E / $CC / $8B / $5E / $D6 / $B1 / $03 / $D3);
  inline($E3 / $B0 / $03 / $8A / $E3 / $BA / $CE / $03 / $EF / $B0 / $05 / $B4 / $0A / $BA / $CE / $03);
  inline($EF / $B0 / $07 / $B4 / $00 / $BA / $CE / $03 / $EF / $8B / $44 / $4E / $8E / $D8 / $8B / $76);
  inline($DE / $8B / $4E / $F6 / $FC / $81 / $F9 / $00 / $FF / $74 / $02 / $EB / $37 / $8B / $4E / $F2);
  inline($8A / $7E / $D4 / $8A / $5E / $D2 / $BA / $CE / $03 / $B0 / $08 / $57 / $51 / $8A / $24 / $EF);
  inline($26 / $20 / $3D / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $F6 / $D4 / $EF / $26 / $20 / $1D);
  inline($46 / $47 / $E2 / $E9 / $59 / $5F / $03 / $76 / $E4 / $03 / $7E / $F0 / $FF / $4E / $F4 / $75);
  inline($DA / $E9 / $D3 / $00 / $BB / $FF / $00 / $8A / $C5 / $98 / $83 / $7E / $F2 / $01 / $75 / $06);
  inline($8A / $DD / $8A / $E5 / $32 / $C0 / $D3 / $E0 / $D3 / $E3 / $88 / $66 / $E2 / $88 / $46 / $E0);
  inline($88 / $7E / $F6 / $8B / $5E / $F2 / $BA / $CE / $03 / $B0 / $08 / $57 / $56 / $53 / $AD / $4E);
  inline($84 / $C9 / $75 / $05 / $4B / $75 / $29 / $EB / $4F / $D3 / $C0 / $53 / $8A / $7E / $D4 / $8A);
  inline($5E / $D2 / $50 / $B0 / $08 / $22 / $66 / $F6 / $EF / $26 / $20 / $3D / $F7 / $46 / $D0 / $20);
  inline($00 / $75 / $09 / $F6 / $D4 / $22 / $66 / $F6 / $EF / $26 / $20 / $1D / $58 / $5B / $47 / $4B);
  inline($4B / $7E / $25 / $53 / $8A / $7E / $D4 / $8A / $5E / $D2 / $86 / $E0 / $B0 / $08 / $EF / $26);
  inline($20 / $3D / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $F6 / $D4 / $EF / $26 / $20 / $1D / $5B);
  inline($47 / $AD / $4E / $D3 / $C0 / $4B / $75 / $DB / $8A / $7E / $D4 / $8A / $5E / $D2 / $50 / $86);
  inline($E0 / $22 / $66 / $E2 / $B0 / $08 / $EF / $26 / $20 / $3D / $F7 / $46 / $D0 / $20 / $00 / $75);
  inline($09 / $F6 / $D4 / $22 / $66 / $E2 / $EF / $26 / $20 / $1D / $58 / $22 / $66 / $E0 / $B0 / $08);
  inline($EF / $26 / $20 / $7D / $01 / $F7 / $46 / $D0 / $20 / $00 / $75 / $0A / $F6 / $D4 / $22 / $66);
  inline($E0 / $EF / $26 / $20 / $5D / $01 / $5B / $5E / $5F / $03 / $76 / $EE / $03 / $7E / $F0 / $FF);
  inline($4E / $F4 / $74 / $03 / $E9 / $54 / $FF / $F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9 / $A3);
  inline($00 / $8B / $46 / $D8 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E / $D8);
  inline($F7 / $46 / $D0 / $04 / $00 / $74 / $69 / $8B / $46 / $CE / $F7 / $66 / $F0 / $8B / $7E / $CC);
  inline($03 / $F8 / $81 / $7E / $F6 / $00 / $FF / $74 / $02 / $EB / $16 / $8B / $4E / $F2 / $8A / $7E);
  inline($D4 / $B0 / $08 / $B4 / $FF / $BA / $CE / $03 / $EF / $26 / $20 / $3D / $47 / $E2 / $FA / $EB);
  inline($3F / $8B / $4E / $F2 / $8B / $5E / $F6 / $8A / $7E / $D4 / $BA / $CE / $03 / $B0 / $08 / $B4);
  inline($FF / $84 / $DB / $75 / $05 / $49 / $75 / $0D / $EB / $15 / $50 / $22 / $66 / $F6 / $EF / $26);
  inline($20 / $3D / $58 / $47 / $49 / $49 / $7E / $07 / $EF / $26 / $20 / $3D / $47 / $E2 / $F9 / $50);
  inline($22 / $66 / $E2 / $EF / $26 / $20 / $3D / $58 / $22 / $66 / $E0 / $EF / $26 / $20 / $7D / $01);
  inline($F7 / $46 / $D0 / $01 / $00 / $74 / $1D / $C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50);
  inline($8B / $46 / $08 / $40 / $50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46);
  inline($D0 / $89 / $44 / $0E / $B0 / $02 / $B4 / $0F / $BA / $C4 / $03 / $EF / $BA / $CE / $03 / $B0);
  inline($08 / $B4 / $FF / $EF / $B0 / $03 / $B4 / $00 / $EF / $B0 / $05 / $B4 / $00 / $EF / $B0 / $07);
  inline($B4 / $0F / $EF / $C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B);
  inline($E5 / $5D / $CA / $06 / $00 / $26 / $8B / $45 / $18 / $89 / $46 / $F0 / $8B / $46 / $06 / $86);
  inline($E0 / $8B / $D0 / $D1 / $E8 / $D1 / $E8 / $03 / $D0 / $8B / $46 / $08 / $03 / $D0 / $8B / $46);
  inline($DC / $8B / $D8 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74 / $03);
  inline($FF / $46 / $F2 / $8B / $44 / $52 / $89 / $46 / $F4 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B);
  inline($FA / $8B / $5E / $F0 / $2B / $5E / $DC / $8B / $54 / $50 / $2B / $56 / $F2 / $8B / $44 / $4E);
  inline($8E / $D8 / $8B / $76 / $DE / $FC / $8B / $46 / $D6 / $3D / $00 / $00 / $74 / $0D / $3D / $03);
  inline($00 / $74 / $45 / $3D / $01 / $00 / $74 / $7C / $E9 / $B5 / $00 / $8B / $4E / $DC / $51 / $83);
  inline($F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72);
  inline($0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $88 / $05 / $47 / $E2);
  inline($E9 / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $D2 / $03 / $F2 / $03 / $FB);
  inline($FF / $4E / $F4 / $75 / $C6 / $E9 / $B2 / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76);
  inline($03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46);
  inline($D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $30 / $05 / $47 / $E2 / $E9 / $59 / $83);
  inline($F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $D2 / $03 / $F2 / $03 / $FB / $FF / $4E / $F4);
  inline($75 / $C6 / $EB / $76 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00);
  inline($AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75);
  inline($06 / $8A / $46 / $D2 / $26 / $20 / $05 / $47 / $E2 / $E9 / $59 / $83 / $F9 / $08 / $76 / $05);
  inline($83 / $E9 / $08 / $EB / $D2 / $03 / $F2 / $03 / $FB / $FF / $4E / $F4 / $75 / $C6 / $EB / $3A);
  inline($8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A);
  inline($46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2);
  inline($26 / $08 / $05 / $47 / $E2 / $E9 / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB);
  inline($D2 / $03 / $F2 / $03 / $FB / $FF / $4E / $F4 / $75 / $C6 / $F7 / $46 / $D0 / $05 / $00 / $75);
  inline($02 / $EB / $58 / $8B / $46 / $D8 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2);
  inline($8E / $D8 / $F7 / $46 / $D0 / $04 / $00 / $74 / $1E / $8B / $46 / $06 / $03 / $46 / $CE / $86);
  inline($E0 / $8B / $F8 / $D1 / $E8 / $D1 / $E8 / $03 / $F8 / $8B / $46 / $08 / $03 / $F8 / $8B / $4E);
  inline($DC / $8A / $46 / $D4 / $AA / $E2 / $FD / $F7 / $46 / $D0 / $01 / $00 / $74 / $1D / $C7 / $44);
  inline($0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46 / $08 / $40 / $50 / $8B / $46 / $06 / $50);
  inline($9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89 / $44 / $0E / $C7 / $46 / $FE / $00 / $00);
  inline($8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B / $E5 / $5D / $CA / $06 / $00 / $C7 / $46 / $F8);
  inline($FF / $FF / $83 / $7E / $D4 / $00 / $74 / $0A / $C7 / $46 / $F8 / $00 / $00 / $C7 / $46 / $D4);
  inline($FF / $FF / $C7 / $46 / $F0 / $5A / $00 / $8B / $46 / $06 / $32 / $E4 / $24 / $03 / $C6 / $46);
  inline($FA / $04 / $28 / $46 / $FA / $26 / $8B / $45 / $20 / $8B / $5E / $CA / $F7 / $E3 / $8B / $C8);
  inline($8B / $46 / $06 / $8B / $5E / $08 / $D1 / $E8 / $D1 / $DB / $D1 / $E8 / $D1 / $DB / $D1 / $EB);
  inline($B4 / $5A / $F6 / $E4 / $03 / $D8 / $03 / $CB / $8B / $D1 / $89 / $56 / $CC / $8B / $46 / $DC);
  inline($8A / $C8 / $80 / $F1 / $07 / $FE / $C1 / $80 / $E1 / $07 / $B5 / $FF / $D2 / $E5 / $32 / $C9);
  inline($89 / $4E / $F6 / $8B / $D8 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3);
  inline($74 / $03 / $FF / $46 / $F2 / $8B / $44 / $52 / $89 / $46 / $F4 / $8B / $46 / $08 / $32 / $E4);
  inline($24 / $07 / $09 / $46 / $F6 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $7E / $CC / $8B / $44);
  inline($50 / $2B / $46 / $F2 / $89 / $46 / $E4 / $8B / $44 / $4E / $8E / $D8 / $8B / $76 / $DE / $8B);
  inline($4E / $F6 / $FC / $8B / $46 / $D6 / $3D / $00 / $00 / $74 / $13 / $3D / $03 / $00 / $75 / $03);
  inline($E9 / $B8 / $00 / $3D / $01 / $00 / $75 / $03 / $E9 / $E1 / $00 / $E9 / $23 / $01 / $81 / $F9);
  inline($00 / $FF / $75 / $49 / $8B / $4E / $F2 / $57 / $51 / $F7 / $46 / $D0 / $20 / $00 / $74 / $13);
  inline($8A / $04 / $8A / $E0 / $F6 / $D4 / $26 / $20 / $25 / $32 / $46 / $F8 / $22 / $04 / $26 / $08);
  inline($05 / $EB / $08 / $8A / $04 / $32 / $46 / $F8 / $26 / $88 / $05 / $46 / $47 / $E2 / $DA / $59);
  inline($5F / $03 / $76 / $E4 / $81 / $C7 / $00 / $20 / $FE / $4E / $FA / $75 / $08 / $81 / $EF / $A6);
  inline($7F / $C6 / $46 / $FA / $04 / $FF / $4E / $F4 / $75 / $BD / $E9 / $0D / $01 / $8B / $5E / $F2);
  inline($BA / $00 / $FF / $D3 / $CA / $57 / $53 / $F7 / $46 / $D0 / $20 / $00 / $74 / $1B / $8A / $04);
  inline($32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $05 / $8A / $04 / $32 / $46 / $F8 / $22 / $04);
  inline($32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $EB / $0F / $26 / $21 / $15 / $8A / $04 / $32 / $46);
  inline($F8 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $46 / $47 / $4B / $75 / $CA / $5B / $5F / $03);
  inline($76 / $E4 / $81 / $C7 / $00 / $20 / $FE / $4E / $FA / $75 / $08 / $81 / $EF / $A6 / $7F / $C6);
  inline($46 / $FA / $04 / $FF / $4E / $F4 / $75 / $AD / $E9 / $AF / $00 / $8B / $5E / $F2 / $57 / $53);
  inline($AC / $32 / $46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $31 / $05 / $47 / $4B / $75 / $F1 / $5B);
  inline($5F / $03 / $76 / $E4 / $81 / $C7 / $00 / $20 / $FE / $4E / $FA / $75 / $08 / $81 / $EF / $A6);
  inline($7F / $C6 / $46 / $FA / $04 / $FF / $4E / $F4 / $75 / $D4 / $EB / $7E / $F6 / $D5 / $8B / $5E);
  inline($F2 / $4B / $57 / $85 / $DB / $74 / $11 / $53 / $AC / $32 / $46 / $F8 / $B4 / $FF / $D3 / $C8);
  inline($26 / $21 / $05 / $47 / $4B / $75 / $F1 / $5B / $AC / $32 / $46 / $F8 / $22 / $C5 / $B4 / $FF);
  inline($D3 / $C8 / $26 / $21 / $05 / $03 / $76 / $E4 / $5F / $81 / $C7 / $00 / $20 / $FE / $4E / $FA);
  inline($75 / $08 / $81 / $EF / $A6 / $7F / $C6 / $46 / $FA / $04 / $FF / $4E / $F4 / $75 / $C3 / $EB);
  inline($39 / $8B / $5E / $F2 / $57 / $53 / $AC / $32 / $46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $09);
  inline($05 / $47 / $4B / $75 / $F1 / $03 / $76 / $E4 / $5B / $5F / $81 / $C7 / $00 / $20 / $FE / $4E);
  inline($FA / $75 / $08 / $81 / $EF / $A6 / $7F / $C6 / $46 / $FA / $04 / $FF / $4E / $F4 / $75 / $D4);
  inline($F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9 / $B8 / $00 / $8B / $46 / $D8 / $50 / $9A / $9D);
  inline($01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E / $D8 / $F7 / $46 / $D0 / $04 / $00 / $74 / $7E);
  inline($8B / $46 / $06 / $03 / $46 / $CE / $32 / $E4 / $24 / $03 / $C6 / $46 / $FA / $04 / $28 / $46);
  inline($FA / $26 / $8B / $45 / $20 / $8B / $5E / $CA / $F7 / $E3 / $8B / $C8 / $8B / $46 / $06 / $03);
  inline($46 / $CE / $8B / $5E / $08 / $D1 / $E8 / $D1 / $DB / $D1 / $E8 / $D1 / $DB / $D1 / $EB / $B4);
  inline($5A / $F6 / $E4 / $03 / $D8 / $03 / $CB / $8B / $D1 / $8B / $FA / $81 / $F9 / $00 / $FF / $75);
  inline($17 / $8B / $4E / $F2 / $B0 / $FF / $8A / $E0 / $F6 / $D4 / $26 / $20 / $25 / $32 / $46 / $F8);
  inline($26 / $08 / $05 / $47 / $E2 / $EE / $EB / $26 / $8B / $5E / $F2 / $8B / $4E / $F6 / $BA / $00);
  inline($FF / $D3 / $CA / $B0 / $FF / $32 / $E4 / $D3 / $C8 / $F7 / $D0 / $26 / $21 / $05 / $B0 / $FF);
  inline($32 / $46 / $F8 / $32 / $E4 / $D3 / $C8 / $26 / $09 / $05 / $47 / $4B / $75 / $E5 / $F7 / $46);
  inline($D0 / $01 / $00 / $74 / $1D / $C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46);
  inline($08 / $40 / $50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89);
  inline($44 / $0E / $C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B / $E5);
  inline($5D / $CA / $06 / $00 / $26 / $8B / $45 / $18 / $89 / $46 / $F0 / $8B / $46 / $F0 / $8B / $5E);
  inline($06 / $F7 / $E3 / $8B / $5E / $08 / $03 / $C3 / $83 / $D2 / $00 / $88 / $56 / $EC / $8B / $D0);
  inline($8B / $46 / $DC / $8B / $D8 / $B1 / $03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3);
  inline($74 / $03 / $FF / $46 / $F2 / $8B / $44 / $52 / $89 / $46 / $F4 / $26 / $8B / $45 / $1E / $8E);
  inline($C0 / $8B / $FA / $50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A);
  inline($C4 / $0C / $40 / $BA / $CD / $03 / $EE / $58 / $8B / $5E / $F0 / $2B / $5E / $DC / $8B / $54);
  inline($50 / $2B / $56 / $F2 / $8B / $44 / $4E / $8E / $D8 / $8B / $76 / $DE / $FC / $8B / $46 / $D6);
  inline($3D / $00 / $00 / $74 / $13 / $3D / $03 / $00 / $75 / $03 / $E9 / $80 / $00 / $3D / $01 / $00);
  inline($75 / $03 / $E9 / $ED / $00 / $E9 / $5E / $01 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76);
  inline($03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46);
  inline($D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $88 / $05 / $47 / $75 / $1A / $FE / $46);
  inline($EC / $52 / $50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4);
  inline($0C / $40 / $BA / $CD / $03 / $EE / $58 / $5A / $E2 / $CD / $59 / $83 / $F9 / $08 / $76 / $05);
  inline($83 / $E9 / $08 / $EB / $B6 / $03 / $F2 / $03 / $FB / $73 / $1A / $FE / $46 / $EC / $52 / $50);
  inline($8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40 / $BA);
  inline($CD / $03 / $EE / $58 / $5A / $FF / $4E / $F4 / $75 / $8E / $E9 / $5B / $01 / $8B / $4E / $DC);
  inline($51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0);
  inline($E4 / $72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $30 / $05);
  inline($47 / $75 / $1A / $FE / $46 / $EC / $52 / $50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0);
  inline($E4 / $D0 / $E4 / $0A / $C4 / $0C / $40 / $BA / $CD / $03 / $EE / $58 / $5A / $E2 / $CD / $59);
  inline($83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $B6 / $03 / $F2 / $03 / $FB / $73 / $1A);
  inline($FE / $46 / $EC / $52 / $50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4);
  inline($0A / $C4 / $0C / $40 / $BA / $CD / $03 / $EE / $58 / $5A / $FF / $4E / $F4 / $75 / $8E / $E9);
  inline($E6 / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A);
  inline($E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A);
  inline($46 / $D2 / $26 / $20 / $05 / $47 / $75 / $1A / $FE / $46 / $EC / $52 / $50 / $8A / $46 / $EC);
  inline($8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40 / $BA / $CD / $03 / $EE);
  inline($58 / $5A / $E2 / $CD / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $B6 / $03);
  inline($F2 / $03 / $FB / $73 / $1A / $FE / $46 / $EC / $52 / $50 / $8A / $46 / $EC / $8A / $E0 / $D0);
  inline($E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40 / $BA / $CD / $03 / $EE / $58 / $5A / $FF);
  inline($4E / $F4 / $75 / $8E / $EB / $72 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9);
  inline($08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0 / $20);
  inline($00 / $75 / $06 / $8A / $46 / $D2 / $26 / $08 / $05 / $47 / $73 / $1A / $FE / $46 / $EC / $52);
  inline($50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40);
  inline($BA / $CD / $03 / $EE / $58 / $5A / $E2 / $CD / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9);
  inline($08 / $EB / $B6 / $03 / $F2 / $03 / $FB / $73 / $1A / $FE / $46 / $EC / $52 / $50 / $8A / $46);
  inline($EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40 / $BA / $CD / $03);
  inline($EE / $58 / $5A / $FF / $4E / $F4 / $75 / $8E / $F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9);
  inline($8F / $00 / $8B / $46 / $D8 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E);
  inline($D8 / $F7 / $46 / $D0 / $04 / $00 / $74 / $55 / $8B / $46 / $F0 / $8B / $5E / $06 / $03 / $5E);
  inline($CE / $F7 / $E3 / $8B / $5E / $08 / $03 / $C3 / $83 / $D2 / $00 / $88 / $56 / $EC / $8B / $F8);
  inline($50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40);
  inline($BA / $CD / $03 / $EE / $58 / $8B / $4E / $DC / $8A / $46 / $D4 / $26 / $88 / $05 / $47 / $73);
  inline($1A / $FE / $46 / $EC / $52 / $50 / $8A / $46 / $EC / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0);
  inline($E4 / $0A / $C4 / $0C / $40 / $BA / $CD / $03 / $EE / $58 / $5A / $E2 / $DE / $F7 / $46 / $D0);
  inline($01 / $00 / $74 / $1D / $C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46 / $08);
  inline($40 / $50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89 / $44);
  inline($0E / $50 / $B0 / $00 / $8A / $E0 / $D0 / $E4 / $D0 / $E4 / $D0 / $E4 / $0A / $C4 / $0C / $40);
  inline($BA / $CD / $03 / $EE / $58 / $C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07);
  inline($1F / $8B / $E5 / $5D / $CA / $06 / $00 / $53 / $52 / $8A / $7E / $EC / $80 / $C7 / $05 / $88);
  inline($7E / $EC / $B0 / $09 / $8A / $E7 / $BA / $CE / $03 / $EF / $5A / $5B / $8B / $7E / $08 / $CB);
  inline($26 / $8B / $45 / $18 / $89 / $46 / $F0 / $8B / $46 / $06 / $8B / $D8 / $B1 / $05 / $D3 / $EB);
  inline($88 / $5E / $EC / $D3 / $E3 / $2B / $C3 / $86 / $E0 / $D1 / $E0 / $8B / $D0 / $D1 / $E8 / $D1);
  inline($E8 / $03 / $D0 / $8B / $46 / $08 / $03 / $D0 / $8B / $46 / $DC / $8B / $D8 / $B1 / $03 / $D3);
  inline($E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74 / $03 / $FF / $46 / $F2 / $8B / $44 / $52);
  inline($89 / $46 / $F4 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $FA / $B0 / $0F / $B4 / $05 / $BA);
  inline($CE / $03 / $EF / $8A / $46 / $EC / $8A / $E0 / $D0 / $E0 / $D0 / $E0 / $02 / $C4 / $88 / $46);
  inline($EC / $B0 / $09 / $8A / $66 / $EC / $BA / $CE / $03 / $EF / $8B / $5E / $F0 / $2B / $5E / $DC);
  inline($8B / $54 / $50 / $2B / $56 / $F2 / $8B / $44 / $4E / $8E / $D8 / $8B / $76 / $DE / $FC / $8B);
  inline($46 / $D6 / $3D / $00 / $00 / $74 / $10 / $3D / $03 / $00 / $74 / $53 / $3D / $01 / $00 / $75);
  inline($03 / $E9 / $95 / $00 / $E9 / $DB / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03);
  inline($B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0D / $F7 / $46 / $D0);
  inline($20 / $00 / $74 / $03 / $47 / $EB / $04 / $8A / $46 / $D2 / $AA / $E2 / $E9 / $59 / $83 / $F9);
  inline($08 / $76 / $05 / $83 / $E9 / $08 / $EB / $D2 / $03 / $F2 / $03 / $FB / $81 / $FF / $00 / $50);
  inline($72 / $05 / $9A / $1C / $2A / $1C / $25 / $FF / $4E / $F4 / $75 / $BB / $E9 / $DA / $00 / $8B);
  inline($4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46);
  inline($D4 / $D0 / $E4 / $72 / $0C / $F7 / $46 / $D0 / $20 / $00 / $75 / $02 / $EB / $06 / $8A / $46);
  inline($D2 / $26 / $30 / $05 / $47 / $E2 / $E7 / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08);
  inline($EB / $D0 / $03 / $F2 / $03 / $FB / $81 / $FF / $00 / $50 / $72 / $05 / $9A / $1C / $2A / $1C);
  inline($25 / $FF / $4E / $F4 / $75 / $B9 / $E9 / $90 / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08);
  inline($76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0C / $F7);
  inline($46 / $D0 / $20 / $00 / $75 / $02 / $EB / $06 / $8A / $46 / $D2 / $26 / $20 / $05 / $47 / $E2);
  inline($E7 / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $D0 / $03 / $F2 / $03 / $FB);
  inline($81 / $FF / $00 / $50 / $72 / $05 / $9A / $1C / $2A / $1C / $25 / $FF / $4E / $F4 / $75 / $B9);
  inline($EB / $47 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A);
  inline($E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0C / $F7 / $46 / $D0 / $20 / $00 / $75 / $02 / $EB);
  inline($06 / $8A / $46 / $D2 / $26 / $08 / $05 / $47 / $E2 / $E7 / $59 / $83 / $F9 / $08 / $76 / $05);
  inline($83 / $E9 / $08 / $EB / $D0 / $03 / $F2 / $03 / $FB / $81 / $FF / $00 / $50 / $72 / $05 / $9A);
  inline($1C / $2A / $1C / $25 / $FF / $4E / $F4 / $75 / $B9 / $F7 / $46 / $D0 / $05 / $00 / $75 / $02);
  inline($EB / $7A / $8B / $46 / $D8 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E);
  inline($D8 / $F7 / $46 / $D0 / $04 / $00 / $74 / $40 / $8B / $46 / $06 / $03 / $46 / $CE / $8B / $D8);
  inline($B1 / $05 / $D3 / $EB / $53 / $8A / $FB / $D0 / $E3 / $D0 / $E3 / $02 / $DF / $88 / $5E / $EC);
  inline($5B / $D3 / $E3 / $2B / $C3 / $86 / $E0 / $D1 / $E0 / $8B / $F8 / $D1 / $E8 / $D1 / $E8 / $03);
  inline($F8 / $8B / $46 / $08 / $03 / $F8 / $B0 / $09 / $8A / $66 / $EC / $BA / $CE / $03 / $EF / $8B);
  inline($4E / $DC / $8A / $46 / $D4 / $AA / $E2 / $FD / $F7 / $46 / $D0 / $01 / $00 / $74 / $1D / $C7);
  inline($44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46 / $08 / $40 / $50 / $8B / $46 / $06);
  inline($50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89 / $44 / $0E / $C7 / $46 / $FE / $00);
  inline($00 / $B0 / $09 / $B4 / $00 / $BA / $CE / $03 / $EF / $B0 / $0F / $B4 / $00 / $BA / $CE / $03);
  inline($EF / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B / $E5 / $5D / $CA / $06 / $00 / $FE / $46);
  inline($EC / $52 / $50 / $53 / $8A / $7E / $EC / $8A / $DF / $80 / $E3 / $01 / $B0 / $F9 / $8A / $E3);
  inline($BA / $C4 / $03 / $EF / $8A / $DF / $80 / $E3 / $02 / $D0 / $E3 / $D0 / $E3 / $D0 / $E3 / $D0);
  inline($E3 / $BA / $CC / $03 / $EC / $24 / $DF / $0A / $D8 / $8A / $C3 / $BA / $C2 / $03 / $EE / $B0);
  inline($F6 / $BA / $C4 / $03 / $EE / $42 / $EC / $8A / $DF / $D0 / $EB / $D0 / $EB / $80 / $C3 / $07);
  inline($F6 / $D3 / $80 / $E3 / $05 / $24 / $F0 / $0A / $C3 / $EE / $5B / $58 / $5A / $CB / $26 / $8B);
  inline($45 / $18 / $89 / $46 / $F0 / $8B / $46 / $F0 / $8B / $5E / $06 / $F7 / $E3 / $8B / $5E / $08);
  inline($03 / $C3 / $83 / $D2 / $00 / $88 / $56 / $EC / $8B / $D0 / $8B / $46 / $DC / $8B / $D8 / $B1);
  inline($03 / $D3 / $E8 / $89 / $46 / $F2 / $D3 / $E0 / $3B / $C3 / $74 / $03 / $FF / $46 / $F2 / $8B);
  inline($44 / $52 / $89 / $46 / $F4 / $26 / $8B / $45 / $1E / $8E / $C0 / $8B / $FA / $B0 / $06 / $B4);
  inline($EA / $BA / $C4 / $03 / $EF / $50 / $53 / $8A / $7E / $EC / $8A / $DF / $80 / $E3 / $01 / $B0);
  inline($F9 / $8A / $E3 / $BA / $C4 / $03 / $EF / $8A / $DF / $80 / $E3 / $02 / $D0 / $E3 / $D0 / $E3);
  inline($D0 / $E3 / $D0 / $E3 / $BA / $CC / $03 / $EC / $24 / $DF / $0A / $D8 / $8A / $C3 / $BA / $C2);
  inline($03 / $EE / $B0 / $F6 / $BA / $C4 / $03 / $EE / $42 / $EC / $8A / $DF / $D0 / $EB / $D0 / $EB);
  inline($80 / $C3 / $07 / $F6 / $D3 / $80 / $E3 / $05 / $24 / $F0 / $0A / $C3 / $EE / $5B / $58 / $8B);
  inline($5E / $F0 / $2B / $5E / $DC / $8B / $54 / $50 / $2B / $56 / $F2 / $8B / $44 / $4E / $8E / $D8);
  inline($8B / $76 / $DE / $FC / $8B / $46 / $D6 / $3D / $00 / $00 / $74 / $10 / $3D / $03 / $00 / $74);
  inline($56 / $3D / $01 / $00 / $75 / $03 / $E9 / $99 / $00 / $E9 / $E0 / $00 / $8B / $4E / $DC / $51);
  inline($83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4);
  inline($72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $88 / $05 / $47);
  inline($75 / $05 / $9A / $93 / $2C / $1C / $25 / $E2 / $E2 / $59 / $83 / $F9 / $08 / $76 / $05 / $83);
  inline($E9 / $08 / $EB / $CB / $03 / $F2 / $03 / $FB / $73 / $05 / $9A / $93 / $2C / $1C / $25 / $FF);
  inline($4E / $F4 / $75 / $B8 / $E9 / $DD / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03);
  inline($B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0);
  inline($20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $30 / $05 / $47 / $75 / $05 / $9A / $93 / $2C);
  inline($1C / $25 / $E2 / $E2 / $59 / $83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $CB / $03);
  inline($F2 / $03 / $FB / $73 / $05 / $9A / $93 / $2C / $1C / $25 / $FF / $4E / $F4 / $75 / $B8 / $E9);
  inline($92 / $00 / $8B / $4E / $DC / $51 / $83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A);
  inline($E0 / $8A / $46 / $D4 / $D0 / $E4 / $72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A);
  inline($46 / $D2 / $26 / $20 / $05 / $47 / $75 / $05 / $9A / $93 / $2C / $1C / $25 / $E2 / $E2 / $59);
  inline($83 / $F9 / $08 / $76 / $05 / $83 / $E9 / $08 / $EB / $CB / $03 / $F2 / $03 / $FB / $73 / $05);
  inline($9A / $93 / $2C / $1C / $25 / $FF / $4E / $F4 / $75 / $B8 / $EB / $48 / $8B / $4E / $DC / $51);
  inline($83 / $F9 / $08 / $76 / $03 / $B9 / $08 / $00 / $AC / $8A / $E0 / $8A / $46 / $D4 / $D0 / $E4);
  inline($72 / $0A / $F7 / $46 / $D0 / $20 / $00 / $75 / $06 / $8A / $46 / $D2 / $26 / $08 / $05 / $47);
  inline($73 / $05 / $9A / $93 / $2C / $1C / $25 / $E2 / $E2 / $59 / $83 / $F9 / $08 / $76 / $05 / $83);
  inline($E9 / $08 / $EB / $CB / $03 / $F2 / $03 / $FB / $73 / $05 / $9A / $93 / $2C / $1C / $25 / $FF);
  inline($4E / $F4 / $75 / $B8 / $F7 / $46 / $D0 / $05 / $00 / $75 / $03 / $E9 / $B1 / $00 / $8B / $46);
  inline($D8 / $50 / $9A / $9D / $01 / $1C / $25 / $8B / $F3 / $8B / $C2 / $8E / $D8 / $F7 / $46 / $D0);
  inline($04 / $00 / $74 / $75 / $8B / $46 / $F0 / $8B / $5E / $06 / $03 / $5E / $CE / $F7 / $E3 / $8B);
  inline($5E / $08 / $03 / $C3 / $83 / $D2 / $00 / $88 / $56 / $EC / $8B / $F8 / $50 / $53 / $8A / $7E);
  inline($EC / $8A / $DF / $80 / $E3 / $01 / $B0 / $F9 / $8A / $E3 / $BA / $C4 / $03 / $EF / $8A / $DF);
  inline($80 / $E3 / $02 / $D0 / $E3 / $D0 / $E3 / $D0 / $E3 / $D0 / $E3 / $BA / $CC / $03 / $EC / $24);
  inline($DF / $0A / $D8 / $8A / $C3 / $BA / $C2 / $03 / $EE / $B0 / $F6 / $BA / $C4 / $03 / $EE / $42);
  inline($EC / $8A / $DF / $D0 / $EB / $D0 / $EB / $80 / $C3 / $07 / $F6 / $D3 / $80 / $E3 / $05 / $24);
  inline($F0 / $0A / $C3 / $EE / $5B / $58 / $8B / $4E / $DC / $8A / $46 / $D4 / $26 / $88 / $05 / $47);
  inline($73 / $05 / $9A / $93 / $2C / $1C / $25 / $E2 / $F3 / $F7 / $46 / $D0 / $01 / $00 / $74 / $1F);
  inline($C7 / $44 / $0E / $20 / $00 / $8B / $46 / $0A / $50 / $8B / $46 / $08 / $40 / $50 / $8B / $46);
  inline($06 / $50 / $9A / $55 / $16 / $1C / $25 / $8B / $46 / $D0 / $89 / $44 / $0E / $EB / $51 / $50);
  inline($53 / $B7 / $00 / $8A / $DF / $80 / $E3 / $01 / $B0 / $F9 / $8A / $E3 / $BA / $C4 / $03 / $EF);
  inline($8A / $DF / $80 / $E3 / $02 / $D0 / $E3 / $D0 / $E3 / $D0 / $E3 / $D0 / $E3 / $BA / $CC / $03);
  inline($EC / $24 / $DF / $0A / $D8 / $8A / $C3 / $BA / $C2 / $03 / $EE / $B0 / $F6 / $BA / $C4 / $03);
  inline($EE / $42 / $EC / $8A / $DF / $D0 / $EB / $D0 / $EB / $80 / $C3 / $07 / $F6 / $D3 / $80 / $E3);
  inline($05 / $24 / $F0 / $0A / $C3 / $EE / $5B / $58 / $B0 / $06 / $B4 / $AE / $BA / $C4 / $03 / $EF);
  inline($C7 / $46 / $FE / $00 / $00 / $8B / $46 / $FE / $5F / $5E / $07 / $1F / $8B / $E5 / $5D / $CA);
  inline($06 / $00);
end;

{ 0x150C0:2FDB -- SetFontScale (frame 2 bytes) }
function SetFontScale(XScale, YScale: Word): Integer;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $8B / $46 / $08 / $A3 / ScaleX / $8B);
  inline($5E / $06 / $89 / $1E / ScaleY / $C7 / $06 / AspectActive / $01 / $00 / $3D / $01 / $00 / $75);
  inline($0B / $83 / $FB / $01 / $75 / $06 / $C7 / $06 / AspectActive / $00 / $00 / $C7 / $46 / $FE / $00);
  inline($00 / $5F / $5E / $07 / $1F);
end;

{ 0x150C0:301F -- DrawString (frame 146 bytes) }
function DrawString(var S: string; X, Y: Word): Integer;
  var Dummy: array[0..143] of Byte;
begin
  inline($1E / $06 / $56 / $57 / $2E / $8C / $D8 / $8E / $D8 / $1E / $FC / $8B / $46 / $0C / $8E / $D8);
  inline($8C / $D0 / $8E / $C0 / $8B / $76 / $0A / $8A / $0C / $32 / $ED / $46 / $8B / $FD / $81 / $EF);
  inline($92 / $00 / $8C / $46 / $0C / $89 / $7E / $0A / $F3 / $A4 / $26 / $C6 / $05 / $00 / $1F / $9A);
  inline($FF / $09 / $1C / $25 / $3D / $00 / $00 / $73 / $06 / $89 / $46 / $FE / $E9 / $AC / $01 / $50);
  inline($9A / $9D / $01 / $1C / $25 / $8B / $FB / $8B / $C2 / $8E / $C0 / $26 / $8B / $45 / $06 / $89);
  inline($46 / $F0 / $26 / $8B / $45 / $0C / $89 / $46 / $EE / $26 / $8B / $45 / $14 / $89 / $46 / $F8);
  inline($26 / $8B / $45 / $16 / $89 / $46 / $F6 / $26 / $F7 / $45 / $0E / $10 / $00 / $75 / $05 / $C7);
  inline($46 / $F8 / $00 / $00 / $83 / $3E / AspectActive / $01 / $75 / $12 / $A1 / ScaleX / $F7 / $66);
  inline($08 / $89 / $46 / $08 / $A1 / ScaleY / $F7 / $66 / $06 / $89 / $46 / $06 / $26 / $8B / $45);
  inline($04 / $50 / $26 / $8B / $45 / $02 / $50 / $9A / $AC / $0E / $1C / $25 / $89 / $56 / $FC / $89);
  inline($5E / $FA / $3D / $00 / $00 / $74 / $06 / $89 / $46 / $FE / $E9 / $3E / $01 / $8B / $46 / $FC);
  inline($8E / $D8 / $8B / $76 / $FA / $56 / $8B / $74 / $44 / $2E / $8C / $D8 / $8E / $C0 / $BF / FontBuffer);
  inline($B9 / $00 / $02 / $F3 / $A4 / $5E / $8B / $46 / $0C / $8E / $C0 / $8B / $7E / $0A / $FC / $B0);
  inline($00 / $B9 / $80 / $00 / $F2 / $AE / $2B / $7E / $0A / $4F / $83 / $FF / $00 / $77 / $08 / $C7);
  inline($46 / $FE / $00 / $00 / $E9 / $03 / $01 / $89 / $7E / $F4 / $C7 / $46 / $F2 / $00 / $00 / $8B);
  inline($46 / $0C / $8E / $C0 / $8B / $7E / $0A / $8B / $4E / $F4 / $26 / $8A / $05 / $32 / $E4 / $3B);
  inline($44 / $24 / $72 / $30 / $3B / $44 / $26 / $77 / $2B / $8B / $46 / $F8 / $3D / $00 / $00 / $75);
  inline($20 / $26 / $8A / $1D / $32 / $FF / $2B / $5C / $24 / $D1 / $E3 / $81 / $C3 / FontBuffer / $06);
  inline($2E / $8C / $D8 / $8E / $C0 / $26 / $8B / $07 / $07 / $83 / $F9 / $01 / $74 / $03 / $03 / $46);
  inline($F6 / $01 / $46 / $F2 / $47 / $E2 / $C3 / $8B / $5E / $F0 / $81 / $FB / $08 / $01 / $74 / $45);
  inline($80 / $FF / $02 / $75 / $0A / $8B / $46 / $F2 / $D1 / $E8 / $29 / $46 / $08 / $EB / $0D / $80);
  inline($FF / $04 / $75 / $08 / $8B / $46 / $F2 / $29 / $46 / $08 / $EB / $00 / $80 / $FB / $01 / $75);
  inline($08 / $8B / $44 / $52 / $29 / $46 / $06 / $EB / $1C / $80 / $FB / $02 / $75 / $08 / $8B / $44);
  inline($2A / $29 / $46 / $06 / $EB / $0F / $80 / $FB / $04 / $75 / $0A / $8B / $44 / $52 / $D1 / $E8);
  inline($29 / $46 / $06 / $EB / $00 / $8B / $46 / $0C / $8E / $C0 / $8B / $7E / $0A / $26 / $8A / $05);
  inline($32 / $E4 / $3B / $44 / $24 / $72 / $48 / $3B / $44 / $26 / $77 / $43 / $50 / $8B / $46 / $08);
  inline($50 / $8B / $46 / $06 / $50 / $9A / $55 / $16 / $1C / $25 / $F7 / $46 / $EE / $08 / $00 / $74);
  inline($08 / $8B / $44 / $52 / $01 / $46 / $06 / $EB / $26 / $8B / $46 / $F8 / $3D / $00 / $00 / $75);
  inline($1B / $26 / $8A / $1D / $32 / $FF / $2B / $5C / $24 / $D1 / $E3 / $81 / $C3 / FontBuffer / $06);
  inline($2E / $8C / $D8 / $8E / $C0 / $26 / $8B / $07 / $07 / $03 / $46 / $F6 / $01 / $46 / $08 / $47);
  inline($FF / $4E / $F4 / $75 / $A8 / $C7 / $46 / $FE / $00 / $00 / $5F / $5E / $07 / $1F);
end;

begin
  UnitInitStub;
  KeepAlivePtr := @ResolveDriverRecord;
  KeepAlivePtr := @ResolveFontSlot;
  KeepAlivePtr := @InitLibrary;
  KeepAlivePtr := @SetMdaCrtcMode;
  KeepAlivePtr := @SetVideoControl;
  KeepAlivePtr := @CopyFontRecord;
  KeepAlivePtr := @FindFreeFontSlot;
  KeepAlivePtr := @RegisterFont;
  KeepAlivePtr := @CloneFontSlot;
  KeepAlivePtr := @UnregisterFont;
  KeepAlivePtr := @CheckEmsDriver;
  KeepAlivePtr := @CalcFontFileSize;
  KeepAlivePtr := @GetAvailableMemory;
  KeepAlivePtr := @AllocateBlock;
  KeepAlivePtr := @FreeBlock;
  KeepAlivePtr := @LockBlock;
  KeepAlivePtr := @LoadFontData;
end.
