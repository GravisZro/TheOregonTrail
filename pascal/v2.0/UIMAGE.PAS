unit UIMAGE;

{ Reconstructed from image module 0x14C60 (0x14C60..0x150BF).
  Graphics driver detection/initialisation and PCX image loading/display. }

interface
{ Shared clip/frame rectangle.  The original modules refer to the
  four Integer fields as A/B/C/D in some units and X/Y/W/H in others;
  a variant part keeps both spellings on the same 8-byte layout. }
type
  TClipRect = record
    case Integer of
      0: (A, B, C, D: Integer);
      1: (X, Y, W, H: Integer);
  end;
procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);

implementation

uses Crt, Graph, UUI, UPCX, UFont, UGlobals, UD16, UD00, UD01, UD02, UD03, UD04, UD05, UD06, UD07,
  UD08, UD09, UD10, UD11, UD12, UD13, UD14, UD15;

type
  TPCXHeader = record
    Reserved: array[0..3] of Byte;
    XMin, YMin, XMax, YMax: Word;
    Rest: array[0..115] of Byte;
  end;

var
  { GraphicsColourFlag (DS:0x179A) is shared with UUI and declared there. }
  ImageHandle: Word absolute UD16.D_G_189C;
  ArchiveFileName: string absolute UD16.D_G_179C;


{ 0x14C60:0x007D }
procedure InitialiseGraphics;
var
  Mode, Driver: Integer;     { bp-2, bp-4 }
  UnusedA, UnusedB: Word;    { bp-6, bp-8, reserved original locals }
  GraphError: Integer;       { bp-0xA }
  Code: Integer;             { bp-0xC }
  UnusedBuf1: string;        { bp-0x10C, reserved original local }
  UnusedBuf2: string;        { bp-0x20C, reserved original local }
  PaletteName: string;       { bp-0x30C }
  LogoName: string;          { bp-0x40C }

  { 0x14C60:0x0000 }
  {$F+}
  function DetectGraphicsDriver: Integer;
  var
    Mode, Driver: Integer;
  begin
    DetectGraph(Driver, Mode);
    if (Driver = 9) or (Driver = 2) then
      DetectGraphicsDriver := 0
    else
      DetectGraphicsDriver := -11;
  end;
  {$F-}
begin
  if (ParamCount > 0) and
     ((ParamStr(1) = 'cga') or (ParamStr(1) = 'CGA')) then
    GraphicsColourFlag := 0;

  if (GraphicsColourFlag = 0) or
     (DetectGraphicsDriver = -11) then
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
  GraphError := GraphResult;
  if GraphError <> 0 then
  begin
    if GraphError = -2 then
      Halt(1)
    else if GraphError = -3 then
      Halt(2)
    else if GraphError = -5 then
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
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer);
var
  Rect: TClipRect;              { bp-8 }
  ResultCode: Integer;          { bp-0xA }
begin
  Rect := ClipRect;
  ResultCode := UPCX.PutImage(ImageData, Rect.A, Rect.B,
    X, Y, X + Rect.C, Y + Rect.D, 0);
end;

{ 0x14C60:0x043C }
procedure FreeImage(ImageData: Pointer);
var
  Code: Integer;
begin
  Code := UPCX.FreeImage(ImageData);
end;

end.
