#include "platform.h"

#include <SDL.h>

namespace platform
{

namespace
{
SDL_TimerID gTimer = 0;
void (*gTimerCallback)() = nullptr;
Uint32 gTimerInterval = 0;

Uint32 timerProc(Uint32, void*)
{
  if (gTimerCallback)
    gTimerCallback();
  return gTimerInterval;
}
} // namespace

uint32_t ticks()
{
  return SDL_GetTicks();
}

void delay(int ms)
{
  if (ms > 0)
    SDL_Delay((Uint32)ms);
}

void startTextInput()
{
  SDL_StartTextInput();
}

void stopTextInput()
{
  SDL_StopTextInput();
}

bool startTimer(int intervalMs, void (*callback)())
{
  stopTimer();
  gTimerInterval = (Uint32)intervalMs;
  gTimerCallback = callback;
  gTimer = SDL_AddTimer(gTimerInterval, timerProc, nullptr);
  return gTimer != 0;
}

void stopTimer()
{
  if (gTimer)
  {
    SDL_RemoveTimer(gTimer);
    gTimer = 0;
  }
  gTimerCallback = nullptr;
}

} // namespace platform
