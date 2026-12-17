unit UPCX;

{ Reconstructed Turbo Pascal 5.0 source unit for image module 0x182E0
  (Genus pcxLib / display / printer support, original range
  0x182E0..0x1CE0F).  Procedure order follows the original code layout.
  Hardware and raw DOS/BIOS helper fragments are emitted verbatim with
  inline() so the original machine-code logic is preserved; higher-level
  table, mode and initialization routines are written in Pascal. }

{$S-}

interface

uses Dos;

type
  TModeInfo = packed record
    Index: Byte;
    Name: string[20];
    BiosMode: Byte;
    BitsPerPixel: Byte;
    Width: Word;
    Height: Word;
    Planes: Byte;
    Planes2: Byte;
    VideoSeg: Word;
    LineSize: Word;
    Kind: Word;
    BlitProc: Pointer;
    BlitData: Pointer;
    DecodeProc: Pointer;
    Reserved: array[0..7] of Byte;
  end;

  PModeInfo = ^TModeInfo;
  PByte = ^Byte;

  TModeInit = packed record
    Index, BiosMode, BitsPerPixel: Byte;
    Width, Height: Word;
    Planes, Planes2: Byte;
    VideoSeg, LineSize, Kind: Word;
  end;

  TDataSegment = packed record
    Pad0: array[0..$0F3B] of Byte;
    VersionChars: array[0..3] of Byte;
    Pad1: array[0..$63] of Byte;
    EmsNameBuf: array[0..7] of Byte;
    ModeNames: array[0..21] of string[20];
    Pad2: array[0..$1391] of Byte;
    CurrentMode: Word;
    ModePage: Word;
    PageOffset: Word;
    ColorMode: Word;
    EntryHeader: array[0..$97] of Byte;
    FileBuf: array[0..$7FF] of Byte;
    Pad3: array[0..9] of Byte;
    BufferSize: Word;
    BufferSeg: Word;
    BufferOfs: Word;
    FileHandle: Word;
    FilePosHi: Word;
    FilePosLo: Word;
    BlitReady: Byte;
    Byte2DC3: Byte;
    DecodeReady: Byte;
    Byte2DC5: Byte;
    Byte2DC6: Byte;
    Pad4: Byte;
    ScanBuf: array[0..$3FF] of Byte;
    LinesLeft: Word;
    PrinterModeA: Word;
    PrinterModeB: Word;
    Modes: array[0..21] of TModeInfo;
    ModeTableA: array[0..11] of Byte;
    ModeTableB: array[0..11] of Byte;
    SavePosLo: Word;
    SavePosHi: Word;
    AsciiName: array[0..15] of Byte;
    PrinterPort: Word;
    PrinterType: Word;
    PrinterMode: Word;
    PrinterFlag: Word;
    LineBytes: Word;
    ToggleFlag: Byte;
    PrinterSeqArea: array[0..$51] of Byte;
    PrinterTextBuf: array[0..11] of Byte;
    Divisors: array[0..9] of LongInt;
  end;
  function OpenArchive(ImageHandle: Word): Integer;
  function SetDisplayPage(Page: Word): Integer;
  procedure GetCurrentModeRaw;
  function GetVersion(var Version: string): Integer;
  function SetBuffer(BufSeg, BufOfs, Size: Word): Integer;
  function GetModeInfo(Mode: Word): PModeInfo;
  function CopyModeInfo(Mode: Word; var Info: TModeInfo): Integer;
  procedure InternalInit;
  procedure LegacyModeSetupRaw;
  function SetCgaPalette(Mode: Word): Integer;
  function Initialize(Mode: Word): Integer;
  procedure DisplayBufferRaw;
  procedure InitBlitProcs;
  procedure BLITPROC1;
  procedure BLITPROC2;
  procedure BLITPROC3;
  procedure BLITPROC4;
  procedure BLITPROC5;
  procedure BLITPROC6;
  procedure BLITPROC7;
  procedure ReadPackHeaderRaw;
  procedure FindPackEntryRaw;
  procedure WritePackHeaderRaw;
  function DisplayImage(FileName: string; A, B, C: Word): Integer;
  procedure RefillBufferRaw;
  function LoadMapScreen(ArchiveName, MapFileName: string; A, B, C: Word): Integer;
  procedure CheckHeaderRaw;
  procedure CopyHeader1Raw;
  procedure CopyHeader2Raw;
  procedure DetectImageModeRaw;
  function GetImageInfo(ArchiveName, ImageName: string; Header: Pointer): Integer;
  procedure LoadArchiveImage2Raw;
  procedure ConvertPaletteRaw1;
  procedure ConvertPaletteRaw2;
  function ApplyPalette(Palette: Pointer): Integer;
  procedure ApplyPaletteExRaw;
  procedure SetPaletteModeRaw1;
  procedure SetPaletteModeRaw2;
  function LoadPalette(ImageHandle: Word; FileName: string; Palette: Pointer): Integer;
  procedure LoadRawImageFileRaw;
  procedure LoadImageFile2Raw;
  procedure InitDisplaySystemRaw;
  procedure DETECTVGARAW;
  procedure DETECTMONORAW;
  procedure DETECTVGAMODERAW;
  procedure DETECTMONOCARDRAW;
  procedure DETECTDACRAW;
  procedure SWAPCURSORRAW;
  procedure SETCURSORRAW;
  procedure DetectGraphicsAdapterRaw;
  function ConfigureDisplay(A1, A2, A3, A4, A5, A6: Word): Integer;
  procedure InitPrinterSequencesRaw;
  procedure SendPrinterInitRaw;
  procedure PrintBitmapRaw;
  procedure PrinterWriteStringRaw;
  procedure CaptureScreenRaw;
  procedure NoOpRaw;
  procedure FormatDecimalRaw;
  procedure InitPrinterDefaults;
  function CheckEmsDriver: Integer;
  procedure CalcImageSizeRaw;
  procedure GetFreeMemoryRaw;
  function LoadImage(UseEMS: Word; ImageData: Pointer; ImageHandle, Width, Height: Word): Integer;
  function FreeImage(ImageData: Pointer): Integer;
  procedure DecodePcxDataRaw;
  procedure SpanHelperRaw;
  function DecodeImage(ArchiveName, ImageName: string; ImageData: Pointer): Integer;
  function PutImage(ImageData: Pointer; A1, A2, A3, A4, A5, A6, A7: Integer): Integer;
  procedure InitDecodeProcs;
  procedure DecoderHelperARaw;
  procedure DecoderHelperBRaw;
  procedure DECODEPROC1;
  procedure DECODEPROC2;
  procedure DECODEPROC3;
  procedure DECODEPROC4;
  procedure DECODEPROC5;
  procedure DECODEPROC6;
  procedure DECODEPROC7;
  procedure LegacyVideoSetup(Mode: Byte);
  function GetImageInfoCore(ArchiveNamePtr, ImageNamePtr, Header: Pointer): Integer;
  function LoadPaletteCore(ImageHandle: Word; FileNamePtr, Palette: Pointer): Integer;
  function DecodeImageCore(ArchiveNamePtr, ImageNamePtr: Pointer; ImageData: Pointer): Integer;

implementation

const
  ModeInitConst: array[0..21] of TModeInit = (
    (Index:0;
     BiosMode:4; BitsPerPixel:2;
     Width:320; Height:200;
     Planes:1; Planes2:1;
     VideoSeg:$B800; LineSize:$0000;
     Kind:1),
    (Index:1;
     BiosMode:6; BitsPerPixel:1;
     Width:640; Height:200;
     Planes:1; Planes2:1;
     VideoSeg:$B800; LineSize:$0000;
     Kind:2),
    (Index:2;
     BiosMode:13; BitsPerPixel:1;
     Width:320; Height:200;
     Planes:4; Planes2:8;
     VideoSeg:$A000; LineSize:$2000;
     Kind:3),
    (Index:3;
     BiosMode:14; BitsPerPixel:1;
     Width:640; Height:200;
     Planes:4; Planes2:4;
     VideoSeg:$A000; LineSize:$4000;
     Kind:3),
    (Index:4;
     BiosMode:15; BitsPerPixel:1;
     Width:640; Height:350;
     Planes:1; Planes2:2;
     VideoSeg:$A000; LineSize:$8000;
     Kind:0),
    (Index:5;
     BiosMode:16; BitsPerPixel:1;
     Width:640; Height:350;
     Planes:4; Planes2:2;
     VideoSeg:$A000; LineSize:$8000;
     Kind:3),
    (Index:6;
     BiosMode:17; BitsPerPixel:1;
     Width:640; Height:480;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:0),
    (Index:7;
     BiosMode:18; BitsPerPixel:1;
     Width:640; Height:480;
     Planes:4; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:4),
    (Index:8;
     BiosMode:19; BitsPerPixel:8;
     Width:320; Height:200;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:9;
     BiosMode:0; BitsPerPixel:1;
     Width:720; Height:348;
     Planes:1; Planes2:2;
     VideoSeg:$B000; LineSize:$8000;
     Kind:0),
    (Index:10;
     BiosMode:41; BitsPerPixel:1;
     Width:800; Height:600;
     Planes:4; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:4),
    (Index:11;
     BiosMode:45; BitsPerPixel:8;
     Width:640; Height:350;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:12;
     BiosMode:46; BitsPerPixel:8;
     Width:640; Height:480;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:13;
     BiosMode:48; BitsPerPixel:8;
     Width:800; Height:600;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:14;
     BiosMode:88; BitsPerPixel:1;
     Width:800; Height:600;
     Planes:4; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:4),
    (Index:15;
     BiosMode:89; BitsPerPixel:1;
     Width:800; Height:600;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:0),
    (Index:16;
     BiosMode:94; BitsPerPixel:8;
     Width:640; Height:400;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:17;
     BiosMode:95; BitsPerPixel:8;
     Width:640; Height:480;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:18;
     BiosMode:22; BitsPerPixel:1;
     Width:800; Height:600;
     Planes:4; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:4),
    (Index:19;
     BiosMode:26; BitsPerPixel:8;
     Width:640; Height:400;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:20;
     BiosMode:27; BitsPerPixel:8;
     Width:640; Height:480;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5),
    (Index:21;
     BiosMode:29; BitsPerPixel:8;
     Width:800; Height:600;
     Planes:1; Planes2:1;
     VideoSeg:$A000; LineSize:$0000;
     Kind:5)
  );
  ModeNamesConst: array[0..21] of string[20] = (
    'CGA 320x200x4       ',
    'CGA 640x200x2       ',
    'EGA 320x200x16      ',
    'EGA 640x200x16      ',
    'EGA 640x350x2       ',
    'EGA 640x350x16      ',
    'VGA 640x480x2       ',
    'VGA 640x480x16      ',
    'VGA 320x200x256     ',
    'Hercules 720x348x2  ',
    'Tseng 800x600x16    ',
    'Tseng 640x350x256   ',
    'Tseng 640x480x256   ',
    'Tseng 800x600x256   ',
    'Paradise 800x600x16 ',
    'Paradise 800x600x2  ',
    'Paradise 640x400x256',
    'Paradise 640x480x256',
    'Video7 800x600x16   ',
    'Video7 640x400x256  ',
    'Video7 640x480x256  ',
    'Video7 800x600x256  '
  );
  TableAConst: array[0..11] of Byte = (
    $35,$2D,$2E,$07,$5B,$02,$57,$57,
    $02,$03,$00,$00
  );
  TableBConst: array[0..11] of Byte = (
    $61,$50,$52,$0F,$19,$06,$19,$19,
    $02,$0D,$0B,$0C
  );
  PrinterSeqConst: array[0..81] of Byte = (
    $02,$1B,$45,$05,$1B,$26,$6C,$31,
    $58,$05,$1B,$26,$6C,$30,$4F,$07,
    $1B,$26,$6C,$32,$45,$1B,$39,$05,
    $1B,$26,$6C,$30,$48,$03,$1B,$2A,
    $70,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$07,$1B,$2A,$74,$31,
    $30,$30,$52,$07,$1B,$2A,$74,$31,
    $35,$30,$52,$07,$1B,$2A,$74,$33,
    $30,$30,$52,$05,$1B,$2A,$72,$31,
    $41,$04,$1B,$2A,$72,$42,$03,$1B,
    $2A,$62
  );
  DivisorConst: array[0..9] of LongInt = (
    1000000000,100000000,10000000,1000000,100000,
    10000,1000,100,10,1
  );

var
  Data: TDataSegment;

{ 0x000F }
function OpenArchive(ImageHandle: Word): Integer;
begin
  if ImageHandle > $15 then
    OpenArchive := -6
  else
  begin
    Data.CurrentMode := ImageHandle;
    OpenArchive := 0;
  end;
end;

{ 0x0047 }
function SetDisplayPage(Page: Word): Integer;
var
  R: Registers;
  Info: PModeInfo;
begin
  Info := GetModeInfo(Data.CurrentMode);
  SetDisplayPage := 0;
  if Page = 1 then
  begin
    Data.ModePage := 1;
    Data.PageOffset := 0;
    if Info^.Index <> 9 then
    begin
      R.AX := $0F00;
      Intr($10, R);
      if R.AL <> Info^.BiosMode then
      begin
        R.AX := Info^.BiosMode;
        Intr($10, R);
      end;
    end
    else
      LegacyVideoSetup(2);
  end
  else if Page = 0 then
  begin
    Data.ModePage := 0;
    Data.PageOffset := 0;
    if Info^.Index <> 9 then
    begin
      R.AX := 3;
      Intr($10, R);
    end
    else
      LegacyVideoSetup($20);
  end
  else
    SetDisplayPage := -7;
end;

{ 0x00EB }
procedure GetCurrentModeRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$A1/$0C/$25/$89/$46/$FE/$3D/$00/$00/$7C/$05/$3D/$15/$00);
  inline($7E/$05/$C7/$46/$FE/$FA/$FF/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5);
  inline($5D/$CB);
end;

{ 0x011A }
function GetVersion(var Version: string): Integer;
begin
  Version := '3.55';
  GetVersion := 0;
end;

{ 0x0155 }
function SetBuffer(BufSeg, BufOfs, Size: Word): Integer;
begin
  if Size >= $800 then
  begin
    Data.BufferSeg := BufSeg;
    Data.BufferOfs := BufOfs;
    Data.BufferSize := Size - $0A;
    SetBuffer := 0;
  end
  else if Size = 0 then
  begin
    Data.BufferSeg := $FFFF;
    SetBuffer := 0;
  end
  else
    SetBuffer := -2;
end;

{ 0x01AC }
function GetModeInfo(Mode: Word): PModeInfo;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$06/$3D/$00/$00/$72/$05/$3D/$15/$00/$76/$07/$C7);
  inline($46/$FE/$FA/$FF/$EB/$28/$BF/$CE/$31/$B8/$38/$00/$8B/$4E/$06/$F7);
  inline($E1/$03/$F8/$8C/$D8/$90/$8E/$C0/$8B/$C7/$8C/$C2/$26/$8A/$1D/$3A);
  inline($5E/$06/$74/$07/$C7/$46/$FE/$19/$FC/$EB/$03/$89/$46/$FE/$8B/$46);
  inline($FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$02/$00);
end;

{ 0x0204 }
function CopyModeInfo(Mode: Word; var Info: TModeInfo): Integer;
begin
  if Mode <= $15 then
  begin
    Info := Data.Modes[Mode];
    Info.Name := Data.ModeNames[Mode];
    CopyModeInfo := 0;
  end
  else
    CopyModeInfo := -999;
end;

{ 0x026B }
procedure InternalInit;
var
  i: Integer;
begin
  Data.CurrentMode := $FFFF;
  Data.ModePage := $FFFF;
  Data.PageOffset := $FFFF;
  Data.ColorMode := 1;
  Data.BlitReady := 0;
  Data.Byte2DC3 := 0;
  Data.DecodeReady := 0;
  Data.Byte2DC5 := 0;
  Data.Byte2DC6 := 0;
  Data.BufferSize := $0800;
  Data.BufferSeg := $FFFF;
  Data.BufferOfs := $FFFF;
  Data.FileHandle := $FFFF;
  for i := 0 to 21 do
  begin
    Data.Modes[i].Index := ModeInitConst[i].Index;
    Data.ModeNames[i] := ModeNamesConst[i];
    Data.Modes[i].Name := ModeNamesConst[i];
    Data.Modes[i].BiosMode := ModeInitConst[i].BiosMode;
    Data.Modes[i].BitsPerPixel := ModeInitConst[i].BitsPerPixel;
    Data.Modes[i].Width := ModeInitConst[i].Width;
    Data.Modes[i].Height := ModeInitConst[i].Height;
    Data.Modes[i].Planes := ModeInitConst[i].Planes;
    Data.Modes[i].Planes2 := ModeInitConst[i].Planes2;
    Data.Modes[i].VideoSeg := ModeInitConst[i].VideoSeg;
    Data.Modes[i].LineSize := ModeInitConst[i].LineSize;
    Data.Modes[i].Kind := ModeInitConst[i].Kind;
    Data.Modes[i].BlitProc := nil;
    Data.Modes[i].BlitData := nil;
    Data.Modes[i].DecodeProc := nil;
    FillChar(Data.Modes[i].Reserved, 8, 0);
    Data.Modes[0].BlitData := @OPENARCHIVE;
  Data.Modes[0].BlitData := @SETDISPLAYPAGE;
  Data.Modes[0].BlitData := @GETCURRENTMODERAW;
  Data.Modes[0].BlitData := @GETVERSION;
  Data.Modes[0].BlitData := @SETBUFFER;
  Data.Modes[0].BlitData := @GETMODEINFO;
  Data.Modes[0].BlitData := @COPYMODEINFO;
  Data.Modes[0].BlitData := @LEGACYMODESETUPRAW;
  Data.Modes[0].BlitData := @SETCGAPALETTE;
  Data.Modes[0].BlitData := @INITIALIZE;
  Data.Modes[0].BlitData := @DISPLAYBUFFERRAW;
  Data.Modes[0].BlitData := @INITBLITPROCS;
  Data.Modes[0].BlitData := @BLITPROC1;
  Data.Modes[0].BlitData := @BLITPROC2;
  Data.Modes[0].BlitData := @BLITPROC3;
  Data.Modes[0].BlitData := @BLITPROC4;
  Data.Modes[0].BlitData := @BLITPROC5;
  Data.Modes[0].BlitData := @BLITPROC6;
  Data.Modes[0].BlitData := @BLITPROC7;
  Data.Modes[0].BlitData := @READPACKHEADERRAW;
  Data.Modes[0].BlitData := @FINDPACKENTRYRAW;
  Data.Modes[0].BlitData := @WRITEPACKHEADERRAW;
  Data.Modes[0].BlitData := @DISPLAYIMAGE;
  Data.Modes[0].BlitData := @REFILLBUFFERRAW;
  Data.Modes[0].BlitData := @LOADMAPSCREEN;
  Data.Modes[0].BlitData := @CHECKHEADERRAW;
  Data.Modes[0].BlitData := @COPYHEADER1RAW;
  Data.Modes[0].BlitData := @COPYHEADER2RAW;
  Data.Modes[0].BlitData := @DETECTIMAGEMODERAW;
  Data.Modes[0].BlitData := @GETIMAGEINFO;
  Data.Modes[0].BlitData := @LOADARCHIVEIMAGE2RAW;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW1;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW2;
  Data.Modes[0].BlitData := @APPLYPALETTE;
  Data.Modes[0].BlitData := @APPLYPALETTEEXRAW;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW1;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW2;
  Data.Modes[0].BlitData := @LOADPALETTE;
  Data.Modes[0].BlitData := @LOADRAWIMAGEFILERAW;
  Data.Modes[0].BlitData := @LOADIMAGEFILE2RAW;
  Data.Modes[0].BlitData := @INITDISPLAYSYSTEMRAW;
  Data.Modes[0].BlitData := @DETECTVGARAW;
  Data.Modes[0].BlitData := @DETECTMONORAW;
  Data.Modes[0].BlitData := @DETECTVGAMODERAW;
  Data.Modes[0].BlitData := @DETECTMONOCARDRAW;
  Data.Modes[0].BlitData := @DETECTDACRAW;
  Data.Modes[0].BlitData := @SWAPCURSORRAW;
  Data.Modes[0].BlitData := @SETCURSORRAW;
  Data.Modes[0].BlitData := @DETECTGRAPHICSADAPTERRAW;
  Data.Modes[0].BlitData := @CONFIGUREDISPLAY;
  Data.Modes[0].BlitData := @INITPRINTERSEQUENCESRAW;
  Data.Modes[0].BlitData := @SENDPRINTERINITRAW;
  Data.Modes[0].BlitData := @PRINTBITMAPRAW;
  Data.Modes[0].BlitData := @PRINTERWRITESTRINGRAW;
  Data.Modes[0].BlitData := @CAPTURESCREENRAW;
  Data.Modes[0].BlitData := @NOOPRAW;
  Data.Modes[0].BlitData := @FORMATDECIMALRAW;
  Data.Modes[0].BlitData := @INITPRINTERDEFAULTS;
  Data.Modes[0].BlitData := @CHECKEMSDRIVER;
  Data.Modes[0].BlitData := @CALCIMAGESIZERAW;
  Data.Modes[0].BlitData := @GETFREEMEMORYRAW;
  Data.Modes[0].BlitData := @LOADIMAGE;
  Data.Modes[0].BlitData := @FREEIMAGE;
  Data.Modes[0].BlitData := @DECODEPCXDATARAW;
  Data.Modes[0].BlitData := @SPANHELPERRAW;
  Data.Modes[0].BlitData := @DECODEIMAGE;
  Data.Modes[0].BlitData := @PUTIMAGE;
  Data.Modes[0].BlitData := @INITDECODEPROCS;
  Data.Modes[0].BlitData := @DECODERHELPERARAW;
  Data.Modes[0].BlitData := @DECODERHELPERBRAW;
  Data.Modes[0].BlitData := @DECODEPROC1;
  Data.Modes[0].BlitData := @DECODEPROC2;
  Data.Modes[0].BlitData := @DECODEPROC3;
  Data.Modes[0].BlitData := @DECODEPROC4;
  Data.Modes[0].BlitData := @DECODEPROC5;
  Data.Modes[0].BlitData := @DECODEPROC6;
  Data.Modes[0].BlitData := @DECODEPROC7;
  Data.Modes[0].BlitData := @GETIMAGEINFOCORE;
  Data.Modes[0].BlitData := @LOADPALETTECORE;
  Data.Modes[0].BlitData := @DECODEIMAGECORE;
  Data.Modes[0].BlitData := @LEGACYVIDEOSETUP;
