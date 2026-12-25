// Native Windows entry point: GDI presentation, WinMM audio, user32 input.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef pascal

#include "ds.h"
#include "oregon.h"
#include "lib/asset_loader.h"
#include "lib/globals.h"
#include "lib/render.h"
#include "lib/sound.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
  pascal::ds::init();

  if (!assets.load())
  {
    MessageBoxA(nullptr, "Failed to load assets.", "The Oregon Trail", MB_ICONERROR | MB_OK);
    return 1;
  }
  if (!render::init(&assets.palette(), &assets.font()))
  {
    MessageBoxA(nullptr, "Failed to create the GDI window.", "The Oregon Trail", MB_ICONERROR | MB_OK);
    return 1;
  }
  sound.init();
  sound.setEnabled(true);

  oregon::main();

  sound.shutdown();
  render::shutdown();
  return 0;
}
