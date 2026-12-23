#include "bridge.h"
#include "uui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "lib/asset_loader.h"
#include "lib/assets_data.h"
#include "lib/globals.h"
#include "lib/render.h"
#include "lib/sound.h"
#include "lib/helpers.h"
#include "lib/platform.h"


int mapHuntingKey(int k)
{
  switch (k)
  {
    case platform::KeyReturn:
      return 0x0d;
    case platform::KeySpace:
      return 0x20;
    case ',':
      return 0x2c;
    case '.':
      return 0x2e;
    case platform::KeyUp:
      return 0xc8;
    case platform::KeyHome:
      return 0xc7;
    case platform::KeyPageUp:
      return 0xc9;
    case platform::KeyLeft:
      return 0xcb;
    case platform::KeyRight:
      return 0xcd;
    case platform::KeyEnd:
      return 0xcf;
    case platform::KeyDown:
      return 0xd0;
    case platform::KeyPageDown:
      return 0xd1;
    case platform::KeyKp0:
      return '0';
    case platform::KeyKp1:
      return '1';
    case platform::KeyKp2:
      return '2';
    case platform::KeyKp3:
      return '3';
    case platform::KeyKp4:
      return '4';
    case 'p':
      return 0x10;
    case platform::KeyKp5:
      return '5';
    case platform::KeyKp6:
      return '6';
    case platform::KeyKp7:
      return '7';
    case platform::KeyKp8:
      return '8';
    case platform::KeyKp9:
      return '9';
    default:
      if (k >= '1' && k <= '9')
        return static_cast<int>(k);
      return 0;
  }
}

namespace
{
bool gTimerActive = false;
void timerTick()
{
  ++uui::TimerCounter;
}

int gLineColor = 15;
int gFillColor = 0;
int gCursorX = 1;
int gCursorY = 1;
int gPendingKey = 0;
bool gKeyBuffered = false;

const IndexedImage* imageFromName(const std::string& name)
{
  // The asset store accepts the original Pascal file name (e.g. "MAP.PCX").
  return assets.image(name);
}

int mapKey(int k)
{
  if (k == platform::KeyEscape)
    return 27;
  if (k == platform::KeyReturn)
    return 13;
  if (k == platform::KeySpace)
    return 32;
  if (k == platform::KeyBackspace)
    return 8;
  if (k == platform::KeyTab)
    return 9;
  if (k >= 32 && k < 127)
    return static_cast<int>(k);
  return mapHuntingKey(k);
}

void syncQuit()
{
  if (render::quit)
    uui::QuitRequested = 1;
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
void FillPoly(int Count, const pascal::Integer* Points)
{
  if (Count < 3 || Points == nullptr)
    return;

  int MinY = Points[1];
  int MaxY = Points[1];
  for (int I = 1; I < Count; ++I)
  {
    MinY = std::min(MinY, static_cast<int>(Points[I * 2 + 1]));
    MaxY = std::max(MaxY, static_cast<int>(Points[I * 2 + 1]));
  }

  // BGI FillPoly fills the polygon with the current fill colour, then
  // outlines it with the current line colour.
  for (int Y = MinY; Y <= MaxY; ++Y)
  {
    int Left = 0x7fffffff;
    int Right = -0x7fffffff;
    for (int I = 0; I < Count; ++I)
    {
      int J = (I + 1) % Count;
      int Y1 = Points[I * 2 + 1];
      int Y2 = Points[J * 2 + 1];
      if ((Y1 <= Y && Y2 > Y) || (Y2 <= Y && Y1 > Y))
      {
        int X1 = Points[I * 2];
        int X2 = Points[J * 2];
        int X = X1 + (Y - Y1) * (X2 - X1) / (Y2 - Y1);
        Left = std::min(Left, X);
        Right = std::max(Right, X);
      }
    }
    if (Left <= Right)
      render::fillRect(Left, Y, Right - Left + 1, 1, gFillColor);
  }

  for (int I = 0; I < Count; ++I)
  {
    int J = (I + 1) % Count;
    render::line(Points[I * 2], Points[I * 2 + 1],
                 Points[J * 2], Points[J * 2 + 1], gLineColor);
  }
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
  gPendingKey = mapKey(k);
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
// toggles a platform timer on the two SetInterruptVector calls.
void SetInterruptVector(int IntNo, Pointer)
{
  if (IntNo != 0x1C)
    return;
  if (!gTimerActive)
  {
    gTimerActive = platform::startTimer(55, timerTick);
  }
  else
  {
    platform::stopTimer();
    gTimerActive = false;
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