end;
  for i := 0 to 11 do
  begin
    Data.ModeTableA[i] := TableAConst[i];
    Data.ModeTableB[i] := TableBConst[i];
    Data.Modes[0].BlitData := @OPENARCHIVE;
  Data.Modes[0].BlitData := @SETDISPLAYPAGE;
  Data.Modes[0].BlitData := @GETCURRENTMODERAW;
  Data.Modes[0].BlitData := @GETVERSION;
  Data.Modes[0].BlitData := @SETBUFFER;
  Data.Modes[0].BlitData := @GETMODEINFO;
  Data.Modes[0].BlitData := @COPYMODEINFO;
  Data.Modes[0].BlitData := @LEGACYMODESETUPRAW;
  Data.Modes[0].BlitData := @SETCGAPALETTE;
  Data.Modes[0].BlitData := @INITIALIZE;
  Data.Modes[0].BlitData := @DISPLAYBUFFERRAW;
  Data.Modes[0].BlitData := @INITBLITPROCS;
  Data.Modes[0].BlitData := @BLITPROC1;
  Data.Modes[0].BlitData := @BLITPROC2;
  Data.Modes[0].BlitData := @BLITPROC3;
  Data.Modes[0].BlitData := @BLITPROC4;
  Data.Modes[0].BlitData := @BLITPROC5;
  Data.Modes[0].BlitData := @BLITPROC6;
  Data.Modes[0].BlitData := @BLITPROC7;
  Data.Modes[0].BlitData := @READPACKHEADERRAW;
  Data.Modes[0].BlitData := @FINDPACKENTRYRAW;
  Data.Modes[0].BlitData := @WRITEPACKHEADERRAW;
  Data.Modes[0].BlitData := @DISPLAYIMAGE;
  Data.Modes[0].BlitData := @REFILLBUFFERRAW;
  Data.Modes[0].BlitData := @LOADMAPSCREEN;
  Data.Modes[0].BlitData := @CHECKHEADERRAW;
  Data.Modes[0].BlitData := @COPYHEADER1RAW;
  Data.Modes[0].BlitData := @COPYHEADER2RAW;
  Data.Modes[0].BlitData := @DETECTIMAGEMODERAW;
  Data.Modes[0].BlitData := @GETIMAGEINFO;
  Data.Modes[0].BlitData := @LOADARCHIVEIMAGE2RAW;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW1;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW2;
  Data.Modes[0].BlitData := @APPLYPALETTE;
  Data.Modes[0].BlitData := @APPLYPALETTEEXRAW;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW1;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW2;
  Data.Modes[0].BlitData := @LOADPALETTE;
  Data.Modes[0].BlitData := @LOADRAWIMAGEFILERAW;
  Data.Modes[0].BlitData := @LOADIMAGEFILE2RAW;
  Data.Modes[0].BlitData := @INITDISPLAYSYSTEMRAW;
  Data.Modes[0].BlitData := @DETECTVGARAW;
  Data.Modes[0].BlitData := @DETECTMONORAW;
  Data.Modes[0].BlitData := @DETECTVGAMODERAW;
  Data.Modes[0].BlitData := @DETECTMONOCARDRAW;
  Data.Modes[0].BlitData := @DETECTDACRAW;
  Data.Modes[0].BlitData := @SWAPCURSORRAW;
  Data.Modes[0].BlitData := @SETCURSORRAW;
  Data.Modes[0].BlitData := @DETECTGRAPHICSADAPTERRAW;
  Data.Modes[0].BlitData := @CONFIGUREDISPLAY;
  Data.Modes[0].BlitData := @INITPRINTERSEQUENCESRAW;
  Data.Modes[0].BlitData := @SENDPRINTERINITRAW;
  Data.Modes[0].BlitData := @PRINTBITMAPRAW;
  Data.Modes[0].BlitData := @PRINTERWRITESTRINGRAW;
  Data.Modes[0].BlitData := @CAPTURESCREENRAW;
  Data.Modes[0].BlitData := @NOOPRAW;
  Data.Modes[0].BlitData := @FORMATDECIMALRAW;
  Data.Modes[0].BlitData := @INITPRINTERDEFAULTS;
  Data.Modes[0].BlitData := @CHECKEMSDRIVER;
  Data.Modes[0].BlitData := @CALCIMAGESIZERAW;
  Data.Modes[0].BlitData := @GETFREEMEMORYRAW;
  Data.Modes[0].BlitData := @LOADIMAGE;
  Data.Modes[0].BlitData := @FREEIMAGE;
  Data.Modes[0].BlitData := @DECODEPCXDATARAW;
  Data.Modes[0].BlitData := @SPANHELPERRAW;
  Data.Modes[0].BlitData := @DECODEIMAGE;
  Data.Modes[0].BlitData := @PUTIMAGE;
  Data.Modes[0].BlitData := @INITDECODEPROCS;
  Data.Modes[0].BlitData := @DECODERHELPERARAW;
  Data.Modes[0].BlitData := @DECODERHELPERBRAW;
  Data.Modes[0].BlitData := @DECODEPROC1;
  Data.Modes[0].BlitData := @DECODEPROC2;
  Data.Modes[0].BlitData := @DECODEPROC3;
  Data.Modes[0].BlitData := @DECODEPROC4;
  Data.Modes[0].BlitData := @DECODEPROC5;
  Data.Modes[0].BlitData := @DECODEPROC6;
  Data.Modes[0].BlitData := @DECODEPROC7;
  Data.Modes[0].BlitData := @GETIMAGEINFOCORE;
  Data.Modes[0].BlitData := @LOADPALETTECORE;
  Data.Modes[0].BlitData := @DECODEIMAGECORE;
  Data.Modes[0].BlitData := @LEGACYVIDEOSETUP;
end;
  Data.VersionChars[0] := Ord('3');
  Data.VersionChars[1] := Ord('.');
  Data.VersionChars[2] := Ord('5');
  Data.VersionChars[3] := Ord('5');
  Data.Modes[0].BlitData := @OPENARCHIVE;
  Data.Modes[0].BlitData := @SETDISPLAYPAGE;
  Data.Modes[0].BlitData := @GETCURRENTMODERAW;
  Data.Modes[0].BlitData := @GETVERSION;
  Data.Modes[0].BlitData := @SETBUFFER;
  Data.Modes[0].BlitData := @GETMODEINFO;
  Data.Modes[0].BlitData := @COPYMODEINFO;
  Data.Modes[0].BlitData := @LEGACYMODESETUPRAW;
  Data.Modes[0].BlitData := @SETCGAPALETTE;
  Data.Modes[0].BlitData := @INITIALIZE;
  Data.Modes[0].BlitData := @DISPLAYBUFFERRAW;
  Data.Modes[0].BlitData := @INITBLITPROCS;
  Data.Modes[0].BlitData := @BLITPROC1;
  Data.Modes[0].BlitData := @BLITPROC2;
  Data.Modes[0].BlitData := @BLITPROC3;
  Data.Modes[0].BlitData := @BLITPROC4;
  Data.Modes[0].BlitData := @BLITPROC5;
  Data.Modes[0].BlitData := @BLITPROC6;
  Data.Modes[0].BlitData := @BLITPROC7;
  Data.Modes[0].BlitData := @READPACKHEADERRAW;
  Data.Modes[0].BlitData := @FINDPACKENTRYRAW;
  Data.Modes[0].BlitData := @WRITEPACKHEADERRAW;
  Data.Modes[0].BlitData := @DISPLAYIMAGE;
  Data.Modes[0].BlitData := @REFILLBUFFERRAW;
  Data.Modes[0].BlitData := @LOADMAPSCREEN;
  Data.Modes[0].BlitData := @CHECKHEADERRAW;
  Data.Modes[0].BlitData := @COPYHEADER1RAW;
  Data.Modes[0].BlitData := @COPYHEADER2RAW;
  Data.Modes[0].BlitData := @DETECTIMAGEMODERAW;
  Data.Modes[0].BlitData := @GETIMAGEINFO;
  Data.Modes[0].BlitData := @LOADARCHIVEIMAGE2RAW;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW1;
  Data.Modes[0].BlitData := @CONVERTPALETTERAW2;
  Data.Modes[0].BlitData := @APPLYPALETTE;
  Data.Modes[0].BlitData := @APPLYPALETTEEXRAW;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW1;
  Data.Modes[0].BlitData := @SETPALETTEMODERAW2;
  Data.Modes[0].BlitData := @LOADPALETTE;
  Data.Modes[0].BlitData := @LOADRAWIMAGEFILERAW;
  Data.Modes[0].BlitData := @LOADIMAGEFILE2RAW;
  Data.Modes[0].BlitData := @INITDISPLAYSYSTEMRAW;
  Data.Modes[0].BlitData := @DETECTVGARAW;
  Data.Modes[0].BlitData := @DETECTMONORAW;
  Data.Modes[0].BlitData := @DETECTVGAMODERAW;
  Data.Modes[0].BlitData := @DETECTMONOCARDRAW;
  Data.Modes[0].BlitData := @DETECTDACRAW;
  Data.Modes[0].BlitData := @SWAPCURSORRAW;
  Data.Modes[0].BlitData := @SETCURSORRAW;
  Data.Modes[0].BlitData := @DETECTGRAPHICSADAPTERRAW;
  Data.Modes[0].BlitData := @CONFIGUREDISPLAY;
  Data.Modes[0].BlitData := @INITPRINTERSEQUENCESRAW;
  Data.Modes[0].BlitData := @SENDPRINTERINITRAW;
  Data.Modes[0].BlitData := @PRINTBITMAPRAW;
  Data.Modes[0].BlitData := @PRINTERWRITESTRINGRAW;
  Data.Modes[0].BlitData := @CAPTURESCREENRAW;
  Data.Modes[0].BlitData := @NOOPRAW;
  Data.Modes[0].BlitData := @FORMATDECIMALRAW;
  Data.Modes[0].BlitData := @INITPRINTERDEFAULTS;
  Data.Modes[0].BlitData := @CHECKEMSDRIVER;
  Data.Modes[0].BlitData := @CALCIMAGESIZERAW;
  Data.Modes[0].BlitData := @GETFREEMEMORYRAW;
  Data.Modes[0].BlitData := @LOADIMAGE;
  Data.Modes[0].BlitData := @FREEIMAGE;
  Data.Modes[0].BlitData := @DECODEPCXDATARAW;
  Data.Modes[0].BlitData := @SPANHELPERRAW;
  Data.Modes[0].BlitData := @DECODEIMAGE;
  Data.Modes[0].BlitData := @PUTIMAGE;
  Data.Modes[0].BlitData := @INITDECODEPROCS;
  Data.Modes[0].BlitData := @DECODERHELPERARAW;
  Data.Modes[0].BlitData := @DECODERHELPERBRAW;
  Data.Modes[0].BlitData := @DECODEPROC1;
  Data.Modes[0].BlitData := @DECODEPROC2;
  Data.Modes[0].BlitData := @DECODEPROC3;
  Data.Modes[0].BlitData := @DECODEPROC4;
  Data.Modes[0].BlitData := @DECODEPROC5;
  Data.Modes[0].BlitData := @DECODEPROC6;
  Data.Modes[0].BlitData := @DECODEPROC7;
  Data.Modes[0].BlitData := @GETIMAGEINFOCORE;
  Data.Modes[0].BlitData := @LOADPALETTECORE;
  Data.Modes[0].BlitData := @DECODEIMAGECORE;
  Data.Modes[0].BlitData := @LEGACYVIDEOSETUP;
end;

{ 0x0C6B }
procedure LegacyModeSetupRaw;
begin
  inline($8B/$E5/$5D/$50/$3C/$02/$74/$0D/$BE/$AA/$36/$BB/$20/$07/$53/$BB);
  inline($D0/$07/$53/$EB/$0B/$BE/$9E/$36/$BB/$00/$00/$53/$BB/$00/$40/$53);
  inline($8A/$E0/$8A/$C4/$BA/$B8/$03/$EE/$B9/$0C/$00/$32/$E4/$FC/$8A/$C4);
  inline($BA/$B4/$03/$EE/$AC/$8A/$D8/$8A/$C3/$BA/$B5/$03/$EE/$FE/$C4/$E2);
  inline($ED/$59/$B8/$00/$B0/$8E/$C0/$33/$FF/$58/$F3/$AB/$5B/$80/$C3/$08);
  inline($8A/$C3/$BA/$B8/$03/$EE/$CB);
end;

{ 0x0CBF }
function SetCgaPalette(Mode: Word): Integer;
begin
  if (Mode <> 3) and (Mode <> 1) then
    Mode := 1;
  Port[$3BF] := Lo(Mode);
  SetCgaPalette := 0;
end;

{ 0x0CF4 }
function Initialize(Mode: Word): Integer;
begin
  if (Mode <> 1) and (Mode <> 0) then
    Mode := 1;
  Data.ColorMode := Mode;
  Initialize := 0;
end;

{ 0x0D28 }
procedure DisplayBufferRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$1E/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$80/$3E/$C2/$2D/$01/$74/$05/$0E/$E8/$84/$00/$90/$A1/$12);
  inline($25/$89/$46/$FC/$8B/$46/$10/$8E/$D8/$8B/$76/$0E/$89/$76/$F8/$8B);
  inline($5E/$0C/$03/$5E/$F8/$4B/$89/$5E/$F6/$8A/$04/$3C/$0A/$74/$07/$C7);
  inline($46/$FE/$FB/$FF/$EB/$4A/$0E/$E8/$BF/$EE/$90/$3D/$00/$00/$7D/$05);
  inline($89/$46/$FE/$EB/$3B/$50/$0E/$E8/$5E/$EF/$90/$3D/$00/$00/$73/$07);
  inline($C7/$46/$FE/$19/$FC/$EB/$29/$8B/$F8/$8B/$C2/$8E/$C0/$83/$7E/$FC);
  inline($01/$75/$19/$26/$80/$3D/$09/$74/$13/$55/$B4/$0F/$CD/$10/$5D/$26);
  inline($3A/$45/$16/$74/$07/$C7/$46/$FE/$F9/$FF/$EB/$04/$26/$FF/$6D/$24);
  inline($8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x0DC2 }
procedure InitBlitProcs;
var
  i: Integer;
begin
  for i := 0 to 21 do
  begin
    case i of
      0, 1: Data.Modes[i].BlitProc := @BlitProc1;
      8:    Data.Modes[i].BlitProc := @BlitProc3;
      9:    Data.Modes[i].BlitProc := @BlitProc4;
      16, 17: Data.Modes[i].BlitProc := @BlitProc5;
      19, 20, 21: Data.Modes[i].BlitProc := @BlitProc7;
    else
      Data.Modes[i].BlitProc := @BlitProc2;
    end;
  end;
  Data.BlitReady := 1;
end;

{ 0x0F96 }
procedure BLITPROC1;
begin
  inline($8B/$E5/$5D/$8B/$44/$08/$2B/$44/$04/$40/$8B/$5E/$0A/$03/$D8/$26);
  inline($3B/$5D/$18/$76/$08/$26/$8B/$45/$18/$2B/$46/$0A/$40/$8A/$5C/$03);
  inline($32/$FF/$F7/$E3/$B3/$08/$F6/$F3/$8A/$CC/$32/$E4/$89/$46/$F0/$FF);
  inline($4E/$F0/$C7/$46/$F2/$00/$00/$80/$F9/$00/$74/$11/$C7/$46/$F2/$01);
  inline($00/$B0/$80/$FE/$C9/$D2/$F8/$88/$46/$F4/$FF/$46/$F0/$8B/$56/$0A);
  inline($B1/$04/$26/$2A/$4D/$17/$D3/$EA/$8B/$46/$08/$D1/$E8/$B1/$04/$D3);
  inline($E0/$03/$D0/$D1/$E0/$D1/$E0/$03/$D0/$8B/$46/$08/$25/$01/$00/$89);
  inline($46/$FA/$3D/$01/$00/$75/$04/$81/$C2/$00/$20/$8B/$44/$0A/$2B/$44);
  inline($06/$40/$8B/$5E/$08/$03/$D8/$26/$3B/$5D/$1A/$76/$07/$26/$8B/$45);
  inline($1A/$2B/$46/$08/$8A/$F8/$B3/$00/$26/$8B/$45/$1E/$8E/$C0/$8B/$FA);
  inline($8B/$54/$42/$8B/$46/$FA/$8A/$F0/$B8/$00/$20/$2B/$44/$42/$89/$46);
  inline($FC/$81/$C6/$80/$00/$FC/$32/$ED/$B1/$01/$AC/$8A/$E0/$80/$E4/$C0);
  inline($80/$FC/$C0/$75/$06/$8A/$C8/$80/$E9/$C0/$AC/$3A/$5E/$F0/$72/$1D);
  inline($77/$1E/$83/$7E/$F2/$01/$75/$15/$50/$26/$8A/$25/$0A/$66/$F4/$2A);
  inline($66/$F4/$22/$46/$F4/$0A/$C4/$26/$88/$05/$58/$EB/$03/$26/$88/$05);
  inline($47/$FE/$C3/$3A/$DA/$75/$1C/$FE/$CF/$32/$DB/$80/$FF/$00/$74/$2D);
  inline($80/$F6/$01/$80/$FE/$01/$75/$05/$03/$7E/$FC/$EB/$06/$81/$EF/$B0);
  inline($1F/$2B/$FA/$E2/$B6/$3B/$76/$F6/$76/$11/$56/$0E/$E8/$67/$0D/$90);
  inline($8B/$F0/$73/$07/$C7/$46/$FE/$FD/$FF/$EB/$07/$EB/$89/$C7/$46/$FE);
  inline($00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x10D2 }
