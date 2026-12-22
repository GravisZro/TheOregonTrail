// Entry point for the self-contained Pascal-mirroring implementation.
// Initializes the local SDL/asset backend, then runs oregon::main().

#include <SDL.h>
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
  if (!render::init(&assets.palette(asset_file::Palette), &assets.font(asset_file::Font)))
  {
    std::fprintf(stderr, "SDL init failed: %s\n", SDL_GetError());
    return 1;
  }
  sound.init();
  sound.setEnabled(true);

  oregon::main();

  sound.shutdown();
  render::shutdown();
  return 0;
}
