unit UFONT;

{ Turbo Pascal 5.0 invocation stub for the original C/assembly UFONT
  module.  UFONT.C is compiled with Turbo C 2.01 to UFONT.ASM,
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

function Initialize(Handle: Word): Integer;
function GetCurrentMode: Integer;
function SetDisplayMode(Mode: Word): Integer;
function GetVersionString(var Buffer): Integer;
function SetPage(Page: Word): Integer;
function SelectFont(Handle: Word): Integer;
function GetActiveFont: Integer;
function LoadFont(Mode: Word; var FileName: string): Integer;
function CreateBuiltinFont(Mode, FontType: Word): Integer;
function UnloadFont(Handle: Word): Integer;
function SetFontColors(FG, BG: Word): Integer;
function SetFontStyle(A, B: Word): Integer;
function SetFontField0C(Value: Word): Integer;
function SetFontFlags(Value: Word): Integer;
function SetFontField14(Value: Word): Integer;
function SetFontSpacing(Value: Word): Integer;
function SetFontYAdjust(Value: Word): Integer;
function SetFontRenderMode(Value: Word): Integer;
function DrawGlyph(Ch, X, Y: Word): Integer;
procedure InstallDrivers;
function SetFontScale(XScale, YScale: Word): Integer;
function DrawString(var S: string; X, Y: Word): Integer;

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
