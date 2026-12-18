unit UFONT;

{ Turbo Pascal 5.0 invocation stub for the original C/assembly module at
  0x150C0..0x182DE.  UFONT.C is compiled with Turbo C 2.01 to UFONT.ASM,
  normalized to UFONTASM.ASM with normalize_tc_asm.py, assembled with TASM
  2.01 into UFONTASM.OBJ, and linked here with the L directive.
  The F+ directive makes the unit initialization call InitLibrary far, producing the
  original 11-byte unit-init stub:
    push bp; mov bp,sp; push cs; call InitLibrary; mov sp,bp; pop bp; retf
  The large private data block U and the VersionChars string constant are
  declared here because the Turbo Pascal 5.0 linker cannot merge Turbo C data
  segments/groups. }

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
function CreateBuiltinFont(Mode, FontType: Word): Integer; { 0x150C0:1226 }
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

var
  U: array[0..$C6D] of Byte;

{$L UFONTASM.OBJ}

procedure InitLibrary; external;
function Initialize(Handle: Word): Integer; external;
function GetCurrentMode: Integer; external;
function SetDisplayMode(Mode: Word): Integer; external;
function GetVersionString(var Buffer): Integer; external;
function SetPage(Page: Word): Integer; external;
function SelectFont(Handle: Word): Integer; external;
function GetActiveFont: Integer; external;
function LoadFont(Mode: Word; var FileName: string): Integer; external;
function CreateBuiltinFont(Mode, FontType: Word): Integer; external;
function UnloadFont(Handle: Word): Integer; external;
function SetFontColors(FG, BG: Word): Integer; external;
function SetFontStyle(A, B: Word): Integer; external;
function SetFontField0C(Value: Word): Integer; external;
function SetFontFlags(Value: Word): Integer; external;
function SetFontField14(Value: Word): Integer; external;
function SetFontSpacing(Value: Word): Integer; external;
function SetFontYAdjust(Value: Word): Integer; external;
function SetFontRenderMode(Value: Word): Integer; external;
function DrawGlyph(Ch, X, Y: Word): Integer; external;
procedure InstallDrivers; external;
function SetFontScale(XScale, YScale: Word): Integer; external;
function DrawString(var S: string; X, Y: Word): Integer; external;

begin
  InitLibrary;
end.
