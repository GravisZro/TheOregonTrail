#pragma once
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <unistd.h>
#include "asset_loader.h"
#include "game.h"
#include "game_data.h"
#include "sound.h"
#include "text_layout.h"
#include "uhunt.h"
#include "uarrival.h"
#include "uarrival.h"
#include "save_format.h"
#include "assets_data.h"
#include "app_runner.h"

static constexpr int SCR_W = 320;
static constexpr int SCR_H = 200;

struct Renderer {
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    SDL_Texture* tex = nullptr;
    uint8_t fb[SCR_W * SCR_H]{};
    uint32_t rgba[SCR_W * SCR_H]{};
    const Palette* pal = nullptr;
    const BitmapFont* font = nullptr;
    bool quit = false;
    bool headless = false;
    std::deque<int> replayKeys;
    std::vector<std::vector<uint8_t>> replayFrames;
    std::vector<std::vector<uint8_t>> replayPresentedCga;
    std::vector<int> trailDelayTrace;
    bool replayExhausted = false;
    bool replayRaft = false;
    bool replayRaftStopAtEnd = false;
    std::map<int, int> replayRaftKeys;
    std::set<int> replayRaftCaptures;
    int clipX1 = 0, clipY1 = 0, clipX2 = SCR_W - 1, clipY2 = SCR_H - 1;
    // Original map screen uses BGI CGAHI 640x200 2-color mode.  cgaFb holds
    // one byte (0/1) per pixel for that mode; normal screens use fb.
    bool cgaMode = false;
    std::vector<uint8_t> cgaFb = std::vector<uint8_t>(640 * 200, 0);
    SDL_Texture* cgaTex = nullptr;
    std::vector<uint32_t> cgaRgba = std::vector<uint32_t>(640 * 200, 0);

