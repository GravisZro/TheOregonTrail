#include "uimage.h"

#include <SDL.h>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "lib/asset_loader.h"
#include "lib/globals.h"
#include "lib/render.h"

namespace uimage
{

namespace
{

// --- SDL/asset backend shims for the UPCX/UFont/BGI entry points --------

// Resolve an archive name (e.g. "LOGO.256") to the loaded asset image.
const IndexedImage* FindImage(const string& FileName)
{
  std::string base = FileName.toStd();
  auto dot = base.find_last_of('.');
  if (dot != std::string::npos)
    base.resize(dot);
  for (auto& c : base)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  if (const IndexedImage* img = assets.image(base))
    return img;
  // A few callers use the archive's full resource name.
  return assets.image(FileName.toStd());
}

// Turbo Pascal command line.  The SDL build takes no DOS-style options; the
// driver selection below therefore always follows the configured flag.
Integer ParamCount()
{
  return 0;
}

string ParamStr(Integer Index)
{
  (void)Index;
  return string();
}

// The SDL backend always presents the VGA 320x200 mode.
void DetectGraph(Integer& Driver, Integer& Mode)
{
  Driver = 9;
  Mode = 0x13;
}

Integer InstallUserDriver(const string& Name, Pointer DetectDriver)
{
  (void)Name;
  (void)DetectDriver;
  return 0;
}

void InitGraph(Integer Driver, Integer Mode, const string& Path)
{
  (void)Driver;
  (void)Mode;
  (void)Path;
}

Integer GraphResult()
{
  return 0;
}

void Halt(Integer Code)
{
  std::exit(Code);
}

// UUI.FatalDiskError($98) has no bridge entry point of its own.
void FatalDiskError(Integer Code)
{
  std::fprintf(stderr, "Fatal disk error %d\n", static_cast<int>(Code));
  std::exit(1);
}

Integer UpcxInitialize(Integer Mode)
{
  (void)Mode;
  return 0;
}

Integer UpcxOpenArchive(Word Handle)
{
  (void)Handle;
  return 0;
}

Integer UFontInitialize(Word Handle)
{
  (void)Handle;
  return 0;
}

Integer UpcxLoadPalette(Word Handle, const string& Name, Pointer Palette)
{
  (void)Handle;
  (void)Name;
  (void)Palette;
  return 0;
}

Integer UpcxApplyPalette(Pointer Palette)
{
  (void)Palette;
  return 0;
}

Integer UpcxGetImageInfo(const string& Archive, const string& FileName, TPCXHeader* Header)
{
  (void)Archive;
  const IndexedImage* Img = FindImage(FileName);
  if (!Img)
    return -1;
  Header->XMin = 0;
  Header->YMin = 0;
  Header->XMax = static_cast<Word>(Img->width);
  Header->YMax = static_cast<Word>(Img->height);
  return 0;
}

Integer UpcxLoadImage(Integer Mode, Pointer& ImageData, Word Handle, Word Width, Word Height)
{
  (void)Mode;
  (void)Handle;
  (void)Width;
  (void)Height;
  ImageData = nullptr;
  return 0;
}

// The archive decoder already produced an IndexedImage; decoding binds it to
// the caller's pointer.
Integer UpcxDecodeImage(const string& Archive, const string& FileName, Pointer& ImageData)
{
  (void)Archive;
  ImageData = const_cast<IndexedImage*>(FindImage(FileName));
  if (!ImageData)
    return -0x1A;
  return 0;
}

Integer UpcxPutImage(Pointer ImageData, Integer SrcX, Integer SrcY, Integer X, Integer Y, Integer Right,
                     Integer Bottom, Integer Mode)
{
  (void)Mode;
  const IndexedImage* Img = static_cast<const IndexedImage*>(ImageData);
  if (!Img)
    return 0;
  int SrcW = Right - X;
  int SrcH = Bottom - Y;
  // A whole-image blit (LoadAndShowImage) is a plain drawImage; a clipped
  // sprite blit (DrawImage) goes through drawSprite.
  if ((SrcX == 0) && (SrcY == 0) && (SrcW == Img->width) && (SrcH == Img->height))
    render::drawImage(Img, X, Y);
  else
    render::drawSprite(Img, SrcX, SrcY, SrcW, SrcH, X, Y, false);
  return 0;
}

Integer UpcxFreeImage(Pointer ImageData)
{
  (void)ImageData;
  return 0;
}

} // namespace

// { 0x14C60:0x007D }
void InitialiseGraphics()
{
  Integer Mode, Driver;      // bp-2, bp-4
  Word UnusedA, UnusedB;     // bp-6, bp-8, reserved original locals
  Integer GraphError;        // bp-0xA
  Integer Code;              // bp-0xC
  string UnusedBuf1;         // bp-0x10C, reserved original local
  string UnusedBuf2;         // bp-0x20C, reserved original local
  string PaletteName;        // bp-0x30C
  string LogoName;           // bp-0x40C

  // { 0x14C60:0x0000 }
  auto DetectGraphicsDriver = [&]() -> Integer
  {
    Integer Result;
    Integer Mode, Driver;
    DetectGraph(Driver, Mode);
    if ((Driver == 9) || (Driver == 2))
      Result = 0;
    else
      Result = -11;
    return Result;
  };

  (void)UnusedA;
  (void)UnusedB;
  (void)UnusedBuf1;
  (void)UnusedBuf2;

  if ((ParamCount() > 0) &&
      ((ParamStr(1) == "cga") || (ParamStr(1) == "CGA")))
    GraphicsColourFlag = 0;

  if ((GraphicsColourFlag == 0) ||
      (DetectGraphicsDriver() == -11))
  {
    GraphicsColourFlag = 0;
    Driver = 1;
    Mode = 1;
  }
  else
  {
    GraphicsColourFlag = 1;
    // The driver-detection callback is unused by the SDL backend.
    Driver = InstallUserDriver("VGA256", nullptr);
    Driver = 0;
  }

  InitGraph(Driver, Mode, "");
  GraphError = GraphResult();
  if (GraphError != 0)
  {
    if (GraphError == -2)
      Halt(1);
    else if (GraphError == -3)
      Halt(2);
    else if (GraphError == -5)
      Halt(0xCB);
  }

  Code = UpcxInitialize(0);

  if (GraphicsColourFlag != 0)
  {
    ArchiveFileName = "OTMCGA.PCL";
    ImageHandle = 8;
    LogoName = "LOGO.256";
  }
  else
  {
    ArchiveFileName = "OTCGA.PCL";
    ImageHandle = 0;
    LogoName = "LOGO.004";
  }

  Code = UpcxOpenArchive(ImageHandle);
  Code = UFontInitialize(ImageHandle);

  if (GraphicsColourFlag != 0)
  {
    Code = UpcxLoadPalette(ImageHandle, "PAL.256", &PaletteName);
    Code = UpcxApplyPalette(&PaletteName);
  }

  (void)Code;
  (void)LogoName;
}

// { 0x14C60:0x021A }
namespace
{
// The original UPCX.PutImage writes the PCX scanlines straight to video
// memory, so the startup logo appears progressively.  Reveal it over the
// same 200 ms window the old showMeccScreen reconstruction uses.
void RevealLogo(const std::vector<uint8_t>& Logo, const Palette* Pal, Integer X, Integer Y)
{
  const int W = assets.logoWidth();
  const int H = assets.logoHeight();
  render::setPalette(Pal);
  render::clear(0);
  render::present();

  const uint32_t Start = SDL_GetTicks();
  int Shown = 0;
  while (!render::quit && Shown < H)
  {
    uint32_t Elapsed = SDL_GetTicks() - Start;
    int Rows = static_cast<int>((uint64_t)Elapsed * (uint64_t)H / 200);
    if (Rows > H)
      Rows = H;
    if (Rows > Shown)
    {
      Shown = Rows;
      render::clear(0);
      render::drawRawOpaque(Logo, W, Shown, X, Y);
      render::present();
    }
    SDL_Event E;
    while (SDL_PollEvent(&E))
    {
      if (E.type == SDL_WINDOWEVENT)
      {
        render::handleWindowEvent(E);
        continue;
      }
      if (E.type == SDL_QUIT)
      {
        render::quit = true;
        return;
      }
      if (E.type == SDL_KEYDOWN)
        Shown = H;
    }
    if (Shown < H)
      SDL_Delay(4);
  }
  if (render::quit)
    return;
  render::clear(0);
  render::drawRawOpaque(Logo, W, H, X, Y);
  render::present();
}
} // namespace

void LoadAndShowImage(const string& FileName, Integer X, Integer Y)
{
  // The startup logo is a standalone resource, not a PCL archive member.
  if (FileName == "LOGO.256")
  {
    RevealLogo(assets.logo(), &assets.palette(), X, Y);
    return;
  }
  if (FileName == "LOGO.004")
  {
    RevealLogo(assets.logo004(), &assets.cgaPalette(), X, Y);
    return;
  }

  TPCXHeader Header;         // bp-0x180
  Integer ResultCode;        // bp-0x182
  Pointer ImageData;         // bp-0x186
  Word Width, Height;        // bp-0x188, bp-0x18A

  do
  {
    ResultCode = UpcxGetImageInfo(ArchiveFileName, FileName, &Header);
    if (ResultCode == -1)
      FatalDiskError(0x98);
  } while (ResultCode == -1);

  Width = static_cast<Word>(Header.XMax - Header.XMin);
  Height = static_cast<Word>(Header.YMax - Header.YMin);

  ResultCode = UpcxLoadImage(1, ImageData, ImageHandle, Width, Height);
  ResultCode = UpcxDecodeImage(ArchiveFileName, FileName, ImageData);
  ResultCode = UpcxPutImage(ImageData, 0, 0, X, Y,
                            X + Width, Y + Height, 0);
  ResultCode = UpcxFreeImage(ImageData);

  (void)ResultCode;
}

// { 0x14C60:0x0321 -- load image, write handle/pointer into ImageData. }
void LoadImage(const string& FileName, Pointer& ImageData)
{
  TPCXHeader Header;         // bp-0x180
  Integer ResultCode;        // bp-0x182
  Word Width, Height;        // bp-0x184, bp-0x186

  do
  {
    ResultCode = UpcxGetImageInfo(ArchiveFileName, FileName, &Header);
    if (ResultCode == -1)
      FatalDiskError(0x98);
  } while (ResultCode == -1);

  Width = static_cast<Word>(Header.XMax - Header.XMin);
  Height = static_cast<Word>(Header.YMax - Header.YMin);

  ResultCode = UpcxLoadImage(1, ImageData, ImageHandle, Width, Height);
  if (ResultCode == 0)
    ResultCode = UpcxDecodeImage(ArchiveFileName, FileName, ImageData);
  if (ResultCode == -0x1A)
    Halt(0xCB);

  (void)ResultCode;
}

// { 0x14C60:0x03EA }
void DrawImage(Pointer ImageData, TClipRect& ClipRect, Integer X, Integer Y)
{
  TClipRect Rect;            // bp-8
  Integer ResultCode;        // bp-0xA

  Rect = ClipRect;
  ResultCode = UpcxPutImage(ImageData, Rect.A, Rect.B,
                            X, Y, X + Rect.C, Y + Rect.D, 0);

  (void)ResultCode;
}

// { 0x14C60:0x043C }
void FreeImage(Pointer ImageData)
{
  Integer Code;

  Code = UpcxFreeImage(ImageData);

  (void)Code;
}

} // namespace uimage
