{$S-}
unit UIMAGE;

{ Reconstructed from image module 0x14D00 (0x14D00..0x151BF).
  Graphics driver detection/initialisation and PCX image loading/display. }

interface
procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);

type
  TClipRect = record
    A, B, C, D: Integer;
  end;
  TFrameRect = record
    X, Y, W, H: Integer;
  end;

const
  ImageRect0: TClipRect = (A: 200; B: 0; C: 48; D: 109);   { DS:0x0D18 }
  AllRect0: TClipRect = (A: 109; B: 0; C: 71; D: 49);      { DS:0x0D20 }
  AllRect1: TClipRect = (A: 0; B: 49; C: 60; D: 36);       { DS:0x0D28 }
  AllRect2: TClipRect = (A: 67; B: 51; C: 79; D: 41);      { DS:0x0D30 }
  AllRect3: TClipRect = (A: 59; B: 0; C: 45; D: 44);       { DS:0x0D38 }
  SharedRect: TClipRect = (A: 0; B: 0; C: 53; D: 32);      { DS:0x0D40 }

  SceneRectsTail: array[1..16] of TClipRect = (             { DS:0x0D48 }
    (A: 0; B: 0; C: 319; D: 19),
    (A: 0; B: 24; C: 319; D: 21),
    (A: 0; B: 51; C: 56; D: 22),
    (A: 60; B: 53; C: 48; D: 17),
    (A: 112; B: 53; C: 48; D: 20),
    (A: 160; B: 53; C: 52; D: 19),
    (A: 216; B: 51; C: 80; D: 21),
    (A: 0; B: 82; C: 48; D: 19),
    (A: 51; B: 84; C: 28; D: 20),
    (A: 84; B: 83; C: 64; D: 21),
    (A: 162; B: 85; C: 60; D: 17),
    (A: 0; B: 114; C: 40; D: 13),
    (A: 52; B: 116; C: 44; D: 13),
    (A: 110; B: 110; C: 44; D: 15),
    (A: 164; B: 112; C: 54; D: 13),
    (A: 220; B: 108; C: 84; D: 20)
  );

  SmallRects: array[0..10] of TClipRect = (                { DS:0x0DC8 }
    (A: 88; B: 0; C: 80; D: 31),
    (A: 0; B: 0; C: 80; D: 31),
    (A: 176; B: 0; C: 80; D: 31),
    (A: 0; B: 35; C: 80; D: 34),
    (A: 88; B: 37; C: 88; D: 31),
    (A: 0; B: 0; C: 28; D: 18),
    (A: 80; B: 2; C: 36; D: 16),
    (A: 36; B: 0; C: 36; D: 16),
    (A: 124; B: 3; C: 40; D: 17),
    (A: 172; B: 3; C: 40; D: 17),
    (A: 224; B: 3; C: 16; D: 22)
  );

  { Initialized data of the linked libraries (UPCX/GRAPH/UFONT). The
    prebuilt v2.1 TPUs carry code only, so this image slice is emitted here
    to reproduce DS:0x0E20..0x157F byte-for-byte. }
  LibraryData: array[0..$75F] of Byte = (
    $0A,$70,$72,$6F,$64,$75,$63,$74,$2E,$70,$66,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $0A,$70,$72,$6F,$64,$75,$63,$74,$2E,$70,$66,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $1E,$00,$20,$50,$43,$58,$20,$54,$65,$78,$74,$20,$31,$2E,$30,$30,
    $20,$00,$20,$43,$6F,$70,$79,$72,$69,$67,$68,$74,$20,$28,$63,$29,
    $20,$47,$65,$6E,$75,$73,$20,$4D,$69,$63,$72,$6F,$70,$72,$6F,$67,
    $72,$61,$6D,$6D,$69,$6E,$67,$2C,$20,$49,$6E,$63,$2E,$20,$31,$39,
    $38,$38,$2D,$38,$39,$00,$20,$41,$6C,$6C,$20,$52,$69,$67,$68,$74,
    $73,$20,$52,$65,$73,$65,$72,$76,$65,$64,$2E,$00,$20,$43,$68,$72,
    $69,$73,$74,$6F,$70,$68,$65,$72,$20,$41,$2E,$20,$48,$6F,$77,$61,
    $72,$64,$20,$00,$20,$50,$43,$58,$20,$50,$72,$6F,$67,$72,$61,$6D,
    $6D,$65,$72,$27,$73,$20,$54,$6F,$6F,$6C,$6B,$69,$74,$20,$33,$2E,
    $35,$35,$20,$00,$20,$43,$6F,$70,$79,$72,$69,$67,$68,$74,$20,$28,
    $63,$29,$20,$47,$65,$6E,$75,$73,$20,$4D,$69,$63,$72,$6F,$70,$72,
    $6F,$67,$72,$61,$6D,$6D,$69,$6E,$67,$2C,$20,$49,$6E,$63,$2E,$20,
    $31,$39,$38,$38,$2D,$38,$39,$00,$20,$41,$6C,$6C,$20,$52,$69,$67,
    $68,$74,$73,$20,$52,$65,$73,$65,$72,$76,$65,$64,$2E,$00,$20,$43,
    $68,$72,$69,$73,$74,$6F,$70,$68,$65,$72,$20,$41,$2E,$20,$48,$6F,
    $77,$61,$72,$64,$20,$00,$45,$4D,$4D,$58,$58,$58,$58,$00,$14,$43,
    $47,$41,$20,$33,$32,$30,$78,$32,$30,$30,$78,$34,$20,$20,$20,$20,
    $20,$20,$20,$14,$43,$47,$41,$20,$36,$34,$30,$78,$32,$30,$30,$78,
    $32,$20,$20,$20,$20,$20,$20,$20,$14,$45,$47,$41,$20,$33,$32,$30,
    $78,$32,$30,$30,$78,$31,$36,$20,$20,$20,$20,$20,$20,$14,$45,$47,
    $41,$20,$36,$34,$30,$78,$32,$30,$30,$78,$31,$36,$20,$20,$20,$20,
    $20,$20,$14,$45,$47,$41,$20,$36,$34,$30,$78,$33,$35,$30,$78,$32,
    $20,$20,$20,$20,$20,$20,$20,$14,$45,$47,$41,$20,$36,$34,$30,$78,
    $33,$35,$30,$78,$31,$36,$20,$20,$20,$20,$20,$20,$14,$56,$47,$41,
    $20,$36,$34,$30,$78,$34,$38,$30,$78,$32,$20,$20,$20,$20,$20,$20,
    $20,$14,$56,$47,$41,$20,$36,$34,$30,$78,$34,$38,$30,$78,$31,$36,
    $20,$20,$20,$20,$20,$20,$14,$56,$47,$41,$20,$33,$32,$30,$78,$32,
    $30,$30,$78,$32,$35,$36,$20,$20,$20,$20,$20,$14,$48,$65,$72,$63,
    $75,$6C,$65,$73,$20,$37,$32,$30,$78,$33,$34,$38,$78,$32,$20,$20,
    $14,$54,$73,$65,$6E,$67,$20,$38,$30,$30,$78,$36,$30,$30,$78,$31,
    $36,$20,$20,$20,$20,$14,$54,$73,$65,$6E,$67,$20,$36,$34,$30,$78,
    $33,$35,$30,$78,$32,$35,$36,$20,$20,$20,$14,$54,$73,$65,$6E,$67,
    $20,$36,$34,$30,$78,$34,$38,$30,$78,$32,$35,$36,$20,$20,$20,$14,
    $54,$73,$65,$6E,$67,$20,$38,$30,$30,$78,$36,$30,$30,$78,$32,$35,
    $36,$20,$20,$20,$14,$50,$61,$72,$61,$64,$69,$73,$65,$20,$38,$30,
    $30,$78,$36,$30,$30,$78,$31,$36,$20,$14,$50,$61,$72,$61,$64,$69,
    $73,$65,$20,$38,$30,$30,$78,$36,$30,$30,$78,$32,$20,$20,$14,$50,
    $61,$72,$61,$64,$69,$73,$65,$20,$36,$34,$30,$78,$34,$30,$30,$78,
    $32,$35,$36,$14,$50,$61,$72,$61,$64,$69,$73,$65,$20,$36,$34,$30,
    $78,$34,$38,$30,$78,$32,$35,$36,$14,$56,$69,$64,$65,$6F,$37,$20,
    $38,$30,$30,$78,$36,$30,$30,$78,$31,$36,$20,$20,$20,$14,$56,$69,
    $64,$65,$6F,$37,$20,$36,$34,$30,$78,$34,$30,$30,$78,$32,$35,$36,
    $20,$20,$14,$56,$69,$64,$65,$6F,$37,$20,$36,$34,$30,$78,$34,$38,
    $30,$78,$32,$35,$36,$20,$20,$14,$56,$69,$64,$65,$6F,$37,$20,$38,
    $30,$30,$78,$36,$30,$30,$78,$32,$35,$36,$20,$20,$03,$43,$47,$41,
    $00,$00,$00,$00,$00,$03,$43,$47,$41,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$06,$45,$47,$41,$56,$47,$41,$00,$00,$06,
    $45,$47,$41,$56,$47,$41,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $07,$49,$42,$4D,$38,$35,$31,$34,$00,$06,$49,$42,$4D,$38,$35,$31,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$04,$48,$45,$52,$43,$00,
    $00,$00,$00,$04,$48,$45,$52,$43,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$03,$41,$54,$54,$00,$00,$00,$00,$00,$03,$41,$54,
    $54,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$06,$50,
    $43,$33,$32,$37,$30,$00,$00,$06,$50,$43,$33,$32,$37,$30,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$04,$54,$52,$49,$50,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$04,$4C,$49,$54,$54,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$04,$53,$41,$4E,$53,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$04,$47,$4F,$54,$48,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $04,$53,$43,$52,$49,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$04,
    $53,$49,$4D,$50,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$04,$54,
    $53,$43,$52,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$04,$4C,$43,
    $4F,$4D,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$04,$45,$55,$52,
    $4F,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,
    $02,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00);