    bool init(const Palette* p, const BitmapFont* f) {
        pal = p;
        font = f;
        if (headless) return true;
        // Use the default OS SIGINT/SIGTERM behavior so Ctrl+C at the
        // command line always terminates immediately.
        SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) return false;
        if (SDL_CreateWindowAndRenderer(SCR_W * 3, SCR_H * 3, SDL_WINDOW_SHOWN, &win, &ren) != 0) return false;
        SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_W, SCR_H);
        cgaTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_W * 3, SCR_H * 3);
        return tex != nullptr && cgaTex != nullptr;
    }
    void shutdown() {
        if (headless) return;
        if (cgaTex) SDL_DestroyTexture(cgaTex);
        if (tex) SDL_DestroyTexture(tex);
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
    }
    std::vector<uint8_t> popupSaved;
    int popupX1 = 0, popupY1 = 0, popupX2 = -1, popupY2 = -1;
    bool popupOpenState = false; // original DS:0x1578 popup-open flag
    // 0x10490:0x1e64 popup window: save region, clear it, draw border.
    void popupOpen(int x1, int y1, int x2, int y2, int borderColor = 3) {
        popupOpenState = true;
        popupX1 = std::max(0, x1); popupY1 = std::max(0, y1);
        popupX2 = std::min(SCR_W - 1, x2); popupY2 = std::min(SCR_H - 1, y2);
        int w = popupX2 - popupX1 + 1, h = popupY2 - popupY1 + 1;
        popupSaved.resize((size_t)w * h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                popupSaved[(size_t)y * w + x] = fb[(popupY1 + y) * SCR_W + (popupX1 + x)];
        resetClip();
        fillRect(popupX1, popupY1, w, h, 0);
        // Exact 0x10490:0x1c5f three-pass beveled border inside the rect:
        // stepped horizontal corners plus 3-px angled sides and two inner
        // vertical edge bars at x1+4 / x2-4.
        int A = popupX1, B = popupY1, C = popupX2, D = popupY2;
        for (int i = 0; i < 3; ++i) {
            int xl = A + 3 - i, xr = C - 3 + i;
            int yt = B + 1 + i, yb = D - 1 - i;
            fillRect(xl, yt, xr - xl + 1, 1, borderColor);
            fillRect(xl, yb, xr - xl + 1, 1, borderColor);
            fillRect(A + 3 - i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
            fillRect(C - 3 + i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
        }
        fillRect(A + 4, B + 1, 1, D - B - 1, borderColor);
        fillRect(C - 4, B + 1, 1, D - B - 1, borderColor);
    }
    void rRect(int x, int y, int w, int h, int c) {
        fillRect(x, y, w, 1, c); fillRect(x, y + h - 1, w, 1, c);
        fillRect(x, y, 1, h, c); fillRect(x + w - 1, y, 1, h, c);
    }
    void popupClose() {
        popupOpenState = false;
        if (popupSaved.empty() || popupX2 < popupX1) return;
        resetClip();
        int w = popupX2 - popupX1 + 1, h = popupY2 - popupY1 + 1;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                fb[(popupY1 + y) * SCR_W + (popupX1 + x)] = popupSaved[(size_t)y * w + x];
        popupSaved.clear();
    }
    void clear(int idx = 0) { std::memset(fb, idx, sizeof(fb)); }
    void setClip(int x1, int y1, int x2, int y2) {
        clipX1 = std::max(0, std::min(SCR_W - 1, x1));
        clipY1 = std::max(0, std::min(SCR_H - 1, y1));
        clipX2 = std::max(clipX1, std::min(SCR_W - 1, x2));
        clipY2 = std::max(clipY1, std::min(SCR_H - 1, y2));
    }
    void resetClip() { clipX1 = 0; clipY1 = 0; clipX2 = SCR_W - 1; clipY2 = SCR_H - 1; }
    void pixel(int x, int y, int c) {
        if (x >= clipX1 && x <= clipX2 && y >= clipY1 && y <= clipY2)
            fb[y * SCR_W + x] = (uint8_t)c;
    }
    void fillRect(int x, int y, int w, int h, int c) {
        int x0 = std::max({0, clipX1, x}), y0 = std::max({0, clipY1, y});
        int x1 = std::min({SCR_W, clipX2 + 1, x + w}), y1 = std::min({SCR_H, clipY2 + 1, y + h});
        for (int yy = y0; yy < y1; ++yy)
            for (int xx = x0; xx < x1; ++xx)
                fb[yy * SCR_W + xx] = (uint8_t)c;
    }
    void line(int x1, int y1, int x2, int y2, int c) {
        int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
        int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
        int err = dx + dy;
        while (true) {
            pixel(x1, y1, c);
            if (x1 == x2 && y1 == y2) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x1 += sx; }
            if (e2 <= dx) { err += dx; y1 += sy; }
        }
    }
    void rect(int x, int y, int w, int h, int c) {
        fillRect(x, y, w, 1, c); fillRect(x, y + h - 1, w, 1, c);
        fillRect(x, y, 1, h, c); fillRect(x + w - 1, y, 1, h, c);
    }
    void panel(int x, int y, int w, int h, int bg = 0, int border = 15) {
        fillRect(x, y, w, h, bg);
        rect(x, y, w, h, border);
    }
    void drawImageRect(const IndexedImage* img, int dx, int dy, int clipX, int clipY, int clipW, int clipH) {
        if (!img) return;
        for (int y = 0; y < img->height; ++y) {
            int sy = dy + y;
            if (sy < clipY || sy >= clipY + clipH || sy < 0 || sy >= SCR_H) continue;
            for (int x = 0; x < img->width; ++x) {
                int sx = dx + x;
                if (sx < clipX || sx >= clipX + clipW || sx < clipX1 || sx > clipX2) continue;
                if (sy < clipY1 || sy > clipY2) continue;
                uint8_t c = img->pixels[(size_t)y * img->width + x];
                if (c != 0) fb[sy * SCR_W + sx] = c;
            }
        }
    }
    void drawImage(const IndexedImage* img, int dx, int dy) {
        drawImageRect(img, dx, dy, 0, 0, SCR_W, SCR_H);
    }
    void drawRaw(const std::vector<uint8_t>& px, int w, int h, int dx, int dy, int clipY, int clipH) {
        for (int y = 0; y < h; ++y) {
            int sy = dy + y;
            if (sy < clipY || sy >= clipY + clipH || sy < 0 || sy >= SCR_H) continue;
            for (int x = 0; x < w; ++x) {
                int sx = dx + x;
                if (sx < 0 || sx >= SCR_W) continue;
                uint8_t c = px[(size_t)y * w + x];
                if (c != 0) fb[sy * SCR_W + sx] = c;
            }
        }
    }
    void drawImageOpaque(const IndexedImage* img, int dx, int dy) {
        if (!img) return;
        for (int y = 0; y < img->height; ++y) {
            int sy = dy + y;
            if (sy < clipY1 || sy > clipY2) continue;
            for (int x = 0; x < img->width; ++x) {
                int sx = dx + x;
                if (sx < clipX1 || sx > clipX2) continue;
                fb[sy * SCR_W + sx] = img->pixels[(size_t)y * img->width + x];
            }
        }
    }
    void drawSprite(const IndexedImage* img, int sx0, int sy0, int sw, int sh,
                    int dx, int dy, bool transparent = true) {
        drawSpriteKey(img, sx0, sy0, sw, sh, dx, dy, transparent ? 0 : -1);
    }
    void drawSpriteKey(const IndexedImage* img, int sx0, int sy0, int sw, int sh,
                       int dx, int dy, int keyColor) {
        if (!img) return;
        for (int y = 0; y < sh; ++y) {
            int sy = sy0 + y, ty = dy + y;
            if (sy < 0 || sy >= img->height || ty < clipY1 || ty > clipY2) continue;
            for (int x = 0; x < sw; ++x) {
                int sx = sx0 + x, tx = dx + x;
                if (sx < 0 || sx >= img->width || tx < clipX1 || tx > clipX2) continue;
                uint8_t c = img->pixels[(size_t)sy * img->width + sx];
                if (keyColor >= 0 && c == keyColor) continue;
                fb[ty * SCR_W + tx] = c;
            }
        }
    }

    void drawRawOpaque(const std::vector<uint8_t>& px, int w, int h, int dx, int dy) {
        for (int y = 0; y < h; ++y) {
            int sy = dy + y;
            if (sy < clipY1 || sy > clipY2) continue;
            for (int x = 0; x < w; ++x) {
                int sx = dx + x;
                if (sx < clipX1 || sx > clipX2) continue;
                fb[sy * SCR_W + sx] = px[(size_t)y * w + x];
            }
        }
    }

    void glyph(int x, int y, unsigned char ch, int color, int bg = -1) {
        if (!font || !font->valid) return;
        int gw = std::max(1, std::min(8, (int)font->charWidth(ch)));
        for (int row = 0; row < font->height && row < 8; ++row) {
            uint8_t g = font->glyphRow(ch, row);
            for (int col = 0; col < 8; ++col) {
                if (g & (1 << (7 - col))) pixel(x + col, y + row, color);
                else if (bg >= 0 && col < gw) pixel(x + col, y + row, bg);
            }
        }
    }
    // Original font provider draws opaque glyph cells using the current
    // foreground/background colour attributes (e9b(3,0)/(0,3)); bg=-1 keeps
    // the transparent behaviour only where explicitly requested.
    void text(int x, int y, const std::string& s, int color = 15, int bg = 0) {
        int cx = x;
        for (char ch : s) {
            if (ch == '\n') { cx = x; y += 8; continue; }
            glyph(cx, y, (unsigned char)ch, color, bg);
            cx += 8;
        }
    }
    // Exact port of 0x10490:0x1855: Pascal string printer splitting on '\\'
    // line breaks with 9 px line pitch and DS:0x157a/0x157c cursor tracking.
    // The character glyph itself is drawn at the exact (x, y) top-left (the
    // original's +6 is cancelled by the BIT8X8 renderer's baseline offset).
    int pascalTextEx(int x, int y, const std::string& s, int color,
                     int* endX, int* endY, int bg = 0) {
        int finalY = y, ex = x, ey = y;
        auto lines = otPascalLines(s, x, y, &finalY, &ex, &ey);
        for (auto& ln : lines) text(ln.x, ln.y, ln.text, color, bg);
        if (endX) *endX = ex;
        if (endY) *endY = ey;
        return finalY;
    }
    int pascalText(int x, int y, const std::string& s, int color = 15, int bg = 0) {
        return pascalTextEx(x, y, s, color, nullptr, nullptr, bg);
    }
    std::vector<std::string> wrap(const std::string& text, int maxChars) {
        return wrapDisplayLines(text, maxChars);
    }
    int textWrapped(int x, int y, const std::string& s, int color, int maxChars, int lineHeight = 9) {
        auto lines = wrap(s, maxChars);
        for (auto& ln : lines) { text(x, y, ln, color); y += lineHeight; }
        return y;
    }
    std::vector<uint8_t> composeCgaDisplay() const {
        // The original CGAHI map mode is 640x200, which fills the same 4:3
        // display area as the 320x200 MCGA screens (non-square pixels).  In
        // the SDL window (960x600) it must therefore be stretched to the full
        // window rather than letterboxed at 960x300.  Use deterministic
        // nearest-neighbor sampling into 960x600.
        const int OW = SCR_W * 3, OH = SCR_H * 3;
        std::vector<uint8_t> out((size_t)OW * OH, 0);
        for (int y = 0; y < OH; ++y) {
            int sy = y * 200 / OH;
            for (int x = 0; x < OW; ++x) {
                int sx = x * 640 / OW;
                out[(size_t)y * OW + x] = cgaFb[(size_t)sy * 640 + sx] ? 15 : 0;
            }
        }
        return out;
    }
    void trailDelay(int ms) {
        if (ms <= 0) return;
        if (headless) {
            trailDelayTrace.push_back(ms);
            return;
        }
        SDL_Delay((Uint32)ms);
    }
    void present() {
        if (cgaMode) {
            const int OW = SCR_W * 3, OH = SCR_H * 3;
            std::vector<uint8_t> disp = composeCgaDisplay();
            if (headless) return;
            if ((int)cgaRgba.size() < OW * OH) cgaRgba.resize((size_t)OW * OH);
            for (int i = 0; i < OW * OH; ++i) {
                uint32_t rgb = disp[i] ? 0x00fcfcfcu : 0x00000000u;
                cgaRgba[i] = 0xff000000u | rgb;
            }
            SDL_RenderSetLogicalSize(ren, 0, 0);
            SDL_UpdateTexture(cgaTex, nullptr, cgaRgba.data(), OW * 4);
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, cgaTex, nullptr, nullptr);
            SDL_RenderPresent(ren);
            return;
        }
        if (headless) return;
        SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
        for (int i = 0; i < SCR_W * SCR_H; ++i) {
            uint8_t c = fb[i];
            rgba[i] = 0xff000000u | ((uint32_t)pal->rgb[c][0] << 16) |
                      ((uint32_t)pal->rgb[c][1] << 8) | pal->rgb[c][2];
        }
        SDL_UpdateTexture(tex, nullptr, rgba, SCR_W * 4);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, nullptr, nullptr);
        SDL_RenderPresent(ren);
    }
    void cgaSet(int x, int y, int on) {
        if (x >= 0 && x < 640 && y >= 0 && y < 200)
            cgaFb[(size_t)y * 640 + x] = on ? 1 : 0;
    }
    void cgaClear(int on = 0) { std::fill(cgaFb.begin(), cgaFb.end(), (uint8_t)(on ? 1 : 0)); }
    void cgaText(int x, int y, const std::string& s, int color = 15) {
        if (!font || !font->valid) return;
        int cx = x;
        for (char ch : s) {
            if (ch == '\n') { cx = x; y += 8; continue; }
            for (int row = 0; row < font->height && row < 8; ++row) {
                uint8_t g = font->glyphRow((unsigned char)ch, row);
                for (int col = 0; col < 8; ++col)
                    if (g & (1 << (7 - col))) cgaSet(cx + col, y + row, color != 0);
            }
            cx += 8;
        }
    }
    static bool isEnterKey(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER; }

    // Repaint the current framebuffer when the window is restored/exposed.
    void handleWindowEvent(const SDL_Event& e) {
        if (headless) return;
        if (e.type == SDL_WINDOWEVENT) {
            if (e.window.event == SDL_WINDOWEVENT_EXPOSED ||
                e.window.event == SDL_WINDOWEVENT_SHOWN ||
                e.window.event == SDL_WINDOWEVENT_RESTORED ||
                e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                present();
            }
        }
    }

    // Discard stale keyboard/text events (especially the Enter that accepted
    // the previous input) before starting a fresh text-entry screen.
    void flushInputEvents() {
        if (headless) return;
        SDL_PumpEvents();
        SDL_FlushEvent(SDL_TEXTINPUT);
        SDL_FlushEvent(SDL_KEYDOWN);
        SDL_FlushEvent(SDL_KEYUP);
        SDL_PumpEvents();
        SDL_FlushEvent(SDL_TEXTINPUT);
    }

    int waitKey(bool* gotText = nullptr, std::string* textOut = nullptr) {
        const bool textMode = gotText && textOut;
        if (headless) {
            if (cgaMode) {
                std::vector<uint8_t> frame(640 * 200);
                for (size_t i = 0; i < frame.size(); ++i) frame[i] = cgaFb[i] ? 15 : 0;
                replayFrames.push_back(std::move(frame));
                replayPresentedCga.push_back(composeCgaDisplay());
            } else {
                replayFrames.emplace_back(fb, fb + SCR_W * SCR_H);
                replayPresentedCga.emplace_back();
            }
            if (replayKeys.empty()) {
                replayExhausted = true;
                quit = true;
                if (textMode) *gotText = false;
                return SDLK_ESCAPE;
            }
            int k = replayKeys.front();
            replayKeys.pop_front();
            if (textMode) {
                if (k >= 32 && k < 127) {
                    *gotText = true;
                    *textOut = std::string(1, (char)k);
                    return 0;
                }
                *gotText = false;
                return k;
            }
            return k;
        }
        SDL_Event e;
        while (true) {
            if (quit) return SDLK_ESCAPE;
            if (textMode) {
                // Text input mode: let SDL generate SDL_TEXTINPUT for printable
                // characters and only act on editing/control keys here.
                if (!SDL_WaitEvent(&e)) continue;
                if (e.type == SDL_WINDOWEVENT) { handleWindowEvent(e); continue; }
                if (e.type == SDL_QUIT) { quit = true; return SDLK_ESCAPE; }
                if (e.type == SDL_TEXTINPUT) {
                    std::string t = e.text.text;
                    bool newline = (t.find('\r') != std::string::npos || t.find('\n') != std::string::npos);
                    if (newline) {
                        t.erase(std::remove_if(t.begin(), t.end(),
                            [](unsigned char c) { return c == '\r' || c == '\n'; }), t.end());
                        if (!t.empty()) *textOut += t;
                        *gotText = false;
                        return SDLK_RETURN;
                    }
                    if (!t.empty()) {
                        *textOut += t;
                        *gotText = true;
                        return 0;
                    }
                    continue;
                }
                if (e.type == SDL_KEYDOWN) {
                    SDL_Keycode k = e.key.keysym.sym;
                    if (k == SDLK_F12) { quit = true; return SDLK_ESCAPE; }
                    if (k == SDLK_BACKSPACE) { *gotText = false; return SDLK_BACKSPACE; }
                    if (isEnterKey(k)) { *gotText = false; return SDLK_RETURN; }
                    if (k == SDLK_ESCAPE) { *gotText = false; return SDLK_ESCAPE; }
                    // Ignore other keydowns so the matching SDL_TEXTINPUT
                    // event is not skipped or dropped.
                }
            } else {
                if (SDL_WaitEvent(&e)) {
                    if (e.type == SDL_WINDOWEVENT) { handleWindowEvent(e); continue; }
                    if (e.type == SDL_QUIT) { quit = true; return SDLK_ESCAPE; }
                    if (e.type == SDL_KEYDOWN) {
                        SDL_Keycode k = e.key.keysym.sym;
                        if (k == SDLK_F12) { quit = true; return SDLK_ESCAPE; }
                        if (isEnterKey(k)) return SDLK_RETURN;
                        return (int)k;
                    }
                }
            }
        }
    }
    int pollKeyNonBlocking() {
        if (headless) {
            if (replayKeys.empty()) {
                if (cgaMode) {
                    std::vector<uint8_t> frame(640 * 200);
                    for (size_t i = 0; i < frame.size(); ++i) frame[i] = cgaFb[i] ? 15 : 0;
                    replayFrames.push_back(std::move(frame));
                } else {
                    replayFrames.emplace_back(fb, fb + SCR_W * SCR_H);
                }
                replayExhausted = true;
                quit = true;
            }
            return 0;
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { quit = true; return SDLK_ESCAPE; }
            if (e.type == SDL_WINDOWEVENT) { handleWindowEvent(e); continue; }
            if (e.type == SDL_KEYDOWN) {
                int k = (int)e.key.keysym.sym;
                if (k == SDLK_ESCAPE) return SDLK_ESCAPE;
                if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return SDLK_RETURN;
                if (k == SDLK_SPACE) return SDLK_SPACE;
                return k;
            }
        }
        return 0;
    }

};

