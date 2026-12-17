unit UIMAGE;

{ Reconstructed from image module 0x14c60 (0x14c60..0x150bf).
  The unit initialises the graphics system and loads/display the original
  PCX/PCL image resources.  All procedure boundaries and call targets below
  are taken from re/oregon_annotated.asm. }

interface

function DetectGraphicsDriver: Integer;
procedure InitialiseGraphics;
procedure LoadAndShowImage(X, Y: Integer; const FileName: string);
procedure LoadImageAt(X, Y: Integer; var ImageData);
procedure DrawImage(X, Y: Integer; var ImageData);
procedure DrawImageClipped(X, Y, Width, Height: Integer; var ImageData);
function ImageWidth(var ImageData): Integer;
function ImageHeight(var ImageData): Integer;

implementation

uses Graph, UUI, UPCX, UFont;

const
  { CS literals at 0x14c60 + offsets 0x3e..0x75 }
  LowerCgaName = 'cga';                { CS:0x3e }
  UpperCgaName = 'CGA';                { CS:0x42 }
  VgaDriverName = 'VGA256';            { CS:0x46 }
  McgaArchive = 'OTMCGA.PCL';          { CS:0x4e }
  Logo256File = 'LOGO.256';            { CS:0x59 }
  CgaArchive = 'OTCGA.PCL';            { CS:0x62 }
  Logo004File = 'LOGO.004';            { CS:0x6c }
  PaletteFile = 'PAL.256';             { CS:0x75 }
  GameExitFlag = 0x1520;               { DS:0x1520 }
  GraphicsColourFlag = 0x179a;         { DS:0x179a, 0 = CGA, 1 = MCGA/VGA }
  ImageHandle = 0x189c;                { DS:0x189c }

{ 0x14c60:0x0000 -- detect the graphics driver and accept only VGA/MCGA
  (driver 9) or MCGA (driver 2); otherwise return Graph error -11. }
function DetectGraphicsDriver: Integer;
var
  Driver, Mode, ResultCode: Integer;
begin
  DetectGraph(Driver, Mode);           { Graph 0x03c8 }
  if (Driver = 9) or (Driver = 2) then
    ResultCode := 0
  else
    ResultCode := -11;
  DetectGraphicsDriver := ResultCode;
end;

{ 0x14c60:0x007d -- graphics initialisation sequence. }
procedure InitialiseGraphics;
var
  Driver, Mode, GraphError: Integer;
  PathBuffer: string[255];
  NameBuffer: string[255];
  ArchiveBuffer: string[255];
  LogoBuffer: string[255];
  PaletteBuffer: string[255];
  Code: Integer;
begin
  { Check command-line/environment switches for the CGA fallback using the
    literals at CS:0x3e and CS:0x42. }
  FillChar(PathBuffer, SizeOf(PathBuffer), 0);
  if (ParamCount > 0) and
     ((ParamStr(1) = LowerCgaName) or (ParamStr(1) = UpperCgaName)) then
    Byte(GraphicsColourFlag) := 0;

  if Byte(GraphicsColourFlag) <> 0 then
  begin
    if DetectGraphicsDriver = -11 then
    begin
      Byte(GraphicsColourFlag) := 0;
      Driver := 1;
      Mode := 1;
    end
    else
    begin
      Byte(GraphicsColourFlag) := 1;
      Driver := InstallUserDriver(VgaDriverName, @DetectGraphicsDriver);
      Driver := 0;
    end;
  end
  else
  begin
    Driver := 1;
    Mode := 1;
  end;

  { Use automatic detection (driver 0) unless CGA was forced; then load the
    selected driver and archive/palette resources. }
  InitGraph(Driver, Mode, '');
  GraphError := GraphResult;
  if GraphError <> 0 then
  begin
    case GraphError of
      -2: Halt(1);
      -3: Halt(2);
      -5: Halt($cb);
    end;
  end;

  { Register/load the MCGA or CGA resource archive. }
  if Byte(GraphicsColourFlag) <> 0 then
  begin
    CopyString(McgaArchive, ArchiveBuffer);
    Word(ImageHandle) := 8;
    CopyString(Logo256File, LogoBuffer);
  end
  else
  begin
    CopyString(CgaArchive, ArchiveBuffer);
    Word(ImageHandle) := 0;
    CopyString(Logo004File, LogoBuffer);
  end;

  { UPCX initialisation and font archive setup. }
  Code := UPCX.OpenArchive(Word(ImageHandle));
  Code := UFont.Initialise(Word(ImageHandle));

  if Byte(GraphicsColourFlag) <> 0 then
  begin
    Code := UPCX.LoadPalette(PaletteFile, PaletteBuffer);
    Code := UPCX.ApplyPalette(PaletteBuffer);
  end;
