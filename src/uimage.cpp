#include "uimage.h"
#include "render.h"
#include "globals.h"

void showMeccScreen(bool cgaLogo)
{
  if (render::headless)
    return;
  // Original startup decodes LOGO.256 through the PCX RLE decoder, which
  // writes the 320x200 image scanline-by-scanline to VGA memory at 0x182e0:
  // 0x0f96, then waits in the 0x10490:0x418c loop for 100 INT 1Ch ticks or a
  // key press.  Present that top-to-bottom scanline write progressively
  // instead of dropping the whole frame in at once.
  const int w = assets.logoWidth(), h = assets.logoHeight();
  const auto& logo = cgaLogo ? assets.logo004() : assets.logo();
  const bool valid = logo.size() == (size_t)w * h;
  if (cgaLogo)
    render::setPalette(&assets.cgaPalette());
  else
    render::setPalette(&assets.palette());
  render::clear(0);
  bool skipWait = false;
  uint32_t start = SDL_GetTicks();
  const uint32_t revealMs = 200;
  int shownRows = 0;
  while (!render::quit && shownRows < h)
  {
    uint32_t elapsed = SDL_GetTicks() - start;
    int rows = (int)((uint64_t)elapsed * (uint64_t)h / revealMs);
    if (rows > h)
      rows = h;
    if (rows > shownRows)
    {
      shownRows = rows;
      render::clear(0);
      if (valid)
        render::drawRawOpaque(logo, w, shownRows, 0, 0);
      render::present();
    }
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
      if (e.type == SDL_WINDOWEVENT)
      {
        render::handleWindowEvent(e);
        continue;
      }
      if (e.type == SDL_QUIT)
      {
        render::quit = true;
        return;
      }
      if (e.type == SDL_KEYDOWN)
        skipWait = true;
    }
    if (shownRows < h)
      SDL_Delay(4);
  }
  if (render::quit)
    return;
  render::clear(0);
  if (valid)
    render::drawRawOpaque(logo, w, h, 0, 0);
  render::present();
  if (skipWait)
  {
    if (cgaLogo)
      render::setPalette(&assets.palette());
    return;
  }
  start = SDL_GetTicks();
  const uint32_t durationMs = (uint32_t)(100.0 * 1000.0 / 18.2065);
  while (!render::quit)
  {
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
      if (e.type == SDL_WINDOWEVENT)
      {
        render::handleWindowEvent(e);
        continue;
      }
      if (e.type == SDL_QUIT)
      {
        render::quit = true;
        return;
      }
      if (e.type == SDL_KEYDOWN)
        return;
    }
    if (SDL_GetTicks() - start >= durationMs)
      break;
    SDL_Delay(10);
  }
  if (cgaLogo)
  {
    render::setPalette(&assets.palette());
    render::present();
  }
}