procedure BLITPROC2;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$B1/$03/$D3/$E8/$89/$46/$EA/$C7/$46);
  inline($F2/$00/$00/$8B/$44/$08/$2B/$44/$04/$40/$8B/$5E/$0A/$03/$D8/$26);
  inline($3B/$5D/$18/$76/$0F/$26/$8B/$45/$18/$2B/$46/$0A/$40/$A8/$07/$74);
  inline($03/$40/$24/$F8/$8A/$5C/$03/$32/$FF/$F7/$E3/$B3/$08/$F6/$F3/$8A);
  inline($CC/$32/$E4/$89/$46/$F0/$FF/$4E/$F0/$80/$F9/$00/$74/$11/$C7/$46);
  inline($F2/$01/$00/$B0/$80/$FE/$C9/$D2/$F8/$88/$46/$F4/$FF/$46/$F0/$B0);
  inline($05/$BA/$CE/$03/$EE/$42/$B0/$00/$EE/$B0/$08/$BA/$CE/$03/$EE/$42);
  inline($B0/$FF/$EE/$C6/$46/$E8/$01/$B0/$02/$BA/$C4/$03/$EE/$42/$8A/$46);
  inline($E8/$EE/$C7/$46/$E4/$01/$00/$C7/$46/$E6/$08/$00/$80/$7C/$41/$03);
  inline($75/$05/$C7/$46/$E6/$04/$00/$80/$7C/$41/$01/$75/$14/$C7/$46/$E4);
  inline($0F/$00/$C7/$46/$E6/$01/$00/$B0/$02/$BA/$C4/$03/$EE/$42/$B0/$0F);
  inline($EE/$26/$8B/$45/$20/$8B/$5E/$06/$F7/$E3/$8B/$D0/$8B/$46/$0A/$B1);
  inline($03/$D3/$E8/$03/$D0/$8B/$46/$08/$83/$7E/$EA/$50/$74/$14/$83/$7E);
  inline($EA/$64/$74/$1C/$B1/$03/$D3/$E0/$03/$D0/$D1/$E0/$D1/$E0/$03/$D0);
  inline($EB/$20/$B1/$04/$D3/$E0/$03/$D0/$D1/$E0/$D1/$E0/$03/$D0/$EB/$12);
  inline($D1/$E0/$D1/$E0/$03/$D0/$D1/$E0/$D1/$E0/$D1/$E0/$03/$D0/$D1/$E0);
  inline($03/$D0/$8B/$44/$0A/$2B/$44/$06/$40/$89/$46/$EE/$8B/$5E/$08/$03);
  inline($D8/$26/$3B/$5D/$1A/$76/$0B/$26/$8B/$45/$1A/$2B/$46/$08/$40/$89);
  inline($46/$EE/$BB/$00/$00/$26/$8B/$45/$1E/$8E/$C0/$8B/$FA/$8B/$44/$42);
  inline($89/$46/$EC/$81/$C6/$80/$00/$FC/$B9/$01/$00/$AC/$8A/$E0/$80/$E4);
  inline($C0/$80/$FC/$C0/$75/$06/$8A/$C8/$80/$E9/$C0/$AC/$3B/$5E/$F0/$72);
  inline($29/$77/$2A/$83/$7E/$F2/$01/$75/$21/$50/$B0/$08/$BA/$CE/$03/$EE);
  inline($42/$8A/$46/$F4/$EE/$26/$8A/$01/$58/$26/$88/$01/$50/$B0/$08/$BA);
  inline($CE/$03/$EE/$42/$B0/$FF/$EE/$58/$EB/$03/$26/$88/$01/$43/$3B/$5E);
  inline($EC/$75/$28/$33/$DB/$8B/$56/$E6/$D0/$66/$E8/$38/$56/$E8/$76/$0E);
  inline($8B/$56/$E4/$88/$56/$E8/$03/$7E/$EA/$FF/$4E/$EE/$74/$28/$50/$B0);
  inline($02/$BA/$C4/$03/$EE/$42/$8A/$46/$E8/$EE/$58/$E2/$9F/$3B/$76/$F6);
  inline($76/$11/$56/$0E/$E8/$89/$0B/$90/$8B/$F0/$73/$07/$C7/$46/$FE/$FD);
  inline($FF/$EB/$12/$E9/$72/$FF/$B0/$02/$BA/$C4/$03/$EE/$42/$B0/$FF/$EE);
  inline($C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA);
  inline($0C/$00);
end;

{ 0x12B1 }
procedure BLITPROC3;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EA/$8B/$44/$08/$2B/$44/$04);
  inline($40/$8B/$5E/$0A/$03/$D8/$26/$3B/$5D/$18/$76/$07/$26/$8B/$45/$18);
  inline($2B/$46/$0A/$48/$89/$46/$F0/$8B/$46/$08/$86/$E0/$8B/$D0/$D1/$E8);
  inline($D1/$E8/$03/$D0/$8B/$46/$0A/$03/$D0/$8B/$44/$0A/$2B/$44/$06/$40);
  inline($89/$46/$EE/$8B/$5E/$08/$03/$D8/$26/$3B/$5D/$1A/$76/$0B/$26/$8B);
  inline($45/$1A/$2B/$46/$08/$40/$89/$46/$EE/$BB/$00/$00/$26/$8B/$45/$1E);
  inline($8E/$C0/$8B/$FA/$8B/$44/$42/$89/$46/$EC/$81/$C6/$80/$00/$FC/$B9);
  inline($01/$00/$AC/$8A/$E0/$80/$E4/$C0/$80/$FC/$C0/$75/$06/$8A/$C8/$80);
  inline($E9/$C0/$AC/$3B/$5E/$F0/$77/$03/$26/$88/$01/$43/$3B/$5E/$EC/$75);
  inline($0A/$33/$DB/$03/$7E/$EA/$FF/$4E/$EE/$74/$1A/$E2/$E6/$3B/$76/$F6);
  inline($76/$11/$56/$0E/$E8/$B0/$0A/$90/$8B/$F0/$73/$07/$C7/$46/$FE/$FD);
  inline($FF/$EB/$07/$EB/$BA/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x1375 }
procedure BLITPROC4;
begin
  inline($8B/$E5/$5D/$8B/$44/$08/$2B/$44/$04/$40/$8B/$5E/$0A/$03/$D8/$26);
  inline($3B/$5D/$18/$76/$08/$26/$8B/$45/$18/$2B/$46/$0A/$40/$B3/$08/$F6);
  inline($F3/$8A/$CC/$32/$E4/$89/$46/$F0/$FF/$4E/$F0/$C7/$46/$F2/$00/$00);
  inline($80/$F9/$00/$74/$11/$C7/$46/$F2/$01/$00/$B0/$80/$FE/$C9/$D2/$F8);
  inline($88/$46/$F4/$FF/$46/$F0/$8B/$46/$08/$32/$E4/$24/$03/$89/$46/$FA);
  inline($26/$8B/$45/$20/$8B/$5E/$06/$F7/$E3/$8B/$C8/$8B/$46/$08/$8B/$5E);
  inline($0A/$D1/$E8/$D1/$DB/$D1/$E8/$D1/$DB/$D1/$EB/$B4/$5A/$F6/$E4/$03);
  inline($D8/$03/$CB/$8B/$44/$0A/$2B/$44/$06/$40/$89/$46/$EE/$8B/$5E/$08);
  inline($03/$D8/$26/$3B/$5D/$1A/$76/$0B/$26/$8B/$45/$1A/$2B/$46/$08/$40);
  inline($89/$46/$EE/$BB/$00/$00/$8B/$56/$FA/$26/$8B/$45/$1E/$8E/$C0/$8B);
  inline($F9/$8B/$44/$42/$89/$46/$EC/$81/$C6/$80/$00/$FC/$B9/$01/$00/$AC);
  inline($8A/$E0/$80/$E4/$C0/$80/$FC/$C0/$75/$06/$8A/$C8/$80/$E9/$C0/$AC);
  inline($3A/$5E/$F0/$72/$1D/$77/$1E/$83/$7E/$F2/$01/$75/$15/$50/$26/$8A);
  inline($21/$0A/$66/$F4/$2A/$66/$F4/$22/$46/$F4/$0A/$C4/$26/$88/$01/$58);
  inline($EB/$03/$26/$88/$01/$43/$3B/$5E/$EC/$75/$19/$33/$DB/$FF/$4E/$EE);
  inline($74/$2C/$42/$83/$FA/$04/$72/$08/$81/$EF/$A6/$5F/$33/$D2/$EB/$04);
  inline($81/$C7/$00/$20/$E2/$BA/$3B/$76/$F6/$76/$11/$56/$0E/$E8/$79/$09);
  inline($90/$8B/$F0/$73/$07/$C7/$46/$FE/$FD/$FF/$EB/$07/$EB/$8E/$C7/$46);
  inline($FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x14A2 }
procedure BLITPROC5;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EA/$8B/$44/$08/$2B/$44/$04);
  inline($40/$8B/$5E/$0A/$03/$D8/$26/$3B/$5D/$18/$76/$07/$26/$8B/$45/$18);
  inline($2B/$46/$0A/$48/$89/$46/$F0/$8B/$46/$08/$8B/$D8/$B1/$05/$D3/$EB);
  inline($88/$5E/$E2/$D3/$E3/$2B/$C3/$86/$E0/$D1/$E0/$8B/$D0/$D1/$E8/$D1);
  inline($E8/$03/$D0/$8B/$46/$0A/$03/$D0/$8B/$44/$0A/$2B/$44/$06/$40/$89);
  inline($46/$EE/$8B/$5E/$08/$03/$D8/$26/$3B/$5D/$1A/$76/$0B/$26/$8B/$45);
  inline($1A/$2B/$46/$08/$40/$89/$46/$EE/$BB/$00/$00/$26/$8B/$45/$1E/$8E);
  inline($C0/$8B/$FA/$8B/$44/$42/$89/$46/$EC/$81/$C6/$80/$00/$FC/$B0/$0F);
  inline($BA/$CE/$03/$EE/$42/$B0/$05/$EE/$8A/$46/$E2/$8A/$E0/$D0/$E0/$D0);
  inline($E0/$02/$C4/$88/$46/$E2/$B0/$09/$BA/$CE/$03/$EE/$42/$8A/$46/$E2);
  inline($EE/$B9/$01/$00/$AC/$8A/$E0/$80/$E4/$C0/$80/$FC/$C0/$75/$06/$8A);
  inline($C8/$80/$E9/$C0/$AC/$3B/$5E/$F0/$77/$03/$26/$88/$01/$43/$3B/$5E);
  inline($EC/$75/$2A/$33/$DB/$03/$7E/$EA/$FF/$4E/$EE/$74/$3A/$81/$FF/$00);
  inline($50/$72/$1A/$50/$53/$8A/$7E/$E2/$80/$C7/$05/$88/$7E/$E2/$B0/$09);
  inline($BA/$CE/$03/$EE/$42/$8A/$C7/$EE/$5B/$58/$8B/$7E/$0A/$E2/$C6/$3B);
  inline($76/$F6/$76/$11/$56/$0E/$E8/$59/$08/$90/$8B/$F0/$73/$07/$C7/$46);
  inline($FE/$FD/$FF/$EB/$07/$EB/$9A/$C7/$46/$FE/$00/$00/$B0/$09/$BA/$CE);
  inline($03/$EE/$42/$B0/$00/$EE/$B0/$0F/$BA/$CE/$03/$EE/$42/$B0/$00/$EE);
  inline($8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x15CC }
procedure BLITPROC6;
begin
  inline($8B/$E5/$5D/$8B/$44/$08/$2B/$44/$04/$40/$8B/$5E/$0A/$03/$D8/$26);
  inline($3B/$5D/$18/$76/$07/$26/$8B/$45/$18/$2B/$46/$0A/$48/$89/$46/$F0);
  inline($26/$8B/$45/$18/$89/$46/$EA/$8B/$5E/$08/$F7/$E3/$8B/$5E/$0A/$03);
  inline($C3/$83/$D2/$00/$88/$56/$E2/$8B/$D0/$8B/$44/$0A/$2B/$44/$06/$40);
  inline($89/$46/$EE/$8B/$5E/$08/$03/$D8/$26/$3B/$5D/$1A/$76/$0B/$26/$8B);
  inline($45/$1A/$2B/$46/$08/$40/$89/$46/$EE/$26/$8B/$45/$1E/$8E/$C0/$8B);
  inline($FA/$50/$8A/$46/$E2/$8A/$E0/$D0/$E4/$D0/$E4/$D0/$E4/$0A/$C4/$0C);
  inline($40/$BA/$CD/$03/$EE/$58/$8B/$44/$42/$89/$46/$EC/$29/$46/$EA/$33);
  inline($DB/$81/$C6/$80/$00/$FC/$B9/$01/$00/$AC/$8A/$E0/$80/$E4/$C0/$80);
  inline($FC/$C0/$75/$06/$8A/$C8/$80/$E9/$C0/$AC/$3B/$5E/$F0/$77/$03/$26);
  inline($88/$05/$47/$75/$18/$FE/$46/$E2/$50/$8A/$46/$E2/$8A/$E0/$D0/$E4);
  inline($D0/$E4/$D0/$E4/$0A/$C4/$0C/$40/$BA/$CD/$03/$EE/$58/$43/$3B/$5E);
  inline($EC/$75/$24/$33/$DB/$03/$7E/$EA/$73/$18/$FE/$46/$E2/$50/$8A/$46);
  inline($E2/$8A/$E0/$D0/$E4/$D0/$E4/$D0/$E4/$0A/$C4/$0C/$40/$BA/$CD/$03);
  inline($EE/$58/$FF/$4E/$EE/$74/$1A/$E2/$B1/$3B/$76/$F6/$76/$11/$56/$0E);
  inline($E8/$2B/$07/$90/$8B/$F0/$73/$07/$C7/$46/$FE/$FD/$FF/$EB/$1B/$EB);
  inline($85/$50/$B0/$00/$8A/$E0/$D0/$E4/$D0/$E4/$D0/$E4/$0A/$C4/$0C/$40);
  inline($BA/$CD/$03/$EE/$58/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x16F0 }
procedure BLITPROC7;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EA/$8B/$44/$08/$2B/$44/$04);
  inline($40/$8B/$5E/$0A/$03/$D8/$26/$3B/$5D/$18/$76/$07/$26/$8B/$45/$18);
  inline($2B/$46/$0A/$48/$89/$46/$F0/$26/$8B/$45/$18/$89/$46/$EA/$8B/$5E);
  inline($08/$F7/$E3/$8B/$5E/$0A/$03/$C3/$83/$D2/$00/$88/$56/$E2/$8B/$D0);
  inline($8B/$44/$0A/$2B/$44/$06/$40/$89/$46/$EE/$8B/$5E/$08/$03/$D8/$26);
  inline($3B/$5D/$1A/$76/$0B/$26/$8B/$45/$1A/$2B/$46/$08/$40/$89/$46/$EE);
  inline($26/$8B/$45/$1E/$8E/$C0/$8B/$FA/$B0/$06/$BA/$C4/$03/$EE/$42/$B0);
  inline($EA/$EE/$50/$53/$8A/$7E/$E2/$8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4);
  inline($03/$EE/$42/$8A/$C3/$EE/$8A/$DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0);
  inline($E3/$D0/$E3/$BA/$CC/$03/$EC/$24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03);
  inline($EE/$B0/$F6/$BA/$C4/$03/$EE/$42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80);
  inline($C3/$07/$F6/$D3/$80/$E3/$05/$24/$F0/$0A/$C3/$EE/$5B/$58/$8B/$44);
  inline($42/$89/$46/$EC/$29/$46/$EA/$33/$DB/$81/$C6/$80/$00/$FC/$B9/$01);
  inline($00/$AC/$8A/$E0/$80/$E4/$C0/$80/$FC/$C0/$75/$06/$8A/$C8/$80/$E9);
  inline($C0/$AC/$3B/$5E/$F0/$77/$03/$26/$88/$05/$47/$75/$4F/$FE/$46/$E2);
  inline($50/$53/$8A/$7E/$E2/$8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE);
  inline($42/$8A/$C3/$EE/$8A/$DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0);
  inline($E3/$BA/$CC/$03/$EC/$24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0);
  inline($F6/$BA/$C4/$03/$EE/$42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07);
  inline($F6/$D3/$80/$E3/$05/$24/$F0/$0A/$C3/$EE/$5B/$58/$43/$3B/$5E/$EC);
  inline($75/$5B/$33/$DB/$03/$7E/$EA/$73/$4F/$FE/$46/$E2/$50/$53/$8A/$7E);
  inline($E2/$8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42/$8A/$C3/$EE);
  inline($8A/$DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3/$BA/$CC/$03);
  inline($EC/$24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6/$BA/$C4/$03);
  inline($EE/$42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6/$D3/$80/$E3);
  inline($05/$24/$F0/$0A/$C3/$EE/$5B/$58/$FF/$4E/$EE/$74/$1F/$49/$74/$03);
  inline($E9/$3F/$FF/$3B/$76/$F6/$76/$11/$56/$0E/$E8/$43/$05/$90/$8B/$F0);
  inline($73/$07/$C7/$46/$FE/$FD/$FF/$EB/$5D/$E9/$12/$FF/$50/$53/$B7/$00);
  inline($8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42/$8A/$C3/$EE/$8A);
  inline($DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3/$BA/$CC/$03/$EC);
  inline($24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6/$BA/$C4/$03/$EE);
  inline($42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6/$D3/$80/$E3/$05);
  inline($24/$F0/$0A/$C3/$EE/$5B/$58/$B0/$06/$BA/$C4/$03/$EE/$42/$B0/$AE);
  inline($EE/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D);
  inline($CA/$0C/$00);
end;

{ 0x1910 }
procedure ReadPackHeaderRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$86/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$12/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($10/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$86/$00/$8C/$46/$12/$89);
  inline($7E/$10/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$10/$8B/$46/$12);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$B0/$00/$1E/$FC/$8B/$46/$0E/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0C/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$86/$00/$8C);
  inline($46/$0E/$89/$7E/$0C/$F3/$A4/$26/$C6/$05/$00/$1F/$8B/$46/$FC/$50);
  inline($8B/$46/$0E/$50/$8B/$46/$0C/$50/$8B/$46/$0A/$50/$8B/$46/$08/$50);
  inline($0E/$E8/$83/$00/$90/$3D/$00/$00/$74/$05/$89/$46/$FE/$EB/$60/$8C);
  inline($D8/$90/$8E/$D8/$8B/$46/$0A/$8E/$C0/$8B/$7E/$08/$26/$8B/$45/$10);
  inline($0B/$C0/$75/$0C/$26/$8B/$45/$0E/$89/$46/$FA/$3B/$46/$06/$76/$07);
  inline($C7/$46/$FE/$FE/$FF/$EB/$38/$8B/$46/$0A/$8E/$C0/$8B/$7E/$08/$1E);
  inline($8B/$5E/$FC/$8B/$4E/$FA/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$3F/$CD/$21);
  inline($1F/$3B/$46/$FA/$74/$07/$C7/$46/$FE/$FD/$FF/$EB/$12/$26/$8A/$1D);
  inline($80/$FB/$0A/$74/$07/$C7/$46/$FE/$FB/$FF/$EB/$03/$89/$46/$FE/$8B);
  inline($5E/$FC/$B4/$3E/$CD/$21/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D);
  inline($CA/$0E/$00);
end;

{ 0x1A20 }
procedure FindPackEntryRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$82/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$8B/$46/$0C/$8E/$D8/$8B/$76/$0A/$8C/$D0/$8E/$C0/$8B);
  inline($FD/$81/$EF/$82/$00/$8C/$D0/$89/$46/$0C/$89/$7E/$0A/$BB/$00/$00);
  inline($8A/$04/$3C/$7A/$77/$06/$3C/$61/$72/$02/$24/$DF/$3C/$00/$74/$16);
  inline($3C/$2E/$75/$0B/$83/$FB/$08/$74/$06/$26/$C6/$01/$20/$EB/$04/$26);
  inline($88/$01/$46/$43/$EB/$DA/$8C/$D8/$90/$8E/$D8/$8B/$46/$08/$8E/$C0);
  inline($8B/$7E/$06/$1E/$8B/$5E/$0E/$B9/$7A/$00/$8B/$D7/$8C/$C0/$8E/$D8);
  inline($B4/$3F/$CD/$21/$1F/$3D/$7A/$00/$74/$07/$C7/$46/$FE/$F4/$FF/$EB);
  inline($65/$26/$80/$3D/$70/$74/$07/$C7/$46/$FE/$F4/$FF/$EB/$58/$1E/$8B);
  inline($5E/$0E/$B9/$54/$00/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$3F/$CD/$21/$1F);
  inline($3D/$54/$00/$74/$07/$C7/$46/$FE/$F2/$FF/$EB/$3A/$26/$80/$3D/$01);
  inline($74/$07/$C7/$46/$FE/$F3/$FF/$EB/$2D/$8B/$46/$0C/$8E/$D8/$8B/$76);
  inline($0A/$57/$83/$C7/$01/$FC/$B9/$0C/$00/$F3/$A6/$5F/$E3/$13/$8B/$5E);
  inline($0E/$26/$8B/$4D/$10/$26/$8B/$55/$0E/$B0/$01/$B4/$42/$CD/$21/$EB);
  inline($AD/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D);
  inline($CA/$0A/$00);
end;

