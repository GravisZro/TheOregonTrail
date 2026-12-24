#include "input_backend.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <algorithm>
#include <deque>
#include <string>

#include "platform.h"

namespace input
{

namespace
{
Display* dpy = nullptr;
Window win = 0;
Atom wmDelete = 0;
bool* quitFlag = nullptr;
void (*presentCb)() = nullptr;

std::deque<int> keyQueue;
std::deque<char> textQueue;

int joyXMin = 6, joyXMax = 15, joyYMin = 6, joyYMax = 15;
int lastJoyX = 0, lastJoyY = 0;
int lastJoyButton1 = 0, lastJoyButton2 = 0;

int mapKey(KeySym key)
{
  switch (key)
  {
    case XK_Escape: return platform::KeyEscape;
    case XK_Return:
    case XK_KP_Enter: return platform::KeyReturn;
    case XK_space: return platform::KeySpace;
    case XK_BackSpace: return platform::KeyBackspace;
    case XK_Tab: return platform::KeyTab;
    case XK_Up: return platform::KeyUp;
    case XK_Down: return platform::KeyDown;
    case XK_Left: return platform::KeyLeft;
    case XK_Right: return platform::KeyRight;
    case XK_Home: return platform::KeyHome;
    case XK_End: return platform::KeyEnd;
    case XK_Page_Up: return platform::KeyPageUp;
    case XK_Page_Down: return platform::KeyPageDown;
    case XK_Insert: return platform::KeyInsert;
    case XK_Delete: return platform::KeyDelete;
    case XK_KP_0: return platform::KeyKp0;
    case XK_KP_1: return platform::KeyKp1;
    case XK_KP_2: return platform::KeyKp2;
    case XK_KP_3: return platform::KeyKp3;
    case XK_KP_4: return platform::KeyKp4;
    case XK_KP_5: return platform::KeyKp5;
    case XK_KP_6: return platform::KeyKp6;
    case XK_KP_7: return platform::KeyKp7;
    case XK_KP_8: return platform::KeyKp8;
    case XK_KP_9: return platform::KeyKp9;
    case XK_F12: return platform::KeyF12;
    default: return platform::KeyNone;
  }
}

void processEvent(XEvent& ev)
{
  switch (ev.type)
  {
    case KeyPress:
    {
      char buf[8];
      KeySym ks = NoSymbol;
      XComposeStatus compose{};
      int n = XLookupString(&ev.xkey, buf, (int)sizeof(buf), &ks, &compose);
      int mapped = mapKey(ks);
      if (mapped != platform::KeyNone)
        keyQueue.push_back(mapped);
      for (int i = 0; i < n; ++i)
      {
        unsigned char c = (unsigned char)buf[i];
        if (c >= 32 && c < 127)
          textQueue.push_back((char)c);
      }
      break;
    }
    case ClientMessage:
      if ((Atom)ev.xclient.data.l[0] == wmDelete)
      {
        if (quitFlag)
          *quitFlag = true;
      }
      break;
    case DestroyNotify:
      if (quitFlag)
        *quitFlag = true;
      break;
    case Expose:
      if (ev.xexpose.count == 0 && presentCb)
        presentCb();
      break;
    default:
      break;
  }
}

void drainEvents()
{
  if (!dpy)
    return;
  while (XPending(dpy))
  {
    XEvent ev;
    XNextEvent(dpy, &ev);
    processEvent(ev);
  }
}
} // namespace

bool init(const NativeContext& context)
{
  dpy = static_cast<Display*>(context.display);
  win = (Window)(uintptr_t)context.window;
  quitFlag = context.quit;
  presentCb = context.present;
  if (!dpy || !win)
    return false;
  wmDelete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
  XSelectInput(dpy, win, KeyPressMask | KeyReleaseMask | ExposureMask |
                           StructureNotifyMask);
  XFlush(dpy);
  return true;
}

void shutdown()
{
  dpy = nullptr;
  win = 0;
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
    if (!dpy || !win)
      return platform::KeyEscape;
    XEvent ev;
    XNextEvent(dpy, &ev);
    processEvent(ev);
  }
}

int pollKey()
{
  if (!dpy || !win)
    return 0;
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

void handleNativeEvent(void*)
{
}

void requestQuit()
{
  if (quitFlag)
    *quitFlag = true;
}

} // namespace input
