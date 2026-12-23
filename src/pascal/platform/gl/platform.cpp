#include "platform.h"

#include <atomic>
#include <chrono>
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
    std::this_thread::sleep_for(std::chrono::milliseconds(gTimerInterval.load()));
    if (!gTimerRunning.load())
      break;
    if (gTimerCallback)
      gTimerCallback();
  }
}
} // namespace

uint32_t ticks()
{
  using namespace std::chrono;
  static const steady_clock::time_point start = steady_clock::now();
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now() - start).count();
}

void delay(int ms)
{
  if (ms > 0)
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void startTextInput()
{
  // GLFW delivers character callbacks continuously; nothing to enable.
}

void stopTextInput()
{
  // GLFW delivers character callbacks continuously; nothing to disable.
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