{ 0x1B10 }
procedure WritePackHeaderRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$84/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$12/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($10/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$84/$00/$8C/$46/$12/$89);
  inline($7E/$10/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$10/$8B/$46/$12);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$74/$01/$1E/$FC/$8B/$46/$0E/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0C/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$84/$00/$8C);
  inline($46/$0E/$89/$7E/$0C/$F3/$A4/$26/$C6/$05/$00/$1F/$8C/$D8/$90/$8E);
  inline($C0/$BF/$BA/$36/$8C/$D0/$8E/$D8/$8B/$F5/$81/$EE/$84/$00/$8C/$C0);
  inline($89/$46/$0E/$89/$7E/$0C/$83/$7E/$06/$01/$75/$02/$EB/$5B/$56/$8A);
  inline($04/$3C/$00/$74/$0F/$3C/$7A/$77/$06/$3C/$61/$72/$02/$24/$DF/$88);
  inline($04/$46/$EB/$EB/$5E/$BB/$00/$00/$B9/$08/$00/$8A/$04/$3C/$00/$74);
  inline($0E/$3C/$2E/$74/$0A/$3C/$2A/$75/$0C/$26/$C6/$01/$3F/$EB/$0A/$26);
  inline($C6/$01/$20/$EB/$04/$26/$88/$01/$46/$43/$E2/$DF/$83/$FB/$0C/$73);
  inline($18/$26/$C6/$01/$2E/$43/$80/$3C/$00/$74/$09/$80/$3C/$2E/$74/$03);
  inline($46/$EB/$F3/$46/$B9/$03/$00/$EB/$C2/$8C/$D8/$90/$8E/$D8/$8C/$D8);
  inline($90/$8E/$C0/$BF/$14/$25/$1E/$8B/$5E/$FC/$B9/$7A/$00/$8B/$D7/$8C);
  inline($C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$7A/$00/$74/$08/$C7/$46/$FE);
  inline($F4/$FF/$E9/$9E/$00/$26/$80/$3D/$70/$74/$08/$C7/$46/$FE/$F4/$FF);
  inline($E9/$90/$00/$83/$7E/$06/$01/$75/$11/$8B/$5E/$FC/$8B/$0E/$B6/$36);
  inline($8B/$16/$B8/$36/$B0/$00/$B4/$42/$CD/$21/$8B/$46/$0A/$8E/$C0/$8B);
  inline($7E/$08/$1E/$8B/$5E/$FC/$B9/$54/$00/$8B/$D7/$8C/$C0/$8E/$D8/$B4);
  inline($3F/$CD/$21/$1F/$3D/$54/$00/$74/$07/$C7/$46/$FE/$F2/$FF/$EB/$53);
  inline($26/$80/$3D/$01/$74/$07/$C7/$46/$FE/$F3/$FF/$EB/$46/$8B/$46/$0E);
  inline($8E/$D8/$8B/$76/$0C/$57/$83/$C7/$01/$B9/$0C/$00/$BB/$00/$00/$8A);
  inline($00/$26/$8A/$21/$43/$3C/$3F/$75/$02/$8A/$C4/$3A/$C4/$E1/$F0/$5F);
  inline($51/$8B/$5E/$FC/$26/$8B/$4D/$10/$26/$8B/$55/$0E/$B0/$01/$B4/$42);
  inline($CD/$21/$59/$E3/$02/$EB/$93/$89/$16/$B6/$36/$A3/$B8/$36/$C7/$46);
  inline($FE/$00/$00/$8B/$5E/$FC/$B4/$3E/$CD/$21/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$0E/$00);
end;

{ 0x1CE4 }
function DisplayImage(FileName: string; A, B, C: Word): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$84/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$0E/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0C/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$84/$00/$8C/$46/$0E/$89);
  inline($7E/$0C/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0C/$8B/$46/$0E);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$A3/$BC/$2D/$73/$07/$C7/$46);
  inline($FE/$FF/$FF/$EB/$68/$8C/$D8/$90/$8E/$C0/$BF/$AC/$25/$83/$3E/$B8);
  inline($2D/$FF/$74/$09/$A1/$B8/$2D/$8E/$C0/$8B/$3E/$BA/$2D/$C7/$06/$BE);
  inline($2D/$00/$00/$C7/$06/$C0/$2D/$00/$00/$1E/$8B/$1E/$BC/$2D/$8B/$0E);
  inline($B6/$2D/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$73/$07/$C7);
  inline($46/$FE/$FD/$FF/$EB/$1F/$8C/$C0/$50/$57/$A1/$B6/$2D/$2D/$0A/$00);
  inline($50/$8B/$46/$0A/$50/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E/$E8/$F0);
  inline($EF/$90/$89/$46/$FE/$8B/$1E/$BC/$2D/$B4/$3E/$CD/$21/$C7/$06/$BC);
  inline($2D/$FF/$FF/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0A/$00);
end;

{ 0x1DB1 }
procedure RefillBufferRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$53/$51/$52/$83/$3E/$BC/$2D/$FF/$75/$03/$F9/$EB/$50/$8C);
  inline($D8/$8E/$C0/$BF/$AC/$25/$83/$3E/$B8/$2D/$FF/$74/$09/$A1/$B8/$2D);
  inline($8E/$C0/$8B/$3E/$BA/$2D/$8B/$46/$06/$2B/$C7/$01/$06/$C0/$2D/$73);
  inline($05/$83/$06/$BE/$2D/$01/$8B/$1E/$BC/$2D/$8B/$0E/$BE/$2D/$8B/$16);
  inline($C0/$2D/$B0/$00/$B4/$42/$CD/$21/$1E/$8B/$1E/$BC/$2D/$8B/$0E/$B6);
  inline($2D/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$89/$7E/$FE/$5A);
  inline($59/$5B/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$02/$00);
end;

{ 0x1E2D }
function LoadMapScreen(ArchiveName, MapFileName: string; A, B, C: Word): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$82/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$12/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($10/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$82/$00/$8C/$46/$12/$89);
  inline($7E/$10/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$10/$8B/$46/$12);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$A3/$BC/$2D/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$C0/$00/$1E/$FC/$8B/$46/$0E/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0C/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$82/$00/$8C);
  inline($46/$0E/$89/$7E/$0C/$F3/$A4/$26/$C6/$05/$00/$1F/$A1/$BC/$2D/$50);
  inline($8B/$46/$0E/$50/$8B/$46/$0C/$50/$8C/$D8/$50/$B8/$14/$25/$50/$0E);
  inline($E8/$35/$FB/$90/$3D/$00/$00/$74/$05/$89/$46/$FE/$EB/$70/$8C/$D8);
  inline($90/$8E/$D8/$8C/$D8/$90/$8E/$C0/$BF/$AC/$25/$83/$3E/$B8/$2D/$FF);
  inline($74/$09/$A1/$B8/$2D/$8E/$C0/$8B/$3E/$BA/$2D/$8B/$1E/$BC/$2D/$B9);
  inline($00/$00/$BA/$00/$00/$B0/$01/$B4/$42/$CD/$21/$89/$16/$BE/$2D/$A3);
  inline($C0/$2D/$1E/$8B/$1E/$BC/$2D/$8B/$0E/$B6/$2D/$8B/$D7/$8C/$C0/$8E);
  inline($D8/$B4/$3F/$CD/$21/$1F/$73/$07/$C7/$46/$FE/$FD/$FF/$EB/$1F/$8C);
  inline($C0/$50/$57/$A1/$B6/$2D/$2D/$0A/$00/$50/$8B/$46/$0A/$50/$8B/$46);
  inline($08/$50/$8B/$46/$06/$50/$0E/$E8/$3A/$EE/$90/$89/$46/$FE/$8B/$1E);
  inline($BC/$2D/$B4/$3E/$CD/$21/$C7/$06/$BC/$2D/$FF/$FF/$8B/$46/$FE/$5F);
  inline($5E/$07/$1F/$8B/$E5/$5D/$CA/$0E/$00);
end;

{ 0x1F53 }
procedure CheckHeaderRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$08/$8E/$D8/$8B/$76/$06/$8A/$04/$3C/$0A/$74/$07);
  inline($C7/$46/$FE/$FB/$FF/$EB/$05/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F);
  inline($5E/$07/$1F/$8B/$E5/$5D/$CA/$04/$00);
end;

{ 0x1F89 }
procedure CopyHeader1Raw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0C/$50/$8B/$46/$0A/$50/$0E/$E8/$9F/$FF/$90/$3D);
  inline($00/$00/$74/$07/$C7/$46/$FE/$FB/$FF/$EB/$1A/$8B/$46/$0C/$8E/$D8);
  inline($8B/$76/$0A/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$B9/$80/$00/$F3/$A4);
  inline($C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA);
  inline($08/$00);
end;

{ 0x1FD8 }
procedure CopyHeader2Raw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E/$E8/$46/$FF/$90/$3D);
  inline($00/$00/$74/$07/$C7/$46/$FE/$FB/$FF/$EB/$1A/$8B/$46/$08/$8E/$D8);
  inline($8B/$76/$06/$8B/$46/$0C/$8E/$C0/$8B/$7E/$0A/$B9/$80/$00/$F3/$A4);
  inline($C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA);
  inline($08/$00);
end;

{ 0x2027 }
procedure DetectImageModeRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$0C/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$C7/$46/$F6/$01/$00/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E);
  inline($E8/$E8/$FE/$90/$3D/$00/$00/$74/$08/$C7/$46/$FE/$FB/$FF/$E9/$3E);
  inline($02/$0E/$E8/$A9/$0F/$90/$89/$46/$F4/$8B/$46/$08/$8E/$D8/$8B/$76);
  inline($06/$8B/$44/$0C/$89/$46/$FC/$8B/$44/$0E/$89/$46/$FA/$8A/$44/$41);
  inline($32/$E4/$89/$46/$F8/$83/$7E/$F8/$03/$75/$03/$FF/$46/$F8/$81/$7E);
  inline($FC/$40/$01/$75/$2D/$80/$7C/$03/$02/$75/$08/$C7/$46/$FE/$00/$00);
  inline($E9/$FC/$01/$83/$7E/$F8/$04/$75/$08/$C7/$46/$FE/$02/$00/$E9/$EE);
  inline($01/$80/$7C/$03/$08/$74/$03/$E9/$BE/$01/$C7/$46/$FE/$08/$00/$E9);
  inline($DD/$01/$81/$7E/$FC/$80/$02/$74/$03/$E9/$04/$01/$81/$7E/$FA/$C8);
  inline($00/$75/$1F/$83/$7E/$F8/$01/$75/$08/$C7/$46/$FE/$01/$00/$E9/$BE);
  inline($01/$83/$7E/$F8/$04/$74/$03/$E9/$8E/$01/$C7/$46/$FE/$03/$00/$E9);
  inline($AD/$01/$81/$7E/$FA/$5E/$01/$75/$4F/$83/$7E/$F8/$01/$75/$0E/$80);
  inline($7C/$03/$01/$75/$08/$C7/$46/$FE/$04/$00/$E9/$92/$01/$83/$7E/$F8);
  inline($04/$75/$08/$C7/$46/$FE/$05/$00/$E9/$84/$01/$80/$7C/$03/$08/$74);
  inline($03/$E9/$54/$01/$83/$7E/$F4/$03/$75/$08/$C7/$46/$FE/$14/$00/$E9);
  inline($6D/$01/$83/$7E/$F4/$02/$75/$08/$C7/$46/$FE/$11/$00/$E9/$5F/$01);
  inline($C7/$46/$FE/$0B/$00/$E9/$57/$01/$81/$7E/$FA/$90/$01/$75/$28/$83);
  inline($7E/$F8/$01/$75/$2C/$80/$7C/$03/$08/$75/$26/$83/$7E/$F4/$03/$75);
  inline($08/$C7/$46/$FE/$13/$00/$E9/$36/$01/$83/$7E/$F4/$02/$75/$12/$C7);
  inline($46/$FE/$10/$00/$E9/$28/$01/$81/$7E/$FA/$E0/$01/$74/$03/$E9/$F7);
  inline($00/$83/$7E/$F8/$01/$75/$0E/$80/$7C/$03/$01/$75/$08/$C7/$46/$FE);
  inline($06/$00/$E9/$0A/$01/$83/$7E/$F8/$04/$75/$08/$C7/$46/$FE/$07/$00);
  inline($E9/$FC/$00/$80/$7C/$03/$08/$74/$03/$E9/$CC/$00/$83/$7E/$F4/$03);
  inline($75/$08/$C7/$46/$FE/$14/$00/$E9/$E5/$00/$83/$7E/$F4/$02/$75/$08);
  inline($C7/$46/$FE/$11/$00/$E9/$D7/$00/$C7/$46/$FE/$0C/$00/$E9/$CF/$00);
  inline($81/$7E/$FC/$D0/$02/$75/$12/$81/$7E/$FA/$5C/$01/$74/$03/$E9/$97);
  inline($00/$C7/$46/$FE/$09/$00/$E9/$B6/$00/$81/$7E/$FC/$20/$03/$74/$03);
  inline($E9/$85/$00/$81/$7E/$FA/$58/$02/$74/$02/$EB/$7C/$83/$7E/$F8/$01);
  inline($75/$28/$80/$7C/$03/$01/$75/$22/$83/$7E/$F4/$03/$75/$08/$C7/$46);
  inline($FE/$12/$00/$E9/$89/$00/$83/$7E/$F4/$02/$75/$07/$C7/$46/$FE/$0F);
  inline($00/$EB/$7C/$C7/$46/$FE/$0A/$00/$EB/$75/$83/$7E/$F8/$04/$75/$21);
  inline($83/$7E/$F4/$03/$75/$07/$C7/$46/$FE/$12/$00/$EB/$62/$83/$7E/$F4);
  inline($02/$75/$07/$C7/$46/$FE/$0E/$00/$EB/$55/$C7/$46/$FE/$0A/$00/$EB);
  inline($4E/$80/$7C/$03/$08/$75/$21/$83/$7E/$F4/$03/$75/$07/$C7/$46/$FE);
  inline($15/$00/$EB/$3B/$83/$7E/$F4/$02/$75/$07/$C7/$46/$FE/$11/$00/$EB);
  inline($2E/$C7/$46/$FE/$0D/$00/$EB/$27/$83/$7E/$F6/$02/$74/$1C/$8B/$44);
  inline($08/$2B/$44/$04/$40/$89/$46/$FC/$8B/$44/$0A/$2B/$44/$06/$40/$89);
  inline($46/$FA/$C7/$46/$F6/$02/$00/$E9/$F4/$FD/$C7/$46/$FE/$FA/$FF/$8B);
  inline($46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$04/$00);
end;

{ 0x22A0 }
function GetImageInfo(ArchiveName, ImageName: string; Header: Pointer): Integer;
begin
  GetImageInfo := GetImageInfoCore(@ArchiveName, @ImageName, Header);
end;

{ 0x2392 }
procedure LoadArchiveImage2Raw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0C/$50/$8B/$46/$0A/$50/$8B/$46/$08/$50/$8B/$46);
  inline($06/$50/$8C/$D8/$1E/$B8/$14/$25/$50/$0E/$E8/$7C/$FF/$90/$3D/$00);
  inline($00/$74/$05/$89/$46/$FE/$EB/$14/$8C/$D8/$90/$8E/$D8/$8C/$D8/$50);
  inline($B8/$14/$25/$50/$0E/$E8/$DE/$FC/$90/$89/$46/$FE/$8B/$46/$FE/$5F);
  inline($5E/$07/$1F/$8B/$E5/$5D/$CA/$08/$00);
end;

{ 0x23E8 }
procedure ConvertPaletteRaw1;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0E/$50/$0E/$E8/$8C/$D9/$90/$3D/$00/$00/$73/$08);
  inline($C7/$46/$FE/$19/$FC/$E9/$B3/$00/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B);
  inline($5D/$22/$8B/$46/$0C/$8E/$D8/$8B/$76/$0A/$8B/$46/$08/$8E/$C0/$8B);
  inline($7E/$06/$83/$FB/$01/$74/$1B/$83/$FB/$02/$74/$31/$83/$FB/$03/$74);
  inline($3C/$83/$FB/$04/$74/$68/$83/$FB/$05/$74/$7B/$C7/$46/$FE/$F7/$FF);
  inline($EB/$79/$8A/$04/$B1/$04/$D2/$E8/$26/$88/$05/$47/$8A/$44/$03/$B1);
  inline($05/$D2/$E8/$26/$88/$05/$C7/$46/$FE/$00/$00/$EB/$5E/$8A/$04/$B1);
  inline($04/$D2/$E8/$26/$88/$05/$C7/$46/$FE/$00/$00/$EB/$4E/$B9/$10/$00);
  inline($8A/$04/$24/$48/$8A/$E0/$46/$8A/$04/$24/$48/$D0/$E8/$0A/$E0/$46);
  inline($8A/$04/$24/$48/$D0/$E8/$D0/$E8/$0A/$E0/$46/$D0/$EC/$26/$88/$25);
  inline($47/$E2/$DD/$26/$C6/$05/$00/$C7/$46/$FE/$00/$00/$EB/$1D/$B9/$30);
  inline($00/$8A/$04/$D0/$E8/$D0/$E8/$26/$88/$05/$46/$47/$49/$75/$F2/$C7);
  inline($46/$FE/$00/$00/$EB/$05/$B9/$00/$03/$EB/$E6/$8B/$46/$FE/$5F/$5E);
  inline($07/$1F/$8B/$E5/$5D/$CA/$0A/$00);
end;

{ 0x24CD }
procedure ConvertPaletteRaw2;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0E/$50/$0E/$E8/$9D/$D8/$90/$3D/$00/$00/$73/$08);
  inline($C7/$46/$FE/$19/$FC/$E9/$E6/$00/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B);
  inline($5D/$22/$8B/$46/$0C/$8E/$C0/$8B/$7E/$0A/$8B/$46/$08/$8E/$D8/$8B);
  inline($76/$06/$83/$FB/$01/$74/$22/$83/$FB/$02/$74/$4C/$83/$FB/$03/$74);
  inline($61/$83/$FB/$04/$75/$03/$E9/$98/$00/$83/$FB/$05/$75/$03/$E9/$A8);
  inline($00/$C7/$46/$FE/$F7/$FF/$E9/$A5/$00/$8A/$04/$B1/$04/$D2/$E0/$26);
  inline($88/$05/$26/$C6/$45/$01/$00/$26/$C6/$45/$02/$00/$8A/$44/$01/$B1);
  inline($05/$D2/$E0/$26/$88/$45/$03/$26/$C6/$45/$04/$00/$26/$C6/$45/$05);
  inline($00/$C7/$46/$FE/$00/$00/$EB/$76/$8A/$04/$B1/$04/$D2/$E0/$26/$88);
  inline($05/$26/$C6/$45/$01/$00/$26/$C6/$45/$02/$00/$C7/$46/$FE/$00/$00);
  inline($EB/$5C/$B9/$10/$00/$8A/$24/$51/$B9/$03/$00/$D0/$E4/$8A/$C4/$24);
  inline($48/$3C/$00/$75/$06/$26/$C6/$05/$00/$EB/$18/$3C/$40/$75/$06/$26);
  inline($C6/$05/$55/$EB/$0E/$3C/$08/$75/$06/$26/$C6/$05/$AA/$EB/$04/$26);
  inline($C6/$05/$FF/$47/$E2/$D5/$59/$46/$E2/$CB/$C7/$46/$FE/$00/$00/$EB);
  inline($1D/$B9/$30/$00/$8A/$04/$D0/$E0/$D0/$E0/$26/$88/$05/$46/$47/$49);
  inline($75/$F2/$C7/$46/$FE/$00/$00/$EB/$05/$B9/$00/$03/$EB/$E6/$8B/$46);
  inline($FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0A/$00);
end;

{ 0x25E5 }
function ApplyPalette(Palette: Pointer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$0E/$E8/$CD/$D6/$90/$3D/$00/$00/$7D/$06/$89/$46/$FE/$E9);
  inline($08/$01/$50/$0E/$E8/$6B/$D7/$90/$3D/$00/$00/$73/$08/$C7/$46/$FE);
  inline($19/$FC/$E9/$F5/$00/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B/$5D/$22/$8B);
  inline($46/$08/$8E/$D8/$8B/$76/$06/$83/$FB/$01/$74/$1F/$83/$FB/$02/$74);
  inline($1A/$83/$FB/$03/$74/$6C/$83/$FB/$04/$74/$7C/$83/$FB/$05/$75/$03);
  inline($E9/$AE/$00/$C7/$46/$FE/$F7/$FF/$E9/$BF/$00/$8A/$34/$8A/$44/$01);
  inline($3C/$04/$7C/$02/$2C/$04/$3C/$00/$75/$04/$B2/$00/$EB/$18/$3C/$01);
  inline($75/$07/$B2/$00/$80/$CE/$10/$EB/$0D/$3C/$02/$75/$04/$B2/$01/$EB);
  inline($05/$B2/$01/$80/$CE/$10/$B7/$01/$8A/$DA/$55/$B4/$0B/$CD/$10/$5D);
  inline($B7/$00/$8A/$DE/$55/$B4/$0B/$CD/$10/$5D/$C7/$46/$FE/$00/$00/$EB);
  inline($79/$8A/$1C/$B7/$00/$55/$B4/$0B/$CD/$10/$5D/$C7/$46/$FE/$00/$00);
  inline($EB/$68/$8C/$D8/$8E/$C0/$8B/$D6/$B0/$02/$55/$B4/$10/$CD/$10/$5D);
  inline($C7/$46/$FE/$00/$00/$EB/$53/$BB/$0F/$00/$8C/$D8/$8E/$C0/$8B/$FE);
  inline($83/$C7/$1E/$26/$8A/$31/$26/$8A/$69/$01/$26/$8A/$49/$02/$53/$B0);
  inline($07/$55/$B4/$10/$CD/$10/$5D/$8A/$DF/$32/$FF/$B0/$10/$55/$B4/$10);
  inline($CD/$10/$5D/$5B/$83/$EF/$02/$4B/$79/$D9/$C7/$46/$FE/$00/$00/$EB);
  inline($19/$8C/$D8/$8E/$C0/$8B/$D6/$B9/$00/$01/$BB/$00/$00/$B0/$12/$55);
  inline($B4/$10/$CD/$10/$5D/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$04/$00);
