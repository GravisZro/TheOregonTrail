#include "pascal/bridge.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "asset_loader.h"
#include "assets_data.h"
#include "globals.h"
#include "render.h"
#include "sound.h"
#include "uui.h"
#include <SDL.h>

int mapHuntingKey(SDL_Keycode k);

namespace
{
SDL_TimerID gTimer = 0;
Uint32 timerTick(Uint32, void*)
{
  ++pascal::ds::ref<pascal::LongInt>(0x153E);
  return 55;
}

int gLineColor = 15;
int gFillColor = 0;
int gCursorX = 1;
int gCursorY = 1;
int gPendingKey = 0;
bool gKeyBuffered = false;

const IndexedImage* imageFromName(const std::string& name)
{
  std::string base = name;
  auto dot = base.find_last_of('.');
  if (dot != std::string::npos)
    base.resize(dot);
  for (auto& c : base)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  if (const IndexedImage* img = assets.image(base))
    return img;
  // A few callers use the archive's full resource name.
  return assets.image(name);
}

int mapKey(SDL_Keycode k)
{
  if (k == SDLK_ESCAPE)
    return 27;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER)
    return 13;
  if (k == SDLK_SPACE)
    return 32;
  if (k == SDLK_BACKSPACE)
    return 8;
  if (k == SDLK_TAB)
    return 9;
  if (k >= 32 && k < 127)
    return static_cast<int>(k);
  return mapHuntingKey(k);
}

void syncQuit()
{
  if (render::quit)
    pascal::uglobals::G_1520[0] = 1;
}
} // namespace

namespace uui
{

int RandomInt(Word n)
{
  if (n == 0)
    return 0;
  return game.rngInt(static_cast<int>(n));
}

void CenteredText(const string& S, int Y, int Color)
{
  ::centeredText(Y, S.toStd(), Color);
}

void PascalText(int X, int Y, const string& S, int Color)
{
  render::pascalText(X, Y, S.toStd(), Color);
}

void PascalTextXY(int X, int Y, const string& S, int Color)
{
  render::pascalText(X, Y, S.toStd(), Color);
}

void PascalTextBlock(int X, int Y, const string& S, int Color)
{
  render::pascalText(X, Y, S.toStd(), Color);
}

void ClearRegion(int X1, int Y1, int X2, int Y2)
{
  if (X2 < X1 || Y2 < Y1)
    return;
  render::fillRect(X1, Y1, X2 - X1 + 1, Y2 - Y1 + 1, 0);
}

void WaitSpace()
{
  ::waitSpacePrompt();
  syncQuit();
}

void GetKey(Char& Key)
{
  if (gKeyBuffered)
  {
    Key = static_cast<Char>(gPendingKey);
    gKeyBuffered = false;
  }
  else
  {
    Key = static_cast<Char>(mapKey(static_cast<SDL_Keycode>(render::waitKey())));
  }
  syncQuit();
}

string WrapText(int Width, const string& S)
{
  std::vector<std::string> lines = render::wrap(S.toStd(), Width);
  std::string joined;
  for (size_t i = 0; i < lines.size(); ++i)
  {
    if (i)
      joined += '\\';
    joined += lines[i];
  }
  return string(joined);
}

void ReadChoice(int MinLen, int MaxLen, const string& Choices, string& Answer)
{
  std::string in = ::readMenuInput(gCursorX, gCursorY, Choices.toStd(), false, MaxLen, MinLen);
  Answer = in;
  syncQuit();
}

void ParseChoice(const string& S, int& Choice)
{
  int code = 0;
  Val(S, Choice, code);
  if (code != 0)
    Choice = 0;
}

void InitializeProgram() {}
void ShutdownProgram() {}
void HideCursor() {}
void ShowLogo() {}
void DrawMainMenu() {}
void SetTextMode(int) {}
void LossAnimation()
{
  ::lossAnimation();
}
int ReadHighScores(int* scores)
{
  (void)scores;
  return 0;
}
void WriteHighScores(const int* scores)
{
  (void)scores;
}

} // namespace uui

namespace uimage
{

void DrawImage(Pointer Image, const TFrameRect& Rect, int X, int Y)
{
  const IndexedImage* img = static_cast<const IndexedImage*>(Image);
  if (!img)
    return;
  render::drawSprite(img, Rect.A, Rect.B, Rect.C, Rect.D, X, Y, false);
}

void LoadImage(const string& FileName, Pointer& Image)
{
  Image = const_cast<IndexedImage*>(imageFromName(FileName.toStd()));
}

void FreeImage(Pointer& Image)
{
  Image = nullptr;
}

void LoadAndShowImage(const string& FileName, int X, int Y)
{
  const IndexedImage* img = imageFromName(FileName.toStd());
  if (img)
    render::drawImage(img, X, Y);
}

void InitialiseGraphics() {}

} // namespace uimage

namespace graph
{

void ClearDevice()
{
  render::clear(0);
}
void SetColor(int Color)
{
  gLineColor = Color;
}
void SetFillStyle(int, int Color)
{
  gFillColor = Color;
}
void Bar(int X1, int Y1, int X2, int Y2)
{
  if (X2 < X1 || Y2 < Y1)
    return;
  render::fillRect(X1, Y1, X2 - X1 + 1, Y2 - Y1 + 1, gFillColor);
}
void PutPixel(int X, int Y, int Color)
{
  render::pixel(X, Y, Color);
}
void Line(int X1, int Y1, int X2, int Y2)
{
  render::line(X1, Y1, X2, Y2, gLineColor);
}
void LineTo(int X, int Y)
{
  render::line(gCursorX, gCursorY, X, Y, gLineColor);
  gCursorX = X;
  gCursorY = Y;
}
void MoveTo(int X, int Y)
{
  gCursorX = X;
  gCursorY = Y;
}
void Rectangle(int X1, int Y1, int X2, int Y2)
{
  render::rect(X1, Y1, X2 - X1 + 1, Y2 - Y1 + 1, gLineColor);
}

} // namespace graph

namespace crt
{

void GotoXY(int X, int Y)
{
  gCursorX = X;
  gCursorY = Y;
}
bool KeyPressed()
{
  if (gKeyBuffered)
    return true;
  int k = render::pollKeyNonBlocking();
  if (k == 0)
  {
    syncQuit();
    return false;
  }
  gPendingKey = mapKey(static_cast<SDL_Keycode>(k));
  gKeyBuffered = true;
  return true;
}
Char ReadKey()
{
  Char c;
  uui::GetKey(c);
  return c;
}
void Sound(int Freq)
{
  sound.noteOn(Freq);
}
void NoSound()
{
  sound.noteOff();
}
void Delay(int Ms)
{
  render::delay(Ms);
}
void TextColor(int) {}
void ClrScr()
{
  render::clear(0);
}

} // namespace crt

namespace umem
{

// The original installs the 18.2 Hz timer ISR at INT 1Ch while hunting.
// The translated FrameStep waits for DS:0x153E to advance, so the bridge
// toggles an SDL timer on the two SetInterruptVector calls.
void SetInterruptVector(int IntNo, Pointer)
{
  if (IntNo != 0x1C)
    return;
  if (gTimer == 0)
    gTimer = SDL_AddTimer(55, timerTick, nullptr);
  else
  {
    SDL_RemoveTimer(gTimer);
    gTimer = 0;
  }
}

} // namespace umem

namespace usound
{

void Sound(int Freq)
{
  crt::Sound(Freq);
}
void NoSound()
{
  crt::NoSound();
}

} // namespace usound
