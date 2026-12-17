#include "uimage.h"
#include "app.h"

    void showMeccScreen() {
        if (renderer::headless) return;
        // Original startup decodes/displays LOGO.256 via pcxLib (the decode
        // completes without an invented frame delay) and then waits in the
        // 0x10490:0x418c loop for 100 INT 1Ch ticks or a key press.
        const int w = assets.logoWidth(), h = assets.logoHeight();
        const auto& logo = assets.logo();
        renderer::clear(0);
        if (logo.size() == (size_t)w * h) renderer::drawRawOpaque(logo, w, h, 0, 0);
        renderer::present();
        uint32_t start = SDL_GetTicks();
        const uint32_t durationMs = (uint32_t)(100.0 * 1000.0 / 18.2065);
        while (!renderer::quit) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_WINDOWEVENT) { renderer::handleWindowEvent(e); continue; }
                if (e.type == SDL_QUIT) { renderer::quit = true; return; }
                if (e.type == SDL_KEYDOWN) return;
            }
            if (SDL_GetTicks() - start >= durationMs) break;
            SDL_Delay(10);
        }
    }