var
  { The visible arrays overlap the stored rectangles above:
    ImageRects[0..4] = the five singles, [5] = SharedRect;
    SceneRects[0] = SharedRect, [1..16] = SceneRectsTail. }
  ImageRects: array[0..5] of TClipRect absolute ImageRect0;
  AllRects: array[0..3] of TClipRect absolute AllRect0;
  SceneRects: array[0..16] of TClipRect absolute SharedRect;
  SuppliesRect: TFrameRect absolute AllRect2;
  TradeRect1: TClipRect absolute SharedRect;
  TradeRect2: TClipRect absolute AllRect3;
  TradeRect3: TClipRect absolute AllRect0;
  TradeRect4: TClipRect absolute AllRect2;

implementation

uses Crt, Graph, UUI, UPCX, UFont, UGlobals;

type
  TPCXHeader = record
    Reserved: array[0..3] of Byte;
    XMin, YMin, XMax, YMax: Word;
    Rest: array[0..115] of Byte;
  end;
  TAdapterInfo = record
    Driver: Word;
    Mode: Word;
  end;

var
  { GraphicsColourFlag (DS:0x179A) is shared with UUI and declared there. }
  ImageHandle: Word absolute UGlobals.G_1B10;
  ArchiveFileName: string absolute UGlobals.G_1A12;


