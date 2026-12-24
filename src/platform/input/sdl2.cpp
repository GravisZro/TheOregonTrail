#include "input_backend.h"

#include <SDL.h>

#include <algorithm>
#include <deque>
#include <string>

#include "platform.h"

namespace input
{

namespace
{
SDL_Window* window = nullptr;
bool* quitFlag = nullptr;
void (*presentCb)() = nullptr;
SDL_Joystick* joystick = nullptr;
bool joystickDetected = false;

int joyXMin = 6, joyXMax = 15, joyYMin = 6, joyYMax = 15;
int lastJoyX = 0, lastJoyY = 0;
int lastJoyButton1 = 0, lastJoyButton2 = 0;

int mapKeyCode(SDL_Keycode k)
{
  switch (k)
  {
    case SDLK_ESCAPE: return platform::KeyEscape;
    case SDLK_RETURN:
    case SDLK_KP_ENTER: return platform::KeyReturn;
    case SDLK_SPACE: return platform::KeySpace;
    case SDLK_BACKSPACE: return platform::KeyBackspace;
    case SDLK_TAB: return platform::KeyTab;
    case SDLK_UP: return platform::KeyUp;
    case SDLK_DOWN: return platform::KeyDown;
    case SDLK_LEFT: return platform::KeyLeft;
    case SDLK_RIGHT: return platform::KeyRight;
    case SDLK_HOME: return platform::KeyHome;
    case SDLK_END: return platform::KeyEnd;
    case SDLK_PAGEUP: return platform::KeyPageUp;
    case SDLK_PAGEDOWN: return platform::KeyPageDown;
    case SDLK_INSERT: return platform::KeyInsert;
    case SDLK_DELETE: return platform::KeyDelete;
    case SDLK_KP_0: return platform::KeyKp0;
    case SDLK_KP_1: return platform::KeyKp1;
    case SDLK_KP_2: return platform::KeyKp2;
    case SDLK_KP_3: return platform::KeyKp3;
    case SDLK_KP_4: return platform::KeyKp4;
    case SDLK_KP_5: return platform::KeyKp5;
    case SDLK_KP_6: return platform::KeyKp6;
    case SDLK_KP_7: return platform::KeyKp7;
    case SDLK_KP_8: return platform::KeyKp8;
    case SDLK_KP_9: return platform::KeyKp9;
    case SDLK_F12: return platform::KeyF12;
    default:
      if (k >= 32 && k < 127)
        return (int)k;
      return platform::KeyNone;
  }
}

bool isEnterKey(SDL_Keycode k)
{
  return k == SDLK_RETURN || k == SDLK_KP_ENTER;
}

void handleWindowEvent(const SDL_Event& e)
{
  if (e.type != SDL_WINDOWEVENT)
    return;
  if (e.window.event == SDL_WINDOWEVENT_CLOSE)
  {
    if (quitFlag)
      *quitFlag = true;
    return;
  }
  if (e.window.event == SDL_WINDOWEVENT_EXPOSED ||
      e.window.event == SDL_WINDOWEVENT_SHOWN ||
      e.window.event == SDL_WINDOWEVENT_RESTORED ||
      e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
  {
    if (presentCb)
      presentCb();
  }
}
} // namespace

bool init(const NativeContext& context)
{
  window = static_cast<SDL_Window*>(context.window);
  quitFlag = context.quit;
  presentCb = context.present;

  if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0 && SDL_NumJoysticks() > 0)
  {
    joystick = SDL_JoystickOpen(0);
    joystickDetected = joystick != nullptr;
    if (joystickDetected)
      SDL_JoystickEventState(SDL_ENABLE);
  }
  SDL_StartTextInput();
  return window != nullptr;
}

void shutdown()
{
  SDL_StopTextInput();
  if (joystick)
  {
    SDL_JoystickClose(joystick);
    joystick = nullptr;
    joystickDetected = false;
  }
  window = nullptr;
  quitFlag = nullptr;
  presentCb = nullptr;
}

void flushEvents()
{
  SDL_PumpEvents();
  SDL_FlushEvent(SDL_TEXTINPUT);
  SDL_FlushEvent(SDL_KEYDOWN);
  SDL_FlushEvent(SDL_KEYUP);
  SDL_PumpEvents();
  SDL_FlushEvent(SDL_TEXTINPUT);
}

int waitKey(bool* gotText, std::string* textOut)
{
  const bool textMode = gotText && textOut;
  SDL_Event e;
  while (true)
  {
    if (quitFlag && *quitFlag)
      return platform::KeyEscape;

    if (textMode)
    {
      if (!SDL_WaitEvent(&e))
        continue;
      if (e.type == SDL_WINDOWEVENT)
      {
        handleWindowEvent(e);
        continue;
      }
      if (e.type == SDL_QUIT)
      {
        if (quitFlag)
          *quitFlag = true;
        return platform::KeyEscape;
      }
      if (e.type == SDL_TEXTINPUT)
      {
        std::string t = e.text.text;
        bool newline = (t.find('\r') != std::string::npos ||
                        t.find('\n') != std::string::npos);
        if (newline)
        {
          t.erase(std::remove_if(t.begin(), t.end(),
                                 [](unsigned char c)
                                 { return c == '\r' || c == '\n'; }),
                  t.end());
          if (!t.empty())
            *textOut += t;
          *gotText = false;
          return platform::KeyReturn;
        }
        if (!t.empty())
        {
          *textOut += t;
          *gotText = true;
          return 0;
        }
        continue;
      }
      if (e.type == SDL_KEYDOWN)
      {
        SDL_Keycode k = e.key.keysym.sym;
        if (k == SDLK_F12)
        {
          if (quitFlag)
            *quitFlag = true;
          return platform::KeyEscape;
        }
        if (k == SDLK_BACKSPACE)
        {
          *gotText = false;
          return platform::KeyBackspace;
        }
        if (isEnterKey(k))
        {
          *gotText = false;
          return platform::KeyReturn;
        }
        if (k == SDLK_ESCAPE)
        {
          *gotText = false;
          return platform::KeyEscape;
        }
        int digit = -1;
        if (k == SDLK_KP_0)
          digit = 0;
        else if (k >= SDLK_KP_1 && k <= SDLK_KP_9)
          digit = 1 + static_cast<int>(k - SDLK_KP_1);
        if (digit >= 0)
        {
          if (e.key.keysym.mod & KMOD_NUM)
            continue;
          *gotText = true;
          *textOut = std::string(1, static_cast<char>('0' + digit));
          return 0;
        }
      }
    }
    else
    {
      if (!SDL_WaitEvent(&e))
        continue;
      if (e.type == SDL_WINDOWEVENT)
      {
        handleWindowEvent(e);
        continue;
      }
      if (e.type == SDL_QUIT)
      {
        if (quitFlag)
          *quitFlag = true;
        return platform::KeyEscape;
      }
      if (e.type == SDL_KEYDOWN)
      {
        SDL_Keycode k = e.key.keysym.sym;
        if (k == SDLK_F12)
        {
          if (quitFlag)
            *quitFlag = true;
          return platform::KeyEscape;
        }
        if (isEnterKey(k))
          return platform::KeyReturn;
        return mapKeyCode(k);
      }
    }
  }
}

int pollKey()
{
  SDL_Event e;
  while (SDL_PollEvent(&e))
  {
    if (e.type == SDL_QUIT)
    {
      if (quitFlag)
        *quitFlag = true;
      return platform::KeyEscape;
    }
    if (e.type == SDL_WINDOWEVENT)
    {
      handleWindowEvent(e);
      continue;
    }
    if (e.type == SDL_KEYDOWN)
      return mapKeyCode(e.key.keysym.sym);
  }
  return 0;
}

bool joystickPresent()
{
  return joystickDetected && joystick != nullptr;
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
  x = 0;
  y = 0;
  b1 = 0;
  b2 = 0;
  if (channel != 1 || !joystick)
    return;
  SDL_JoystickUpdate();
  int ax = SDL_JoystickGetAxis(joystick, 0);
  int ay = SDL_JoystickGetAxis(joystick, 1);
  x = (int)(((int64_t)ax + 32768) * 200 / 65535);
  y = (int)(((int64_t)ay + 32768) * 200 / 65535);
  b1 = SDL_JoystickGetButton(joystick, 0) ? 1 : 0;
  b2 = SDL_JoystickGetButton(joystick, 1) ? 1 : 0;
}

int joystickPollKey(bool enabled)
{
  if (!enabled || !joystickPresent())
    return 0;
  int x = 0, y = 0, b1 = 0, b2 = 0;
  joystickGetPosition(1, x, y, b1, b2);
  int nx, ny;
  if (joyXMin <= joyXMax)
    nx = (x <= joyXMin) ? 0 : (x < joyXMax ? 1 : 2);
  else
    nx = (x >= joyXMin) ? 0 : (x > joyXMax ? 1 : 2);
  if (joyYMin <= joyYMax)
    ny = (y <= joyYMin) ? 0 : (y < joyYMax ? 1 : 2);
  else
    ny = (y >= joyYMin) ? 0 : (y > joyYMax ? 1 : 2);
  int key = 0;
  if (nx < 200 && ny < 200)
  {
    if (nx != lastJoyX || ny != lastJoyY)
      key = 0x37 - ny * 3 + nx;
    lastJoyX = nx;
    lastJoyY = ny;
    if (b2 != 0 && lastJoyButton2 == 0)
      key = 0x0d;
    lastJoyButton2 = b2;
    if (b1 != 0 && lastJoyButton1 == 0)
      key = 0x20;
    lastJoyButton1 = b1;
  }
  return key;
}

void handleNativeEvent(void*)
{
}

void requestQuit()
{
  if (quitFlag)
    *quitFlag = true;
}

} // namespace input
