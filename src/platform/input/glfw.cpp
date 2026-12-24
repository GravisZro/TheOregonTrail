#include "input_backend.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <deque>
#include <string>

#include "platform.h"

namespace input
{

namespace
{
GLFWwindow* window = nullptr;
bool* quitFlag = nullptr;
std::deque<int> keyQueue;
std::deque<char> textQueue;

bool joystickDetected = false;
int joyXMin = 6, joyXMax = 15, joyYMin = 6, joyYMax = 15;
int lastJoyX = 0, lastJoyY = 0;
int lastJoyButton1 = 0, lastJoyButton2 = 0;

int mapKey(int key)
{
  switch (key)
  {
    case GLFW_KEY_ESCAPE: return platform::KeyEscape;
    case GLFW_KEY_ENTER:
    case GLFW_KEY_KP_ENTER: return platform::KeyReturn;
    case GLFW_KEY_SPACE: return platform::KeySpace;
    case GLFW_KEY_BACKSPACE: return platform::KeyBackspace;
    case GLFW_KEY_TAB: return platform::KeyTab;
    case GLFW_KEY_UP: return platform::KeyUp;
    case GLFW_KEY_DOWN: return platform::KeyDown;
    case GLFW_KEY_LEFT: return platform::KeyLeft;
    case GLFW_KEY_RIGHT: return platform::KeyRight;
    case GLFW_KEY_HOME: return platform::KeyHome;
    case GLFW_KEY_END: return platform::KeyEnd;
    case GLFW_KEY_PAGE_UP: return platform::KeyPageUp;
    case GLFW_KEY_PAGE_DOWN: return platform::KeyPageDown;
    case GLFW_KEY_INSERT: return platform::KeyInsert;
    case GLFW_KEY_DELETE: return platform::KeyDelete;
    case GLFW_KEY_KP_0: return platform::KeyKp0;
    case GLFW_KEY_KP_1: return platform::KeyKp1;
    case GLFW_KEY_KP_2: return platform::KeyKp2;
    case GLFW_KEY_KP_3: return platform::KeyKp3;
    case GLFW_KEY_KP_4: return platform::KeyKp4;
    case GLFW_KEY_KP_5: return platform::KeyKp5;
    case GLFW_KEY_KP_6: return platform::KeyKp6;
    case GLFW_KEY_KP_7: return platform::KeyKp7;
    case GLFW_KEY_KP_8: return platform::KeyKp8;
    case GLFW_KEY_KP_9: return platform::KeyKp9;
    case GLFW_KEY_F12: return platform::KeyF12;
    default: return platform::KeyNone;
  }
}

void keyCallback(GLFWwindow*, int key, int, int action, int)
{
  if (action != GLFW_PRESS && action != GLFW_REPEAT)
    return;
  int mapped = mapKey(key);
  if (mapped != platform::KeyNone)
    keyQueue.push_back(mapped);
}

void charCallback(GLFWwindow*, unsigned int codepoint)
{
  if (codepoint >= 32 && codepoint < 127)
    textQueue.push_back((char)codepoint);
}
} // namespace

bool init(const NativeContext& context)
{
  window = static_cast<GLFWwindow*>(context.window);
  quitFlag = context.quit;
  if (!window)
    return false;
  glfwSetKeyCallback(window, keyCallback);
  glfwSetCharCallback(window, charCallback);
  joystickDetected = glfwJoystickPresent(GLFW_JOYSTICK_1);
  return true;
}

void shutdown()
{
  if (window)
  {
    glfwSetKeyCallback(window, nullptr);
    glfwSetCharCallback(window, nullptr);
  }
  window = nullptr;
  quitFlag = nullptr;
  keyQueue.clear();
  textQueue.clear();
}

void flushEvents()
{
  keyQueue.clear();
  textQueue.clear();
  if (window)
    glfwPollEvents();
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
    if (!window)
      return platform::KeyEscape;
    glfwWaitEvents();
  }
}

int pollKey()
{
  if (!window)
    return 0;
  glfwPollEvents();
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
  return joystickDetected && glfwJoystickPresent(GLFW_JOYSTICK_1);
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
  if (channel != 1 || !joystickPresent())
    return;
  int count = 0;
  const float* axes = glfwGetJoystickAxes(GLFW_JOYSTICK_1, &count);
  if (axes && count >= 2)
  {
    x = (int)((axes[0] + 1.0f) * 100.0f);
    y = (int)((axes[1] + 1.0f) * 100.0f);
  }
  const unsigned char* buttons = glfwGetJoystickButtons(GLFW_JOYSTICK_1, &count);
  if (buttons && count >= 2)
  {
    b1 = buttons[0] != 0 ? 1 : 0;
    b2 = buttons[1] != 0 ? 1 : 0;
  }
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
