unit UFONT;

{ Turbo Pascal 5.0 invocation stub for the UFONT module. BUILD.BAT links
  the plain C build (UFONT.C -> UFONT.OBJ, with a tiny placeholder
  UFONTASM.OBJ assembled from UFONTNIL.ASM) by default, or UFONT.ASM ->
  UFONTASM.OBJ with a tiny placeholder UFONT.OBJ when run as
  "BUILD.BAT /asm". The F+ directive makes the unit initialization call
  InitLibrary far, producing the original 11-byte unit-init stub:
    push bp; mov bp,sp; push cs; call InitLibrary; mov sp,bp; pop bp; retf
  The large private data block U and the VersionChars string constant are
  declared here because the Turbo Pascal 5.0 linker cannot merge Turbo C data
  segments/groups. }

{$F+}

interface

function Initialize(Mode: Word): Integer;
function GetCurrentMode: Integer;
function SetDisplayMode(Mode: Word): Integer;
function GetVersionString(var Destination): Integer;
function SetPage(Page: Word): Integer;
function SelectFont(FontHandle: Word): Integer;
function GetActiveFont: Integer;
function LoadFont(Mode: Word; var FontFileName: string): Integer;
function CreateBuiltinFont(Mode, FontType: Word): Integer;
function UnloadFont(FontHandle: Word): Integer;
function SetFontColors(ForegroundColor, BackgroundColor: Word): Integer;
function SetFontStyle(StyleWord, AttributeMask: Word): Integer;
function SetFontLayoutFlags(LayoutFlags: Word): Integer;
function SetFontFlags(FontFlags: Word): Integer;
function SetFontFixedAdvance(FixedAdvance: Word): Integer;
function SetFontSpacing(CharSpacing: Word): Integer;
function SetFontYAdjust(YAdjust: Word): Integer;
function SetFontRenderMode(RenderMode: Word): Integer;
function DrawGlyph(CharacterCode, XPos, YPos: Word): Integer;
procedure InstallDrivers;
function SetFontScale(HorizontalScale, VerticalScale: Word): Integer;
function DrawString(var Text: string; XPos, YPos: Word): Integer;

var
  U: array[0..$41C] of Byte;

implementation

const
  VersionChars: array[0..4] of Char = ('1', '.', '0', '0', #0);


{$L UFONT.OBJ}
{$L UFONTASM.OBJ}

procedure InitLibrary; external;
function Initialize(Mode: Word): Integer; external;
function GetCurrentMode: Integer; external;
function SetDisplayMode(Mode: Word): Integer; external;
function GetVersionString(var Destination): Integer; external;
function SetPage(Page: Word): Integer; external;
function SelectFont(FontHandle: Word): Integer; external;
function GetActiveFont: Integer; external;
function LoadFont(Mode: Word; var FontFileName: string): Integer; external;
function CreateBuiltinFont(Mode, FontType: Word): Integer; external;
function UnloadFont(FontHandle: Word): Integer; external;
function SetFontColors(ForegroundColor, BackgroundColor: Word): Integer; external;
function SetFontStyle(StyleWord, AttributeMask: Word): Integer; external;
function SetFontLayoutFlags(LayoutFlags: Word): Integer; external;
function SetFontFlags(FontFlags: Word): Integer; external;
function SetFontFixedAdvance(FixedAdvance: Word): Integer; external;
function SetFontSpacing(CharSpacing: Word): Integer; external;
function SetFontYAdjust(YAdjust: Word): Integer; external;
function SetFontRenderMode(RenderMode: Word): Integer; external;
function DrawGlyph(CharacterCode, XPos, YPos: Word): Integer; external;
procedure InstallDrivers; external;
function SetFontScale(HorizontalScale, VerticalScale: Word): Integer; external;
function DrawString(var Text: string; XPos, YPos: Word): Integer; external;
begin
  InitLibrary;
end.