end;

{ 0x2719 }
procedure ApplyPaletteExRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$04/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$0E/$E8/$8A/$D5/$90/$3D/$00/$00/$7D/$06/$89/$46/$FE/$E9);
  inline($FE/$00/$50/$0E/$E8/$28/$D6/$90/$3D/$00/$00/$73/$08/$C7/$46/$FE);
  inline($19/$FC/$E9/$EB/$00/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B/$5D/$22/$8B);
  inline($46/$08/$8E/$C0/$8B/$7E/$06/$B8/$40/$00/$8E/$D8/$BE/$66/$00/$83);
  inline($FB/$01/$74/$1F/$83/$FB/$02/$74/$1A/$83/$FB/$03/$74/$41/$83/$FB);
  inline($04/$74/$5D/$83/$FB/$05/$75/$03/$E9/$A0/$00/$C7/$46/$FE/$F7/$FF);
  inline($E9/$AD/$00/$8A/$1C/$8A/$FB/$80/$E3/$0F/$26/$88/$1D/$8A/$DF/$80);
  inline($E3/$20/$B1/$04/$D2/$EB/$8A/$D3/$8A/$DF/$80/$E3/$10/$B1/$04/$D2);
  inline($EB/$02/$DA/$26/$88/$5D/$01/$C7/$46/$FE/$00/$00/$E9/$81/$00/$B8);
  inline($00/$00/$B9/$08/$00/$26/$89/$05/$40/$47/$E2/$F9/$B8/$38/$00/$B9);
  inline($08/$00/$26/$89/$05/$40/$47/$E2/$F9/$C7/$46/$FE/$00/$00/$EB/$60);
  inline($B0/$1A/$55/$B4/$10/$CD/$10/$5D/$B1/$04/$80/$FB/$01/$74/$02/$B1);
  inline($06/$8A/$DF/$32/$FF/$D3/$EB/$89/$5E/$FC/$BB/$00/$00/$53/$B0/$07);
  inline($55/$B4/$10/$CD/$10/$5D/$8A/$DF/$32/$FF/$0B/$5E/$FC/$8B/$D7/$B9);
  inline($01/$00/$B0/$17/$55/$B4/$10/$CD/$10/$5D/$83/$C7/$03/$5B/$43/$83);
  inline($FB/$10/$72/$D9/$C7/$46/$FE/$00/$00/$EB/$15/$8B/$D7/$B9/$00/$01);
  inline($BB/$00/$00/$B0/$17/$55/$B4/$10/$CD/$10/$5D/$C7/$46/$FE/$00/$00);
  inline($8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$04/$00);
end;

{ 0x2843 }
procedure SetPaletteModeRaw1;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$10/$50/$0E/$E8/$01/$D5/$90/$3D/$00/$00/$73/$07);
  inline($C7/$46/$FE/$19/$FC/$EB/$74/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B/$5D);
  inline($22/$83/$FB/$05/$75/$44/$8B/$46/$0E/$8E/$D8/$8B/$76/$0C/$80/$7C);
  inline($01/$05/$74/$07/$C7/$46/$FE/$F6/$FF/$EB/$50/$8B/$5E/$0A/$81/$EB);
  inline($00/$03/$8A/$40/$FF/$3C/$0A/$74/$0B/$3C/$0C/$74/$1D/$C7/$46/$FE);
  inline($F7/$FF/$EB/$37/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$03/$F3/$B9/$00);
  inline($03/$F3/$A4/$C7/$46/$FE/$00/$00/$EB/$21/$8B/$46/$10/$50/$8B/$46);
  inline($0E/$50/$8B/$46/$0C/$05/$10/$00/$50/$8B/$46/$08/$50/$8B/$46/$06);
  inline($50/$0E/$E8/$DD/$FA/$90/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E);
  inline($07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x28E8 }
procedure SetPaletteModeRaw2;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$10/$50/$0E/$E8/$52/$D4/$90/$3D/$00/$00/$73/$07);
  inline($C7/$46/$FE/$19/$FC/$EB/$65/$8B/$F8/$8B/$C2/$8E/$C0/$26/$8B/$5D);
  inline($22/$83/$FB/$05/$75/$35/$8B/$46/$0E/$8E/$C0/$8B/$7E/$0C/$26/$80);
  inline($7D/$01/$05/$74/$07/$C7/$46/$FE/$F6/$FF/$EB/$40/$8B/$5E/$0A/$81);
  inline($EB/$00/$03/$26/$8A/$41/$FF/$3C/$0A/$74/$0B/$3C/$0C/$74/$0C/$C7);
  inline($46/$FE/$F7/$FF/$EB/$26/$26/$C6/$41/$FF/$0C/$8B/$46/$10/$50/$8B);
  inline($46/$0E/$50/$8B/$46/$0C/$05/$10/$00/$50/$8B/$46/$08/$50/$8B/$46);
  inline($06/$50/$0E/$E8/$2C/$FB/$90/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F);
  inline($5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x297E }
function LoadPalette(ImageHandle: Word; FileName: string; Palette: Pointer): Integer;
begin
  LoadPalette := LoadPaletteCore(ImageHandle, @FileName, Palette);
end;

{ 0x2B1B }
procedure LoadRawImageFileRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$86/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$0C/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0A/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$86/$00/$8C/$46/$0C/$89);
  inline($7E/$0A/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0A/$8B/$46/$0C);
  inline($8E/$D8/$B0/$02/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$82/$01/$8B/$46/$0E/$50/$0E/$E8/$33/$D3/$90/$3D);
  inline($00/$00/$73/$07/$C7/$46/$FE/$19/$FC/$EB/$8B/$8B/$F8/$8B/$C2/$8E);
  inline($C0/$26/$8B/$5D/$22/$83/$FB/$05/$74/$17/$8B/$5E/$FC/$B9/$00/$00);
  inline($BA/$10/$00/$B0/$00/$B4/$42/$CD/$21/$C7/$46/$FA/$30/$00/$E9/$0E);
  inline($01/$C7/$46/$FA/$00/$03/$8C/$D8/$90/$8E/$C0/$BF/$AC/$25/$8B/$46);
  inline($08/$8E/$D8/$8B/$76/$06/$1E/$8B/$5E/$FC/$B9/$0A/$00/$8B/$D7/$8C);
  inline($C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$26/$80/$7D/$01/$05/$74/$62/$26);
  inline($C6/$45/$01/$05/$8B/$5E/$FC/$B9/$00/$00/$BA/$00/$00/$B0/$00/$B4);
  inline($42/$CD/$21/$1E/$8B/$5E/$FC/$B9/$0A/$00/$8B/$D7/$8C/$C0/$8E/$D8);
  inline($B4/$40/$CD/$21/$1F/$8B/$5E/$FC/$2B/$C9/$2B/$D2/$B0/$02/$B4/$42);
  inline($CD/$21/$52/$50/$B0/$00/$B4/$42/$CD/$21/$58/$5A/$8B/$5E/$FC/$8B);
  inline($CA/$8B/$D0/$B0/$00/$B4/$42/$CD/$21/$26/$C6/$05/$0C/$1E/$8B/$5E);
  inline($FC/$B9/$01/$00/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$40/$CD/$21/$1F/$EB);
  inline($7E/$8B/$5E/$FC/$2B/$C9/$2B/$D2/$B0/$02/$B4/$42/$CD/$21/$52/$50);
  inline($B0/$00/$B4/$42/$CD/$21/$58/$5A/$8B/$5E/$FC/$8B/$CA/$8B/$D0/$B0);
  inline($00/$B4/$42/$CD/$21/$8B/$5E/$FC/$B9/$FF/$FF/$BA/$FF/$FC/$B0/$01);
  inline($B4/$42/$CD/$21/$1E/$8B/$5E/$FC/$B9/$01/$00/$8B/$D7/$8C/$C0/$8E);
  inline($D8/$B4/$3F/$CD/$21/$1F/$26/$8A/$1D/$80/$FB/$0A/$74/$0C/$80/$FB);
  inline($0C/$74/$2C/$C7/$46/$FE/$F7/$FF/$EB/$57/$26/$C6/$05/$0C/$8B/$5E);
  inline($FC/$B9/$FF/$FF/$BA/$FF/$FF/$B0/$01/$B4/$42/$CD/$21/$1E/$8B/$5E);
  inline($FC/$B9/$01/$00/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$40/$CD/$21/$1F/$8B);
  inline($46/$0E/$50/$8C/$D8/$90/$8E/$C0/$06/$BF/$AC/$25/$57/$8B/$46/$08);
  inline($50/$8B/$46/$06/$50/$0E/$E8/$1E/$F9/$90/$1E/$8B/$5E/$FC/$8B/$4E);
  inline($FA/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$40/$CD/$21/$1F/$C7/$46/$FE/$00);
  inline($00/$8B/$5E/$FC/$B4/$3E/$CD/$21/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B);
  inline($E5/$5D/$CA/$0A/$00);
end;

{ 0x2CFD }
procedure LoadImageFile2Raw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$8A/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$10/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0E/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$8A/$00/$8C/$46/$10/$89);
  inline($7E/$0E/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0E/$8B/$46/$10);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$8A/$01/$1E/$FC/$8B/$46/$0C/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0A/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$8A/$00/$8C);
  inline($46/$0C/$89/$7E/$0A/$F3/$A4/$26/$C6/$05/$00/$1F/$8B/$46/$FC/$50);
  inline($8B/$46/$0C/$50/$8B/$46/$0A/$50/$8C/$D8/$50/$B8/$14/$25/$50/$0E);
  inline($E8/$DB/$ED/$90/$3D/$00/$00/$74/$06/$89/$46/$FE/$E9/$3A/$01/$8C);
  inline($D8/$90/$8E/$D8/$BE/$14/$25/$8B/$44/$10/$89/$46/$F8/$8B/$44/$0E);
  inline($89/$46/$F6/$8B/$46/$12/$50/$0E/$E8/$EA/$D0/$90/$3D/$00/$00/$73);
  inline($08/$C7/$46/$FE/$19/$FC/$E9/$17/$01/$8B/$F8/$8B/$C2/$8E/$C0/$26);
  inline($8B/$5D/$22/$83/$FB/$05/$74/$03/$E9/$AF/$00/$1E/$8B/$5E/$FC/$B9);
  inline($80/$00/$8B/$D6/$8C/$D8/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$80/$00);
  inline($74/$08/$C7/$46/$FE/$FD/$FF/$E9/$DF/$00/$80/$7C/$01/$05/$74/$08);
  inline($C7/$46/$FE/$F6/$FF/$E9/$D1/$00/$8B/$5E/$FC/$8B/$4E/$F8/$8B/$56);
  inline($F6/$B0/$01/$B4/$42/$CD/$21/$8B/$5E/$FC/$B9/$FF/$FF/$BA/$7F/$FC);
  inline($B0/$01/$B4/$42/$CD/$21/$1E/$8B/$5E/$FC/$B9/$01/$00/$8B/$D6/$8C);
  inline($D8/$8E/$D8/$B4/$3F/$CD/$21/$1F/$8A/$1C/$89/$5E/$FA/$80/$FB/$0A);
  inline($74/$0D/$80/$FB/$0C/$74/$08/$C7/$46/$FE/$F7/$FF/$E9/$8A/$00/$8B);
  inline($46/$08/$8E/$C0/$8B/$7E/$06/$1E/$8B/$5E/$FC/$B9/$00/$03/$8B/$D7);
  inline($8C/$C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$00/$03/$74/$07/$C7/$46);
  inline($FE/$FD/$FF/$EB/$64/$8C/$C0/$8E/$D8/$8B/$F7/$8B/$5E/$FA/$80/$FB);
  inline($0C/$74/$44/$C7/$46/$FE/$00/$00/$EB/$4F/$8C/$D8/$90/$8E/$D8/$BE);
  inline($AC/$25/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$8B/$5E/$FC/$B9/$00/$00);
  inline($BA/$10/$00/$B0/$01/$B4/$42/$CD/$21/$1E/$8B/$5E/$FC/$B9/$30/$00);
  inline($8B/$D6/$8C/$D8/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$30/$00/$74/$07);
  inline($C7/$46/$FE/$FD/$FF/$EB/$12/$8B/$46/$12/$50/$1E/$56/$06/$57/$0E);
  inline($E8/$29/$F6/$90/$C7/$46/$FE/$00/$00/$8B/$5E/$FC/$B4/$3E/$CD/$21);
  inline($8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0E/$00);
end;

{ 0x2EE7 }
procedure InitDisplaySystemRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$0A/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$26/$C7/$05/$00/$00/$26);
  inline($C7/$45/$02/$00/$00/$C6/$46/$FC/$01/$C6/$46/$FA/$01/$C6/$46/$F8);
  inline($01/$C6/$46/$F6/$01/$80/$7E/$FC/$01/$75/$05/$0E/$E8/$3D/$00/$90);
  inline($80/$7E/$FA/$01/$75/$05/$0E/$E8/$22/$01/$90/$80/$7E/$F8/$01/$75);
  inline($05/$0E/$E8/$71/$01/$90/$80/$7E/$F6/$01/$75/$05/$0E/$E8/$84/$01);
  inline($90/$0E/$E8/$EE/$01/$90/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E);
  inline($07/$1F/$8B/$E5/$5D/$CA/$04/$00);
end;

{ 0x2F5C }
procedure DETECTVGARAW;
begin
  inline($8B/$E5/$5D/$B0/$00/$55/$B4/$1A/$CD/$10/$5D/$3C/$1A/$74/$03/$E9);
  inline($D6/$00/$B9/$02/$00/$80/$FB/$00/$75/$0C/$26/$C6/$05/$00/$26/$C6);
  inline($45/$01/$00/$E9/$8E/$00/$80/$FB/$01/$75/$0B/$26/$C6/$05/$01/$26);
  inline($C6/$45/$01/$01/$EB/$7E/$80/$FB/$02/$75/$0B/$26/$C6/$05/$02/$26);
  inline($C6/$45/$01/$02/$EB/$6E/$80/$FB/$04/$75/$0B/$26/$C6/$05/$03/$26);
  inline($C6/$45/$01/$03/$EB/$5E/$80/$FB/$05/$75/$0B/$26/$C6/$05/$03/$26);
  inline($C6/$45/$01/$01/$EB/$4E/$80/$FB/$07/$75/$0B/$26/$C6/$05/$04/$26);
  inline($C6/$45/$01/$05/$EB/$3E/$80/$FB/$08/$75/$0B/$26/$C6/$05/$05/$26);
  inline($C6/$45/$01/$05/$EB/$2E/$80/$FB/$0A/$75/$0B/$26/$C6/$05/$04/$26);
  inline($C6/$45/$01/$03/$EB/$1E/$80/$FB/$0B/$75/$0B/$26/$C6/$05/$04/$26);
  inline($C6/$45/$01/$04/$EB/$0E/$80/$FB/$0C/$75/$09/$26/$C6/$05/$04/$26);
  inline($C6/$45/$01/$05/$49/$74/$08/$8A/$DF/$83/$C7/$02/$E9/$56/$FF/$83);
  inline($EF/$02/$C6/$46/$FA/$00/$C6/$46/$F8/$00/$C6/$46/$F6/$00/$57/$26);
  inline($80/$3D/$01/$74/$09/$83/$C7/$02/$26/$80/$3D/$01/$75/$09/$C6/$46);
  inline($F6/$01/$26/$C7/$05/$00/$00/$5F/$CB);
end;

{ 0x3042 }
procedure DETECTMONORAW;
begin
  inline($8B/$E5/$5D/$B3/$10/$55/$B4/$12/$CD/$10/$5D/$80/$FB/$10/$74/$42);
  inline($8A/$C1/$3C/$01/$77/$04/$B4/$02/$EB/$22/$3C/$03/$77/$04/$B4/$03);
  inline($EB/$1A/$3C/$05/$77/$04/$B4/$01/$EB/$12/$3C/$07/$77/$04/$B4/$02);
  inline($EB/$0A/$3C/$09/$77/$04/$B4/$03/$EB/$02/$B4/$01/$B0/$03/$0E/$E8);
  inline($E7/$00/$90/$80/$FC/$01/$74/$06/$C6/$46/$F8/$00/$EB/$04/$C6/$46);
  inline($F6/$00/$CB);
end;

{ 0x3092 }
procedure DETECTVGAMODERAW;
begin
  inline($8B/$E5/$5D/$BA/$D4/$03/$0E/$E8/$5C/$00/$90/$72/$09/$B0/$02/$B4);
  inline($02/$0E/$E8/$BA/$00/$90/$CB);
end;

{ 0x30A6 }
procedure DETECTMONOCARDRAW;
begin
  inline($8B/$E5/$5D/$BA/$B4/$03/$0E/$E8/$3E/$00/$90/$72/$36/$BA/$BA/$03);
  inline($EC/$24/$80/$8A/$E0/$B9/$00/$80/$EC/$24/$80/$3A/$E0/$E1/$F9/$75);
  inline($06/$B0/$01/$B4/$01/$EB/$17/$EC/$8A/$D0/$B4/$01/$B0/$80/$80/$E2);
  inline($70/$74/$0B/$B0/$81/$80/$FA/$10/$74/$04/$B0/$82/$B4/$03/$0E/$E8);
  inline($6F/$00/$90/$CB);
end;

{ 0x30E7 }
procedure DETECTDACRAW;
begin
  inline($8B/$E5/$5D/$B0/$0F/$EE/$42/$EC/$8A/$E0/$B0/$66/$EE/$B9/$00/$01);
  inline($E2/$FE/$EC/$86/$E0/$EE/$80/$FC/$66/$74/$01/$F9/$CB);
end;

{ 0x3101 }
procedure SWAPCURSORRAW;
begin
  inline($8B/$E5/$5D/$26/$80/$7D/$02/$00/$74/$33/$26/$80/$3D/$04/$7D/$2D);
  inline($26/$80/$7D/$02/$04/$7D/$26/$55/$B4/$0F/$CD/$10/$5D/$24/$07/$3C);
  inline($07/$74/$09/$26/$80/$7D/$01/$01/$75/$13/$EB/$07/$26/$80/$7D/$01);
  inline($01/$74/$0A/$26/$8B/$05/$26/$87/$45/$02/$26/$89/$05/$CB);
end;

{ 0x313C }
procedure SETCURSORRAW;
begin
  inline($8B/$E5/$5D/$26/$80/$3D/$00/$75/$05/$26/$89/$05/$EB/$04/$26/$89);
  inline($45/$02/$CB);
end;

{ 0x314C }
procedure DetectGraphicsAdapterRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$B0/$00/$55/$B4/$6F/$CD/$10/$5D/$32/$C0/$81/$FB/$37/$56);
  inline($75/$08/$C7/$46/$FE/$03/$00/$E9/$80/$00/$B8/$00/$C0/$8E/$C0/$BF);
  inline($00/$00/$B9/$F4/$01/$B0/$50/$F2/$AE/$E3/$37/$26/$80/$3D/$41/$75);
  inline($F6/$26/$80/$7D/$01/$52/$75/$EF/$26/$80/$7D/$02/$41/$75/$E8/$26);
  inline($80/$7D/$03/$44/$75/$E1/$26/$80/$7D/$04/$49/$75/$DA/$26/$80/$7D);
  inline($05/$53/$75/$D3/$26/$80/$7D/$06/$45/$75/$CC/$C7/$46/$FE/$02/$00);
  inline($EB/$38/$B8/$00/$C0/$8E/$C0/$BF/$00/$00/$B9/$F4/$01/$B0/$54/$F2);
  inline($AE/$E3/$22/$26/$80/$3D/$73/$75/$F6/$26/$80/$7D/$01/$65/$75/$EF);
  inline($26/$80/$7D/$02/$6E/$75/$E8/$26/$80/$7D/$03/$67/$75/$E1/$C7/$46);
  inline($FE/$01/$00/$EB/$05/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CB);
end;

{ 0x31FE }
function ConfigureDisplay(A1, A2, A3, A4, A5, A6: Word): Integer;
begin
  if A2 > 1 then
  begin
    ConfigureDisplay := -16;
    Exit;
  end;
  Data.PrinterModeA := A2;
  if A1 > 2 then
  begin
    ConfigureDisplay := -17;
    Exit;
  end;
  Data.PrinterPort := A1;
  Data.PrinterModeB := A3;
  Data.PrinterType := A4;
  Data.PrinterMode := A6;
  Data.PrinterFlag := A5;
  ConfigureDisplay := 0;
end;

