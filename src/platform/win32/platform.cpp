#include "platform.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <thread>

namespace platform
{

namespace
{
std::atomic<bool> gTimerRunning{false};
std::atomic<int> gTimerInterval{0};
void (*gTimerCallback)() = nullptr;
std::thread gTimerThread;

void timerLoop()
{
  while (gTimerRunning.load())
  {
    Sleep((DWORD)gTimerInterval.load());
    if (!gTimerRunning.load())
      break;
    if (gTimerCallback)
      gTimerCallback();
  }
}
} // namespace

uint32_t ticks()
{
  // GetTickCount is available on Windows 2000; GetTickCount64 is Vista+.
  static DWORD start = GetTickCount();
  return (uint32_t)(GetTickCount() - start);
}

void delay(int ms)
{
  if (ms > 0)
    Sleep((DWORD)ms);
}

void startTextInput()
{
  // Windows character input is delivered through WM_CHAR continuously.
}

void stopTextInput()
{
  // Windows character input is delivered through WM_CHAR continuously.
}

bool startTimer(int intervalMs, void (*callback)())
{
  stopTimer();
  if (intervalMs <= 0 || !callback)
    return false;
  gTimerInterval.store(intervalMs);
  gTimerCallback = callback;
  gTimerRunning.store(true);
  gTimerThread = std::thread(timerLoop);
  return true;
}

void stopTimer()
{
  gTimerRunning.store(false);
  if (gTimerThread.joinable())
    gTimerThread.join();
  gTimerCallback = nullptr;
}

} // namespace platform
