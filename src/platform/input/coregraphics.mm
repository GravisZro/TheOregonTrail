#include "input_backend.h"

#import <Cocoa/Cocoa.h>

#include <algorithm>
#include <deque>
#include <string>

#include "platform.h"

namespace input
{

namespace
{
bool* quitFlag = nullptr;
void (*presentCb)() = nullptr;

std::deque<int> keyQueue;
std::deque<char> textQueue;

int joyXMin = 6, joyXMax = 15, joyYMin = 6, joyYMax = 15;
int lastJoyX = 0, lastJoyY = 0;
int lastJoyButton1 = 0, lastJoyButton2 = 0;

int mapMacKey(unichar c, NSEventModifierFlags mods)
{
  switch (c)
  {
    case 0x1b: return platform::KeyEscape;
    case '\r':
    case '\n': return platform::KeyReturn;
    case 0x7f: return platform::KeyBackspace;
    case '\t': return platform::KeyTab;
    case ' ': return platform::KeySpace;
    case NSUpArrowFunctionKey: return platform::KeyUp;
    case NSDownArrowFunctionKey: return platform::KeyDown;
    case NSLeftArrowFunctionKey: return platform::KeyLeft;
    case NSRightArrowFunctionKey: return platform::KeyRight;
    case NSHomeFunctionKey: return platform::KeyHome;
    case NSEndFunctionKey: return platform::KeyEnd;
    case NSPageUpFunctionKey: return platform::KeyPageUp;
    case NSPageDownFunctionKey: return platform::KeyPageDown;
    case NSInsertFunctionKey: return platform::KeyInsert;
    case NSDeleteFunctionKey: return platform::KeyDelete;
    case NSF12FunctionKey: return platform::KeyF12;
    default: break;
  }
  if ((mods & NSEventModifierFlagNumericPad) && c >= '0' && c <= '9')
    return platform::KeyKp0 + (c - '0');
  return platform::KeyNone;
}

void handleKeyEvent(NSEvent* event)
{
  NSString* chars = [event characters];
  NSString* charsIgnoring = [event charactersIgnoringModifiers];
  NSEventModifierFlags mods = [event modifierFlags];

  unichar c = [charsIgnoring length] ? [charsIgnoring characterAtIndex:0] : 0;
  int key = mapMacKey(c, mods);
  if ([event keyCode] == 76) // keypad enter
    key = platform::KeyReturn;
  if (key != platform::KeyNone)
    keyQueue.push_back(key);

  for (NSUInteger i = 0; i < [chars length]; ++i)
  {
    unichar ch = [chars characterAtIndex:i];
    if (ch >= 32 && ch < 127)
      textQueue.push_back((char)ch);
  }
}

void drainEvents()
{
  while (true)
  {
    NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                        untilDate:[NSDate distantPast]
                                           inMode:NSDefaultRunLoopMode
                                          dequeue:YES];
    if (!event)
      break;
    [NSApp sendEvent:event];
  }
}

void pumpEvent()
{
  NSEvent* event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                      untilDate:[NSDate distantFuture]
                                         inMode:NSDefaultRunLoopMode
                                        dequeue:YES];
  if (event)
    [NSApp sendEvent:event];
}
} // namespace

bool init(const NativeContext& context)
{
  quitFlag = context.quit;
  presentCb = context.present;
  (void)presentCb;
  return true;
}

void shutdown()
{
  quitFlag = nullptr;
  presentCb = nullptr;
  keyQueue.clear();
  textQueue.clear();
}

void flushEvents()
{
  keyQueue.clear();
  textQueue.clear();
  drainEvents();
}

int waitKey(bool* gotText, std::string* textOut)
{
  const bool textMode = gotText && textOut;
  while (true)
  {
    if (quitFlag && *quitFlag)
      return platform::KeyEscape;
    if (!textQueue.empty())
    {
      char c = textQueue.front();
      textQueue.pop_front();
      if (textMode)
      {
        *gotText = true;
        *textOut = std::string(1, c);
        return 0;
      }
      return (unsigned char)c;
    }
    if (!keyQueue.empty())
    {
      int k = keyQueue.front();
      keyQueue.pop_front();
      if (textMode)
      {
        if (k == platform::KeyBackspace || k == platform::KeyReturn ||
            k == platform::KeyEscape)
        {
          *gotText = false;
          return k;
        }
        if (k == platform::KeyF12)
        {
          if (quitFlag)
            *quitFlag = true;
          return platform::KeyEscape;
        }
        continue;
      }
      return k;
    }
    pumpEvent();
  }
}

int pollKey()
{
  drainEvents();
  if (!textQueue.empty())
  {
    char c = textQueue.front();
    textQueue.pop_front();
    return (unsigned char)c;
  }
  if (!keyQueue.empty())
  {
    int k = keyQueue.front();
    keyQueue.pop_front();
    return k;
  }
  return 0;
}

bool joystickPresent()
{
  return false;
}

void joystickLoadCalibration(const std::array<uint8_t, 9>& data)
{
  joyXMin = data[0] | (data[1] << 8);
  joyXMax = data[2] | (data[3] << 8);
  joyYMin = data[4] | (data[5] << 8);
  joyYMax = data[6] | (data[7] << 8);
}

void joystickStoreCalibration(std::array<uint8_t, 9>& data, bool enabled)
{
  data[0] = (uint8_t)(joyXMin & 0xff);
  data[1] = (uint8_t)((joyXMin >> 8) & 0xff);
  data[2] = (uint8_t)(joyXMax & 0xff);
  data[3] = (uint8_t)((joyXMax >> 8) & 0xff);
  data[4] = (uint8_t)(joyYMin & 0xff);
  data[5] = (uint8_t)((joyYMin >> 8) & 0xff);
  data[6] = (uint8_t)(joyYMax & 0xff);
  data[7] = (uint8_t)((joyYMax >> 8) & 0xff);
  data[8] = enabled ? 1 : 0;
}

void joystickSetCalibration(int xMin, int xMax, int yMin, int yMax)
{
  joyXMin = std::max(0, std::min(65535, xMin));
  joyXMax = std::max(0, std::min(65535, xMax));
  joyYMin = std::max(0, std::min(65535, yMin));
  joyYMax = std::max(0, std::min(65535, yMax));
  lastJoyX = lastJoyY = 0;
  lastJoyButton1 = lastJoyButton2 = 0;
}

void joystickGetCalibration(int& xMin, int& xMax, int& yMin, int& yMax)
{
  xMin = joyXMin;
  xMax = joyXMax;
  yMin = joyYMin;
  yMax = joyYMax;
}

void joystickGetPosition(int channel, int& x, int& y, int& b1, int& b2)
{
  (void)channel;
  x = 0;
  y = 0;
  b1 = 0;
  b2 = 0;
}

int joystickPollKey(bool enabled)
{
  (void)enabled;
  return 0;
}

void handleNativeEvent(void* event)
{
  handleKeyEvent(static_cast<NSEvent*>(event));
}

void requestQuit()
{
  if (quitFlag)
    *quitFlag = true;
}

} // namespace input