{ 0x3265 }
procedure InitPrinterSequencesRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8C/$D8/$90/$8E/$C0/$C6/$06/$D4/$36/$01/$8B/$46/$0A/$8B);
  inline($0E/$CC/$36/$83/$F9/$00/$74/$2C/$83/$F9/$01/$75/$0C/$D1/$E8/$D1);
  inline($E8/$8B/$C8/$03/$C1/$03/$C1/$EB/$1B/$83/$F9/$02/$75/$04/$D1/$E8);
  inline($EB/$12/$83/$F9/$03/$75/$06/$D1/$E8/$D1/$E8/$EB/$07/$83/$F9/$04);
  inline($75/$02/$D1/$E0/$A3/$D2/$36/$83/$3E/$CC/$31/$01/$74/$09/$83/$3E);
  inline($CC/$31/$02/$74/$02/$D1/$E8/$BB/$00/$00/$53/$50/$06/$BF/$27/$37);
  inline($57/$0E/$E8/$19/$05/$90/$BF/$23/$37/$04/$03/$26/$88/$05/$B8/$00);
  inline($00/$50/$8B/$46/$08/$50/$06/$BF/$F6/$36/$57/$0E/$E8/$FF/$04/$90);
  inline($03/$F8/$26/$C6/$05/$78/$40/$47/$50/$B8/$00/$00/$50/$8B/$46/$06);
  inline($50/$06/$57/$0E/$E8/$E7/$04/$90/$5B/$03/$F8/$26/$C6/$05/$59/$40);
  inline($03/$C3/$BF/$F2/$36/$04/$03/$26/$88/$05/$8B/$16/$CA/$36/$B4/$02);
  inline($CD/$17/$F6/$C4/$29/$74/$07/$C7/$46/$FE/$EE/$FF/$EB/$59/$83/$3E);
  inline($D0/$36/$01/$75/$10/$BE/$D5/$36/$0E/$E8/$D4/$01/$90/$BE/$D8/$36);
  inline($0E/$E8/$CC/$01/$90/$BE/$DE/$36/$0E/$E8/$C4/$01/$90/$BE/$F2/$36);
  inline($0E/$E8/$BC/$01/$90/$83/$3E/$CC/$31/$01/$74/$1B/$83/$3E/$CC/$31);
  inline($02/$74/$0A/$BE/$08/$37/$0E/$E8/$A6/$01/$90/$EB/$12/$BE/$00/$37);
  inline($0E/$E8/$9C/$01/$90/$EB/$08/$BE/$10/$37/$0E/$E8/$92/$01/$90/$BE);
  inline($18/$37/$0E/$E8/$8A/$01/$90/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5);
  inline($5D/$CA/$06/$00);
end;

{ 0x3396 }
procedure SendPrinterInitRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$BE/$1E/$37/$0E/$E8/$5C/$01/$90/$83/$3E/$CE/$36/$01/$75);
  inline($08/$BE/$EC/$36/$0E/$E8/$4D/$01/$90/$8B/$46/$FE/$5F/$5E/$07/$1F);
  inline($8B/$E5/$5D/$CB);
end;

{ 0x33C7 }
procedure PrintBitmapRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$0E/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0E/$8E/$D8/$8B/$76/$0C/$8C/$D8/$90/$8E/$C0/$89);
  inline($76/$F4/$8B/$5E/$0A/$03/$5E/$F4/$4B/$89/$5E/$F2/$8A/$04/$3C/$0A);
  inline($74/$08/$C7/$46/$FE/$FB/$FF/$E9/$EF/$00/$80/$7C/$41/$01/$75/$08);
  inline($80/$7C/$03/$01/$75/$02/$EB/$08/$C7/$46/$FE/$ED/$FF/$E9/$D9/$00);
  inline($8B/$44/$08/$2B/$44/$04/$40/$99/$BB/$08/$00/$F7/$F3/$8B/$CA/$89);
  inline($46/$F8/$FF/$4E/$F8/$C6/$46/$FA/$00/$80/$F9/$00/$74/$10/$C6/$46);
  inline($FA/$01/$B0/$80/$FE/$C9/$D2/$F8/$88/$46/$FC/$FF/$46/$F8/$8B/$5C);
  inline($0A/$2B/$5C/$06/$43/$26/$89/$1E/$C8/$31/$8B/$44/$42/$89/$46/$F6);
  inline($50/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E/$E8/$EA/$FD/$90/$8C/$D8);
  inline($90/$8E/$C0/$BF/$C8/$2D/$8B/$46/$0E/$8E/$D8/$8B/$76/$0C/$81/$C6);
  inline($80/$00/$BB/$00/$00/$FC/$B9/$01/$00/$AC/$8A/$E0/$80/$E4/$C0/$80);
  inline($FC/$C0/$75/$06/$8A/$C8/$80/$E9/$C0/$AC/$3B/$5E/$F8/$72/$19/$77);
  inline($1A/$80/$7E/$FA/$01/$75/$11/$50/$8A/$66/$FC/$22/$C4/$80/$F4/$FF);
  inline($0A/$C4/$26/$88/$01/$58/$EB/$03/$26/$88/$01/$43/$3B/$5E/$F6/$75);
  inline($1B/$50/$51/$0E/$E8/$5E/$00/$90/$59/$58/$73/$07/$C7/$46/$FE/$EC);
  inline($FF/$EB/$21/$33/$DB/$26/$FF/$0E/$C8/$31/$74/$13/$E2/$BC/$3B/$76);
  inline($F2/$72/$0A/$56/$0E/$E8/$D8/$E9/$90/$72/$0E/$8B/$F0/$EB/$97/$C7);
  inline($46/$FE/$00/$00/$0E/$E8/$9A/$FE/$90/$8B/$46/$FE/$5F/$5E/$07/$1F);
  inline($8B/$E5/$5D/$CA/$0A/$00);
end;

{ 0x34FA }
procedure PrinterWriteStringRaw;
begin
  inline($8B/$E5/$5D/$AC/$8A/$C8/$32/$ED/$8B/$16/$CA/$36/$AC/$B4/$00/$CD);
  inline($17/$E2/$F9/$CB);
end;

{ 0x350B }
procedure CaptureScreenRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$04/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$C7/$46/$FC/$00/$00/$8C/$D8/$90/$8E/$C0/$BE/$C8/$2D/$8B);
  inline($FE/$83/$3E/$CC/$36/$00/$75/$03/$E9/$C3/$01/$83/$3E/$CC/$36/$01);
  inline($74/$03/$E9/$91/$00/$A1/$C8/$31/$25/$03/$00/$3D/$00/$00/$75/$03);
  inline($E9/$62/$02/$8B/$0E/$D2/$36/$8A/$24/$80/$E4/$E0/$8A/$04/$24/$0E);
  inline($D0/$E0/$0A/$E0/$8A/$44/$01/$24/$C0/$D0/$C0/$D0/$C0/$0A/$E0/$88);
  inline($25/$8A/$64/$01/$D0/$E4/$D0/$E4/$8A/$C4/$80/$E4/$80/$24/$38/$D0);
  inline($E0/$0A/$E0/$8A/$44/$02/$24/$E0/$D0/$E8/$D0/$E8/$D0/$E8/$D0/$E8);
  inline($0A/$E0/$8A/$44/$02/$24/$08/$D0/$E8/$D0/$E8/$D0/$E8/$0A/$E0/$88);
  inline($65/$01/$8A/$64/$02/$80/$E4/$06/$D0/$CC/$D0/$CC/$D0/$CC/$8A/$44);
  inline($03/$24/$E0/$D0/$E8/$D0/$E8/$0A/$E0/$8A/$44/$03/$24/$0E/$D0/$E8);
  inline($0A/$E0/$88/$65/$02/$83/$C6/$04/$83/$C7/$03/$83/$E9/$03/$83/$F9);
  inline($00/$7F/$84/$E9/$28/$01/$83/$3E/$CC/$36/$02/$75/$46/$A1/$C8/$31);
  inline($25/$01/$00/$3D/$00/$00/$74/$03/$E9/$CA/$01/$8B/$0E/$D2/$36/$8A);
  inline($24/$80/$E4/$C0/$8A/$04/$24/$0C/$D0/$E0/$D0/$E0/$0A/$E0/$8A/$44);
  inline($01/$24/$C0/$D0/$E8/$D0/$E8/$D0/$E8/$D0/$E8/$0A/$E0/$8A/$44/$01);
  inline($24/$0C/$D0/$E8/$D0/$E8/$0A/$E0/$88/$25/$83/$C6/$02/$47/$E2/$CF);
  inline($E9/$DB/$00/$83/$3E/$CC/$36/$03/$75/$71/$A1/$C8/$31/$25/$03/$00);
  inline($3D/$00/$00/$74/$03/$E9/$7D/$01/$8B/$0E/$D2/$36/$8A/$24/$80/$E4);
  inline($80/$8A/$04/$24/$08/$D0/$E0/$D0/$E0/$D0/$E0/$0A/$E0/$8A/$44/$01);
  inline($24/$80/$D0/$E8/$D0/$E8/$0A/$E0/$8A/$44/$01/$24/$08/$D0/$E0/$0A);
  inline($E0/$8A/$44/$02/$24/$80/$D0/$E8/$D0/$E8/$D0/$E8/$D0/$E8/$0A/$E0);
  inline($8A/$44/$02/$24/$08/$D0/$E8/$0A/$E0/$8A/$44/$03/$24/$80/$D0/$C0);
  inline($D0/$C0/$0A/$E0/$8A/$44/$03/$24/$08/$D0/$E8/$D0/$E8/$D0/$E8/$0A);
  inline($E0/$88/$25/$83/$C6/$04/$47/$E2/$A3/$EB/$63/$83/$3E/$CC/$36/$04);
  inline($74/$02/$EB/$5A/$8B/$0E/$D2/$36/$8B/$D9/$4B/$8A/$30/$D1/$E3/$43);
  inline($51/$B9/$02/$00/$33/$C0/$8A/$D6/$80/$E2/$01/$0A/$C2/$D0/$E2/$0A);
  inline($C2/$8A/$D6/$80/$E2/$02/$D0/$E2/$0A/$C2/$D0/$E2/$0A/$C2/$8A/$D6);
  inline($80/$E2/$04/$D0/$E2/$D0/$E2/$0A/$C2/$D0/$E2/$0A/$C2/$8A/$D6/$80);
  inline($E2/$08/$D0/$E2/$D0/$E2/$D0/$E2/$0A/$C2/$D0/$E2/$0A/$C2/$88/$01);
  inline($4B/$D0/$EE/$D0/$EE/$D0/$EE/$D0/$EE/$E2/$B9/$59/$E2/$AA/$83/$3E);
  inline($CC/$31/$01/$74/$52/$83/$3E/$CC/$31/$02/$74/$4B/$80/$36/$D4/$36);
  inline($01/$80/$3E/$D4/$36/$01/$75/$03/$E9/$9A/$00/$BE/$C8/$2D/$8B/$FE);
  inline($8B/$0E/$D2/$36/$D1/$E9/$8A/$24/$80/$E4/$C0/$8A/$04/$24/$0C/$D0);
  inline($E0/$D0/$E0/$0A/$E0/$8A/$44/$01/$24/$C0/$D0/$E8/$D0/$E8/$D0/$E8);
  inline($D0/$E8/$0A/$E0/$8A/$44/$01/$24/$0C/$D0/$E8/$D0/$E8/$0A/$E0/$88);
  inline($25/$83/$C6/$02/$47/$E2/$CF/$BE/$23/$37/$0E/$E8/$94/$FD/$90/$B0);
  inline($57/$8B/$16/$CA/$36/$B4/$00/$CD/$17/$BE/$C8/$2D/$8B/$16/$CA/$36);
  inline($8B/$0E/$D2/$36/$83/$3E/$CC/$31/$01/$74/$09/$83/$3E/$CC/$31/$02);
  inline($74/$02/$D1/$E9/$AC/$34/$FF/$B4/$00/$CD/$17/$E2/$F7/$83/$3E/$CC);
  inline($36/$04/$75/$0C/$FF/$46/$FC/$83/$7E/$FC/$02/$73/$03/$E9/$5E/$FF);
  inline($55/$B4/$01/$CD/$16/$5D/$74/$0D/$55/$B4/$00/$CD/$16/$5D/$3C/$1B);
  inline($75/$03/$F9/$EB/$01/$F8/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D);
  inline($CB);
end;

{ 0x37B9 }
procedure NoOpRaw;
begin
  inline($8B/$E5/$5D/$CB);
end;

{ 0x37BA }
procedure FormatDecimalRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$04/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$8B/$56/$0C/$8B/$46/$0A);
  inline($33/$C9/$33/$F6/$C6/$46/$FC/$30/$3B/$94/$35/$37/$74/$04/$72/$15);
  inline($EB/$06/$3B/$84/$33/$37/$72/$0D/$2B/$84/$33/$37/$1B/$94/$35/$37);
  inline($FE/$46/$FC/$EB/$E3/$83/$F9/$00/$75/$06/$80/$7E/$FC/$30/$74/$08);
  inline($8A/$5E/$FC/$26/$88/$1D/$41/$47/$83/$FE/$24/$74/$09/$C6/$46/$FC);
  inline($30/$83/$C6/$04/$EB/$C2/$83/$F9/$00/$75/$06/$26/$C6/$05/$30/$41);
  inline($47/$26/$C6/$05/$24/$89/$4E/$FE/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B);
  inline($E5/$5D/$CA/$08/$00);
end;

{ 0x383C }
procedure InitPrinterDefaults;
var
  i: Integer;
begin
  Data.PrinterModeA := 0;
  Data.PrinterModeB := 1;
  Data.PrinterPort := 0;
  Data.PrinterType := 0;
  Data.PrinterMode := 1;
  Data.PrinterFlag := 1;
  for i := 0 to 81 do
    Data.PrinterSeqArea[i] := PrinterSeqConst[i];
  for i := 0 to 9 do
    Data.Divisors[i] := DivisorConst[i];
end;

{ 0x3A52 }
function CheckEmsDriver: Integer;
var
  R: Registers;
  i: Integer;
  ok: Boolean;
const
  EmsName = 'EMMXXXX0';
begin
  R.AX := $3567;
  Intr($21, R);
  ok := True;
  if (Mem[R.ES:$000A] <> $45) or (Mem[R.ES:$000B] <> $4D) or
     (Mem[R.ES:$000C] <> $4D) or (Mem[R.ES:$000D] <> $58) or
     (Mem[R.ES:$000E] <> $58) or (Mem[R.ES:$000F] <> $58) or
     (Mem[R.ES:$0010] <> $58) or (Mem[R.ES:$0011] <> $30) then
    ok := False;
  if ok then
    CheckEmsDriver := 0
  else
    CheckEmsDriver := -21;
end;

{ 0x3AAF }
procedure CalcImageSizeRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0A/$50/$0E/$E8/$99/$C4/$90/$3D/$00/$00/$73/$0A);
  inline($C7/$46/$FE/$19/$FC/$BA/$FF/$FF/$EB/$2F/$8B/$F8/$8B/$C2/$8E/$C0);
  inline($33/$C0/$26/$8A/$45/$17/$26/$8A/$5D/$1C/$F6/$E3/$8B/$D8/$8B/$46);
  inline($08/$D1/$E8/$D1/$E8/$D1/$E8/$40/$40/$F7/$E3/$8B/$5E/$06/$F7/$E3);
  inline($05/$80/$00/$83/$D2/$00/$89/$46/$FE/$8B/$46/$FE/$5F/$5E/$07/$1F);
  inline($8B/$E5/$5D/$CA/$06/$00);
end;

{ 0x3B12 }
procedure GetFreeMemoryRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$5E/$06/$83/$FB/$00/$74/$0F/$83/$FB/$01/$74/$23/$C7);
  inline($46/$FE/$E8/$FF/$BA/$FF/$FF/$EB/$28/$B4/$42/$CD/$67/$0A/$E4/$74);
  inline($0A/$C7/$46/$FE/$EA/$FF/$BA/$FF/$FF/$EB/$16/$B8/$00/$40/$F7/$E3);
  inline($EB/$0C/$BB/$FF/$FF/$B4/$48/$CD/$21/$B8/$10/$00/$F7/$E3/$89/$46);
  inline($FE/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$02/$00);
end;

{ 0x3B6D }
function LoadImage(UseEMS: Word; ImageData: Pointer; ImageHandle, Width, Height: Word): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$04/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0A/$50/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E/$E8);
  inline($06/$FF/$90/$8B/$5E/$10/$83/$FB/$00/$74/$0D/$83/$FB/$01/$74/$55);
  inline($C7/$46/$FE/$E8/$FF/$E9/$86/$00/$BB/$00/$40/$F7/$F3/$0B/$D2/$74);
  inline($01/$40/$89/$46/$FC/$B4/$42/$CD/$67/$0A/$E4/$74/$07/$C7/$46/$FE);
  inline($EA/$FF/$EB/$6A/$39/$5E/$FC/$76/$07/$C7/$46/$FE/$E9/$FF/$EB/$5E);
  inline($8B/$5E/$FC/$B4/$43/$CD/$67/$0A/$E4/$74/$07/$C7/$46/$FE/$EA/$FF);
  inline($EB/$4C/$8B/$46/$0E/$8E/$C0/$8B/$7E/$0C/$26/$89/$15/$26/$C7/$45);
  inline($02/$00/$00/$EB/$34/$83/$FA/$10/$72/$07/$C7/$46/$FE/$E6/$FF/$EB);
  inline($2D/$BB/$10/$00/$F7/$F3/$40/$8B/$D8/$B4/$48/$CD/$21/$73/$07/$C7);
  inline($46/$FE/$E6/$FF/$EB/$18/$8B/$D0/$8B/$46/$0E/$8E/$C0/$8B/$7E/$0C);
  inline($26/$C7/$05/$00/$00/$26/$89/$55/$02/$C7/$46/$FE/$00/$00/$8B/$46);
  inline($FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0C/$00);
end;

{ 0x3C35 }
function FreeImage(ImageData: Pointer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$02/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$08/$3D/$00/$00/$74/$02/$EB/$12/$8B/$56/$06/$B4);
  inline($45/$CD/$67/$0A/$E4/$74/$19/$C7/$46/$FE/$EA/$FF/$EB/$17/$8B/$46);
  inline($08/$8E/$C0/$B4/$49/$CD/$21/$73/$07/$C7/$46/$FE/$E7/$FF/$EB/$05);
  inline($C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA);
  inline($04/$00);
end;

{ 0x3C84 }
procedure DecodePcxDataRaw;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$14/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$8B/$46/$0E/$8E/$D8/$8B/$76/$0C/$89/$76/$FC/$8B/$5E/$0A);
  inline($03/$5E/$FC/$4B/$89/$5E/$FA/$8A/$04/$3C/$0A/$74/$08/$C7/$46/$FE);
  inline($FB/$FF/$E9/$2E/$01/$8A/$5C/$41/$32/$FF/$89/$5E/$F8/$8B/$44/$42);
  inline($33/$D2/$F7/$E3/$89/$46/$F6/$8B/$44/$0A/$2B/$44/$06/$40/$89/$46);
  inline($F4/$8B/$46/$08/$3D/$00/$00/$74/$02/$EB/$62/$8B/$56/$06/$89/$56);
  inline($F2/$B4/$4C/$CD/$67/$0A/$E4/$74/$08/$C7/$46/$FE/$EA/$FF/$E9/$F2);
  inline($00/$89/$5E/$F0/$33/$C0/$89/$46/$EE/$8B/$4E/$F0/$B8/$FF/$FF/$83);
  inline($F9/$04/$76/$03/$B9/$04/$00/$8B/$56/$F2/$8B/$5E/$EE/$FF/$46/$EE);
  inline($40/$50/$B4/$44/$CD/$67/$0A/$E4/$58/$E1/$EC/$74/$08/$C7/$46/$FE);
  inline($EA/$FF/$E9/$BE/$00/$B4/$41/$CD/$67/$0A/$E4/$74/$08/$C7/$46/$FE);
  inline($EA/$FF/$E9/$AE/$00/$8B/$C3/$8E/$C0/$33/$FF/$EB/$08/$8B/$46/$08);
  inline($8E/$C0/$8B/$7E/$06/$B9/$FF/$FF/$80/$7C/$03/$08/$74/$36/$80/$7C);
  inline($41/$04/$74/$30/$8B/$44/$08/$2B/$44/$04/$40/$8A/$5C/$03/$32/$FF);
  inline($F7/$E3/$BB/$08/$00/$F7/$F3/$8A/$CA/$80/$F1/$07/$FE/$C1/$80/$E1);
  inline($07/$D2/$E5/$80/$FA/$00/$74/$02/$FE/$C0/$32/$C9/$24/$01/$75/$04);
  inline($B1/$FF/$86/$E9/$86/$E9/$89/$4E/$EC/$FC/$B9/$80/$00/$F3/$A4/$8B);
  inline($5E/$F6/$B9/$01/$00/$AC/$8A/$E0/$80/$E4/$C0/$80/$FC/$C0/$75/$06);
  inline($8A/$C8/$80/$E9/$C0/$AC/$26/$88/$05/$4B/$75/$13/$8B/$5E/$EC/$26);
  inline($21/$5D/$FF/$8B/$5E/$F6/$FF/$4E/$F4/$83/$7E/$F4/$00/$74/$1F/$47);
  inline($75/$09/$0E/$E8/$2E/$00/$90/$73/$02/$EB/$18/$E2/$D9/$3B/$76/$FA);
  inline($72/$0A/$56/$0E/$E8/$C7/$E1/$90/$72/$09/$8B/$F0/$EB/$B4/$C7/$46);
  inline($FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0A/$00);
