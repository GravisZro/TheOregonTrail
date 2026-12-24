#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace input
{

// Native window/display handles.  Each backend interprets the fields it
// needs; the others are ignored.
struct NativeContext
{
  void* display = nullptr; // X11 Display*
  void* window = nullptr;  // GLFWwindow*, SDL_Window*, X11 Window, NSWindow*
  void* view = nullptr;    // NSView*
  bool* quit = nullptr;    // render::quit
  void (*present)() = nullptr;
};

bool init(const NativeContext& context);
void shutdown();

void flushEvents();
int waitKey(bool* gotText = nullptr, std::string* textOut = nullptr);
int pollKey();

bool joystickPresent();
void joystickLoadCalibration(const std::array<uint8_t, 9>& data);
void joystickStoreCalibration(std::array<uint8_t, 9>& data, bool enabled);
void joystickSetCalibration(int xMin, int xMax, int yMin, int yMax);
void joystickGetCalibration(int& xMin, int& xMax, int& yMin, int& yMax);
void joystickGetPosition(int channel, int& x, int& y, int& b1, int& b2);
int joystickPollKey(bool enabled);

// AppKit delivers key events through the NSView class, which lives in the
// renderer.  The renderer forwards those events here.
void handleNativeEvent(void* event);
void requestQuit();

} // namespace input
