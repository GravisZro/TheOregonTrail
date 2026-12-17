unit UIMAGE;

{ Reconstructed from image module 0x14C60 (0x14C60..0x150BF).
  Graphics driver detection/initialisation and PCX image loading/display. }

interface

function DetectGraphicsDriver: Integer;
procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect; Y, X: Integer);
procedure FreeImage(ImageData: Pointer);

implementation

uses Crt, Graph, UUI, UPCX, UFont;

type
  TPCXHeader = record
    Reserved: array[0..3] of Byte;
    XMin, YMin, XMax, YMax: Word;
    Rest: array[0..171] of Byte;
  end;

var
  GraphicsColourFlag: Byte;  { DS:0x179A }
  ImageHandle: Word;         { DS:0x189C }
  ArchiveFileName: string;   { DS:0x179C }

{ 0x14C60:0x0000 }
function DetectGraphicsDriver: Integer;
var
  Driver, Mode, ResultCode: Integer;
begin
  DetectGraph(Driver, Mode);
  if (Driver = 9) or (Driver = 2) then
    ResultCode := 0
  else
    ResultCode := -11;
  DetectGraphicsDriver := ResultCode;
end;

{ 0x14C60:0x007D }
procedure InitialiseGraphics;
var
  Driver, Mode: Integer;     { bp-4, bp-2 }
  GraphError: Integer;       { bp-0xA }
  Code: Integer;             { bp-0xC }
  ParamBuf1, ParamBuf2: string; { bp-0x50C, bp-0x60C }
  LogoName: string;          { bp-0x40C }
  PaletteName: string;       { bp-0x30C }
begin
  if (ParamCount > 0) and
     ((ParamStr(1) = 'cga') or (ParamStr(1) = 'CGA')) then
    GraphicsColourFlag := 0;

  if GraphicsColourFlag <> 0 then
  begin
    if DetectGraphicsDriver = -11 then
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
  end
  else
  begin
    Driver := 1;
    Mode := 1;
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
    Code := UPCX.LoadPalette(ImageHandle, 'PAL.256', PaletteName);
    Code := UPCX.ApplyPalette(PaletteName);
  end;
end;

{ 0x14C60:0x021A }
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
var
  NameBuf: string;           { bp-0x100 }
  Header: TPCXHeader;        { bp-0x180 }
  ResultCode: Integer;       { bp-0x182 }
  ImageData: Pointer;        { bp-0x186 }
  Width, Height: Integer;    { bp-0x188, bp-0x18A }
begin
  NameBuf := FileName;
  repeat
    ResultCode := UPCX.GetImageInfo(ArchiveFileName, NameBuf, Header);
    if ResultCode = -1 then
      UUI.FatalDiskError($98);
  until ResultCode <> -1;

  Width := Header.XMax - Header.XMin;
  Height := Header.YMax - Header.YMin;

  ResultCode := UPCX.LoadImage(1, ImageData, ImageHandle,
    Width, Height);
  ResultCode := UPCX.DecodeImage(ArchiveFileName, NameBuf,
    ImageData);
  ResultCode := UPCX.PutImage(ImageData, 0, 0, X, Y,
    X + Width, Y + Height, 0);
  ResultCode := UPCX.FreeImage(ImageData);
end;

{ 0x14C60:0x0321 -- load image, write handle/pointer into ImageData. }
procedure LoadImage(FileName: string; var ImageData: Pointer);
var
  NameBuf: string;           { bp-0x100 }
  Header: TPCXHeader;        { bp-0x180 }
  ResultCode: Integer;       { bp-0x182 }
  Width, Height: Integer;    { bp-0x184, bp-0x186 }
begin
  NameBuf := FileName;
  repeat
    ResultCode := UPCX.GetImageInfo(ArchiveFileName, NameBuf, Header);
    if ResultCode = -1 then
      UUI.FatalDiskError($98);
  until ResultCode <> -1;

  Width := Header.XMax - Header.XMin;
  Height := Header.YMax - Header.YMin;

  ResultCode := UPCX.LoadImage(1, ImageData, ImageHandle,
    Width, Height);
  if ResultCode = 0 then
    ResultCode := UPCX.DecodeImage(ArchiveFileName, NameBuf,
      ImageData);
  if ResultCode = -$1A then
    Halt($CB);
end;

{ 0x14C60:0x03EA }
procedure DrawImage(ImageData: Pointer; var ClipRect; Y, X: Integer);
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

end.