struct App {
    // Original DS:0x1618 / DS:0x177c day-loop stop flags.
    bool eventStopRequested = false;
    bool eventTradeStop = false;
    bool landmarkTalk = true; // original DS:0x1729
    Renderer r;
    AssetStore assets;
    OplSound sound;
    Game game;
    bool joystickOn = false; // DS:0x1411
    int talkCycle = 0;       // DS:0x1740
    std::array<savefmt::TombstoneRecord, 2> tombRecords_{};
    int activeTombSlot_ = 0;
    void persistHighScores();
    void syncTombstonesFromRecords();
    void storeTombstone(int slot, const std::string& name, const std::string& epitaph);
    void ornamentStrip(int y);
    void ornamentFrame(int topY, int bottomY);
    void clearInner(int topY, int bottomY);
    void centeredText(int y, const std::string& t, int color = 15);
    static bool landmarkHasStore(int idx);
    std::string landmarkDisplayName(int idx) const;
    std::string dateString() const;
    void promptAt(int x, int y);
    void waitSpacePrompt();
    void waitSpacePromptDeath();
    std::string readMenuInput(int cursorX, int cursorY, const std::string& allowed, bool spaceLeaves = false, int maxLen = 1, int minLen = 1);
    char readYesNo(int x, int y);
    void showMessage(const std::string& title, const std::string& text, const std::string& imgName = "", int clipY = 0, int clipH = 200);
    static bool validNameChar(char c);
    static bool blankName(const std::string& s);
    std::string inputOnFamily(const std::string& prompt, int promptX, int promptY, int inputX, int inputY, int maxLen, const std::string& initial, const std::vector<std::string>& listNames = {});
    std::string inputOtherNames(const std::string& leader);
    std::string readNameFieldAt(int x, int y, int maxLen);
    bool nameConfirmation(std::vector<std::string>& names);
    static std::string money(int cents);
    int currentStatusBandColor() const;
    void drawTravelStatus();
    void redrawTravelStatusLower();
    void updateTravelStatusValuesOnly();
    void drawTravelAnimation(int moved);
    void drawStatus();
    void drawTravelScreen();
    void drawSuppliesTextBlock(bool includeMoney = true);
    void showSupplies();
    void showMap();
    void storeBackdrop();
    void storeNotice(const std::string& msg, int y = 130);
    static std::string storeMoney(int cents, bool padded = false);
    void storeIntro();
    void drawStoreItemBase(int billSoFarCents, const int* crop = nullptr, int cropX = 0, int cropY = 0);
    int storeReadQuantity(int ex, int ey, const std::string& allowed, int maxLen);
    int storeMenu(int oxen, int food, int clothing, int bullets, int billCents, const int catBills[5], const std::string& actionVerb);
    void showTrailStart();
    void storeFinishMessage();
    void openStore(bool initial);
    void openFortStore();
    static std::string tradeItemName(int item, int qty);
    static std::string tradeItemPhrase(int item, int qty);
    bool doTrade();
    void talkToPeople();
    int occupationMenu();
    int monthMenu();
    void changePace();
    void changeRations();
    void restPrompt();
    void riverIntro();
    int riverMenu();
    void showRiverInfo();
    std::string riverLossSupplies(const Real48& th);
    std::string riverLossOxen(const Real48& th);
    std::string riverLossDrown(Real48 th);
    void drawBevelBorder(int A, int B, int C, int D, int borderColor);
    void showRiverCrossingAnimation(int method, const std::string& msg, const std::string& lossList = "", bool damage = false);
    bool ferryCrossing(std::string& outMsg);
    void handleRiver();
    int riverMenuOptionsWaitIndex() const;
    bool rngOrFalse() const;
    static int mapHuntingKey(SDL_Keycode k);
    void applyHuntingOps(const std::vector<hunting::RenderOp>& ops);
    int runHuntingGame();
    void showHuntingInstructions();
    void handleHunt();
    int dallesMenu();
    bool barlowPrompt();
    void showRaftDamage(const raft::Damage& d);
    void applyRaftOps(const std::vector<raft::Op>& ops);
    void showRaftInstructions();
    void handleDalles();
    bool arrivalPrompt(const LandmarkDef& lm);
    void distancePopup(const std::string& msg);
    int branchMenu(const LandmarkDef& lm);
    void handleArrival();
    void drawEnterPromptBar();
    void eventPopupMessage(const std::string& msg, int yOffset = 0);
    void waitEventPrompt();
    void eventLoseDays(const std::string& msg, int maxDays);
    static std::string eventItemName(int idx, int amt);
    int pickEventPartyMember();
    void eventSetIllness(int idx, int kind, int days);
    void eventKillPartyMember(int idx);
    void drawEventsCrop(int which, int dx, int dy);
    void eventFlashPopup(const std::string& msg);
    void handleBrokenWagonEvent();
    void renderTombstone(const savefmt::TombstoneRecord& tr);
    void processDailyEvents();
    void setupLandmarkState();
    void recordMapVisit();
    bool runContinueSegment();
    bool dispatchTravelMenuChoice(int k, bool& arrived);
    void mustTradePrompt();
    void travelLoop(bool initialFromStart = true);
    void handleVictory();
    static bool validEpitaphChar(char c);
    bool readTextFieldAt(int x, int y, int maxLen, bool (*valid)(char), std::string& out);
    void showTopTenVictory();
    void handleDeath();
    void showTopTen(bool original, bool fromMain = false);
    int drawManagementOptions();
    void calibrateJoystickScreen();
    void eraseTopTenScreen();
    void eraseTombstonesScreen();
    void eraseSavedGamesScreen();
    void soundToggleScreen();
    void joystickToggleScreen();
    void management();
    void learnAboutTrail();
    int savedGamesSelect(const std::vector<savefmt::GameRecord>& recs, const std::string& headingPrefix);
    void showSaveQuestion(const char* title, const char* question, int x, int y);
    void saveGame();
    bool loadGame();
    int occupationInt() const;
    bool loadOrCreateGame();
    void newGameSetup();
    void startNewTravel();
    void showMeccScreen();
    void drawMainMenuScreen();
    void mainMenuLoop();
    int runReplay(const std::vector<int>& keys, uint32_t seedValue, std::vector<std::vector<uint8_t>>* framesOut = nullptr, const ReplayRaftScript* raftScript = nullptr, ReplayExtras* extrasOut = nullptr);
    int run();
};
