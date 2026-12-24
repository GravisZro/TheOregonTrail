// Entry point for the native macOS Core Graphics backend.

#include <cstdio>

#include "ds.h"
#include "oregon.h"
#include "lib/asset_loader.h"
#include "lib/globals.h"
#include "lib/render.h"
#include "lib/sound.h"

int main(int argc, char** argv)
{
  (void)argc;
  (void)argv;

  pascal::ds::init();

  if (!assets.load())
  {
    std::fprintf(stderr, "Failed to load assets\n");
    return 1;
  }
  if (!render::init(&assets.palette(), &assets.font()))
  {
    std::fprintf(stderr, "Core Graphics init failed\n");
    return 1;
  }
  if (!sound.init())
    std::fprintf(stderr, "Audio init failed; continuing without sound.\n");
  sound.setEnabled(true);

  oregon::main();

  sound.shutdown();
  render::shutdown();
  return 0;
}