end;

{ 0x3DF1 }
procedure SpanHelperRaw;
begin
  inline($8B/$E5/$5D/$83/$7E/$08/$00/$74/$0C/$50/$8C/$C0/$05/$00/$10/$8E);
  inline($C0/$58/$F8/$EB/$42/$50/$53/$51/$8B/$4E/$F0/$2B/$4E/$EE/$83/$F9);
  inline($00/$77/$07/$C7/$46/$FE/$FE/$FF/$EB/$24/$B8/$FF/$FF/$83/$F9/$04);
  inline($76/$03/$B9/$04/$00/$8B/$56/$F2/$8B/$5E/$EE/$FF/$46/$EE/$40/$50);
  inline($B4/$44/$CD/$67/$0A/$E4/$58/$E1/$EC/$75/$03/$F8/$EB/$06/$C7/$46);
  inline($FE/$EA/$FF/$F9/$59/$5B/$58/$CB);
end;

{ 0x3E46 }
function DecodeImage(ArchiveName, ImageName: string; ImageData: Pointer): Integer;
begin
  DecodeImage := DecodeImageCore(@ArchiveName, @ImageName, ImageData);
end;

{ 0x3F65 }
function PutImage(ImageData: Pointer; A1, A2, A3, A4, A5, A6, A7: Integer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$83/$EC/$26/$1E/$06/$56/$57/$8C/$D8/$90);
  inline($8E/$D8/$80/$3E/$C4/$2D/$01/$74/$05/$0E/$E8/$F3/$00/$90/$A1/$12);
  inline($25/$89/$46/$FC/$8B/$46/$16/$3D/$00/$00/$74/$02/$EB/$61/$8B/$56);
  inline($14/$89/$56/$DE/$B4/$4C/$CD/$67/$0A/$E4/$74/$08/$C7/$46/$FE/$EA);
  inline($FF/$E9/$B6/$00/$89/$5E/$DC/$33/$C0/$89/$46/$DA/$8B/$4E/$DC/$B8);
  inline($FF/$FF/$83/$F9/$04/$76/$03/$B9/$04/$00/$8B/$56/$DE/$8B/$5E/$DA);
  inline($FF/$46/$DA/$40/$50/$B4/$44/$CD/$67/$0A/$E4/$58/$E1/$EC/$74/$08);
  inline($C7/$46/$FE/$EA/$FF/$E9/$82/$00/$B4/$41/$CD/$67/$0A/$E4/$74/$07);
  inline($C7/$46/$FE/$EA/$FF/$EB/$73/$8B/$C3/$8E/$D8/$33/$F6/$EB/$08/$8B);
  inline($46/$16/$8E/$D8/$8B/$76/$14/$8A/$04/$3C/$0A/$74/$07/$C7/$46/$FE);
  inline($FB/$FF/$EB/$56/$0E/$E8/$21/$BF/$90/$3D/$00/$00/$7D/$05/$89/$46);
  inline($FE/$EB/$47/$50/$0E/$E8/$C0/$BF/$90/$3D/$00/$00/$73/$07/$C7/$46);
  inline($FE/$19/$FC/$EB/$35/$8B/$F8/$8B/$C2/$8E/$C0/$83/$7E/$FC/$01/$75);
  inline($19/$26/$80/$3D/$09/$74/$13/$55/$B4/$0F/$CD/$10/$5D/$26/$3A/$45);
  inline($16/$74/$07/$C7/$46/$FE/$F9/$FF/$EB/$10/$8A/$44/$41/$88/$46/$E8);
  inline($8B/$44/$42/$89/$46/$EA/$26/$FF/$6D/$2C/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x4069 }
procedure InitDecodeProcs;
var
  i: Integer;
begin
  for i := 0 to 21 do
  begin
    case i of
      0, 1: Data.Modes[i].DecodeProc := @DecodeProc1;
      8:    Data.Modes[i].DecodeProc := @DecodeProc3;
      9:    Data.Modes[i].DecodeProc := @DecodeProc4;
      11, 12, 13: Data.Modes[i].DecodeProc := @DecodeProc6;
      16, 17: Data.Modes[i].DecodeProc := @DecodeProc5;
      19, 20, 21: Data.Modes[i].DecodeProc := @DecodeProc7;
    else
      Data.Modes[i].DecodeProc := @DecodeProc2;
    end;
  end;
  Data.DecodeReady := 1;
end;

{ 0x423D }
procedure DecoderHelperARaw;
begin
  inline($8B/$E5/$5D/$83/$7E/$16/$00/$74/$0C/$50/$8C/$D8/$05/$00/$10/$8E);
  inline($D8/$58/$F8/$EB/$44/$50/$53/$51/$52/$8B/$4E/$DC/$2B/$4E/$DA/$83);
  inline($F9/$00/$77/$07/$C7/$46/$FE/$FE/$FF/$EB/$24/$B8/$FF/$FF/$83/$F9);
  inline($04/$76/$03/$B9/$04/$00/$8B/$56/$DE/$8B/$5E/$DA/$FF/$46/$DA/$40);
  inline($50/$B4/$44/$CD/$67/$0A/$E4/$58/$E1/$EC/$75/$03/$F8/$EB/$06/$C7);
  inline($46/$FE/$EA/$FF/$F9/$5A/$59/$5B/$58/$CB);
end;

{ 0x4294 }
procedure DecoderHelperBRaw;
begin
  inline($8B/$E5/$5D/$05/$80/$00/$83/$D2/$00/$83/$7E/$16/$00/$74/$02/$EB);
  inline($14/$83/$FA/$00/$74/$1C/$8B/$CA/$0E/$E8/$80/$FF/$90/$72/$1A/$E2);
  inline($F7/$33/$D2/$EB/$0D/$B9/$0C/$00/$D1/$E0/$D1/$D2/$E2/$FA/$B1/$0C);
  inline($D3/$E8/$89/$46/$F2/$89/$56/$F4/$F8/$CB);
end;

{ 0x42CB }
procedure DECODEPROC1;
begin
  inline($8B/$E5/$5D/$8B/$46/$EA/$F7/$66/$10/$8B/$5E/$12/$B1/$04/$26/$2A);
  inline($4D/$17/$D3/$EB/$03/$C3/$83/$D2/$00/$0E/$E8/$9F/$FF/$90/$73/$03);
  inline($E9/$C5/$00/$8B/$56/$0E/$B1/$04/$26/$2A/$4D/$17/$D3/$EA/$8B/$46);
  inline($0C/$D1/$E8/$B1/$04/$D3/$E0/$03/$D0/$D1/$E0/$D1/$E0/$03/$D0/$8B);
  inline($46/$0C/$24/$01/$88/$46/$FA/$3C/$01/$75/$04/$81/$C2/$00/$20/$8B);
  inline($46/$0A/$2B/$46/$0E/$40/$B1/$04/$26/$2A/$4D/$17/$D3/$E8/$89/$46);
  inline($EE/$8B/$46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45/$1E/$8E);
  inline($C0/$8B/$FA/$8B/$46/$EE/$29/$46/$EA/$B8/$00/$20/$2B/$46/$EE/$89);
  inline($46/$FC/$8C/$D8/$03/$46/$F4/$8E/$D8/$03/$76/$F2/$BB/$50/$00/$2B);
  inline($5E/$EE/$FC/$8B/$4E/$EE/$81/$FE/$00/$FC/$76/$14/$A4/$83/$FE/$00);
  inline($75/$09/$0E/$E8/$B5/$FE/$90/$73/$02/$EB/$3D/$49/$75/$EE/$EB/$08);
  inline($D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4/$03/$76/$EA/$73/$09/$0E/$E8/$9A);
  inline($FE/$90/$73/$02/$EB/$22/$FF/$4E/$F0/$74/$18/$80/$76/$FA/$01/$80);
  inline($7E/$FA/$01/$75/$05/$03/$7E/$FC/$EB/$07/$81/$EF/$B0/$1F/$2B/$7E);
  inline($EE/$EB/$B0/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B);
  inline($E5/$5D/$CA/$12/$00);
end;

{ 0x43BD }
procedure DECODEPROC2;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$B1/$03/$D3/$E8/$89/$46/$EC/$8B/$46);
  inline($EA/$8B/$5E/$10/$80/$7E/$E8/$01/$74/$04/$D1/$E3/$D1/$E3/$F7/$E3);
  inline($8B/$5E/$12/$B1/$03/$D3/$EB/$03/$C3/$83/$D2/$00/$0E/$E8/$90/$FE);
  inline($90/$73/$03/$E9/$48/$01/$B0/$05/$BA/$CE/$03/$EE/$42/$B0/$00/$EE);
  inline($C6/$46/$E6/$0F/$B0/$02/$BA/$C4/$03/$EE/$42/$8A/$46/$E6/$EE/$B0);
  inline($08/$BA/$CE/$03/$EE/$42/$B0/$FF/$EE/$80/$7E/$E8/$01/$74/$24/$C6);
  inline($46/$E6/$01/$B0/$02/$BA/$C4/$03/$EE/$42/$8A/$46/$E6/$EE/$C7/$46);
  inline($E2/$01/$00/$C7/$46/$E4/$08/$00/$80/$7E/$E8/$03/$75/$05/$C7/$46);
  inline($E4/$04/$00/$26/$8B/$45/$20/$8B/$5E/$06/$F7/$E3/$8B/$D0/$8B/$46);
  inline($0E/$B1/$03/$D3/$E8/$03/$D0/$8B/$46/$0C/$83/$7E/$EC/$50/$74/$14);
  inline($83/$7E/$EC/$64/$74/$1C/$B1/$03/$D3/$E0/$03/$D0/$D1/$E0/$D1/$E0);
  inline($03/$D0/$EB/$20/$B1/$04/$D3/$E0/$03/$D0/$D1/$E0/$D1/$E0/$03/$D0);
  inline($EB/$12/$D1/$E0/$D1/$E0/$03/$D0/$D1/$E0/$D1/$E0/$D1/$E0/$03/$D0);
  inline($D1/$E0/$03/$D0/$8B/$46/$0A/$2B/$46/$0E/$40/$B1/$03/$D3/$E8/$89);
  inline($46/$EE/$8B/$46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45/$1E);
  inline($8E/$C0/$8B/$FA/$8B/$46/$EE/$29/$46/$EA/$8C/$D8/$03/$46/$F4/$8E);
  inline($D8/$03/$76/$F2/$8B/$5E/$EC/$2B/$5E/$EE/$FC/$8B/$4E/$EE/$81/$FE);
  inline($00/$FC/$76/$14/$A4/$83/$FE/$00/$75/$09/$0E/$E8/$41/$FD/$90/$73);
  inline($02/$EB/$5B/$49/$75/$EE/$EB/$08/$D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4);
  inline($03/$76/$EA/$73/$09/$0E/$E8/$26/$FD/$90/$73/$02/$EB/$40/$03/$FB);
  inline($80/$7E/$E8/$01/$74/$17/$2B/$7E/$EC/$8B/$56/$E4/$D0/$66/$E6/$38);
  inline($56/$E6/$76/$0E/$8B/$56/$E2/$88/$56/$E6/$03/$7E/$EC/$FF/$4E/$F0);
  inline($74/$0D/$B0/$02/$BA/$C4/$03/$EE/$42/$8A/$46/$E6/$EE/$EB/$9C/$B0);
  inline($02/$BA/$C4/$03/$EE/$42/$B0/$0F/$EE/$C7/$46/$FE/$00/$00/$8B/$46);
  inline($FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x4545 }
procedure DECODEPROC3;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EC/$8B/$46/$EA/$8B/$5E/$10);
  inline($F7/$E3/$8B/$5E/$12/$03/$C3/$83/$D2/$00/$0E/$E8/$10/$FD/$90/$73);
  inline($03/$E9/$86/$00/$8B/$46/$0C/$86/$E0/$8B/$D0/$D1/$E8/$D1/$E8/$03);
  inline($D0/$8B/$46/$0E/$03/$D0/$8B/$46/$0A/$2B/$46/$0E/$40/$89/$46/$EE);
  inline($8B/$46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45/$1E/$8E/$C0);
  inline($8B/$FA/$8B/$46/$EE/$29/$46/$EA/$8C/$D8/$03/$46/$F4/$8E/$D8/$03);
  inline($76/$F2/$8B/$5E/$EC/$2B/$5E/$EE/$FC/$8B/$4E/$EE/$81/$FE/$00/$FC);
  inline($76/$14/$A4/$83/$FE/$00/$75/$09/$0E/$E8/$51/$FC/$90/$73/$02/$EB);
  inline($29/$49/$75/$EE/$EB/$08/$D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4/$03/$76);
  inline($EA/$73/$09/$0E/$E8/$36/$FC/$90/$73/$02/$EB/$0E/$03/$FB/$FF/$4E);
  inline($F0/$74/$02/$EB/$C4/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07);
  inline($1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x45F9 }
procedure DECODEPROC4;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$B1/$03/$D3/$E8/$89/$46/$EC/$8B/$46);
  inline($EA/$F7/$66/$10/$8B/$5E/$12/$B1/$03/$D3/$EB/$03/$C3/$83/$D2/$00);
  inline($0E/$E8/$4C/$FC/$90/$73/$03/$E9/$B9/$00/$8B/$46/$0C/$32/$E4/$24);
  inline($03/$88/$46/$FA/$26/$8B/$45/$20/$8B/$5E/$06/$F7/$E3/$8B/$C8/$8B);
  inline($46/$0C/$8B/$5E/$0E/$D1/$E8/$D1/$DB/$D1/$E8/$D1/$DB/$D1/$EB/$B4);
  inline($5A/$F6/$E4/$03/$D8/$03/$CB/$8B/$D1/$8B/$46/$0A/$2B/$46/$0E/$40);
  inline($B1/$03/$D3/$E8/$89/$46/$EE/$8B/$46/$08/$2B/$46/$0C/$40/$89/$46);
  inline($F0/$26/$8B/$45/$1E/$8E/$C0/$8B/$FA/$8B/$46/$EE/$29/$46/$EA/$8C);
  inline($D8/$03/$46/$F4/$8E/$D8/$03/$76/$F2/$FC/$8B/$4E/$EE/$81/$FE/$00);
  inline($FC/$76/$14/$A4/$83/$FE/$00/$75/$09/$0E/$E8/$72/$FB/$90/$73/$02);
  inline($EB/$41/$49/$75/$EE/$EB/$08/$D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4/$03);
  inline($76/$EA/$73/$09/$0E/$E8/$57/$FB/$90/$73/$02/$EB/$26/$2B/$7E/$EE);
  inline($FE/$46/$FA/$80/$7E/$FA/$04/$72/$0A/$81/$EF/$A6/$5F/$C6/$46/$FA);
  inline($00/$EB/$04/$81/$C7/$00/$20/$FF/$4E/$F0/$74/$02/$EB/$AC/$C7/$46);
  inline($FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x46E6 }
procedure DECODEPROC5;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EC/$8B/$46/$EA/$8B/$5E/$10);
  inline($F7/$E3/$8B/$5E/$12/$03/$C3/$83/$D2/$00/$0E/$E8/$5B/$FB/$90/$73);
  inline($03/$E9/$D6/$00/$8B/$46/$0C/$8B/$D8/$B1/$05/$D3/$EB/$88/$5E/$E0);
  inline($D3/$E3/$2B/$C3/$86/$E0/$D1/$E0/$8B/$D0/$D1/$E8/$D1/$E8/$03/$D0);
  inline($8B/$46/$0E/$03/$D0/$8B/$46/$0A/$2B/$46/$0E/$40/$89/$46/$EE/$8B);
  inline($46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45/$1E/$8E/$C0/$8B);
  inline($FA/$8B/$46/$EE/$29/$46/$EA/$8C/$D8/$03/$46/$F4/$8E/$D8/$03/$76);
  inline($F2/$8B/$5E/$EC/$2B/$5E/$EE/$FC/$B0/$0F/$BA/$CE/$03/$EE/$42/$B0);
  inline($05/$EE/$8A/$46/$E0/$8A/$E0/$D0/$E0/$D0/$E0/$02/$C4/$88/$46/$E0);
  inline($B0/$09/$BA/$CE/$03/$EE/$42/$8A/$46/$E0/$EE/$8B/$4E/$EE/$81/$FE);
  inline($00/$FC/$76/$14/$A4/$83/$FE/$00/$75/$09/$0E/$E8/$6A/$FA/$90/$73);
  inline($02/$EB/$47/$49/$75/$EE/$EB/$08/$D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4);
  inline($03/$76/$EA/$73/$09/$0E/$E8/$4F/$FA/$90/$73/$02/$EB/$2C/$03/$FB);
  inline($81/$FF/$00/$50/$72/$18/$53/$8A/$7E/$E0/$80/$C7/$05/$88/$7E/$E0);
  inline($B0/$09/$BA/$CE/$03/$EE/$42/$8A/$C7/$EE/$5B/$8B/$7E/$0E/$FF/$4E);
  inline($F0/$74/$02/$EB/$A6/$C7/$46/$FE/$00/$00/$B0/$09/$BA/$CE/$03/$EE);
  inline($42/$B0/$00/$EE/$B0/$0F/$BA/$CE/$03/$EE/$42/$B0/$00/$EE/$8B/$46);
  inline($FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x47FE }
procedure DECODEPROC6;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EC/$8B/$46/$EA/$8B/$5E/$10);
  inline($F7/$E3/$8B/$5E/$12/$03/$C3/$83/$D2/$00/$0E/$E8/$39/$FA/$90/$73);
  inline($03/$E9/$EE/$00/$8B/$46/$EC/$8B/$5E/$0C/$F7/$E3/$8B/$5E/$0E/$03);
  inline($C3/$83/$D2/$00/$88/$56/$E0/$8B/$D0/$8B/$46/$0A/$2B/$46/$0E/$40);
  inline($89/$46/$EE/$8B/$46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45);
  inline($1E/$8E/$C0/$8B/$FA/$50/$8A/$46/$E0/$8A/$E0/$D0/$E4/$D0/$E4/$D0);
  inline($E4/$0A/$C4/$0C/$40/$BA/$CD/$03/$EE/$58/$8B/$46/$EE/$29/$46/$EA);
  inline($8C/$D8/$03/$46/$F4/$8E/$D8/$03/$76/$F2/$8B/$5E/$EC/$2B/$5E/$EE);
  inline($FC/$8B/$4E/$EE/$81/$FE/$00/$FC/$77/$06/$81/$FF/$00/$FC/$76/$30);
  inline($A4/$83/$FE/$00/$75/$09/$0E/$E8/$5C/$F9/$90/$73/$02/$EB/$73/$83);
  inline($FF/$00/$75/$18/$FE/$46/$E0/$50/$8A/$46/$E0/$8A/$E0/$D0/$E4/$D0);
  inline($E4/$D0/$E4/$0A/$C4/$0C/$40/$BA/$CD/$03/$EE/$58/$E2/$D2/$EB/$08);
  inline($D1/$E9/$F3/$A5/$D1/$D1/$F3/$A4/$03/$76/$EA/$73/$09/$0E/$E8/$25);
  inline($F9/$90/$73/$02/$EB/$3C/$03/$FB/$73/$18/$FE/$46/$E0/$50/$8A/$46);
  inline($E0/$8A/$E0/$D0/$E4/$D0/$E4/$D0/$E4/$0A/$C4/$0C/$40/$BA/$CD/$03);
  inline($EE/$58/$FF/$4E/$F0/$74/$02/$EB/$88/$50/$B0/$00/$8A/$E0/$D0/$E4);
  inline($D0/$E4/$D0/$E4/$0A/$C4/$0C/$40/$BA/$CD/$03/$EE/$58/$C7/$46/$FE);
  inline($00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$12/$00);
end;

