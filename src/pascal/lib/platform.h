#pragma once

#include <cstdint>

// Platform-neutral host services used by the game/library code.
// Platform implementations live under platform/<name>/.
namespace platform
{

// Key codes returned by render::waitKey()/pollKeyNonBlocking().
// Printable ASCII is returned unchanged; special keys use values above 0xFF.
enum KeyCode
{
  KeyNone = 0,
  KeyEscape = 0x1B,
  KeyReturn = 0x0D,
  KeySpace = 0x20,
  KeyBackspace = 0x08,
  KeyTab = 0x09,

  KeyUp = 0x100,
  KeyDown = 0x101,
  KeyLeft = 0x102,
  KeyRight = 0x103,
  KeyHome = 0x104,
  KeyEnd = 0x105,
  KeyPageUp = 0x106,
  KeyPageDown = 0x107,
  KeyInsert = 0x108,
  KeyDelete = 0x109,

  KeyKp0 = 0x120,
  KeyKp1 = 0x121,
  KeyKp2 = 0x122,
  KeyKp3 = 0x123,
  KeyKp4 = 0x124,
  KeyKp5 = 0x125,
  KeyKp6 = 0x126,
  KeyKp7 = 0x127,
  KeyKp8 = 0x128,
  KeyKp9 = 0x129,

  KeyF12 = 0x130
};

uint32_t ticks();
void delay(int ms);

void startTextInput();
void stopTextInput();

// Starts a periodic timer.  Only one timer is active at a time.
bool startTimer(int intervalMs, void (*callback)());
void stopTimer();

} // namespace platform