{ 0x14D00:0x00B5 }
procedure InitialiseGraphics;
var
  Mode, Driver: Integer;     { bp-2, bp-4 }
  Code: Integer;             { bp-6 }
  UnusedBuf1: string;        { bp-0x106, reserved original local }
  UnusedBuf2: string;        { bp-0x206, reserved original local }
  PaletteName: string;       { bp-0x306 }
  LogoName: string;          { bp-0x406 }

  { 0x14D00:0x0020 }
  {$F+}
  function DetectGraphicsDriver: Integer;
  var
    Info: TAdapterInfo;      { bp-6 }
  begin
    Code := UPCX.InitDisplaySystemRaw(@Info);
    if (Lo(Info.Driver) in [4, 5]) or
       (Lo(Info.Mode) in [4, 5]) then
      DetectGraphicsDriver := 0
    else
      DetectGraphicsDriver := -11;
  end;
  {$F-}
begin
  if ParamCount > 0 then
  begin
    if (ParamStr(1) = 'cga') or (ParamStr(1) = 'CGA') then
      GraphicsColourFlag := 0
    else if (ParamStr(1) = 'vga') or (ParamStr(1) = 'VGA') then
      GraphicsColourFlag := 1;
  end
  else
    GraphicsColourFlag := Ord(DetectGraphicsDriver = 0);

  if GraphicsColourFlag = 0 then
  begin
    GraphicsColourFlag := 0;
    Driver := 1;
    Mode := 1;
  end
  else
  begin
    GraphicsColourFlag := 1;
    Driver := InstallUserDriver('VGA256', @DetectGraphicsDriver);
    Driver := 0;
  end;

  InitGraph(Driver, Mode, '');
  Code := GraphResult;
  if Code <> 0 then
  begin
    if Code = -2 then
      Halt(1)
    else if Code = -3 then
      Halt(2)
    else if Code = -5 then
      Halt($CB);
  end;

  Code := UPCX.Initialize(0);

  if GraphicsColourFlag <> 0 then
  begin
    ArchiveFileName := 'OTMCGA.PCL';
    ImageHandle := 8;
    LogoName := 'LOGO.256';
  end
  else
  begin
    ArchiveFileName := 'OTCGA.PCL';
    ImageHandle := 0;
    LogoName := 'LOGO.004';
  end;

  Code := UPCX.OpenArchive(ImageHandle);
  Code := UFont.Initialize(ImageHandle);

  if GraphicsColourFlag <> 0 then
  begin
    Code := UPCX.LoadPalette(ImageHandle, 'PAL.256', @PaletteName);
    Code := UPCX.ApplyPalette(@PaletteName);
  end;