{ 0x491A }
procedure DECODEPROC7;
begin
  inline($8B/$E5/$5D/$26/$8B/$45/$18/$89/$46/$EC/$8B/$46/$EA/$8B/$5E/$10);
  inline($F7/$E3/$8B/$5E/$12/$03/$C3/$83/$D2/$00/$0E/$E8/$13/$F9/$90/$73);
  inline($03/$E9/$E2/$01/$8B/$46/$EC/$8B/$5E/$0C/$F7/$E3/$8B/$5E/$0E/$03);
  inline($C3/$83/$D2/$00/$88/$56/$E0/$8B/$D0/$8B/$46/$0A/$2B/$46/$0E/$40);
  inline($89/$46/$EE/$8B/$46/$08/$2B/$46/$0C/$40/$89/$46/$F0/$26/$8B/$45);
  inline($1E/$8E/$C0/$8B/$FA/$B0/$06/$BA/$C4/$03/$EE/$42/$B0/$EA/$EE/$50);
  inline($53/$8A/$7E/$E0/$8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42);
  inline($8A/$C3/$EE/$8A/$DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3);
  inline($BA/$CC/$03/$EC/$24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6);
  inline($BA/$C4/$03/$EE/$42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6);
  inline($D3/$80/$E3/$05/$24/$F0/$0A/$C3/$EE/$5B/$58/$8B/$46/$EE/$29/$46);
  inline($EA/$8C/$D8/$03/$46/$F4/$8E/$D8/$03/$76/$F2/$8B/$5E/$EC/$2B/$5E);
  inline($EE/$FC/$8B/$4E/$EE/$81/$FE/$00/$FC/$77/$06/$81/$FF/$00/$FC/$76);
  inline($69/$A4/$83/$FE/$00/$75/$0A/$0E/$E8/$F5/$F7/$90/$73/$03/$E9/$25);
  inline($01/$83/$FF/$00/$75/$4F/$FE/$46/$E0/$50/$53/$8A/$7E/$E0/$8A/$DF);
  inline($80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42/$8A/$C3/$EE/$8A/$DF/$80);
  inline($E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3/$BA/$CC/$03/$EC/$24/$DF);
  inline($0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6/$BA/$C4/$03/$EE/$42/$EC);
  inline($8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6/$D3/$80/$E3/$05/$24/$F0);
  inline($0A/$C3/$EE/$5B/$58/$49/$75/$99/$EB/$08/$D1/$E9/$F3/$A5/$D1/$D1);
  inline($F3/$A4/$03/$76/$EA/$73/$0A/$0E/$E8/$85/$F7/$90/$73/$03/$E9/$B5);
  inline($00/$03/$FB/$73/$4F/$FE/$46/$E0/$50/$53/$8A/$7E/$E0/$8A/$DF/$80);
  inline($E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42/$8A/$C3/$EE/$8A/$DF/$80/$E3);
  inline($02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3/$BA/$CC/$03/$EC/$24/$DF/$0A);
  inline($D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6/$BA/$C4/$03/$EE/$42/$EC/$8A);
  inline($DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6/$D3/$80/$E3/$05/$24/$F0/$0A);
  inline($C3/$EE/$5B/$58/$FF/$4E/$F0/$74/$03/$E9/$16/$FF/$50/$53/$B7/$00);
  inline($8A/$DF/$80/$E3/$01/$B0/$F9/$BA/$C4/$03/$EE/$42/$8A/$C3/$EE/$8A);
  inline($DF/$80/$E3/$02/$D0/$E3/$D0/$E3/$D0/$E3/$D0/$E3/$BA/$CC/$03/$EC);
  inline($24/$DF/$0A/$D8/$8A/$C3/$BA/$C2/$03/$EE/$B0/$F6/$BA/$C4/$03/$EE);
  inline($42/$EC/$8A/$DF/$D0/$EB/$D0/$EB/$80/$C3/$07/$F6/$D3/$80/$E3/$05);
  inline($24/$F0/$0A/$C3/$EE/$5B/$58/$B0/$06/$BA/$C4/$03/$EE/$42/$B0/$AE);
  inline($EE/$C7/$46/$FE/$00/$00/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D);
  inline($CA/$12/$00);
end;

{ RAW CORE 0x22A0 }
function GetImageInfoCore(ArchiveNamePtr, ImageNamePtr, Header: Pointer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$84/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$10/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0E/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$84/$00/$8C/$46/$10/$89);
  inline($7E/$0E/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0E/$8B/$46/$10);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$92/$00/$1E/$FC/$8B/$46/$0C/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0A/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$84/$00/$8C);
  inline($46/$0C/$89/$7E/$0A/$F3/$A4/$26/$C6/$05/$00/$1F/$8B/$46/$FC/$50);
  inline($8B/$46/$0C/$50/$8B/$46/$0A/$50/$8C/$D8/$50/$B8/$14/$25/$50/$0E);
  inline($E8/$1D/$D1/$90/$3D/$00/$00/$74/$05/$89/$46/$FE/$EB/$43/$8C/$D8);
  inline($90/$8E/$D8/$1E/$8B/$5E/$FC/$B9/$80/$00/$8B/$56/$06/$8B/$46/$08);
  inline($8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$80/$00/$74/$07/$C7/$46/$FE/$FD);
  inline($FF/$EB/$1E/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E/$E8/$46/$D6/$90);
  inline($3D/$00/$00/$74/$07/$C7/$46/$FE/$FB/$FF/$EB/$0C/$C7/$46/$FE/$00);
  inline($00/$8B/$5E/$FC/$B4/$3E/$CD/$21/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B);
  inline($E5/$5D/$CA/$0C/$00);
end;

{ RAW CORE 0x297E }
function LoadPaletteCore(ImageHandle: Word; FileNamePtr, Palette: Pointer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$86/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$0C/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0A/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$86/$00/$8C/$46/$0C/$89);
  inline($7E/$0A/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0A/$8B/$46/$0C);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$89/$46/$FC/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$3D/$01/$8B/$46/$0E/$50/$0E/$E8/$85/$B3/$90/$3D);
  inline($00/$00/$73/$08/$C7/$46/$FE/$19/$FC/$E9/$27/$01/$8B/$F8/$8B/$C2);
  inline($8E/$C0/$26/$8B/$5D/$22/$83/$FB/$05/$74/$03/$E9/$BF/$00/$8C/$D8);
  inline($90/$8E/$D8/$BE/$AC/$25/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$1E/$8B);
  inline($5E/$FC/$B9/$0A/$00/$8B/$D6/$8C/$D8/$8E/$D8/$B4/$3F/$CD/$21/$1F);
  inline($80/$7C/$01/$05/$74/$08/$C7/$46/$FE/$F6/$FF/$E9/$DE/$00/$8B/$5E);
  inline($FC/$2B/$C9/$2B/$D2/$B0/$02/$B4/$42/$CD/$21/$52/$50/$B0/$00/$B4);
  inline($42/$CD/$21/$58/$5A/$8B/$5E/$FC/$8B/$CA/$8B/$D0/$B0/$00/$B4/$42);
  inline($CD/$21/$8B/$5E/$FC/$B9/$FF/$FF/$BA/$FF/$FC/$B0/$01/$B4/$42/$CD);
  inline($21/$1E/$8B/$5E/$FC/$B9/$01/$00/$8B/$D6/$8C/$D8/$8E/$D8/$B4/$3F);
  inline($CD/$21/$1F/$8A/$1C/$89/$5E/$FA/$80/$FB/$0A/$74/$0D/$80/$FB/$0C);
  inline($74/$08/$C7/$46/$FE/$F7/$FF/$E9/$82/$00/$1E/$8B/$5E/$FC/$B9/$00);
  inline($03/$8B/$D7/$8C/$C0/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$00/$03/$74);
  inline($07/$C7/$46/$FE/$FD/$FF/$EB/$64/$8C/$C0/$8E/$D8/$8B/$F7/$8B/$5E);
  inline($FA/$80/$FB/$0C/$74/$44/$C7/$46/$FE/$00/$00/$EB/$4F/$8C/$D8/$90);
  inline($8E/$D8/$BE/$AC/$25/$8B/$46/$08/$8E/$C0/$8B/$7E/$06/$8B/$5E/$FC);
  inline($B9/$00/$00/$BA/$10/$00/$B0/$00/$B4/$42/$CD/$21/$1E/$8B/$5E/$FC);
  inline($B9/$30/$00/$8B/$D6/$8C/$D8/$8E/$D8/$B4/$3F/$CD/$21/$1F/$3D/$30);
  inline($00/$74/$07/$C7/$46/$FE/$FD/$FF/$EB/$12/$8B/$46/$0E/$50/$1E/$56);
  inline($06/$57/$0E/$E8/$B4/$D8/$90/$C7/$46/$FE/$00/$00/$8B/$5E/$FC/$B4);
  inline($3E/$CD/$21/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA/$0A/$00);
end;

{ RAW CORE 0x3E46 }
function DecodeImageCore(ArchiveNamePtr, ImageNamePtr: Pointer; ImageData: Pointer): Integer;
begin
  inline($8B/$E5/$5D/$55/$8B/$EC/$81/$EC/$82/$00/$1E/$06/$56/$57/$8C/$D8);
  inline($90/$8E/$D8/$1E/$FC/$8B/$46/$10/$8E/$D8/$8C/$D0/$8E/$C0/$8B/$76);
  inline($0E/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$82/$00/$8C/$46/$10/$89);
  inline($7E/$0E/$F3/$A4/$26/$C6/$05/$00/$1F/$1E/$8B/$56/$0E/$8B/$46/$10);
  inline($8E/$D8/$B0/$00/$B4/$3D/$CD/$21/$1F/$A3/$BC/$2D/$73/$08/$C7/$46);
  inline($FE/$FF/$FF/$E9/$B9/$00/$1E/$FC/$8B/$46/$0C/$8E/$D8/$8C/$D0/$8E);
  inline($C0/$8B/$76/$0A/$8A/$0C/$32/$ED/$46/$8B/$FD/$81/$EF/$82/$00/$8C);
  inline($46/$0C/$89/$7E/$0A/$F3/$A4/$26/$C6/$05/$00/$1F/$A1/$BC/$2D/$50);
  inline($8B/$46/$0C/$50/$8B/$46/$0A/$50/$8C/$D8/$50/$B8/$14/$25/$50/$0E);
  inline($E8/$6A/$CE/$90/$3D/$00/$00/$74/$05/$89/$46/$FE/$EB/$69/$8C/$D8);
  inline($90/$8E/$D8/$8C/$D8/$90/$8E/$C0/$BF/$AC/$25/$83/$3E/$B8/$2D/$FF);
  inline($74/$09/$A1/$B8/$2D/$8E/$C0/$8B/$3E/$BA/$2D/$8B/$1E/$BC/$2D/$B9);
  inline($00/$00/$BA/$00/$00/$B0/$01/$B4/$42/$CD/$21/$89/$16/$BE/$2D/$A3);
  inline($C0/$2D/$1E/$8B/$1E/$BC/$2D/$8B/$0E/$B6/$2D/$8B/$D7/$8C/$C0/$8E);
  inline($D8/$B4/$3F/$CD/$21/$1F/$73/$07/$C7/$46/$FE/$FD/$FF/$EB/$18/$8C);
  inline($C0/$50/$57/$A1/$B6/$2D/$50/$8B/$46/$08/$50/$8B/$46/$06/$50/$0E);
  inline($E8/$88/$EE/$90/$89/$46/$FE/$8B/$1E/$BC/$2D/$B4/$3E/$CD/$21/$C7);
  inline($06/$BC/$2D/$FF/$FF/$8B/$46/$FE/$5F/$5E/$07/$1F/$8B/$E5/$5D/$CA);
  inline($0C/$00);
end;

procedure LegacyVideoSetup(Mode: Byte);
var
  i, n: Integer;
  FillVal, Count: Word;
begin
  Port[$3B8] := Mode;
  if Mode = 2 then
  begin
    FillVal := 0;
    Count := $4000;
  end
  else
  begin
    FillVal := $0720;
    Count := $07D0;
  end;
  for i := 0 to 11 do
  begin
    Port[$3B4] := i;
    if Mode = 2 then
      Port[$3B5] := Data.ModeTableA[i]
    else
      Port[$3B5] := Data.ModeTableB[i];
  end;
  for n := 0 to Count - 1 do
    MemW[$B000:$0000 + n * 2] := FillVal;
  Port[$3B8] := Mode + 8;
end;

procedure PatchRawWord(ProcPtr: Pointer; CodeOfs, OldVal, Delta: Word);
var
  W: array[0..1] of Word;
  V: Word;
begin
  Move(ProcPtr, W, 4);
  V := OldVal + Delta;
  PByte(Ptr(W[1], W[0] + CodeOfs))^ := Byte(V and $FF);
  PByte(Ptr(W[1], W[0] + CodeOfs + 1))^ := Byte(V shr 8);
end;

procedure RelocateRawCode;
var
  W: array[0..1] of Word;
  Base: Word;
begin
  Base := Ofs(Data);
  PatchRawWord(@GETCURRENTMODERAW, $0016, $250C, Base);
  PatchRawWord(@GETMODEINFO, $002D, $31CE, Base);
  PatchRawWord(@LEGACYMODESETUPRAW, $000C, $36AA, Base);
  PatchRawWord(@LEGACYMODESETUPRAW, $0019, $369E, Base);
  PatchRawWord(@DISPLAYBUFFERRAW, $0017, $2DC2, Base);
  PatchRawWord(@DISPLAYBUFFERRAW, $0022, $2512, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $0085, $36BA, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $0107, $2514, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $0141, $36B6, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $0145, $36B8, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $01BC, $36B6, Base);
  PatchRawWord(@WRITEPACKHEADERRAW, $01BF, $36B8, Base);
  PatchRawWord(@DISPLAYIMAGE, $004D, $2DBC, Base);
  PatchRawWord(@DISPLAYIMAGE, $005E, $25AC, Base);
  PatchRawWord(@DISPLAYIMAGE, $0062, $2DB8, Base);
  PatchRawWord(@DISPLAYIMAGE, $0068, $2DB8, Base);
  PatchRawWord(@DISPLAYIMAGE, $006E, $2DBA, Base);
  PatchRawWord(@DISPLAYIMAGE, $0072, $2DBE, Base);
  PatchRawWord(@DISPLAYIMAGE, $0078, $2DC0, Base);
  PatchRawWord(@DISPLAYIMAGE, $007F, $2DBC, Base);
  PatchRawWord(@DISPLAYIMAGE, $0083, $2DB6, Base);
  PatchRawWord(@DISPLAYIMAGE, $009E, $2DB6, Base);
  PatchRawWord(@DISPLAYIMAGE, $00BA, $2DBC, Base);
  PatchRawWord(@DISPLAYIMAGE, $00C2, $2DBC, Base);
  PatchRawWord(@REFILLBUFFERRAW, $001A, $2DBC, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0027, $25AC, Base);
  PatchRawWord(@REFILLBUFFERRAW, $002B, $2DB8, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0031, $2DB8, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0037, $2DBA, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0040, $2DC0, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0046, $2DBE, Base);
  PatchRawWord(@REFILLBUFFERRAW, $004B, $2DBC, Base);
  PatchRawWord(@REFILLBUFFERRAW, $004F, $2DBE, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0053, $2DC0, Base);
  PatchRawWord(@REFILLBUFFERRAW, $005E, $2DBC, Base);
  PatchRawWord(@REFILLBUFFERRAW, $0062, $2DB6, Base);
  PatchRawWord(@LOADMAPSCREEN, $004D, $2DBC, Base);
  PatchRawWord(@LOADMAPSCREEN, $0080, $2DBC, Base);
  PatchRawWord(@LOADMAPSCREEN, $008F, $2514, Base);
  PatchRawWord(@LOADMAPSCREEN, $00AC, $25AC, Base);
  PatchRawWord(@LOADMAPSCREEN, $00B0, $2DB8, Base);
  PatchRawWord(@LOADMAPSCREEN, $00B6, $2DB8, Base);
  PatchRawWord(@LOADMAPSCREEN, $00BC, $2DBA, Base);
  PatchRawWord(@LOADMAPSCREEN, $00C0, $2DBC, Base);
  PatchRawWord(@LOADMAPSCREEN, $00D0, $2DBE, Base);
  PatchRawWord(@LOADMAPSCREEN, $00D3, $2DC0, Base);
  PatchRawWord(@LOADMAPSCREEN, $00D8, $2DBC, Base);
  PatchRawWord(@LOADMAPSCREEN, $00DC, $2DB6, Base);
  PatchRawWord(@LOADMAPSCREEN, $00F7, $2DB6, Base);
  PatchRawWord(@LOADMAPSCREEN, $0113, $2DBC, Base);
  PatchRawWord(@LOADMAPSCREEN, $011B, $2DBC, Base);
  PatchRawWord(@GETIMAGEINFOCORE, $0092, $2514, Base);
  PatchRawWord(@LOADARCHIVEIMAGE2RAW, $0029, $2514, Base);
  PatchRawWord(@LOADARCHIVEIMAGE2RAW, $0044, $2514, Base);
  PatchRawWord(@LOADPALETTECORE, $008A, $25AC, Base);
  PatchRawWord(@LOADPALETTECORE, $0149, $25AC, Base);
  PatchRawWord(@LOADRAWIMAGEFILERAW, $009F, $25AC, Base);
  PatchRawWord(@LOADRAWIMAGEFILERAW, $01AD, $25AC, Base);
  PatchRawWord(@LOADIMAGEFILE2RAW, $008F, $2514, Base);
  PatchRawWord(@LOADIMAGEFILE2RAW, $00A8, $2514, Base);
  PatchRawWord(@LOADIMAGEFILE2RAW, $0193, $25AC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $001C, $36D4, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0024, $36CC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0058, $36D2, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $005C, $31CC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0063, $31CC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0071, $3727, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $007A, $3723, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $008B, $36F6, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00B6, $36F2, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00BF, $36CA, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00D3, $36D0, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00D9, $36D5, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00E1, $36D8, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00E9, $36DE, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00F1, $36F2, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $00FA, $31CC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0101, $31CC, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0107, $3708, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0111, $3700, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $011B, $3710, Base);
  PatchRawWord(@INITPRINTERSEQUENCESRAW, $0123, $3718, Base);
  PatchRawWord(@SENDPRINTERINITRAW, $0016, $371E, Base);
  PatchRawWord(@SENDPRINTERINITRAW, $001F, $36CE, Base);
  PatchRawWord(@SENDPRINTERINITRAW, $0025, $36EC, Base);
  PatchRawWord(@PRINTBITMAPRAW, $008B, $31C8, Base);
  PatchRawWord(@PRINTBITMAPRAW, $00A7, $2DC8, Base);
  PatchRawWord(@PRINTBITMAPRAW, $010B, $31C8, Base);
  PatchRawWord(@PRINTERWRITESTRINGRAW, $000D, $36CA, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0020, $2DC8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0026, $36CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0030, $36CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0039, $31C8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0048, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $00CB, $36CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $00D1, $31C8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $00E0, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0118, $36CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $011E, $31C8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $012D, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0190, $36CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0199, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $01F3, $31CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $01FA, $31CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0201, $36D4, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0206, $36D4, Base);
  PatchRawWord(@CAPTURESCREENRAW, $020F, $2DC8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0215, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $024B, $3723, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0256, $36CA, Base);
  PatchRawWord(@CAPTURESCREENRAW, $025D, $2DC8, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0261, $36CA, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0265, $36D2, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0269, $31CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0270, $31CC, Base);
  PatchRawWord(@CAPTURESCREENRAW, $0282, $36CC, Base);
  PatchRawWord(@FORMATDECIMALRAW, $002D, $3735, Base);
  PatchRawWord(@FORMATDECIMALRAW, $0037, $3733, Base);
  PatchRawWord(@FORMATDECIMALRAW, $003D, $3733, Base);
  PatchRawWord(@FORMATDECIMALRAW, $0041, $3735, Base);
  PatchRawWord(@DECODEIMAGECORE, $0050, $2DBC, Base);
  PatchRawWord(@DECODEIMAGECORE, $0083, $2DBC, Base);
  PatchRawWord(@DECODEIMAGECORE, $0092, $2514, Base);
  PatchRawWord(@DECODEIMAGECORE, $00AF, $25AC, Base);
  PatchRawWord(@DECODEIMAGECORE, $00B3, $2DB8, Base);
  PatchRawWord(@DECODEIMAGECORE, $00B9, $2DB8, Base);
  PatchRawWord(@DECODEIMAGECORE, $00BF, $2DBA, Base);
  PatchRawWord(@DECODEIMAGECORE, $00C3, $2DBC, Base);
  PatchRawWord(@DECODEIMAGECORE, $00D3, $2DBE, Base);
  PatchRawWord(@DECODEIMAGECORE, $00D6, $2DC0, Base);
  PatchRawWord(@DECODEIMAGECORE, $00DB, $2DBC, Base);
  PatchRawWord(@DECODEIMAGECORE, $00DF, $2DB6, Base);
  PatchRawWord(@DECODEIMAGECORE, $00FA, $2DB6, Base);
  PatchRawWord(@DECODEIMAGECORE, $010F, $2DBC, Base);
  PatchRawWord(@DECODEIMAGECORE, $0117, $2DBC, Base);
  PatchRawWord(@PUTIMAGE, $001A, $2DC4, Base);
  PatchRawWord(@PUTIMAGE, $0025, $2512, Base);
end;


begin
  InternalInit;
  RelocateRawCode;
  InitPrinterDefaults;
end.