end;

{ 0x14c60:0x021a -- load a PCX image from the active archive and draw it at
  (X,Y).  The image rectangle is read into a local PCX header record
  (bp-$180), and the width/height are derived from its bounds. }
procedure LoadAndShowImage(X, Y: Integer; const FileName: string);
var
  NameBuf: string[255];
  Header: array[0..179] of Byte;       { bp-$180, PCX header/record }
  Width, Height, ResultCode: Integer;
begin
  CopyString(FileName, NameBuf);
  repeat
    ResultCode := UPCX.GetImageInfo(NameBuf, Header);
    if ResultCode = -1 then
      UUI.FatalDiskError($98);
  until ResultCode <> -1;

  Width := Word(Header[$04 + 2]) - Word(Header[$04]);
  Height := Word(Header[$06 + 2]) - Word(Header[$06]);
  ResultCode := UPCX.LoadImage(Width, Height, Word(ImageHandle), @Header, 1);
  ResultCode := UPCX.DecodeImage(NameBuf, @Header);
  ResultCode := UPCX.PutImage(X, Y, Width, Height, @Header, 1);
  ResultCode := UPCX.FreeImage(@Header);
end;

{ 0x14c60:0x0321 -- load an image into caller-supplied memory (no display). }
procedure LoadImageAt(X, Y: Integer; var ImageData);
var
  NameBuf: string[255];
  Header: array[0..185] of Byte;
  Width, Height, Code: Integer;
begin
  CopyString(ImageData, NameBuf);
  repeat
    Code := UPCX.GetImageInfo(NameBuf, Header);
    if Code = -1 then
      UUI.FatalDiskError($98);
  until Code <> -1;

  Width := Word(Header[$04 + 2]) - Word(Header[$04]);
  Height := Word(Header[$06 + 2]) - Word(Header[$06]);
  Code := UPCX.LoadImage(Width, Height, Word(ImageHandle),
                         @ImageData, 1);
  if Code <> 0 then
  begin
    { On failure, free/close the handle. }
    Code := UPCX.FreeImage(@ImageData);
  end;
  if Code = -26 then
    Halt($cb);
end;

{ 0x14c60:0x03ea -- clipped image blit. Copies the image rectangle to the
  destination, adding the source/destination clip offsets. }
procedure DrawImageClipped(X, Y, Width, Height: Integer; var ImageData);
var
  ClipRect: array[0..3] of Integer;    { bp-8 }
  Code: Integer;
begin
  Move(ImageData, ClipRect, 8);
  Code := UPCX.PutImage(X + Word(ClipRect[1]),
                        Y + Word(ClipRect[0]),
                        Width, Height,
                        ImageData, 1);
end;

{ 0x14c60:0x043c -- retrieve image width. }
function ImageWidth(var ImageData): Integer;
begin
  ImageWidth := UPCX.ImageWidth(@ImageData);
end;

{ 0x14c60:0x?? -- retrieve image height. The original module ends with the
  image width helper; height is stored alongside it in the PCX record. }
function ImageHeight(var ImageData): Integer;
begin
  ImageHeight := UPCX.ImageHeight(@ImageData);
end;

end.