end;

{ 0x14C60:0x021A }
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
var
  Header: TPCXHeader;        { bp-0x180 }
  ResultCode: Integer;       { bp-0x182 }
  ImageData: Pointer;        { bp-0x186 }
  Width, Height: Word;       { bp-0x188, bp-0x18A }
begin
  repeat
    ResultCode := UPCX.GetImageInfo(ArchiveFileName, FileName, @Header);
    if ResultCode = -1 then
      UUI.FatalDiskError($98);
  until ResultCode <> -1;

  Width := Header.XMax - Header.XMin;
  Height := Header.YMax - Header.YMin;

  ResultCode := UPCX.LoadImage(1, @ImageData, ImageHandle,
    Width, Height);
  ResultCode := UPCX.DecodeImage(ArchiveFileName, FileName,
    ImageData);
  ResultCode := UPCX.PutImage(ImageData, 0, 0, X, Y,
    X + Width, Y + Height, 0);
  ResultCode := UPCX.FreeImage(ImageData);
end;

{ 0x14C60:0x0321 -- load image, write handle/pointer into ImageData. }
procedure LoadImage(FileName: string; var ImageData: Pointer);
var
  Header: TPCXHeader;        { bp-0x180 }
  ResultCode: Integer;       { bp-0x182 }
  Width, Height: Word;       { bp-0x184, bp-0x186 }
begin
  repeat
    ResultCode := UPCX.GetImageInfo(ArchiveFileName, FileName, @Header);
    if ResultCode = -1 then
      UUI.FatalDiskError($98);
  until ResultCode <> -1;

  Width := Header.XMax - Header.XMin;
  Height := Header.YMax - Header.YMin;

  ResultCode := UPCX.LoadImage(1, @ImageData, ImageHandle,
    Width, Height);
  if ResultCode = 0 then
    ResultCode := UPCX.DecodeImage(ArchiveFileName, FileName,
      ImageData);
  if ResultCode = -$1A then
    Halt($CB);
end;

{ 0x14C60:0x03EA }
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer);
var
  Rect: array[0..3] of Integer; { bp-8 }
  ResultCode: Integer;          { bp-0xA }
begin
  Move(ClipRect, Rect, 8);
  ResultCode := UPCX.PutImage(ImageData, Rect[0], Rect[1],
    X, Y, X + Rect[2], Y + Rect[3], 0);
end;

{ 0x14C60:0x043C }
procedure FreeImage(ImageData: Pointer);
var
  Code: Integer;
begin
  Code := UPCX.FreeImage(ImageData);
end;

begin
end.
