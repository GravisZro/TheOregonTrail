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
#include "helpers.h"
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
