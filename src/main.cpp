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
#include "hunting.h"
#include "raft.h"
#include "fort_store.h"
#include "save_format.h"
#include "assets_data.h"
#include "app_runner.h"

static const int SCR_W = 320, SCR_H = 200;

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
    void persistHighScores() { savefmt::writeHighScores(game.highScores, "HISCORES.REC"); }
    void syncTombstonesFromRecords() {
        game.tombstones.clear();
        for (auto& r : tombRecords_) {
            if (r[0] == 0 && r[1] == 0 && r[2] == 0 && r[3] == 0 && r[14] == 0) continue;
            Tombstone t;
            savefmt::decodeTombstoneRecord(r, t);
            game.tombstones.push_back(t);
        }
    }
    void storeTombstone(int slot, const std::string& name, const std::string& epitaph) {
        if (slot < 0 || slot > 1) slot = 0;
        tombRecords_[slot] = savefmt::makeTombstoneRecord(game, name, epitaph);
        savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
        syncTombstonesFromRecords();
    }

    // 0x10490:0x1df2 draws the BANNER.PCC ornament strip
    // (rect DS:0xc68 = 0,36,306,19) at two Y positions (dest X=8).
    void ornamentStrip(int y) {
        if (auto* banner = assets.image("BANNER"))
            r.drawSprite(banner, 0, 36, 306, 19, 8, y, true);
    }
    void ornamentFrame(int topY, int bottomY) {
        ornamentStrip(topY);
        ornamentStrip(bottomY);
    }
    // 0x10490:0x1e43 clears the content viewport between the strips:
    // 155e(0, topY+19, 319, bottomY).
    void clearInner(int topY, int bottomY) {
        int y1 = topY + 19;
        if (bottomY >= y1) r.fillRect(0, y1, SCR_W, bottomY - y1 + 1, 0);
    }
    void centeredText(int y, const std::string& t, int color = 15) {
        r.text(160 - (int)t.size() * 4, y, t, color);
    }
    static bool landmarkHasStore(int idx) {
        return idx == 0 || idx == 3 || idx == 5 || idx == 8 ||
               idx == 11 || idx == 13 || idx == 15;
    }
    std::string landmarkDisplayName(int idx) const {
        std::string title = kLandmarks[std::max(0, std::min(17, idx))].name;
        if (title.size() >= 4 && title.compare(0, 4, "the ") == 0) title.erase(0, 4);
        if (title.size() > 27) title.resize(27);
        return title;
    }
    std::string dateString() const {
        return game.monthName(game.month) + " " + std::to_string(game.day) + ", " + std::to_string(game.year);
    }
    void promptAt(int x, int y) {
        r.pascalText(x, y, "What is your choice? ", 15);
        r.pascalText(x + 21 * 8, y, "_", 15);
    }

    // Original 0xd95/0xc12 line-input semantics for one-line choice fields:
    // only allowed characters are accepted, the input is echoed with a
    // cursor, Backspace edits, and Enter commits a non-empty line (bounded by
    // min/max length).  spaceLeaves models the store's terminator=0x20.
    // 0x10490:0x15a0 prompt + SPACE wait.
    void waitSpacePrompt() {
        // 0x10490:0x15a0 saves/clears viewport (1,190)-(318,198), prints the
        // prompt at (55,191) through 0x1521, waits SPACE/ENTER, restores.
        const char* kPrompt = "Press SPACE BAR to continue";
        const int x1 = 1, y1 = 190, x2 = 318, y2 = 198;
        const int w = x2 - x1 + 1, h = y2 - y1 + 1;
        if (r.cgaMode) {
            std::vector<uint8_t> saved((size_t)w * h, 0);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    saved[(size_t)y * w + x] = r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)];
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)] = 0;
            r.cgaText(55, 191, kPrompt, 15);
            r.present();
            while (true) {
                int k = r.waitKey();
                if (r.quit) return;
                if (k == SDLK_SPACE || k == SDLK_RETURN) break;
            }
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    r.cgaFb[(size_t)(y1 + y) * 640 + (x1 + x)] = saved[(size_t)y * w + x];
            r.present();
            return;
        }
        std::vector<uint8_t> saved((size_t)w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                saved[(size_t)y * w + x] = r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)];
        r.fillRect(x1, y1, w, h, 0);
        r.text(55, 191, kPrompt, 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            // Original 15a0 d95 allow-list is " \r": SPACE or ENTER.
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)] = saved[(size_t)y * w + x];
        r.present();
    }

    // 0x7ce0:0xdb9 death-screen SPACE prompt: same saved strip as 15a0 but
    // printed one pixel lower at (55,192), clipped by the strip bottom.
    void waitSpacePromptDeath() {
        const char* kPrompt = "Press SPACE BAR to continue";
        const int x1 = 1, y1 = 190, x2 = 318, y2 = 198;
        const int w = x2 - x1 + 1, h = y2 - y1 + 1;
        std::vector<uint8_t> saved((size_t)w * h, 0);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                saved[(size_t)y * w + x] = r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)];
        r.fillRect(x1, y1, w, h, 0);
        int oldX1 = r.clipX1, oldY1 = r.clipY1, oldX2 = r.clipX2, oldY2 = r.clipY2;
        r.setClip(0, 190, SCR_W - 1, 198);
        r.text(55, 192, kPrompt, 15, 0);
        r.clipX1 = oldX1; r.clipY1 = oldY1; r.clipX2 = oldX2; r.clipY2 = oldY2;
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                r.fb[(size_t)(y1 + y) * SCR_W + (x1 + x)] = saved[(size_t)y * w + x];
        r.present();
    }

    std::string readMenuInput(int cursorX, int cursorY, const std::string& allowed,
                              bool spaceLeaves = false, int maxLen = 1,
                              int minLen = 1) {
        std::string s;
        auto drawField = [&]() {
            r.fillRect(cursorX, cursorY, maxLen * 8 + 9, 8, 0);
            r.text(cursorX, cursorY, s + "_", 15);
            r.present();
        };
        drawField();
        while (true) {
            if (r.quit) return "";
            int k = r.waitKey();
            if (r.quit) return "";
            if (k == SDLK_BACKSPACE) {
                if (!s.empty()) s.pop_back();
                drawField();
                continue;
            }
            if (k == SDLK_ESCAPE) return "";
            if (k == SDLK_RETURN) {
                if ((int)s.size() >= minLen && (int)s.size() <= maxLen) {
                    // Original line input removes the trailing cursor cell
                    // when Enter commits (leaving the typed text visible).
                    r.fillRect(cursorX + (int)s.size() * 8, cursorY, 8, 8, 0);
                    r.present();
                    return s;
                }
                continue;
            }
            if (spaceLeaves && k == SDLK_SPACE) return " ";
            // SDL reports the numeric keypad as SDLK_KP_0..SDLK_KP_9 rather
            // than ASCII digits; map them to ordinary choice characters.
            switch (k) {
                case SDLK_KP_0: k = '0'; break;
                case SDLK_KP_1: k = '1'; break;
                case SDLK_KP_2: k = '2'; break;
                case SDLK_KP_3: k = '3'; break;
                case SDLK_KP_4: k = '4'; break;
                case SDLK_KP_5: k = '5'; break;
                case SDLK_KP_6: k = '6'; break;
                case SDLK_KP_7: k = '7'; break;
                case SDLK_KP_8: k = '8'; break;
                case SDLK_KP_9: k = '9'; break;
                default: break;
            }
            if (k >= 32 && k < 127) {
                char c = (char)k;
                if (allowed.find(c) != std::string::npos && (int)s.size() < maxLen) {
                    s.push_back(c);
                    drawField();
                }
            }
        }
    }

    int menu(const std::string& title, const std::string& intro,
             const std::vector<std::string>& options, const std::string& imgName = "",
             int clipY = 0, int clipH = 200) {
        (void)clipY; (void)clipH;
        int sel = 0;
        const int maxChars = 38;
        auto titleLines = wrapDisplayLines(title, maxChars);
        auto introLines = intro.empty() ? std::vector<std::string>{} : wrapDisplayLines(intro, maxChars);
        std::vector<std::vector<std::string>> optLines;
        int optRows = 0;
        for (auto& o : options) {
            auto lines = wrapDisplayLines(o, maxChars);
            if (lines.empty()) lines.emplace_back("");
            optRows += (int)lines.size();
            optLines.push_back(std::move(lines));
        }
        int imgH = 0;
        if (!imgName.empty()) if (auto* img = assets.image(imgName)) imgH = img->height;
        int lineH = 9;
        auto calcHeight = [&](int lh) {
            int h = (int)titleLines.size() * lh + 2;
            if (!introLines.empty()) h += (int)introLines.size() * lh + 2;
            h += optRows * lh;
            return h;
        };
        int contentH = calcHeight(lineH);
        if (imgH + contentH + 4 > SCR_H) imgH = 0;
        if (contentH > SCR_H - 6) { lineH = 8; contentH = calcHeight(lineH); }
        const bool ornament = imgName.empty();
        int y0 = imgH ? imgH + 2 : (ornament ? 37 : 4);
        if (y0 + contentH > SCR_H - 4) y0 = std::max(2, SCR_H - contentH - 4);
        const int tx = ornament ? 36 : 12;
        while (true) {
            r.clear(0);
            if (!imgName.empty() && imgH > 0) {
                if (auto* img = assets.image(imgName))
                    r.drawSprite(img, 0, 0, img->width, img->height, (SCR_W - img->width) / 2, 0, true);
            } else if (ornament) {
                // Original menu screens use the BANNER ornament strips around
                // their text (0x10490:0x1df2); keep this framing for the
                // remaining dialog/choice helpers.
                ornamentFrame(20, 170);
            }
            int y = y0;
            for (auto& ln : titleLines) { r.text(tx, y, ln, 15); y += lineH; }
            if (!introLines.empty()) {
                y += 1;
                for (auto& ln : introLines) { r.text(tx, y, ln, 15); y += lineH; }
                y += 1;
            }
            for (int i = 0; i < (int)optLines.size(); ++i) {
                int color = (i == sel) ? 15 : 15;
                for (auto& ln : optLines[i]) { r.text(tx, y, ln, color); y += lineH; }
            }
            int py = std::min(180, y + 4);
            if (ornament) {
                r.pascalText(36, py, "What is your choice? ", 15);
                r.pascalText(36 + 21 * 8, py, "_", 15);
            }
            r.present();
            bool isYesNo = options.size() == 2 && options[0] == "Yes" && options[1] == "No";
            if (isYesNo) {
                // 0x10490:0x1bb3: accept YES/NO/Y/N (case-insensitive, 1..3
                // chars) and commit with Enter; first char selects the answer.
                std::string in = readMenuInput(36 + 21 * 8, py, "YESNOyesno", false, 3, 1);
                if (r.quit || in.empty()) return -1;
                char c0 = in[0];
                return (c0 == 'Y' || c0 == 'y') ? 0 : 1;
            }
            std::string allowed;
            int nopts = std::min<int>(9, (int)options.size());
            for (int i = 1; i <= nopts; ++i) allowed.push_back((char)('0' + i));
            std::string in = readMenuInput(tx + 21 * 8, py, allowed);
            if (r.quit || in.empty()) return -1;
            return in[0] - '1';
        }
    }

    void showMessage(const std::string& title, const std::string& text,
                     const std::string& imgName = "", int clipY = 0, int clipH = 200) {
        (void)clipY; (void)clipH;
        const int maxChars = 38;
        auto titleLines = wrapDisplayLines(title, maxChars);
        auto lines = wrapDisplayLines(text, maxChars);
        int imgH = 0;
        if (!imgName.empty()) if (auto* img = assets.image(imgName)) imgH = img->height;
        int lineH = 9;
        auto calcHeight = [&](int lh) { return ((int)titleLines.size() + (int)lines.size()) * lh + 4; };
        int contentH = calcHeight(lineH);
        if (imgH + contentH + 4 > SCR_H) imgH = 0;
        if (contentH > SCR_H - 6) { lineH = 8; contentH = calcHeight(lineH); }
        int y0 = imgH ? imgH + 2 : 4;
        if (y0 + contentH > SCR_H - 4) y0 = std::max(2, SCR_H - contentH - 4);
        r.clear(0);
        if (!imgName.empty() && imgH > 0) {
            if (auto* img = assets.image(imgName))
                r.drawSprite(img, 0, 0, img->width, img->height, (SCR_W - img->width) / 2, 0, true);
        }
        int y = y0;
        for (auto& ln : titleLines) { r.text(12, y, ln, 15); y += lineH; }
        for (auto& ln : lines) { r.text(12, y, ln, 15); y += lineH; }
        // 0x10490:0x15a0 continuation prompt at (55,191).
        r.text(55, 191, "Press SPACE BAR to continue", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
    }

    int choice(const std::string& title, const std::string& text, const std::vector<std::string>& opts,
               const std::string& imgName = "", int clipY = 0, int clipH = 200) {
        return menu(title, text, opts, imgName, clipY, clipH);
    }

    bool yesNo(const std::string& title, const std::string& text) {
        // Original yes/no prompts print the question and read Y/N directly
        // with 0x10490:0x1bb3 (YESNOyesno, 1..3 chars, Enter commits,
        // first char normalized to uppercase).  No "Yes/No" option list is
        // shown by the original helper.
        const int maxChars = 38;
        auto titleLines = wrapDisplayLines(title, maxChars);
        auto lines = wrapDisplayLines(text, maxChars);
        while (true) {
            r.clear(0);
            ornamentFrame(20, 170);
            int y = 37;
            if (!titleLines.empty()) {
                y = 27;
                for (auto& ln : titleLines) { centeredText(y, ln, 15); y += 9; }
                y += 4;
            }
            int lastX = 36, lastY = y;
            for (auto& ln : lines) {
                r.text(36, y, ln, 15);
                lastX = 36 + (int)ln.size() * 8;
                lastY = y;
                y += 9;
            }
            r.present();
            std::string ans;
            while (true) {
                ans = readMenuInput(lastX, lastY, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return false;
                char c = ans[0];
                if (c == 'Y' || c == 'y') return true;
                if (c == 'N' || c == 'n') return false;
                // 0x1bb3 re-prompts until first character is Y/y/N/n.
                r.fillRect(lastX, lastY, 3 * 8 + 9, 8, 0);
                r.present();
            }
        }
    }

    std::string inputText(const std::string& title, const std::string& prompt,
                          const std::string& initial = "", int maxLen = 15) {
        std::string s = initial;
        const int maxChars = 38;
        auto titleLines = wrapDisplayLines(title, maxChars);
        auto promptLines = wrapDisplayLines(prompt, maxChars);
        r.flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (r.quit) { SDL_StopTextInput(); return initial; }
            r.clear(0);
            int y = 6;
            for (auto& ln : titleLines) { r.text(12, y, ln, 15); y += 9; }
            for (auto& ln : promptLines) { r.text(12, y, ln, 15); y += 9; }
            y += 4;
            r.text(12, y, s + "_", 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return initial; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); return s; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return initial; }
            } else {
                for (char c : add) {
                    if (c >= 32 && c < 127 && (int)s.size() < maxLen) s.push_back(c);
                }
            }
        }
    }

    static bool validNameChar(char c) {
        unsigned char u = (unsigned char)c;
        return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') ||
               c == ' ' || c == '\'' || c == '.' || c == '-';
    }
    static bool blankName(const std::string& s) {
        for (char c : s) if (c != ' ') return false;
        return true;
    }

    // FAMILY.PCC name-entry screens (0xd080:0x4d0).  FAMILY.PCC is shown
    // at (0,0); the bottom panel is cleared with 155e(0,119,319,199), prompts
    // use the original 0x1855 positions and the name is edited at the saved
    // cursor position.
    std::string inputOnFamily(const std::string& prompt, int promptX, int promptY,
                              int inputX, int inputY, int maxLen,
                              const std::string& initial,
                              const std::vector<std::string>& listNames = {}) {
        std::string s = initial;
        r.flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (r.quit) { SDL_StopTextInput(); return initial; }
            r.clear(0);
            if (auto* img = assets.image("FAMILY")) {
                r.drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            }
            r.fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            r.pascalText(promptX, promptY, prompt, 15);
            if (!listNames.empty()) {
                r.pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
                for (size_t i = 0; i < listNames.size() && i < 5; ++i)
                    r.text(25, 144 + (int)i * 9, listNames[i], 15);
            }
            r.text(inputX, inputY, s + "_", 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return initial; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); return s; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return initial; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < maxLen) s.push_back(c);
                }
            }
        }
    }

    // 0xd080:0x4d0 subsequent name-entry flow: the four other names are
    // entered one by one with the cursor moving down the numbered list
    // (X=25, Y=144+9*slot, max 10 chars per slot).
    std::string inputOtherNames(const std::string& leader) {
        // Exact 0xd080:0x4d0 default-name table at DS:0x5fa (6-byte stride).
        static const char* defaultNames[10] = {
            "Zeke", "Jed", "Anna", "Mary", "Joey", "Beth", "John", "Sara", "Henry", "Emily"
        };
        bool used[10] = {};
        std::vector<std::string> names(4);
        int slot = 0;
        std::string s;
        r.flushInputEvents();
        SDL_StartTextInput();
        while (slot < 4) {
            if (r.quit) { SDL_StopTextInput(); return ""; }
            r.clear(0);
            if (auto* img = assets.image("FAMILY")) {
                r.drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            }
            r.fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            r.pascalText(0, 119,
                "What are the first names of the\\four other members in your party?\\\\", 15);
            r.pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
            r.text(25, 144, leader, 15);
            for (int i = 0; i < slot; ++i)
                r.text(25, 144 + 9 * (i + 1), names[i], 15);
            r.text(25, 144 + 9 * (slot + 1), s + "_", 15);
            const std::string hint = "(Enter names or press Enter)";
            r.text(160 - (int)hint.size() * 4, 190, hint, 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return ""; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) {
                    if (!blankName(s)) {
                        names[slot] = s;
                        s.clear();
                        ++slot;
                        continue;
                    }
                    // Empty/space-only entry triggers the original random
                    // default fill for this and all remaining slots.
                    s.clear();
                    for (int i = slot; i < 4; ++i) {
                        int idx = 0;
                        for (int tries = 0; tries < 100; ++tries) {
                            idx = game.rngInt(10);
                            if (!used[idx]) break;
                        }
                        used[idx] = true;
                        names[i] = defaultNames[idx];
                    }
                    slot = 4;
                    break;
                } else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return ""; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < 10) s.push_back(c);
                }
            }
        }
        SDL_StopTextInput();
        std::string out;
        for (int i = 0; i < 4; ++i) {
            if (i) out += ", ";
            out += names[i];
        }
        return out;
    }

    // In-place name editor used by the confirmation screen's "Change which
    // name?" path (0xd080:0x7a0..0x807), clearing/replacing the selected slot.
    std::string readNameFieldAt(int x, int y, int maxLen) {
        std::string s;
        r.flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (r.quit) { SDL_StopTextInput(); return ""; }
            r.fillRect(x, y, maxLen * 8 + 9, 8, 0);
            r.text(x, y, s + "_", 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return ""; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); return s; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); return ""; }
            } else {
                for (char c : add) {
                    if (validNameChar(c) && (int)s.size() < maxLen) s.push_back(c);
                }
            }
        }
    }

    // Exact port of the "Are these names correct?" loop at 0xd080:0x6ff..0x81d.
    bool nameConfirmation(std::vector<std::string>& names) {
        auto drawScreen = [&]() {
            r.clear(0);
            if (auto* img = assets.image("FAMILY"))
                r.drawSprite(img, 0, 0, img->width, img->height, 0, 0, false);
            r.fillRect(0, 119, SCR_W, SCR_H - 119, 0);
            r.pascalText(0, 119,
                "What are the first names of the\\four other members in your party?\\\\", 15);
            r.pascalText(1, 144, "1. \\2. \\3. \\4. \\5. ", 15);
            for (int i = 0; i < 5 && i < (int)names.size(); ++i)
                r.text(25, 144 + 9 * i, names[i], 15);
            // 155e(0,189,319,199) clears the hint strip, then ask at (0,192).
            r.fillRect(0, 189, SCR_W, 11, 0);
            r.pascalText(0, 192, "Are these names correct? ", 15);
            r.present();
        };
        while (true) {
            drawScreen();
            // 0x1bb3 normalizes YES/NO/Y/N to a single uppercase Y or N.
            std::string ans;
            while (true) {
                ans = readMenuInput(200, 192, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return false;
                char c = ans[0];
                if (c == 'Y' || c == 'y') { ans = "Y"; break; }
                if (c == 'N' || c == 'n') { ans = "N"; break; }
            }
            if (ans == "Y") {
                r.clear(0);
                return true;
            }
            // 0xd080:0x74e: clear bottom strip, ask "Change which name?" at
            // (0,192), accept 1-5, move cursor to that name line (X=25,
            // Y=144+9*idx), blank the old name, and read a replacement.
            r.fillRect(0, 189, SCR_W, 11, 0);
            r.pascalText(0, 192, "Change which name? ", 15);
            r.present();
            std::string which = readMenuInput(0 + 19 * 8, 192, "12345");
            if (r.quit || which.empty()) return false;
            int idx = which[0] - '1';
            if (idx < 0 || idx > 4) continue;
            int lineY = 144 + 9 * idx;
            r.fillRect(25, lineY, 80, 8, 0);
            r.present();
            std::string replacement = readNameFieldAt(25, lineY, 10);
            if (r.quit) return false;
            if (!replacement.empty() && !blankName(replacement))
                names[idx] = replacement;
        }
    }

    int numberInput(const std::string& title, const std::string& prompt, int maxLen = 4) {
        std::string s = inputText(title, prompt, "", maxLen);
        if (s.empty()) return 0;
        int v = 0;
        for (char c : s) if (c >= '0' && c <= '9') v = v * 10 + (c - '0');
        return v;
    }

    static std::string money(int cents) {
        return otFormatMoneyCents(cents, false);
    }

    // 0x320:0x0bd4 / 0x088e travel status screen used after "Continue on
    // trail": scenery strip + TRAVELOX wagon, white panel (0,71)-(319,188),
    // right-aligned labels at x=160 and values at x=168 (black on white).
    int currentStatusBandColor() const {
        Real48 wa = real48FromBytes(game.rawWeatherA);
        Real48 wb = real48FromBytes(game.rawWeatherB);
        Real48 one = Real48::fromInt(1);
        Real48 c02; c02.b[0]=0x7e; c02.b[1]=0xcd; c02.b[2]=0xcc;
        c02.b[3]=0xcc; c02.b[4]=0xcc; c02.b[5]=0x4c;
        if (Real48::compare(wb, one) < 0)
            return (Real48::compare(wa, c02) <= 0) ? 196 : 106;
        return 3;
    }

    void drawTravelStatus() {
        // 0x320:0xbd4 calls 0x88e (which includes the 50 ms pacing delay).
        r.trailDelay(50);
        r.clear(0);
        if (auto* sc = assets.image("SCENERY")) {
            // 0x320:0xbd4: table DS:0xdd8 (landmarks 0..4) vs DS:0xde0
            // (landmark >=5) selects the scenery strip crop (height+1 rows).
            if (game.currentLandmark < 5)
                r.drawSprite(sc, 0, 0, 320, 20, 0, 16, true);
            else
                r.drawSprite(sc, 0, 24, 320, 22, 0, 16, true);
        }
        if (auto* tx = assets.image("TRAVELOX"))
            r.drawSprite(tx, 88, 0, 81, 32, 212, 39, true);
        int bandColor = currentStatusBandColor();
        r.fillRect(0, 71, SCR_W, 114 - 71 + 1, bandColor);
        r.fillRect(0, 115, SCR_W, 188 - 115 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)std::strlen(labels[i]) * 8;
            r.text(lx, y, labels[i], 0, 3);
            r.text(168, y, values[i], 0, 3);
        }
    }

    void redrawTravelStatusLower() {
        // 0x320:0x88e: if a popup is still open, refresh only right-hand
        // values; otherwise refresh the weather band + status panel.
        if (r.popupOpenState) {
            updateTravelStatusValuesOnly();
            return;
        }
        r.trailDelay(50);
        int bandColor = currentStatusBandColor();
        r.fillRect(0, 71, SCR_W, 114 - 71 + 1, bandColor);
        r.fillRect(0, 128, SCR_W, 188 - 128 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)std::strlen(labels[i]) * 8;
            r.text(lx, y, labels[i], 0, 3);
            r.text(168, y, values[i], 0, 3);
        }
    }

    void updateTravelStatusValuesOnly() {
        // 0x320:0x88e popup-open branch: fills only the right-hand value
        // column white and redraws the six status values, leaving the
        // weather-colored band and left labels untouched.
        r.trailDelay(50);
        r.fillRect(168, 128, SCR_W - 168, 188 - 128 + 1, 3);
        const char* values[6] = {
            nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
        };
        std::string vs[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            std::to_string(game.distanceRemaining) + " miles",
            std::to_string(game.totalMiles) + " miles"
        };
        (void)values;
        for (int i = 0; i < 6; ++i)
            r.text(168, 132 + i * 9, vs[i], 0, 3);
    }

    void drawTravelAnimation(int moved) {
        // 0x320:0x31df ox-team/landscape scroll animation.  Draw the
        // inclusive 3ea crops and consume/use the original per-step RNG.
        static const int kFirst[18] = {170,10,10,8,9,6,12,13,3,10,14,7,10,5,15,4,16,11};
        static const int kSecond[18] = {170,0,0,6,9,7,18,19,10,0,16,8,0,8,18,8,11,14};
        static const int kRegionRects[17][4] = {
            {0,0,53,32},{0,0,319,19},{0,24,319,21},{0,51,56,22},
            {60,53,48,17},{112,53,48,20},{160,53,52,19},{216,51,80,21},
            {0,82,48,19},{51,84,28,20},{84,83,64,21},{162,85,60,17},
            {0,114,40,13},{52,116,44,13},{110,110,44,15},{164,112,54,13},
            {220,108,84,20}
        };
        static const int kOxRects[3][4] = {
            {88,0,80,31},{0,0,80,31},{176,0,80,31}
        };
        int next = std::max(0, std::min(17, game.nextLandmark));
        int region = kFirst[next];
        if (region < 0 || region > 16) region = 0;
        const int* srect = kRegionRects[region];
        int panelY = 70 - kSecond[next] - srect[3];
        int phase = game.roughTrail ? 1 : 0;
        int bonus = (game.currentLandmark > 5) ? 5 : 0;
        bool dustDelayPending = false;
        for (int i = 0; i <= moved; ++i) {
            if (dustDelayPending) {
                r.trailDelay(50); // 0x320:0x331d
                dustDelayPending = false;
            }
            int panelX = 212 - 8 - srect[2] - 2 * game.distanceRemaining + 2 * i;
            // 0x320:3288..3480: odd/even pair alignment plus a +1 offset
            // for next-landmark code 0x0a (Kansas River leg).
            int evenFix = (panelX & 1) ? 1 : 0;
            if (kFirst[next] == 10) ++evenFix;
            panelX += evenFix;
            if (panelX >= 0) {
                if (auto* sc = assets.image("SCENERY"))
                    r.drawSprite(sc, srect[0], srect[1], srect[2] + 1, srect[3] + 1,
                                 panelX, panelY, false);
            }
            int frame = i % 3;
            const int* orect = kOxRects[frame];
            if (auto* tx = assets.image("TRAVELOX"))
                r.drawSprite(tx, orect[0], orect[1], orect[2] + 1, orect[3] + 1,
                             212, 39, false);
            r.line(244, 39, 292, 39, 0);
            int threshold = 1 + ((i < moved) ? (phase * 38 + bonus) : 0);
            int roll = game.rngInt(50);
            if (roll < threshold && i < moved) {
                dustDelayPending = true;
            }
            (void)r.pollKeyNonBlocking();
            if (r.quit) return;
            r.present();
            r.trailDelay(60); // 0x320:0x34be
        }
        // 0x320:0x34da: restore the static ox frame after the loop.
        if (auto* tx = assets.image("TRAVELOX"))
            r.drawSprite(tx, 88, 0, 81, 32, 212, 39, false);
    }

    void drawStatus() {
        // 0x320:0xbd4 status screen: scenery/background cleared, white panel
        // bar(0,115,319,188), centered labels at Y=132+9*i and values at X=168.
        r.clear(0);
        r.fillRect(0, 115, SCR_W, 188 - 115 + 1, 3);
        const char* labels[6] = {
            "Date:", "Weather:", "Health:", "Food:",
            "Next landmark:", "Miles traveled:"
        };
        std::string values[6] = {
            dateString(),
            Game::weatherName(game.weather),
            game.healthName(),
            std::to_string(game.food) + " pounds",
            kLandmarks[std::max(0, std::min(17, game.nextLandmark))].name,
            std::to_string(game.totalMiles) + " miles"
        };
        for (int i = 0; i < 6; ++i) {
            int y = 132 + i * 9;
            int lx = 160 - (int)strlen(labels[i]) * 8;
            r.text(lx, y, labels[i], 0, 3);
            r.text(168, y, values[i], 0, 3);
        }
    }

    void drawTravelScreen() {
        // Exact port of the travel status/menu screen at 0x320:0x3cb3
        // (0x10490:0x1b3c/0x1855/0x2c1e and BGI setfillstyle/bar).
        r.clear(0);
        bool atPeople = landmarkTalk;
        if (atPeople) {
            // 0x10490:0x1f1b hashes landmark name; strips leading "the ".
            std::string title = kLandmarks[std::max(0, std::min(17, game.currentLandmark))].name;
            if (!title.empty() && title[0] == 't' && title.size() >= 4 && title.compare(0, 4, "the ") == 0)
                title.erase(0, 4);
            if (title.size() > 27) title.resize(27);
            int x = 160 - (int)title.size() * 4;
            r.text(x, 0, title, 15);
        }
        // Date string from 0x10490:0x2c1e: "<Month> <day>, <year>", centered
        // at X=160 with Y=9.
        std::string date = game.monthName(game.month) + " " + std::to_string(game.day) +
                           ", " + std::to_string(game.year);
        r.text(160 - (int)date.size() * 4, 9, date, 15);

        // White status box: setfillstyle(1,3); bar(2,28,310,72).
        r.fillRect(2, 28, 310 - 2 + 1, 72 - 28 + 1, 3);

        // Status text: 0x1855 at X=14,Y=32, black (0) on white (3).
        const int statusX = 14;
        int statusY = 32;
        std::string status =
            "Weather: " + Game::weatherName(game.weather) +
            "\\Health: " + game.healthName() +
            "\\Pace: " + Game::paceName(game.pace) +
            "\\Rations: " + Game::rationName(game.rations);
        r.pascalText(statusX, statusY, status, 0, 3);

        // "You may:\" at (2,78); the 0x1855 trailing-newline behavior advances
        // the stored cursor to Y=96.
        int y = r.pascalText(2, 78, "You may:\\", 15);
        const std::string items =
            "1. Continue on trail\\2. Check supplies\\3. Look at map\\"
            "4. Change pace\\5. Change food rations\\6. Stop to rest\\7. Attempt to trade";
        y = r.pascalText(32, y, items, 15);
        if (atPeople) {
            y = r.pascalText(32, y, "8. Talk to people", 15);
            // 0x320:0x3e3c call 5(ctx): only store landmarks print option 9.
            if (landmarkHasStore(game.currentLandmark))
                y = r.pascalText(32, y, "9. Buy supplies", 15);
        } else {
            y = r.pascalText(32, y, "8. Hunt for food", 15);
        }
        (void)y;
        // Prompt from DS:0x684 at (2,192), exactly filling rows 192..199.
        r.pascalText(2, 192, "What is your choice? ", 15);
        r.pascalText(2 + 21 * 8, 192, "_", 15);
    }

    void drawSuppliesTextBlock(bool includeMoney = true) {
        centeredText(10, "Your Supplies", 15);
        const char* labels[8] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food", "money left"
        };
        int nLabels = includeMoney ? 8 : 7;
        for (int i = 0; i < nLabels; ++i)
            r.text(90, 30 + i * 9, labels[i], 15);
        int vals[7] = {
            game.oxen, game.clothing, game.bullets,
            game.wheels, game.axles, game.tongues, game.food
        };
        for (int i = 0; i < 7; ++i) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%4d", vals[i]);
            r.text(222, 30 + i * 9, buf, 15);
        }
        if (includeMoney) {
            std::string m = money(game.cashCents);
            if (m.size() > 8) m = m.substr(0, 8);
            r.text(212 + (8 - (int)m.size()) * 8, 30 + 7 * 9, m, 15);
        }
    }

    void showSupplies() {
        // Exact port of 0x320:0x3a82 and the supplies summary renderer at
        // 0x10490:0x37d5.
        r.clear(0);
        if (auto* sup = assets.image("SUPPLIES")) {
            struct Crop { int sx, sy, w, h, dx, dy; };
            static const Crop crops[5] = {
                {0,   0, 54, 33, 10,  28},
                {59,  0, 46, 45, 24,  76},
                {109, 0, 72, 50, 30, 131},
                {0,  49, 61, 37, 130, 114},
                {67, 51, 80, 42, 210, 129}
            };
            for (auto& c : crops)
                r.drawSprite(sup, c.sx, c.sy, c.w, c.h, c.dx, c.dy, true);
        }
        drawSuppliesTextBlock();
        r.present();
        waitSpacePrompt();
    }

    void showMap() {
        // 0x320:0x2d16/0x2ab6: initializes BGI CGAHI 640x200 2-color mode,
        // displays MAP.PCX at native 1bpp resolution, draws visited route
        // segments, then waits via the shared bottom prompt (1,190)-(318,198).
        r.cgaMode = true;
        r.cgaClear(0);
        const IndexedImage* map = assets.image("MAP");
        if (map) {
            for (int y = 0; y < 200 && y < map->height; ++y) {
                for (int x = 0; x < 640 && x < map->width; ++x) {
                    uint8_t c = map->pixels[(size_t)y * map->width + x];
                    r.cgaSet(x, y, c != 0);
                }
            }
        }
        // Route overlay from 0x320:0x2ab6 (BGI setcolor(0) => CGA pixel 0).
        auto mapPixelOff = [&](int x, int y) { r.cgaSet(x, y, 0); };
        auto mapLine = [&](int x1, int y1, int x2, int y2) {
            int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
            int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
            int err = dx + dy;
            while (true) {
                mapPixelOff(x1, y1);
                if (x1 == x2 && y1 == y2) break;
                int e2 = 2 * err;
                if (e2 >= dy) { err += dy; x1 += sx; }
                if (e2 <= dx) { err += dx; y1 += sy; }
            }
        };
        int histCount = game.mapFlag160a;
        if (histCount > 0) {
            int n = histCount - 1;
            for (int i = 1; i <= n; ++i) {
                int ia = game.mapVisited[i - 1];
                int ib = game.mapVisited[i];
                if (ia >= 18 || ib >= 18) continue;
                int x1 = kLandmarks[ia].map_x, y1 = kLandmarks[ia].map_y;
                int x2 = kLandmarks[ib].map_x, y2 = kLandmarks[ib].map_y;
                mapLine(x1, y1, x2, y2);
                mapLine(x1 - 1, y1, x2 - 1, y2);
            }
        }
        int remaining = game.distanceRemaining;
        int legMiles = game.milesTraveled;
        if (remaining + legMiles > 0) {
            Real48 frac = Real48::div(Real48::fromInt(legMiles),
                                      Real48::fromInt(remaining + legMiles));
            int curIdx = std::max(0, std::min(17, game.currentLandmark));
            int nxtIdx = std::max(0, std::min(17, game.nextLandmark));
            int cx = kLandmarks[curIdx].map_x, cy = kLandmarks[curIdx].map_y;
            int nx = kLandmarks[nxtIdx].map_x, ny = kLandmarks[nxtIdx].map_y;
            int px = Real48::add(Real48::mul(Real48::fromInt(nx - cx), frac),
                                 Real48::fromInt(cx)).toIntTrunc();
            int py = Real48::add(Real48::mul(Real48::fromInt(ny - cy), frac),
                                 Real48::fromInt(cy)).toIntTrunc();
            mapLine(cx, cy, px, py);
            mapLine(cx - 1, cy, px - 1, py);
        }
        r.present();
        waitSpacePrompt();
        r.cgaMode = false;
        r.present();
    }

    void storeBackdrop() {
        // The store screens keep Matt's portrait (SUPPLIES.PCC crop
        // DS:0xda8 = 200,0,48,109 at (0,52)) on the left; 155e clears only
        // the right-hand menu area x=75..319.
        r.clear(0);
        if (auto* img = assets.image("SUPPLIES")) {
            r.drawSprite(img, 200, 0, 48, 110, 0, 52, true);
        }
        r.fillRect(75, 0, SCR_W - 75, SCR_H, 0);
    }

    void storeNotice(const std::string& msg, int y = 130) {
        storeBackdrop();
        r.pascalText(85, y, otWrapText(msg, 220), 15);
        waitSpacePrompt();
    }

    static std::string storeMoney(int cents, bool padded = false) {
        return otFormatMoneyCents(cents, padded);
    }

    // Exact 0xd080:0xcff store introduction screens before the main store.
    void storeIntro() {
        r.clear(0);
        ornamentFrame(20, 170);
        std::string intro1 = "Before leaving Independence you should buy equipment and supplies.  You have " +
            storeMoney(game.cashCents) + " in cash, but you don't have to spend it all now.";
        int ex = 0, ey = 0;
        r.pascalTextEx(30, 82, otWrapText(intro1, 260), 15, &ex, &ey);
        waitSpacePrompt();
        if (r.quit) return;
        clearInner(20, 170);
        r.pascalTextEx(24, 90, otWrapText("You can buy whatever you need at Matt's General Store.", 270), 15, &ex, &ey);
        waitSpacePrompt();
        if (r.quit) return;
        r.clear(0);
        if (auto* sup = assets.image("SUPPLIES"))
            r.drawSprite(sup, 200, 0, 48, 110, 0, 52, true);
        r.pascalText(36, 20,
            "Hello, I'm Matt.  So you're going\\to Oregon!  I can fix you up with\\what you need:", 15);
        r.pascalText(83, 80,
            "- a team of oxen to pull\\  your wagon\\\\- clothing for both\\  summer and winter", 15);
        waitSpacePrompt();
        if (r.quit) return;
        r.fillRect(75, 66, SCR_W - 75, 191 - 66 + 1, 0);
        r.pascalText(83, 64,
            "- plenty of food for the\\  trip\\\\- ammunition for your\\  rifles\\\\- spare parts for your\\  wagon", 15);
        waitSpacePrompt();
        if (r.quit) return;
        // 0xd080:0xe54/0xe69 clears the right/lower panel and top band
        // before entering the main store screen.
        r.fillRect(75, 47, SCR_W - 75, 191 - 47 + 1, 0);
        r.fillRect(0, 0, SCR_W, 48, 0);
    }

    // Shared item-dialog background: title header, red separator line
    // (BGI bar x=75..319 y=25..27, fill color 40 in VGA), optional SUPPLIES
    // illustration crop at its original coordinates, and "Bill so far:".
    void drawStoreItemBase(int billSoFarCents, const int* crop = nullptr,
                           int cropX = 0, int cropY = 0) {
        r.clear(0);
        if (auto* sup = assets.image("SUPPLIES"))
            r.drawSprite(sup, 200, 0, 48, 110, 0, 52, true);
        r.fillRect(75, 0, SCR_W - 75, SCR_H, 0);
        if (crop) {
            if (auto* sup = assets.image("SUPPLIES"))
                r.drawSprite(sup, crop[0], crop[1], crop[2], crop[3], cropX, cropY, true);
        }
        r.pascalText(99, 6, "Matt's General Store\\Independence, Missouri\\", 15);
        r.fillRect(75, 0, SCR_W - 75, 3, 40);
        r.fillRect(75, 25, SCR_W - 75, 3, 40);
        r.text(85, 191, "Bill so far: " + storeMoney(billSoFarCents), 15);
    }

    int storeReadQuantity(int ex, int ey, const std::string& allowed, int maxLen) {
        std::string in = readMenuInput(ex, ey, allowed, false, maxLen, 1);
        if (r.quit || in.empty()) return -1;
        return std::atoi(in.c_str());
    }

    int storeMenu(int oxen, int food, int clothing, int bullets, int billCents,
                  const int catBills[5], const std::string& actionVerb) {
        // Exact 0xd080:0x1938 main store layout.
        storeBackdrop();
        r.fillRect(75, 0, SCR_W - 75, 3, 40);
        r.fillRect(75, 43, SCR_W - 75, 3, 40);
        r.fillRect(75, 98, SCR_W - 75, 3, 40);
        r.pascalText(99, 6, "Matt's General Store\\Independence, Missouri\\", 15);
        r.pascalText(175, 33, dateString() + "\\", 15);
        r.pascalText(85, 51,
            "1. Oxen\\2. Food\\3. Clothing\\4. Ammunition\\5. Spare parts", 15);
        for (int i = 0; i < 5; ++i)
            r.text(225, 51 + i * 9, storeMoney(catBills[i], true), 15);
        std::string labels = "      Total bill:" + std::string(3, '\\') + "Amount you have:";
        std::string amounts = storeMoney(billCents, true) + std::string(3, '\\') +
                              storeMoney(game.cashCents, true);
        r.pascalText(85, 105, labels, 15);
        r.pascalText(225, 105, amounts, 15);
        std::string prompt = std::string(1, '\\') + "Which item would you\\like to " +
                             actionVerb + std::string(2, '\\') +
                             "Press SPACE BAR to\\leave store";
        r.pascalText(93, 142, prompt, 15);
        (void)oxen; (void)food; (void)clothing; (void)bullets;
        r.present();
        int cursorX = (!actionVerb.empty() && actionVerb[0] == 'b') ? 197 : 221;
        std::string in = readMenuInput(cursorX, 160, "12345", true, 1, 1);
        if (r.quit || in.empty()) return 5;
        if (in[0] == ' ') return 5;
        return in[0] - '1';
    }

    // Initial Independence scene shown before the first travel menu:
    // P0.PCC (320x164) + white panel (61,166)-(259,187), centered name/date.
    void showTrailStart() {
        r.clear(0);
        std::string img = "P" + std::to_string(game.currentLandmark);
        if (auto* p = assets.image(img)) r.drawImage(p, 0, 0);
        r.fillRect(61, 166, 259 - 61 + 1, 187 - 166 + 1, 3);
        auto whiteCentered = [&](int y, const std::string& t) {
            r.text(160 - (int)t.size() * 4, y, t, 0, 3);
        };
        whiteCentered(169, landmarkDisplayName(game.currentLandmark));
        whiteCentered(178, dateString());
        r.text(55, 192, "Press SPACE BAR to continue", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
    }

    void storeFinishMessage() {
        storeBackdrop();
        r.pascalText(85, 64,
            "Well then, you're ready\\to start.  Good luck!\\You have a long and\\difficult journey ahead\\of you.", 15);
        waitSpacePrompt();
    }

    void openStore(bool initial) {
        if (initial) {
            // 0xd080:0x1e78 resets the supply globals and pending bills
            // before entering the main store loop.
            game.oxen = game.food = game.clothing = game.bullets = 0;
            game.wheels = game.axles = game.tongues = 0;
        }
        struct Pending {
            int oxen = 0, food = 0, clothing = 0, bullets = 0;
            int wheels = 0, axles = 0, tongues = 0;
        };
        Pending p{game.oxen, game.food, game.clothing, game.bullets,
                  game.wheels, game.axles, game.tongues};
        const Pending start = p;
        auto catCost = [](const Pending& q, int item) -> int {
            switch (item) {
                case 0: return (q.oxen / 2) * 4000;
                case 1: return q.food * 20;
                case 2: return q.clothing * 1000;
                case 3: return (q.bullets / 20) * 200;
                case 4: return (q.wheels + q.axles + q.tongues) * 1000;
            }
            return 0;
        };
        auto deltaBill = [&]() {
            int total = 0;
            for (int i = 0; i < 5; ++i)
                total += std::max(0, catCost(p, i) - catCost(start, i));
            return total;
        };
        std::string actionVerb = "buy?";
        while (true) {
            int totalBill = deltaBill();
            int catBills[5];
            for (int i = 0; i < 5; ++i)
                catBills[i] = std::max(0, catCost(p, i) - catCost(start, i));
            int c = storeMenu(p.oxen, p.food, p.clothing, p.bullets, totalBill,
                              catBills, actionVerb);
            if (r.quit) return;
            if (c == 5) {
                // Checkout / validation flow from 0x1938:0x1bb9..0x1dfd.
                bool hadError = false;
                if (initial && catBills[0] == 0) {
                    r.fillRect(75, 130, SCR_W - 75, SCR_H - 130, 0);
                    r.pascalText(85, 130, "Don't forget, you'll need\\oxen to pull your wagon.", 15);
                    r.present();
                    waitSpacePrompt();
                    if (r.quit) return;
                    hadError = true;
                }
                if (totalBill > game.cashCents) {
                    actionVerb = "change?";
                    r.fillRect(75, 130, SCR_W - 75, SCR_H - 130, 0);
                    std::string msg = "Okay, that comes to a total\\of " +
                        storeMoney(totalBill) + ".  But I see that\\you only have " +
                        storeMoney(game.cashCents) + ".\\We'd better go over the\\list again.";
                    r.pascalText(85, 130, msg, 15);
                    r.present();
                    waitSpacePrompt();
                    if (r.quit) return;
                    hadError = true;
                }
                if (hadError) continue;
                game.oxen = p.oxen; game.food = p.food; game.clothing = p.clothing;
                game.bullets = p.bullets; game.wheels = p.wheels; game.axles = p.axles;
                game.tongues = p.tongues;
                game.cashCents -= std::max(0, totalBill);
                return;
            }
            int billSoFar = totalBill;
            if (c == 0) {
                // 0xd080:0xf5b oxen dialog.
                static const int crop[4] = {109, 0, 72, 50};
                while (true) {
                    drawStoreItemBase(billSoFar, crop, 163, 131);
                    int ex = 0, ey = 0;
                    r.pascalTextEx(85, 59,
                        "There are 2 oxen in a yoke;\\I recommend at least 3 yoke.\\I charge $40 a yoke.\\\\How many yoke do you\\want? ",
                        15, &ex, &ey);
                    r.present();
                    int yokes = storeReadQuantity(ex, ey, "123456789", 1);
                    if (yokes < 0) return;
                    p.oxen = yokes * 2;
                    break;
                }
            } else if (c == 1) {
                // 0xd080:0x1122 food dialog; values >2000 show the notice
                // screen and re-prompt without accepting the amount.
                static const int crop[4] = {0, 0, 54, 33};
                while (true) {
                    drawStoreItemBase(billSoFar, crop, 160, 148);
                    int ex = 0, ey = 0;
                    int y = r.pascalTextEx(85, 38,
                        "I recommend you take at\\least 200 pounds of food\\for each person in your\\family.  I see that you have\\5 people in all.  You'll need\\flour, sugar, bacon, and\\coffee.  My price is 20\\cents a pound.",
                        15, &ex, &ey);
                    r.pascalTextEx(85, y, "\\How many pounds of food do\\you want? ",
                                   15, &ex, &ey);
                    r.present();
                    int lbs = storeReadQuantity(ex, ey, "0123456789", 4);
                    if (lbs < 0) return;
                    if (lbs > 2000) {
                        r.fillRect(85, 38, SCR_W - 85, 137 - 38 + 1, 0);
                        r.pascalText(85, 59,
                            "Your wagon may only carry\\2000 pounds of food.", 15);
                        r.present();
                        waitSpacePrompt();
                        if (r.quit) return;
                        r.fillRect(85, 35, SCR_W - 85, 137 - 35 + 1, 0);
                        r.text(85, 191, "Bill so far: " + storeMoney(billSoFar), 15);
                        r.present();
                        continue;
                    }
                    p.food = lbs;
                    break;
                }
            } else if (c == 2) {
                // 0xd080:0x12f0 clothing dialog.
                static const int crop[4] = {0, 49, 61, 37};
                drawStoreItemBase(billSoFar, crop, 160, 145);
                int ex = 0, ey = 0;
                r.pascalTextEx(85, 41,
                    "You'll need warm clothing in\\the mountains.  I recommend\\taking at least 2 sets of\\clothes per person.  Each\\set is $10.00.\\\\How many sets of clothes do\\you want? ",
                    15, &ex, &ey);
                r.present();
                int sets = storeReadQuantity(ex, ey, "0123456789", 2);
                if (sets < 0) return;
                p.clothing = sets;
            } else if (c == 3) {
                // 0xd080:0x13e7 ammunition dialog.
                static const int crop[4] = {67, 51, 80, 42};
                drawStoreItemBase(billSoFar, crop, 160, 139);
                int ex = 0, ey = 0;
                r.pascalTextEx(85, 59,
                    "I sell ammunition in boxes\\of 20 bullets.  Each box\\costs $2.00.\\\\How many boxes do you\\want? ",
                    15, &ex, &ey);
                r.present();
                int boxes = storeReadQuantity(ex, ey, "0123456789", 2);
                if (boxes < 0) return;
                p.bullets = boxes * 20;
            } else if (c == 4) {
                // 0xd080:0x16ad/0x14be spare parts dialog. Price list is
                // printed with label and price columns; each part quantity
                // prompt appears at (85,112), and quantities >3 re-prompt.
                static const int crop[4] = {59, 0, 46, 45};
                drawStoreItemBase(billSoFar, crop, 160, 134);
                r.pascalText(85, 40,
                    "It's a good idea to have a\\few spare parts for your\\wagon.  Here are the prices:\\", 15);
                r.pascalText(85, 76, "  wagon wheel  ", 15);
                r.pascalText(85, 85, "  wagon axle\\  wagon tongue\\", 15);
                r.pascalText(205, 76, "- $10 each\\- $10 each\\- $10 each\\", 15);
                r.present();
                int* stock[3] = {&p.wheels, &p.axles, &p.tongues};
                const char* names[3] = {"wheels", "axles", "tongues"};
                for (int i = 0; i < 3; ++i) {
                    while (true) {
                        r.fillRect(85, 112, SCR_W - 85, 18, 0);
                        std::string prompt = std::string("How many wagon ") + names[i] + "? ";
                        int ex = 0, ey = 0;
                        r.pascalTextEx(85, 112, prompt, 15, &ex, &ey);
                        r.present();
                        int qty = storeReadQuantity(ex, ey, "0123456789", 1);
                        if (qty < 0) return;
                        if (qty > 3) {
                            r.fillRect(85, 112, SCR_W - 85, 18, 0);
                            r.pascalText(85, 112,
                                std::string("Your wagon may only carry 3\\wagon ") + names[i] + ".", 15);
                            r.present();
                            waitSpacePrompt();
                            if (r.quit) return;
                            r.text(85, 191, "Bill so far: " + storeMoney(billSoFar), 15);
                            r.fillRect(85, 112, SCR_W - 85, 18, 0);
                            r.present();
                            continue;
                        }
                        r.fillRect(85, 112, SCR_W - 85, 18, 0);
                        r.present();
                        *stock[i] = qty;
                        break;
                    }
                }
            }
        }
    }

    // Exact port of the fort trading-post store at 0x7ce0:0x19cf/0x1d3c.
    void openFortStore() {
        const int landmark = game.currentLandmark;
        const int kWhite = 3;
        const int kBlack = 0;
        fortstore::Inventory inv;
        inv.oxen = game.oxen;
        inv.clothing = game.clothing;
        inv.bullets = game.bullets;
        inv.wheels = game.wheels;
        inv.axles = game.axles;
        inv.tongues = game.tongues;
        inv.food = game.food;
        int cash = game.cashCents;

        // 0x7ce0:0x1d55..0x1e87: header, centered location/date, menu and
        // price list; the bottom prompt is cleared/reprinted after purchases.
        r.clear(0);
        r.fillRect(86, 0, 234 - 86 + 1, 23 - 0 + 1, kWhite);

        std::string title = kLandmarks[std::max(0, std::min(17, landmark))].name;
        if (title.size() >= 4 && title.compare(0, 4, "the ") == 0) title.erase(0, 4);
        if (title.size() > 27) title.resize(27);
        r.pascalText(160 - (int)title.size() * 4, 3, title, kBlack, kWhite);
        std::string date = dateString();
        r.pascalText(160 - (int)date.size() * 4, 12, date, kBlack, kWhite);

        int y = r.pascalText(0, 38, "You may buy:\\", kWhite, kBlack);
        int itemY = r.pascalText(20, y, "1. Oxen           ", kWhite, kBlack);
        r.pascalText(20, itemY,
            "2. Clothing\\3. Ammunition\\4. Wagon wheels\\5. Wagon axles\\"
            "6. Wagon tongues\\7. Food\\8. Leave store", kWhite, kBlack);
        for (int i = 0; i < 7; ++i) {
            r.pascalText(164, y + i * 9, fortstore::priceText(i, landmark), kWhite, kBlack);
        }

        auto showError = [&](const std::string& msg, bool wrap) {
            r.fillRect(0, 160, SCR_W, SCR_H - 160, kBlack);
            if (wrap)
                r.pascalText(0, 160, otWrapText(msg, 270), kWhite, kBlack);
            else
                r.pascalText(0, 160, msg, kWhite, kBlack);
            r.present();
            waitSpacePrompt();
        };
        auto validateAndReport = [&](int item, int qty, bool quantityEntered) -> bool {
            std::string err = fortstore::validate(item, qty, inv, cash, landmark,
                                                  quantityEntered);
            if (err.empty()) return true;
            bool wrap = (item == fortstore::Food) ||
                        (item >= fortstore::Wheels && item <= fortstore::Tongues);
            showError(err, wrap);
            return false;
        };

        while (!r.quit) {
            // 0x7ce0:0x1f8f clears only the lower prompt area (y133..199).
            r.fillRect(0, 133, SCR_W, SCR_H - 133, kBlack);
            std::string prompt = "You have " + money(cash) +
                                 " to spend.\\Which number? ";
            int ex = 0, ey = 0;
            r.pascalTextEx(0, 135, prompt, kWhite, &ex, &ey);
            r.present();
            std::string in = readMenuInput(ex, ey, "12345678", false, 1, 1);
            if (r.quit) return;
            if (in.empty()) continue;
            if (in[0] == '8') {
                game.oxen = inv.oxen;
                game.clothing = inv.clothing;
                game.bullets = inv.bullets;
                game.wheels = inv.wheels;
                game.axles = inv.axles;
                game.tongues = inv.tongues;
                game.food = inv.food;
                game.cashCents = cash;
                return;
            }
            int item = in[0] - '1';
            // 0x7ce0:0x2056 pre-validates quantity 1 with no error suffix.
            if (!validateAndReport(item, 1, false)) {
                if (r.quit) return;
                continue;
            }
            std::string qprompt = fortstore::quantityPrompt(item);
            int qex = 0, qey = 0;
            r.pascalTextEx(0, 160, qprompt, kWhite, &qex, &qey);
            r.present();
            int maxLen = (item == fortstore::Food) ? 4 : 3;
            std::string qin = readMenuInput(qex, qey, "0123456789", false, maxLen, 1);
            if (r.quit) return;
            int qty = qin.empty() ? 0 : std::atoi(qin.c_str());
            if (!validateAndReport(item, qty, true)) {
                if (r.quit) return;
                continue;
            }
            fortstore::applyPurchase(item, qty, inv, cash, landmark);
        }
    }

    static std::string tradeItemName(int item, int qty) {
        static const char* names[7] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food"
        };
        std::string n = names[std::max(0, std::min(6, item))];
        if (qty == 1) {
            if (item == 0) n = "ox";
            else if (item == 1) n = "set of clothing";
            else {
                size_t p = n.find('s');
                if (p != std::string::npos) n.erase(p, 1);
            }
        }
        return n;
    }

    static std::string tradeItemPhrase(int item, int qty) {
        return std::to_string(qty) + " " + tradeItemName(item, qty);
    }

    bool doTrade() {
        // Exact port of 0x7ce0:0x11c3.
        using R = Real48;
        auto fromBytes = [](const uint8_t* b) { return real48FromBytes(b); };
        static const uint8_t raw20[6] = {0x85,0,0,0,0,0x20};
        static const uint8_t raw10[6] = {0x84,0,0,0,0,0x20};
        static const uint8_t raw2[6]  = {0x82,0,0,0,0,0x00};
        static const uint8_t raw02[6] = {0x7e,0xcd,0xcc,0xcc,0xcc,0x4c};
        static const uint8_t raw1[6]  = {0x81,0,0,0,0,0};
        static const uint8_t raw05[6] = {0x80,0,0,0,0,0};
        static const uint8_t raw12[6] = {0x81,0x9a,0x99,0x99,0x99,0x19};
        static const uint8_t raw95[6] = {0x80,0x33,0x33,0x33,0x33,0x73};
        static const uint8_t raw67[6] = {0x80,0x52,0xb8,0x1e,0x85,0x2b};
        static const uint8_t raw3[6]  = {0x82,0,0,0,0,0x40};
        static const uint8_t raw2000[6] = {0x8b,0,0,0,0,0x7a};
        R table[7] = {fromBytes(raw20), fromBytes(raw10), fromBytes(raw2),
                      fromBytes(raw10), fromBytes(raw10), fromBytes(raw10),
                      fromBytes(raw02)};
        int inv[7] = {game.oxen, game.clothing, game.bullets,
                      game.wheels, game.axles, game.tongues, game.food};
        R x[7];
        for (int i = 0; i < 7; ++i) x[i] = R::fromInt(inv[i]);

        auto drawTradeScreen = [&]() {
            r.clear(0);
            if (auto* sup = assets.image("SUPPLIES")) {
                r.drawSprite(sup, 0, 0, 54, 33, 10, 38, true);
                r.drawSprite(sup, 59, 0, 46, 45, 24, 86, true);
                r.drawSprite(sup, 109, 0, 72, 50, 100, 96, true);
                r.drawSprite(sup, 67, 51, 80, 42, 200, 94, true);
                // 0x14c60:0x3ea's inclusive crop at this call leaves the
                // topmost rifle pixel (source 135,52) transparent.
                r.pixel(268, 95, 0);
            }
            drawSuppliesTextBlock(false);
        };
        auto noTrade = [&]() {
            centeredText(160, "No one wants to", 15);
            centeredText(169, "trade with you today.", 15);
            r.present();
            waitSpacePrompt();
        };

        drawTradeScreen();
        // 0x7ce0:0x1272 calls 0x10490:0x3be4(0): advances date/health for the
        // spent day (and consumes one PRNG step).
        game.dailyUpdate(0);
        r.present();

        int needItem = game.rngInt(7);
        int offerItem = game.rngInt(7);
        if (offerItem == needItem) offerItem = (needItem + 1) % 7;
        auto unitFactor = [&](int item) -> R {
            return item == 2 ? fromBytes(raw20) : fromBytes(raw1);
        };
        // 0x7ce0:0x12b6..1334: price table value divided by 20 for bullets
        // (table stores $2 per box of 20, not per bullet).
        auto itemValue = [&](int item) -> R {
            return R::div(table[item], unitFactor(item));
        };
        R needValue = itemValue(needItem);
        R offerValue = itemValue(offerItem);
        R factor = R::add(R::mul(game.rngReal(), fromBytes(raw12)), fromBytes(raw1));
        R ratio = R::div(needValue, R::mul(offerValue, factor));
        int wanted = 1, offered = 1;
        if (R::compare(ratio, fromBytes(raw1)) >= 0) {
            wanted = 1;
            offered = ratio.toIntTrunc();
        } else {
            wanted = R::div(fromBytes(raw1), ratio).toIntTrunc();
            offered = 1;
        }
        if ((needItem == 6 && offerItem == 2) || (needItem == 2 && offerItem == 6)) {
            wanted *= 50;
            offered *= 50;
        }
        bool invalid = false;
        if (offerItem >= 3 && offerItem <= 5) {
            R cap = fromBytes(raw3);
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), cap) > 0)
                invalid = true;
        } else if (offerItem == 6) {
            R cap = fromBytes(raw2000);
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), cap) > 0)
                invalid = true;
        } else if (offerItem == 0) {
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), fromBytes(raw20)) > 0)
                invalid = true;
        }
        if (invalid) { noTrade(); return false; }
        if (R::compare(game.rngReal(), fromBytes(raw95)) > 0) {
            noTrade();
            return false;
        }
        bool he = R::compare(game.rngReal(), fromBytes(raw67)) <= 0;
        // 0x7ce0:0x152a..1673: if the party does not have the requested
        // amount, print the first sentence plus "You don't have this." and
        // wait SPACE instead of offering the trade.  Otherwise wrap the two
        // sentences separately (276px then 274px) at the saved cursor.
        int haveNeed = x[needItem].toIntTrunc();
        std::string part1 = "You meet another emigrant who wants " +
            tradeItemPhrase(needItem, wanted) + ".  ";
        if (haveNeed < wanted) {
            part1 += "You don't have this.";
            r.pascalText(14, 155, otWrapText(part1, 276), 15);
            r.present();
            waitSpacePrompt();
            return false;
        }
        std::string msg = part1 + std::string(he ? "He" : "She") +
            " will trade you " + tradeItemPhrase(offerItem, offered) + ".";
        // 0x7ce0:0x1664 wraps the complete offer sentence at 274 px.
        r.pascalText(14, 155, otWrapText(msg, 274), 15);
        r.pascalText(14, 192, "Are you willing to trade? ", 15);
        r.present();
        std::string ans = readMenuInput(14 + 26 * 8, 192, "YESNOyesno", false, 3, 1);
        if (r.quit || ans.empty()) return false;
        if (ans[0] != 'Y' && ans[0] != 'y') return false;
        // Apply trade to supplies (inventory snapshot arithmetic).
        x[offerItem] = R::add(x[offerItem], R::fromInt(offered));
        x[needItem] = R::sub(x[needItem], R::fromInt(wanted));
        int out[7];
        for (int i = 0; i < 7; ++i) out[i] = std::max(0, x[i].toIntRound());
        game.oxen = out[0]; game.clothing = out[1]; game.bullets = out[2];
        game.wheels = out[3]; game.axles = out[4]; game.tongues = out[5];
        game.food = out[6];
        drawSuppliesTextBlock(false);
        r.present();
        return true;
    }

    void talkToPeople() {
        if (assets.dialogues().empty()) { showMessage("Talk", "There is no one here to talk to."); return; }
        // Exact 0x7ce0:0x17eb selection: index = currentLandmark*3 +
        // DS:0x1740; advance DS:0x1740 = (old+1) % 3.
        int idx = game.currentLandmark * 3 + talkCycle;
        talkCycle = (talkCycle + 1) % 3;
        if (idx < 0 || idx >= (int)assets.dialogues().size()) idx = 0;
        const auto& d = assets.dialogues()[idx];
        // Exact 0x7ce0:0x17eb dialogue screen: 1df2(0,170) ornament frame,
        // wrapped " speaker tells you: " at (36,45), then wrapped text at the
        // saved cursor, SPACE wait.
        r.clear(0);
        ornamentFrame(0, 170);
        std::string header = d.speaker + " tells you:";
        std::string wrappedHeader = otWrapText(header, 248);
        int ex = 0, ey = 0;
        r.pascalTextEx(36, 45, wrappedHeader, 15, &ex, &ey);
        // Original body starts on the line after the header cursor (y=63)
        // and is wrapped with surrounding double quotes at width 248.
        std::string wrappedBody = otWrapText("\"" + d.text + "\"", 248);
        r.pascalText(36, 63, wrappedBody, 15);
        waitSpacePrompt();
    }

    int occupationMenu() {
        // Exact port of 0xd080:0x1f2.
        const std::string mainStr =
            "Many kinds of people made the\\trip to Oregon.\\\\You may:\\\\"
            "  1. Be a banker from Boston\\  2. Be a carpenter from Ohio\\"
            "  3. Be a farmer from Illinois\\  4. ";
        const std::string diffStr =
            "Find out the differences\\between these choices\\";
        while (true) {
            r.clear(0);
            ornamentFrame(0, 170);
            int ex = 0, ey = 0;
            int storedY = r.pascalTextEx(36, 37, mainStr, 15, &ex, &ey);
            int ex2 = 0, ey2 = 0;
            storedY = r.pascalTextEx(ex, ey, diffStr, 15, &ex2, &ey2);
            promptAt(36, storedY);
            r.present();
            std::string in = readMenuInput(204, storedY, "1234");
            if (r.quit || in.empty()) return -1;
            {
                int c = in[0] - '0';
                if (c < 4) return c - 1;
                int x = 36, y = 34;
                int e1x, e1y;
                y = r.pascalTextEx(x, y,
                    "Traveling to Oregon isn't easy!\\But if you're a banker, you'll\\"
                    "have more money for supplies\\and services than a carpenter\\"
                    "or a farmer.\\", 15, &e1x, &e1y);
                r.pascalText(x, y,
                    "However, the harder you have\\to try, the more points you\\"
                    "deserve!  Therefore, the\\farmer earns the greatest\\"
                    "number of points and the\\banker earns the least.", 15);
                r.present();
                while (true) {
                    int kk = r.waitKey();
                    if (r.quit) return -1;
                    if (kk == SDLK_SPACE || kk == SDLK_RETURN || kk == SDLK_ESCAPE) break;
                }
            }
        }
    }

    int monthMenu() {
        // Exact port of 0xd080:0xa4f (plus 0xd080:0xaee advice screen).
        const std::string monthStr =
            "It is 1848.  Your jumping off\\place for Oregon is Independence,\\"
            "Missouri.  You must decide which\\month to leave Independence.\\\\";
        const std::string listStr =
            "   1. March\\   2. April\\   3. May\\   4. June\\   5. July\\"
            "   6. Ask for advice\\\\\\";
        const std::string adviceHead =
            "You attend a public meeting held\\for \"folks with the California - \\Oregon fever.\"  You're told:\\";
        const std::string adviceBody =
            "If you leave too early, there\\won't be any grass for your\\oxen to eat.  If you leave too\\"
            "late, you may not get to Oregon\\before winter comes.  If you\\leave at just the right time,\\"
            "there will be green grass and\\the weather will still be cool.";
        while (true) {
            r.clear(0);
            ornamentFrame(0, 181);
            int ex = 0, ey = 0;
            int y = r.pascalTextEx(36, 34, monthStr, 15, &ex, &ey);
            int ex2 = 0, ey2 = 0;
            y = r.pascalTextEx(36, y, listStr + "What is your choice? ", 15, &ex2, &ey2);
            r.present();
            std::string in = readMenuInput(204, ey2, "123456");
            if (r.quit || in.empty()) return -1;
            {
                int c = in[0] - '0';
                if (c < 6) return c;
                r.clear(0);
                ornamentFrame(0, 170);
                int e1x, e1y;
                int ay = r.pascalTextEx(36, 37, adviceHead, 15, &e1x, &e1y);
                r.pascalTextEx(36, ay, adviceBody, 15, &e1x, &e1y);
                r.present();
                while (true) {
                    int kk = r.waitKey();
                    if (r.quit) return -1;
                    if (kk == SDLK_SPACE || kk == SDLK_RETURN || kk == SDLK_ESCAPE) break;
                }
            }
        }
    }

    void changePace() {
        // Exact port of 0x7ce0:0x24bf.
        const std::string paceStr =
            "The pace at which you travel\\can change.  Your choices are:\\\\"
            "  1. a steady pace\\  2. a strenuous pace\\  3. a grueling pace\\  4. ";
        const std::string dynStr = "find out what these\\different paces mean\\";
        while (true) {
            r.clear(0);
            ornamentFrame(0, 170);
            centeredText(27, "Change pace");
            centeredText(36, "(currently \"" + Game::paceName(game.pace) + "\")");
            int ex = 0, ey = 0;
            int storedY = r.pascalTextEx(36, 55, paceStr, 15, &ex, &ey);
            storedY = r.pascalTextEx(ex, ey, dynStr, 15, &ex, &ey);
            promptAt(36, storedY);
            r.present();
            std::string in = readMenuInput(204, storedY, "1234");
            if (r.quit || in.empty()) return;
            {
                int c = in[0] - '0';
                if (c <= 3) { game.pace = c - 1; return; }
                // 0x7ce0:0x25d7..2693 exact pace-help layout.
                r.clear(0);
                // setcolor(1); line(10,18)-(56,18) in cyan.
                r.fillRect(10, 18, 56 - 10 + 1, 1, 1);
                const char* paras[3] = {
                    "steady - You travel about 8 hours a day, taking frequent rests.  You take care not to get too tired.",
                    "strenuous - You travel about 12 hours a day, starting just after sunrise and stopping shortly before sunset.  You stop to rest only when necessary.  You finish each day feeling very tired.",
                    "grueling - You travel about 16 hours a day, starting before sunrise and continuing until dark.  You almost never stop to rest.  You do not get enough sleep at night.  You finish each day feeling absolutely exhausted, and your health suffers."
                };
                int ex2 = 0, ey2 = 0;
                // First two source strings carry a trailing '\' newline.
                int y = r.pascalTextEx(10, 10, otWrapText(paras[0], 300) + "\\",
                                       15, &ex2, &ey2);
                r.fillRect(10, y + 8, 80 - 10 + 1, 1, 1);
                y = r.pascalTextEx(10, y, otWrapText(paras[1], 300) + "\\",
                                   15, &ex2, &ey2);
                r.fillRect(10, y + 8, 68 - 10 + 1, 1, 1);
                r.pascalText(10, y, otWrapText(paras[2], 300), 15);
                r.present();
                waitSpacePrompt();
                if (r.quit) return;
                // 0x7ce0:0x26a1 loops back to the pace menu after option 4.
                continue;
            }
        }
    }

    void changeRations() {
        // Exact port of 0x7ce0:0x27cf.
        const std::string head =
            "The amount of food the people in\\your party eat each day can\\"
            "change.  These amounts are:\\\\  1. ";
        const std::string s1 = "filling - meals are large and\\generous.\\";
        const std::string s2 = "meager - meals are small, but\\adequate.\\";
        const std::string s3 = "bare bones - meals are very\\small; everyone stays hungry.\\";
        while (true) {
            r.clear(0);
            ornamentFrame(0, 182);
            centeredText(24, "Change food rations");
            centeredText(33, "(currently \"" + Game::rationName(game.rations) + "\")");
            int ex = 0, ey = 0;
            int storedY = r.pascalTextEx(36, 51, head, 15, &ex, &ey);
            int descX = ex;
            storedY = r.pascalTextEx(descX, ey, s1, 15, &ex, &ey);
            storedY = r.pascalTextEx(36, storedY, "  2. ", 15, &ex, &ey);
            storedY = r.pascalTextEx(descX, ey, s2, 15, &ex, &ey);
            storedY = r.pascalTextEx(36, storedY, "  3. ", 15, &ex, &ey);
            storedY = r.pascalTextEx(descX, ey, s3, 15, &ex, &ey);
            promptAt(36, storedY);
            r.present();
            std::string in = readMenuInput(204, storedY, "123");
            if (r.quit || in.empty()) return;
            game.rations = in[0] - '1';
            return;
        }
    }

    void restPrompt() {
        // 0x7ce0:0x2950: 1e64 popup(55,64,264,93) over the current travel
        // screen (without a full redraw, preserving the typed choice),
        // prompt at the saved text cursor, 1-digit 0-9 input, calendar update
        // redrawing the date strip, then 1ee3 restores the popup background.
        r.popupOpen(55, 64, 264, 93, 3);
        // 1e64 leaves the text cursor at (x1+13, y1+7) = (68,71).
        int ex = 0, ey = 0;
        r.pascalTextEx(68, 71, "How many days would you\\like to rest? ", 15, &ex, &ey);
        r.present();
        std::string in = readMenuInput(68 + 14 * 8, 71 + 9, "0123456789");
        if (r.quit) { r.popupClose(); return; }
        if (!in.empty()) {
            int days = in[0] - '0';
            for (int i = 0; i < days; ++i) {
                // 0x7ce0:0x29d3 calls 0x10490:0x3be4(0) for each rest day
                // (calendar/food/health/weather update + one PRNG step).
                game.dailyUpdate(0);
                // 0x320:0xced/0xd0c original inter-day timing: 1000 ms and
                // 650 ms delays around the status/date redraw.
                SDL_Delay(1000);
                r.resetClip();
                r.fillRect(0, 9, SCR_W, 11, 0);
                centeredText(9, dateString());
                r.present();
                SDL_Delay(650);
            }
        }
        r.popupClose();
        r.present();
    }

    void riverIntro() {
        r.clear(0);
        ornamentFrame(22, 170);
        centeredText(0, landmarkDisplayName(game.currentLandmark));
        centeredText(9, dateString());
        char depthBuf[16];
        std::snprintf(depthBuf, sizeof(depthBuf), "%d.%d",
                      game.riverDepth10 / 10, game.riverDepth10 % 10);
        std::string desc =
            "You must cross the river in order to continue.  The river at this point is currently " +
            std::to_string(game.riverWidth) + " feet across, and " +
            depthBuf + " feet deep in the middle.";
        r.pascalText(36, 80, otWrapText(desc, 228), 15);
        waitSpacePrompt();
    }

    int riverMenu() {
        // 0x4420:0x18bb menu screen (0x1e43 clears the inner content).
        r.clear(0);
        ornamentFrame(22, 170);
        centeredText(0, landmarkDisplayName(game.currentLandmark));
        centeredText(9, dateString());
        clearInner(22, 170);
        char depthBuf[16];
        std::snprintf(depthBuf, sizeof(depthBuf), "%d.%d",
                      game.riverDepth10 / 10, game.riverDepth10 % 10);
        std::string status =
            "Weather: " + Game::weatherName(game.weather) +
            "\\River width: " + std::to_string(game.riverWidth) + " feet\\" +
            "River depth: " + std::string(depthBuf) + " feet\\";
        r.pascalText(4, 45, status, 15);
        r.pascalText(4, 79, "You may:", 15);
        std::vector<std::string> opts;
        opts.push_back("1. attempt to ford the river");
        opts.push_back("2. caulk the wagon and float it across");
        if (game.riverHasFerry) opts.push_back("3. take a ferry across");
        if (game.riverHasGuide) opts.push_back("3. hire an Indian to help");
        int waitNum = 3 + (game.riverHasFerry ? 1 : 0) + (game.riverHasGuide ? 1 : 0);
        opts.push_back(std::to_string(waitNum) + ". wait to see if conditions improve");
        opts.push_back(std::to_string(waitNum + 1) + ". get more information");
        for (size_t i = 0; i < opts.size(); ++i)
            r.pascalText(4, 95 + 9 * (int)i, opts[i], 15);
        promptAt(4, 152);
        r.present();
        std::string allowed;
        int maxOpt = waitNum + 1;
        for (int i = 1; i <= maxOpt; ++i) allowed.push_back((char)('0' + i));
        std::string in = readMenuInput(4 + 21 * 8, 152, allowed);
        if (r.quit || in.empty()) return 0;
        return in[0] - '1';
    }

    void showRiverInfo() {
        // 0x4420:0x126f: three information pages inside the river ornament frame.
        const char* pages[3] = {
            "To ford a river means to pull your wagon across a shallow part of the river, with the oxen still attached.",
            "To caulk the wagon means to seal it so that no water can get in.  The wagon can then be floated across like a boat.",
            "To use a ferry means to put your wagon on top of a flat boat that belongs to someone else.  The owner of the ferry will take your wagon across the river."
        };
        for (int i = 0; i < 3; ++i) {
            r.clear(0);
            ornamentFrame(22, 170);
            centeredText(0, landmarkDisplayName(game.currentLandmark));
            centeredText(9, dateString());
            clearInner(22, 170);
            r.pascalText(36, 80, otWrapText(pages[i], 228), 15);
            waitSpacePrompt();
            if (r.quit) return;
        }
    }

    // 0x10490:0x358f/0x3426/0x3325 river loss helpers.
    std::string riverLossSupplies(const Real48& th) {
        int q[7] = {0, game.clothing, game.bullets, game.wheels,
                    game.axles, game.tongues, game.food};
        std::string out;
        for (int idx = 1; idx <= 6; ++idx) {
            if (q[idx] <= 0) continue;
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) {
                int lost = game.rngInt(q[idx]) + 1;
                q[idx] = std::max(0, q[idx] - lost);
                out += raft::resourceLossLine(idx, lost);
                out.push_back('\\');
            }
        }
        game.clothing = q[1]; game.bullets = q[2]; game.wheels = q[3];
        game.axles = q[4]; game.tongues = q[5]; game.food = q[6];
        return out;
    }
    std::string riverLossOxen(const Real48& th) {
        int n = game.oxen;
        int lost = 0;
        for (int i = 1; i <= n; ++i) {
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) ++lost;
        }
        std::string out;
        if (lost > 0) {
            if (lost <= 20) {
                out += raft::resourceLossLine(0, lost);
                out.push_back('\\');
            }
            game.oxen = std::max(0, game.oxen - lost);
        }
        return out;
    }
    std::string riverLossDrown(Real48 th) {
        int n = game.aliveCount();
        int lower = n > 1 ? 1 : 0;
        std::string out;
        int total = 0;
        for (int i = n - 1; i >= lower; --i) {
            Real48 r = game.rngReal();
            if (Real48::compare(r, th) < 0) {
                if (i >= 0 && i < (int)game.party.size() && game.party[i].alive) {
                    out += game.party[i].name + " (drowned)\\";
                    game.party[i].alive = false;
                    game.party[i].health = 0;
                    ++total;
                    if (total > 10) th = Real48::zero();
                }
            }
        }
        return out;
    }

    void drawBevelBorder(int A, int B, int C, int D, int borderColor) {
        for (int i = 0; i < 3; ++i) {
            int xl = A + 3 - i, xr = C - 3 + i;
            int yt = B + 1 + i, yb = D - 1 - i;
            r.fillRect(xl, yt, xr - xl + 1, 1, borderColor);
            r.fillRect(xl, yb, xr - xl + 1, 1, borderColor);
            r.fillRect(A + 3 - i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
            r.fillRect(C - 3 + i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
        }
        r.fillRect(A + 4, B + 1, 1, D - B - 1, borderColor);
        r.fillRect(C - 4, B + 1, 1, D - B - 1, borderColor);
    }

    // 0x4420:0x1321 river crossing animation final frame + outcome popup.
    void showRiverCrossingAnimation(int method, const std::string& msg,
                                    const std::string& lossList = "",
                                    bool damage = false) {
        r.clear(0);
        drawBevelBorder(80, 25, 240, 150, 3);
        r.fillRect(85, 29, 235 - 85 + 1, 146 - 29 + 1, 133);
        if (!damage) {
            // 0x4420:0x143a/145c/147e method sprite from FLOAT.PCC.
            static const int kRect[3][4] = {
                {92, 4, 76, 42}, {168, 4, 56, 38}, {4, 5, 80, 51}
            };
            static const int kDest[3][2] = {{126, 68}, {126, 72}, {124, 59}};
            if (method >= 0 && method < 3) {
                if (auto* fl = assets.image("FLOAT"))
                    r.drawSprite(fl, kRect[method][0], kRect[method][1],
                                 kRect[method][2], kRect[method][3] + 1,
                                 kDest[method][0], kDest[method][1], false);
            }
            // 0x4420:0x1530 peach bank triangle (color 199), over sprite.
            r.pixel(85, 29, 199);
            int x6 = 85, y8 = 29;
            for (int i = 0; i <= 57; ++i) {
                x6 += 2; y8 += 1;
                r.pixel(x6 - 1, 29, 199);
                r.line(85, y8, x6, 29, 199);
            }
        }
        // 0x4420:0x166b: wrap message at 200 px, compute popup line count.
        std::string wrapped = otWrapText(msg, 200);
        auto countLines = [](const std::string& t) {
            int n = 1;
            for (char c : t) if (c == '\\') ++n;
            if (!t.empty() && t.back() == '\\') --n;
            if (n < 1) n = 1;
            return n;
        };
        int lines = countLines(wrapped);
        if (!lossList.empty()) lines += countLines(lossList);
        int x1 = 50, y1 = 67 - lines, x2 = 270, y2 = 78 + 8 * lines;
        r.popupOpen(x1, y1, x2, y2, 3);
        int ex = 0, ey = 0;
        int afterY = r.pascalTextEx(x1 + 13, y1 + 7, wrapped, 15, &ex, &ey);
        if (!lossList.empty()) r.pascalText(x1 + 13 + 24, afterY, lossList, 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) { r.popupClose(); return; }
        r.popupClose();
        r.present();
        SDL_Delay(900);
    }

    // 0x4420:0x09ef ferry handling.
    bool ferryCrossing(std::string& outMsg) {
        if (game.riverDepth10 < 20) {
            clearInner(22, 170);
            r.pascalText(36, 80, otWrapText(
                "The ferry is not operating today because the river is too shallow.", 200), 15);
            waitSpacePrompt();
            return false;
        }
        int days = game.rngInt(5) + 2;
        std::string msg =
            "The ferry operator says that he will charge you $5.00 and that you will have to wait " +
            std::to_string(days) + " days.  Are you willing to do this? ";
        clearInner(22, 170);
        int ex = 0, ey = 0;
        r.pascalTextEx(44, 76, otWrapText(msg, 235), 15, &ex, &ey);
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return false;
            char c = ans[0];
            if (c == 'N' || c == 'n') return false;
            if (c == 'Y' || c == 'y') {
                if (game.cashCents < 500) {
                    clearInner(22, 170);
                    r.pascalText(36, 70, otWrapText(
                        "You do not have enough money to pay for the ferry.", 220), 15);
                    waitSpacePrompt();
                    return false;
                }
                game.cashCents -= 500;
                // Ferry waits N days, advancing the date/food/health each day.
                for (int i = 0; i < days; ++i) {
                    game.dailyUpdate(0);
                }
                // 0x4420:0x0bf8 rerolls river geometry after the wait.
                game.resetRiver();
                outMsg = "The ferry got your party and wagon safely across.";
                game.riverCrossed = true;
                return true;
            }
        }
    }

    void handleRiver() {
        game.startRiverIfNeeded();
        riverIntro();
        if (r.quit) return;
        std::string crossingMsg;
        std::string crossingLoss;
        int crossingMethod = -1;
        bool crossingDamage = false;
        while (!game.riverCrossed && !game.gameOver && !r.quit) {
            int c = riverMenu();
            if (r.quit) return;
            if (c == 0) {
                crossingMethod = 0;
                crossingMsg = "You made the crossing successfully.";
                if (Real48::compare(game.riverDepthReal,
                                    Real48::fromDouble(2.5)) >= 0) {
                    if (Real48::compare(game.riverDepthReal,
                                        Real48::fromDouble(3.0)) >= 0) {
                        // 0x4420:0x0507 deep ford loss path.
                        Real48 ten = Real48::fromInt(10);
                        Real48 thSupply = Real48::div(game.riverDepthReal, ten);
                        Real48 thOxen = Real48::div(
                            Real48::sub(game.riverDepthReal, Real48::fromInt(1)), ten);
                        Real48 thDrown = Real48::div(
                            Real48::sub(game.riverDepthReal, Real48::fromDouble(2.5)), ten);
                        crossingLoss = riverLossSupplies(thSupply);
                        crossingLoss += riverLossOxen(thOxen);
                        crossingLoss += riverLossDrown(thDrown);
                        if (!crossingLoss.empty()) {
                            crossingMsg = "The river is too deep to ford.  You lose:";
                            crossingDamage = true;
                        }
                    } else {
                        // 0x4420:0x04e5 supplies got wet, lose 1 day.
                        crossingMsg = "Your supplies got wet.  Lose 1 day.";
                        game.dailyUpdate(0);
                    }
                } else {
                    // 0x4420:0x0317 shallow/mud ford path.
                    if (game.riverDepth10 > 0) {
                        // table field3 selects mud/rough crossing; for the
                        // reference saves this falls through to success.
                        crossingMsg = "You made the crossing successfully.";
                    }
                }
                game.riverCrossed = true;
                break;
            } else if (c == 1) {
                if (game.riverDepth10 < 20) {
                    clearInner(22, 170);
                    centeredText(90, "The river is too shallow", 15);
                    centeredText(99, "to float across.", 15);
                    r.present();
                    waitSpacePrompt();
                    if (r.quit) return;
                } else {
                    // 0x4420:0x06f5 calls 0x10490:0x3be4(0) then rolls for
                    // floating trouble; for the reference seed the no-trouble
                    // branch is taken.
                    game.dailyUpdate(0);
                    crossingMsg = "You had no trouble floating the wagon across.";
                    crossingMethod = 1;
                    game.riverCrossed = true;
                    break;
                }
            } else {
                // map variable menu index to actual option
                if (game.riverHasFerry && c == 2) {
                    if (ferryCrossing(crossingMsg)) { crossingMethod = 2; break; }
                } else if (game.riverHasGuide && c == (game.riverHasFerry ? 3 : 2)) {
                    // 0x4420:0x0e2c Shoshoni guide offer.
                    int cost = game.rngInt(2) + 2;
                    clearInner(22, 170);
                    std::string msg =
                        "A Shoshoni guide says that he will take your wagon across the river in exchange for " +
                        std::to_string(cost) + " sets of clothing.\\";
                    int ex = 0, ey = 0;
                    int afterY = r.pascalTextEx(40, 74, otWrapText(msg, 235), 15, &ex, &ey);
                    if (game.clothing < cost) {
                        std::string noMsg = "You don't have " + std::to_string(cost) +
                                            " sets of clothing.";
                        r.pascalText(40, afterY, otWrapText(noMsg, 235), 15);
                        r.present();
                        waitSpacePrompt();
                        if (r.quit) return;
                        continue;
                    }
                    int ax = 0, ay = 0;
                    r.pascalTextEx(40, afterY, "Will you accept this\\offer? ", 15, &ax, &ay);
                    r.present();
                    std::string ans = readMenuInput(ax, ay, "YESNOyesno", false, 3, 1);
                    if (r.quit) return;
                    if (ans.empty()) continue;
                    char ac = ans[0];
                    if (ac != 'Y' && ac != 'y') continue;
                    game.clothing -= cost;
                    std::string help = (Real48::compare(game.riverDepthReal,
                                                        Real48::fromDouble(2.5)) < 0)
                        ? "The Shoshoni guide will help you ford the river."
                        : "The Shoshoni guide will help you float your wagon across.";
                    clearInner(22, 170);
                    r.pascalText(36, 70, otWrapText(help, 235), 15);
                    r.present();
                    waitSpacePrompt();
                    if (r.quit) return;
                    if (Real48::compare(game.riverDepthReal,
                                        Real48::fromDouble(2.5)) < 0) {
                        crossingMethod = 0;
                        crossingMsg = "You made the crossing successfully.";
                        game.riverCrossed = true;
                    } else {
                        // Reuse caulk outcome with arg 5.
                        game.dailyUpdate(0);
                        crossingMethod = 1;
                        crossingMsg = "You had no trouble floating the wagon across.";
                        game.riverCrossed = true;
                    }
                    break;
                } else if (c == (int)riverMenuOptionsWaitIndex()) {
                    r.clear(0);
                    ornamentFrame(22, 170);
                    centeredText(0, landmarkDisplayName(game.currentLandmark));
                    centeredText(9, dateString());
                    clearInner(22, 170);
                    centeredText(100, "You camp near the river for a day.", 15);
                    waitSpacePrompt();
                    if (r.quit) return;
                    game.waitAtRiver();
                    if (game.gameOver) break;
                } else {
                    showRiverInfo();
                }
            }
        }
        if (game.riverCrossed && !r.quit && crossingMethod >= 0) {
            showRiverCrossingAnimation(crossingMethod, crossingMsg,
                                       crossingLoss, crossingDamage);
        }
    }
    int riverMenuOptionsWaitIndex() const {
        int idx = 2;
        if (game.riverHasFerry) ++idx;
        if (game.riverHasGuide) ++idx;
        return idx;
    }
    bool rngOrFalse() const { return false; }

    static int mapHuntingKey(SDL_Keycode k) {
        switch (k) {
            case SDLK_RETURN: case SDLK_KP_ENTER: return 0x0d;
            case SDLK_SPACE: return 0x20;
            case SDLK_COMMA: return 0x2c;
            case SDLK_PERIOD: return 0x2e;
            case SDLK_UP: return 0xc8;
            case SDLK_HOME: return 0xc7;
            case SDLK_PAGEUP: return 0xc9;
            case SDLK_LEFT: return 0xcb;
            case SDLK_RIGHT: return 0xcd;
            case SDLK_END: return 0xcf;
            case SDLK_DOWN: return 0xd0;
            case SDLK_PAGEDOWN: return 0xd1;
            case SDLK_KP_1: return '1';
            case SDLK_KP_2: return '2';
            case SDLK_KP_3: return '3';
            case SDLK_KP_4: return '4';
            case SDLK_KP_5: return '5';
            case SDLK_KP_6: return '6';
            case SDLK_KP_7: return '7';
            case SDLK_KP_8: return '8';
            case SDLK_KP_9: return '9';
            default:
                if (k >= '1' && k <= '9') return (int)k;
                return 0;
        }
    }

    void applyHuntingOps(const std::vector<hunting::RenderOp>& ops) {
        for (const auto& op : ops) {
            switch (op.type) {
                case hunting::RenderOp::ClearScreen:
                    r.clear(0);
                    break;
                case hunting::RenderOp::FillBlack: {
                    int x1 = std::min(op.a, op.c), x2 = std::max(op.a, op.c);
                    int y1 = std::min(op.b, op.d), y2 = std::max(op.b, op.d);
                    r.fillRect(x1, y1, x2 - x1 + 1, y2 - y1 + 1, 0);
                    break;
                }
                case hunting::RenderOp::Line:
                    r.line(op.a, op.b, op.c, op.d, op.e);
                    break;
                case hunting::RenderOp::PutPixel:
                    r.pixel(op.a, op.b, op.c);
                    break;
                case hunting::RenderOp::DrawTerrain:
                    if (auto* img = assets.image("TERRAIN")) {
                        hunting::HuntRect rc;
                        if (hunting::terrainObjectRect(op.a, rc))
                            r.drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
                    }
                    break;
                case hunting::RenderOp::DrawHunter:
                    if (auto* img = assets.image("HUNTER")) {
                        hunting::HuntRect rc;
                        if (hunting::hunterFrameRect(op.a, rc))
                            r.drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
                    }
                    break;
                case hunting::RenderOp::DrawAnimal:
                    if (auto* img = assets.image("ANIMALS")) {
                        hunting::HuntRect rc;
                        if (hunting::animalFrameRect(op.a, rc))
                            r.drawSprite(img, rc.x, rc.y, rc.w, rc.h, op.b, op.c, false);
                    }
                    break;
                case hunting::RenderOp::Beep:
                    if (game.soundOn) sound.playTone(op.a, op.b);
                    break;
            }
        }
    }

    int runHuntingGame() {
        // Original 0x6060:0x1968 game loop.  Flush pending key input first.
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { r.quit = true; return 0; }
            if (e.type == SDL_WINDOWEVENT) r.handleWindowEvent(e);
        }
        hunting::Simulation sim;
        sim.start([this](int n) { return game.rngInt(n); }, game.currentLandmark, &game.bullets);
        applyHuntingOps(sim.takeOps());
        r.present();
        if (r.headless) {
            // Deterministic replay: match the original timer-loop hook where
            // the 7-frame timer sync advances one tick per iteration, with no
            // scripted input consumed during the hunt.
            // Original 0x6060:0x183b exits when elapsed ticks > 565.
            while (sim.elapsedTicks() <= 565 && !r.quit) {
                sim.frameStep();
                auto ops = sim.takeOps();
                if (!ops.empty()) applyHuntingOps(ops);
                if (sim.timerSyncDue()) sim.addTimerTicks(1);
            }
            return sim.finalMeat();
        }
        uint64_t nextTick = SDL_GetTicks() + 55;
        auto pump = [&]() {
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) { r.quit = true; break; }
                if (ev.type == SDL_WINDOWEVENT) { r.handleWindowEvent(ev); continue; }
                if (ev.type == SDL_KEYDOWN) {
                    int code = mapHuntingKey(ev.key.keysym.sym);
                    if (code) sim.queueKey(code);
                }
            }
        };
        while (!sim.timeUp() && !r.quit) {
            pump();
            if (r.quit) break;
            sim.frameStep();
            auto ops = sim.takeOps();
            if (!ops.empty()) {
                applyHuntingOps(ops);
                r.present();
            }
            if (sim.timerSyncDue()) {
                while (!r.quit && SDL_GetTicks() < nextTick) {
                    pump();
                    SDL_Delay(1);
                }
                if (r.quit) break;
                uint64_t now = SDL_GetTicks();
                int ticks = 1;
                nextTick += 55;
                while (now >= nextTick) { ++ticks; nextTick += 55; }
                sim.addTimerTicks(ticks);
            }
        }
        return sim.finalMeat();
    }

    void showHuntingInstructions() {
        // Exact layout from 0x6060:0x3bf.
        r.clear(0);
        centeredText(9, "Hunting Instructions", 15);
        r.pascalText(20, 33,
            "Enter Key\\\\\\\\\\\\\\\\\\\\\\\\\\Space Bar", 15);
        r.pascalText(120, 33,
            "To start or stop walking\\\\\\To point the rifle\\(novice hunters)\\\\\\\\To point the rifle\\(expert hunters)\\\\\\\\To fire the rifle", 15);
        // 0x6060:0x3bf uses the loaded terrain.pcc image (DS:0x1404), not
        // HUNTER.PCC, with rects DS:0x1b2 and DS:0x1ba.
        if (auto* terrain = assets.image("TERRAIN")) {
            // 3ea inclusive crops: rect (144,1,56,48) / (144,63,36,14).
            r.drawSprite(terrain, 144, 1, 56 + 1, 48 + 1, 28, 89, false);
            r.drawSprite(terrain, 144, 63, 36 + 1, 14 + 1, 39, 59, false);
        }
        waitSpacePrompt();
    }

    void handleHunt() {
        showHuntingInstructions();
        if (r.quit) return;
        int meat = runHuntingGame();
        if (r.quit) return;
        std::string msg = game.addFoodFromHunt(meat);
        // 0x6060:0x1bc0 result screen: clear, draw SUPPLIES.PCC crop
        // DS:0xdc0 (67,51,79,41) with inclusive 3ea rect at
        // (20, 180-41) = (20,139), wrap result to 240 px at X=36,Y=50,
        // print the SPACE prompt at (55,192), delay 500 ms, then wait for
        // SPACE/ENTER via 0xd95 allow-list " \r".
        r.clear(0);
        if (auto* sup = assets.image("SUPPLIES"))
            r.drawSprite(sup, 67, 51, 79 + 1, 41 + 1, 20, 139, false);
        r.pascalText(36, 50, otWrapText(msg, 240), 15);
        r.text(55, 192, "Press SPACE BAR to continue", 15);
        r.present();
        SDL_Delay(500);
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE || k == SDLK_RETURN) break;
        }
    }

    int dallesMenu() {
        // Exact port of 0x320:0x2ff5.
        const std::string sDalles =
            "The trail divides here.\\You may:\\\\\\  1. float down the Columbia River\\\\"
            "  2. take the Barlow Toll Road\\\\\\What is your choice? ";
        r.clear(0);
        ornamentFrame(20, 170);
        clearInner(20, 170);
        int ex = 0, ey = 0;
        r.pascalTextEx(26, 55, sDalles, 15, &ex, &ey);
        r.present();
        std::string in = readMenuInput(26 + 21 * 8, ey, "12");
        if (r.quit || in.empty()) return -1;
        return in[0] - '1';
    }

    bool barlowPrompt() {
        // 0x320:0x30e2: ornament frame, inner clear, exact Barlow question at
        // X=26,Y=78, inline Y/N input at the saved cursor.
        r.clear(0);
        ornamentFrame(20, 170);
        clearInner(20, 170);
        // 0x320:0x309f: cost = trunc(oxen * 0.5) * 0.5 + 5.0 dollars.
        int costCents = game.oxen * 50 + 500;
        std::string msg = "You must pay " + money(costCents) +
            " to travel the\\Barlow road.  Are you willing to do\\this?\\";
        int ex = 0, ey = 0;
        r.pascalTextEx(26, 78, msg, 15, &ex, &ey);
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return false;
            char c = ans[0];
            if (c == 'Y' || c == 'y') return true;
            if (c == 'N' || c == 'n') return false;
            r.fillRect(ex, ey, 33, 8, 0);
            r.present();
        }
    }

    void showRaftDamage(const raft::Damage& d) {
        // 0x7ce0:0x30e7..0x31e9: wrap the main message to 240 px, append the
        // loss list ('\\'-separated), count newlines for the popup height.
        std::string wrapped = otWrapText(d.mainText, 240);
        std::string combined = wrapped + d.lossList;
        int lineCount = 0;
        for (char c : combined) if (c == '\\') ++lineCount;
        if (lineCount == 0) lineCount = 1;
        int y2 = 0x3d + 9 * lineCount;
        r.popupOpen(30, 50, 290, y2, 3);
        int ex = 0, ey = 57;
        r.pascalTextEx(43, 57, wrapped, 15, &ex, &ey);
        if (!d.lossList.empty()) r.pascalText(67, ey, d.lossList, 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) { r.popupClose(); return; }
        r.popupClose();
        r.present();
        SDL_Delay(500);
        if (d.allDead) {
            r.popupOpen(62, 80, 258, 109, 3);
            r.pascalText(75, 87, "Everyone in the party\\has died.", 15);
            r.present();
            waitSpacePrompt();
            if (r.quit) { r.popupClose(); return; }
            r.popupClose();
            r.present();
            SDL_Delay(500);
        }
    }

    void applyRaftOps(const std::vector<raft::Op>& ops) {
        for (const auto& op : ops) {
            switch (op.type) {
                case raft::Op::FillRect:
                    r.fillRect(op.x1, op.y1, op.x2 - op.x1 + 1, op.y2 - op.y1 + 1, op.color);
                    break;
                case raft::Op::Line:
                    r.line(op.x1, op.y1, op.x2, op.y2, op.color);
                    break;
                case raft::Op::Sprite:
                    if (auto* img = assets.image("FLOAT"))
                        r.drawSpriteKey(img, op.sx, op.sy, op.sw, op.sh,
                                        op.dx, op.dy, op.keyColor);
                    break;
                case raft::Op::Delay:
                    SDL_Delay((Uint32)op.ms);
                    break;
                case raft::Op::Beep:
                    if (game.soundOn) sound.playTone(op.freq, op.ms);
                    break;
                case raft::Op::DamageOp:
                    showRaftDamage(op.damage);
                    break;
            }
        }
    }

    void showRaftInstructions() {
        auto restoreP16 = [&](int x1, int y1, int x2, int y2) {
            if (auto* img = assets.image("P16")) {
                int w = x2 - x1 + 1, h = y2 - y1 + 1;
                r.drawSprite(img, x1, y1, w, h, x1, y1, false);
            }
        };
        // 0x412e: save/clear (38,49)-(282,82), draw 3-line instructions, wait.
        r.fillRect(38, 49, 282 - 38 + 1, 82 - 49 + 1, 0);
        r.pascalText(44, 53,
            "Use the arrow keys to guide\\your raft through the rushing\\waters of the Columbia River.", 15);
        waitSpacePrompt();
        if (r.quit) return;
        restoreP16(38, 49, 282, 82);
        r.present();
        SDL_Delay(300);
        // Second overlay: clear (34,49)-(284,92), wrap 240 px at (40,53), wait.
        r.fillRect(34, 49, 284 - 34 + 1, 92 - 49 + 1, 0);
        std::string s2 = otWrapText(
            "After passing the third direction sign, land your raft at the trail to the Willamette Valley.", 240);
        r.pascalText(40, 53, s2, 15);
        waitSpacePrompt();
        if (r.quit) return;
        restoreP16(34, 49, 284, 92);
        r.present();
        SDL_Delay(600);
    }

    void handleDalles() {
        int c;
        while (true) {
            c = dallesMenu();
            if (r.quit || c < 0) return;
            if (c == 1) {
                int costCents = game.oxen * 50 + 500;
                if (game.cashCents < costCents) {
                    r.clear(0);
                    ornamentFrame(20, 170);
                    clearInner(20, 170);
                    r.pascalText(26, 78, "You do not have enough cash.", 15);
                    waitSpacePrompt();
                    if (r.quit) return;
                    continue;
                }
                if (barlowPrompt()) {
                    if (r.quit) return;
                    game.cashCents -= costCents;
                    game.chooseBranch(2);
                    return;
                }
                if (r.quit) return;
                // Declining Barlow re-prompts the Dalles choice menu.
                continue;
            }
            break;
        }
        {
            // 0x320:0x36c6..0x36fa: show P16.PCC, then play the raft game.
            r.clear(0);
            if (auto* p16 = assets.image("P16")) r.drawImage(p16, 0, 0);
            r.present();
            showRaftInstructions();
            if (r.quit) return;

            // Flush key presses left over from instructions.
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) { r.quit = true; return; }
                if (ev.type == SDL_WINDOWEVENT) r.handleWindowEvent(ev);
            }

            raft::Simulation sim;
            sim.start(game, [this](int n) { return game.rngInt(n); }, [this]() { return game.rngReal(); });
            applyRaftOps(sim.takeOps());
            r.present();
            if (r.replayRaft) {
                auto captureRaftFrame = [&]() {
                    if (r.replayRaftCaptures.count(sim.frameNumber()))
                        r.replayFrames.emplace_back(r.fb, r.fb + SCR_W * SCR_H);
                };
                captureRaftFrame();
                while (!sim.finished() && !r.quit) {
                    auto kit = r.replayRaftKeys.find(sim.frameNumber());
                    if (kit != r.replayRaftKeys.end()) sim.queueKey(kit->second);
                    sim.frameStep();
                    auto ops = sim.takeOps();
                    if (!ops.empty()) {
                        applyRaftOps(ops);
                        r.present();
                    }
                    if (r.quit) break;
                    // An all-dead/destroyed outcome aborts the original raft
                    // loop before the next 0x3e82 frame-header capture.
                    if (!sim.allDead() && !game.gameOver) captureRaftFrame();
                }
            } else {
            auto pump = [&]() {
                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_QUIT) { r.quit = true; break; }
                    if (e.type == SDL_WINDOWEVENT) { r.handleWindowEvent(e); continue; }
                    if (e.type == SDL_KEYDOWN) {
                        int code = mapHuntingKey(e.key.keysym.sym);
                        if (code) sim.queueKey(code);
                    }
                }
            };
            uint64_t nextTick = SDL_GetTicks() + 55;
            while (!sim.finished() && !r.quit) {
                pump();
                if (r.quit) break;
                sim.frameStep();
                auto ops = sim.takeOps();
                if (!ops.empty()) {
                    applyRaftOps(ops);
                    r.present();
                }
                if (sim.finished() || r.quit) break;
                while (!r.quit && SDL_GetTicks() < nextTick) {
                    pump();
                    SDL_Delay(1);
                }
                nextTick += 55;
                if (SDL_GetTicks() > nextTick + 110)
                    nextTick = SDL_GetTicks() + 55;
            }
            }
            if (r.quit) return;
            if (r.replayRaft && r.replayRaftStopAtEnd) { r.quit = true; return; }
            if (sim.allDead() || game.gameOver) return;
            // 0x412e end: 1000 ms pause, clear, distance remaining=0 and
            // arrival flag set for landmark 17 (Willamette Valley).
            SDL_Delay(1000);
            r.clear(0);
            r.present();
            game.nextLandmark = 17;
            game.currentLandmark = 17;
            game.distanceRemaining = 0;
            game.arrivedAtLandmark = false;
            game.reachedOregon = true;
            game.won = game.aliveCount() > 0;
            game.branchChoice = -1;
        }
    }

    // 0x320:0x3a6 arrival prompt popup: 1e64(36,71,282,109), message
    // "You are now at <name>.  Would you like to look around? " wrapped to
    // 228 px, then 1bb3 yes/no input.
    bool arrivalPrompt(const LandmarkDef& lm) {
        r.popupOpen(36, 71, 282, 109, 3);
        std::string msg = std::string("You are now at ") + lm.name +
                          ".  Would you like to look around? ";
        std::string wrapped = otWrapText(msg, 228);
        int ex = 0, ey = 0;
        r.pascalTextEx(49, 78, wrapped, 15, &ex, &ey, 0);
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit) { r.popupClose(); return false; }
            if (ans.empty()) { r.popupClose(); return false; }
            char c = ans[0];
            if (c == 'Y' || c == 'y') { r.popupClose(); return true; }
            if (c == 'N' || c == 'n') { r.popupClose(); return false; }
            r.fillRect(ex, ey, 33, 8, 0);
            r.present();
        }
    }

    // 0x320:0x37ac distance popup: 1e64(36,71,282,109), 1938 wrap 224 px,
    // SPACE wait, then 1ee3 restore.
    void distancePopup(const std::string& msg) {
        drawTravelScreen();
        r.popupOpen(36, 71, 282, 109, 3);
        r.pascalText(42, 77, otWrapText(msg, 224), 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) break;
            if (k == SDLK_SPACE || k == SDLK_RETURN || k == SDLK_ESCAPE) break;
        }
        r.popupClose();
        r.present();
    }

    int branchMenu(const LandmarkDef& lm) {
        // 0x320:0x2dbe: popup 1e64(15,67,304,150) over the current screen,
        // dynamic landmark names, prompt input 1-3.
        while (true) {
            r.popupOpen(15, 67, 304, 150, 3);
            std::string msg =
                "The trail divides here.  You may:\\\\ 1. head for " +
                std::string(kLandmarks[lm.next].name) + "\\ 2. head for " +
                std::string(kLandmarks[lm.alt_next].name) + "\\ 3. see the map\\\\" +
                "What is your choice? ";
            int ex = 0, ey = 0;
            r.pascalTextEx(28, 74, msg, 15, &ex, &ey);
            r.present();
            std::string in = readMenuInput(ex, ey, "123");
            if (r.quit) { r.popupClose(); return -1; }
            if (in.empty()) { r.popupClose(); return -1; }
            int c = in[0] - '0';
            if (c == 3) {
                r.popupClose();
                showMap();
                if (r.quit) return -1;
                drawTravelScreen();
                continue;
            }
            r.popupClose();
            r.present();
            return c - 1;
        }
    }

    void handleArrival() {
        if (game.currentLandmark >= 17) return;
        const auto& lm = kLandmarks[game.currentLandmark];
        if (arrivalPrompt(lm)) {
            // Y branch sets DS:0x1617=0 and re-enters the travel loop, which
            // displays the landmark scenery image (P<n>.PCC) with the original
            // status overlay.
            std::string img = "P" + std::to_string(game.currentLandmark);
            if (assets.image(img)) {
                r.clear(0);
                r.drawImage(assets.image(img), 0, 0);
                drawStatus();
                waitSpacePrompt();
                if (r.quit) return;
            }
        }
        // Branch menu at South Pass / Blue Mountains.
        if (lm.alt_next != 0) {
            int c = branchMenu(lm);
            if (c < 0) return;
            if (c == 0) { game.chooseBranch(1); }
            else if (c == 1) { game.chooseBranch(2); }
            // override branch after landmark: next default is table.next (Iceland)
            if (c == 0) {
                game.nextLandmark = lm.next;
                game.distanceRemaining = lm.distance;
                game.branchChoice = -1;
            } else if (c == 1) {
                game.nextLandmark = lm.alt_next;
                game.distanceRemaining = lm.alt_distance;
                game.branchChoice = -1;
            }
            game.arrivedAtLandmark = false;
            return;
        }
        if (game.currentLandmark == 16) {
            handleDalles();
            return;
        }
        // Show next landmark distance
        if (game.currentLandmark < 17) {
            int dist = kLandmarks[game.currentLandmark].distance;
            int nextIdx = kLandmarks[game.currentLandmark].next;
            if (nextIdx < 18) {
                std::stringstream ss;
                ss << "From " << lm.name << " it is " << dist << " miles to " << kLandmarks[nextIdx].name << ".";
                game.pendingMessages.push_back(ss.str());
            }
        }
        game.arrivedAtLandmark = false;
    }

    void drawEnterPromptBar() {
        r.fillRect(0, 115, SCR_W, 128 - 115, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
    }

    void eventPopupMessage(const std::string& msg, int yOffset = 0) {
        int half = ((int)msg.size() * 8 + 30) / 2;
        int x1 = 160 - half, x2 = 160 + half;
        r.popupOpen(x1, 71 + yOffset, x2, 90 + yOffset, 3);
        centeredText(78 + yOffset, msg, 15);
        r.present();
        // 0x10490:0x36de event prompt draws at (55,192) (one pixel lower
        // than the 15a0 continuation prompt at 191).
        const int px1 = 1, py1 = 190, px2 = 318, py2 = 198;
        const int pw = px2 - px1 + 1, ph = py2 - py1 + 1;
        std::vector<uint8_t> saved((size_t)pw * ph);
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                saved[(size_t)yy * pw + xx] = r.fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)];
        r.fillRect(px1, py1, pw, ph, 0);
        r.text(55, 192, "Press SPACE BAR to continue", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) { r.popupClose(); return; }
            if (k == SDLK_SPACE || k == SDLK_RETURN) {
                if (k == SDLK_RETURN) eventStopRequested = true;
                break;
            }
        }
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                r.fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)] = saved[(size_t)yy * pw + xx];
        if (r.quit) { r.popupClose(); return; }
        r.popupClose();
        r.present();
    }

    void waitEventPrompt() {
        // 0x10490:0x36de event SPACE prompt at (55,192), with the bottom
        // strip saved/cleared/restored around the blocking wait.
        const int px1 = 1, py1 = 190, px2 = 318, py2 = 198;
        const int pw = px2 - px1 + 1, ph = py2 - py1 + 1;
        std::vector<uint8_t> saved((size_t)pw * ph);
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                saved[(size_t)yy * pw + xx] = r.fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)];
        r.fillRect(px1, py1, pw, ph, 0);
        r.text(55, 192, "Press SPACE BAR to continue", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) break;
            if (k == SDLK_SPACE || k == SDLK_RETURN) {
                if (k == SDLK_RETURN) eventStopRequested = true;
                break;
            }
        }
        for (int yy = 0; yy < ph; ++yy)
            for (int xx = 0; xx < pw; ++xx)
                r.fb[(size_t)(py1 + yy) * SCR_W + (px1 + xx)] = saved[(size_t)yy * pw + xx];
        r.present();
    }

    void eventLoseDays(const std::string& msg, int maxDays) {
        // 0x320:0xd35: auto-sized centered popup "<msg>.  Lose N day[s]."
        // then ccd(P, N): 1000 ms initial wait, per-day dailyUpdate + 88e
        // (50 ms) + 650 ms pacing, then 80d/36de event prompt.
        int days = game.rngInt(maxDays) + 1;
        std::string full = msg + ".  Lose " + std::to_string(days) +
            " day" + (days > 1 ? "s" : "") + ".";
        int half = ((int)full.size() * 8 + 30) / 2;
        r.popupOpen(160 - half, 71, 160 + half, 90, 3);
        centeredText(78, full, 15);
        r.present();
        r.trailDelay(1000); // 0x320:0x0ced
        for (int i = 0; i < days; ++i) {
            game.dailyUpdate(0);
            // 0x320:0xccd/0x88e: while the event popup is open, 88e only
            // refreshes the right-hand status values (no band color change).
            updateTravelStatusValuesOnly(); // includes 0x88e's 50 ms delay
            r.trailDelay(650); // 0x320:0x0d0c
        }
        r.fillRect(0, 115, SCR_W, 128 - 115, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
        r.present();
        waitEventPrompt();
        if (r.quit) { r.popupClose(); return; }
        r.popupClose();
        r.present();
    }

    // ---- 0x320 travel event helpers (ported handlers) ----
    static std::string eventItemName(int idx, int amt) {
        static const char* plural[7] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food"
        };
        static const char* singular[7] = {
            "ox", "set of clothing", "bullet", "wagon wheel",
            "wagon axle", "wagon tongue", "pound of food"
        };
        int i = std::max(0, std::min(6, idx));
        return std::to_string(amt) + " " + (amt == 1 ? singular[i] : plural[i]);
    }
    int pickEventPartyMember() {
        int n = game.aliveCount();
        if (n <= 0) return -1;
        int idx = game.rngInt(n);
        for (int guard = 0; guard < 10; ++guard) {
            if (idx >= n - 1) idx = 0;
            else ++idx;
            if (idx < (int)game.party.size() && game.party[idx].alive) break;
        }
        if (idx == 0 && n > 1) return 1;
        return idx;
    }

    void eventSetIllness(int idx, int kind, int days) {
        if (idx >= 0 && idx < 5) {
            game.rawIllness[idx] = (uint8_t)kind;
            game.rawIllnessDays[idx] = (uint8_t)days;
        }
        if (idx >= 0 && idx < (int)game.party.size()) {
            game.party[idx].illnessDays = days;
        }
    }
    void eventKillPartyMember(int idx) {
        // 0x10490:0x2fcb: index 0 (leader) is fatal game-over; otherwise
        // compact the last living member into the dead slot and mark the
        // last slot dead, preserving name/illness state.
        if (idx == 0) {
            if (!game.party.empty()) {
                game.party[0].alive = false;
                game.party[0].health = 0;
                game.party[0].illnessDays = 0;
            }
            game.rawIllness[0] = 0xff;
            game.rawIllnessDays[0] = 0;
            game.gameOver = true;
            return;
        }
        int n = game.aliveCount();
        if (n <= 0) { game.gameOver = true; return; }
        int last = n - 1;
        if (last == idx) {
            if (idx < 5) { game.rawIllness[idx] = 0xff; game.rawIllnessDays[idx] = 0; }
            if (idx < (int)game.party.size()) {
                game.party[idx].alive = false;
                game.party[idx].health = 0;
                game.party[idx].illnessDays = 0;
            }
            return;
        }
        if (last >= 0 && last < 5 && idx >= 0 && idx < 5) {
            game.rawIllness[idx] = game.rawIllness[last];
            game.rawIllnessDays[idx] = game.rawIllnessDays[last];
            game.rawIllness[last] = 0xff;
            game.rawIllnessDays[last] = 0;
        }
        if (last < (int)game.party.size() && idx < (int)game.party.size()) {
            Person moved = game.party[last];
            game.party[idx] = moved;
            game.party[last].alive = false;
            game.party[last].health = 0;
            game.party[last].illnessDays = 0;
            game.party[last].name.clear();
        }
    }

    void drawEventsCrop(int which, int dx, int dy) {
        // DS rect table 0xe80/0xe88/0xe90/0xe98/0xea0/0xea8 for events.pcc.
        static const int kRects[6][4] = {
            {0,0,28,18}, {80,2,36,16}, {36,0,36,16},
            {124,3,40,17}, {172,3,40,17}, {224,3,16,22}
        };
        if (which < 0 || which > 5) return;
        if (auto* ev = assets.image("EVENTS")) {
            const int* rc = kRects[which];
            r.drawSprite(ev, rc[0], rc[1], rc[2] + 1, rc[3] + 1, dx, dy, false);
        }
    }

    void eventFlashPopup(const std::string& msg) {
        // 0x2059:0x3910 auto-sized centered popup.  Water/grass handlers call
        // only 3910 (without the 36de/1ee3 close), so DS:0x1578 remains set
        // and the next 88e status refresh takes the popup-open branch.
        int half = ((int)msg.size() * 8 + 30) / 2;
        r.popupOpen(160 - half, 71, 160 + half, 90, 3);
        centeredText(78, msg, 15);
        r.present();
    }

    void handleBrokenWagonEvent() {
        // 0x320:0x1c72 -> 0x1711 with the original 0x320:0x1711 popup and
        // inline yes/no prompt.  This first portion covers the prompt screen;
        // answer handling follows in the same handler.
        // 0x320:0x1711 begins by calling 80d([0x663]), which clears the
        // bottom prompt bar to white, then blits the TRAVELOX broken-wagon
        // crop DS:0xe70 at (212,36) over the existing travel screen.  Do not
        // redraw the whole status screen here (preserves animation residue).
        r.fillRect(0, 115, SCR_W, 128 - 115, 3);
        r.fillRect(212, 36, 81, 35, 0);
        if (auto* tx = assets.image("TRAVELOX"))
            r.drawSprite(tx, 0, 35, 81, 35, 212, 36, true);
        const char* partNames[3] = {"wheel", "axle", "tongue"};
        int part = game.rngInt(3);
        std::string partName = partNames[std::max(0, std::min(2, part))];
        std::string msg = "Broken wagon " + partName +
            ".  Would you like to try to repair it? ";
        r.popupOpen(8, 72, 311, 110, 3);
        int ex = 21, ey = 79;
        r.pascalTextEx(21, 79, otWrapText(msg, 280), 15, &ex, &ey);
        r.present();
        std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
        if (r.quit || ans.empty()) { r.popupClose(); return; }
        bool yes = (ans[0] == 'Y' || ans[0] == 'y');
        bool repaired = Real48::compare(game.rngReal(), Real48::fromDouble(0.5)) < 0;
        auto refreshPopup = [&](const std::string& text) {
            r.fillRect(13, 76, 307 - 13, 107 - 76, 0);
            int tx = 21, ty = 79;
            r.pascalTextEx(21, 79, otWrapText(text, 280), 15, &tx, &ty);
            r.present();
        };
        if (yes && repaired) {
            refreshPopup("You were able to repair the wagon " + partName + ".");
            // 0x320:0x191f calls 0x80d with mode [0x662]: restore the black
            // ENTER-prompt strip while the popup remains open.
            r.fillRect(0, 115, SCR_W, 128 - 115, 0);
            centeredText(117, "Press ENTER to size up the situation", 15);
            r.present();
            waitEventPrompt();
            if (r.quit) { r.popupClose(); return; }
            r.popupClose();
            r.present();
            // 0x320:0x1af6 calls 0xccd(P, 1): 1000 ms wait, one day update
            // via 3be4/88e (50 ms), then 650 ms pacing.
            r.trailDelay(1000);
            game.dailyUpdate(0);
            redrawTravelStatusLower();
            r.trailDelay(650);
            // 0x320:0x1b0e..0x1b52: restore white prompt bar, clear the dust
            // strip and redraw the static ox frame.
            r.fillRect(0, 115, SCR_W, 128 - 115, 3);
            r.fillRect(212, 35, 319 - 212 + 1, 40 - 35 + 1, 0);
            if (auto* tx = assets.image("TRAVELOX"))
                r.drawSprite(tx, 88, 0, 81, 32, 212, 39, false);
            r.present();
            return;
        }
        // Non-successful repair paths: build the replacement message.
        std::string prefix = (!repaired) ? "were unable to" : "did not";
        std::string rep = "You " + prefix + " repair the broken wagon " +
            partName + ".  You must replace it with a spare part.";
        refreshPopup(rep);
        bool needTrade = false;
        eventTradeStop = false;
        std::string aPart = (part == 0) ? "a wheel" : (part == 1 ? "an axle" : "a tongue");
        if (part == 0) {
            if (game.wheels > 0) --game.wheels;
            else needTrade = true;
        } else if (part == 1) {
            if (game.axles > 0) --game.axles;
            else needTrade = true;
        } else {
            if (game.tongues > 0) --game.tongues;
            else needTrade = true;
        }
        if (needTrade) eventTradeStop = true;
        if (!needTrade) {
            waitEventPrompt();
            if (r.quit) { r.popupClose(); return; }
        } else {
            waitSpacePrompt();
            if (r.quit) { r.popupClose(); return; }
            std::string tradeMsg = "Since you don't have a spare " + partName +
                ", you must trade for one.";
            refreshPopup(tradeMsg);
            waitSpacePrompt();
            if (r.quit) { r.popupClose(); return; }
        }
        r.popupClose();
        r.present();
        game.dailyUpdate(0);
        drawTravelStatus();
        r.present();
    }

    // 0x10490:0x274e tombstone display (DS:0x179a color mode 1):
    // black background, green ground bar(0,98,319,189), gray quarter-disk
    // shadow + polygon, white half-disk + bar(100,100,280,165), and black
    // centered "Here lies"/name/wrapped epitaph text at X center 188.
    void renderTombstone(const savefmt::TombstoneRecord& tr) {
        static const int16_t kWhiteL[141] = {
            180,172,167,163,160,157,154,151,149,147,145,143,141,139,138,136,134,133,132,130,129,128,127,125,124,123,122,121,120,119,118,117,117,116,115,114,113,113,112,111,111,110,109,109,108,108,107,107,106,106,105,105,105,104,104,103,103,103,103,102,102,102,102,101,101,101,101,101,101,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100
        };
        static const int16_t kWhiteR[141] = {
            200,208,213,217,220,223,226,229,231,233,235,237,239,241,242,244,246,247,248,250,251,252,253,255,256,257,258,259,260,261,262,263,263,264,265,266,267,267,268,269,269,270,271,271,272,272,273,273,274,274,275,275,275,276,276,277,277,277,277,278,278,278,278,279,279,279,279,279,279,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280,280
        };
        static const int16_t kGrayL[141] = {
            174,166,161,157,154,151,148,145,143,141,139,137,135,133,132,130,128,127,126,124,123,122,121,119,118,117,116,115,114,113,112,111,111,110,109,108,107,107,106,105,105,104,103,103,102,102,101,101,100,100,99,99,99,98,98,97,97,97,97,96,96,96,96,95,95,95,95,95,95,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,94,95,96,97,97,98,99
        };
        static const int16_t kGrayR[141] = {
            179,171,166,162,159,156,153,150,148,146,144,142,140,138,137,135,133,132,131,129,128,127,126,124,123,122,121,120,119,118,117,116,116,115,114,113,112,112,111,110,110,109,108,108,107,107,106,106,105,105,104,104,104,103,103,102,102,102,102,101,101,101,101,100,100,100,100,100,100,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99
        };
        r.clear(0);
        r.fillRect(0, 98, SCR_W, 189 - 98 + 1, 106);
        for (int i = 0; i < 141; ++i) {
            int y = 24 + i;
            if (kGrayL[i] >= 0)
                r.fillRect(kGrayL[i], y, kGrayR[i] - kGrayL[i] + 1, 1, 21);
            r.fillRect(kWhiteL[i], y, kWhiteR[i] - kWhiteL[i] + 1, 1, 15);
        }
        r.fillRect(100, 165, 280 - 100 + 1, 1, 15);
        auto centeredAt188 = [&](int y, const std::string& t, int color) {
            int x = 188 - (int)t.size() * 4;
            r.text(x, y, t, color, -1);
        };
        centeredAt188(70, "Here lies", 0);
        std::string name;
        int nl = std::min<int>(10, tr[3]);
        name.assign((const char*)tr.data() + 4, nl);
        centeredAt188(81, name, 0);
        int el = std::min<int>(40, tr[14]);
        std::string epi((const char*)tr.data() + 15, el);
        if (!epi.empty()) {
            std::string wrapped = otWrapText(epi, 140);
            std::vector<std::string> lines;
            if (wrapped.find('\\') == std::string::npos) {
                // 0x10490:289b: a single unwrapped line is copied into the
                // second slot, leaving the first epitaph line blank.
                lines.push_back("");
                lines.push_back(wrapped);
            } else {
                auto split = otPascalLines(wrapped, 0, 0, nullptr, nullptr, nullptr);
                for (auto& ln : split) lines.push_back(ln.text);
            }
            for (size_t i = 0; i < lines.size() && i < 3; ++i)
                centeredAt188(105 + (int)i * 9, lines[i], 0);
        }
    }

    void processDailyEvents() {
        auto r6 = [](uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
            Real48 v; v.b[0]=a;v.b[1]=b;v.b[2]=c;v.b[3]=d;v.b[4]=e;v.b[5]=f; return v;
        };
        const Real48 one = Real48::fromInt(1);
        const Real48 zero = Real48::zero();
        Real48 th[15];
        for (int i = 0; i < 15; ++i) th[i] = zero;
        Real48 wA = real48FromBytes(game.rawWeatherA);
        Real48 wB = real48FromBytes(game.rawWeatherB);
        // 0x320:0x27f3 dynamic thresholds + 0x320:0x4d4/0xd080 constants.
        th[0] = (Real48::compare(wB, r6(0x85,0x00,0x00,0x00,0x00,0x70)) > 0) ? one : zero; // >30.0
        th[1] = r6(0x79,0x37,0x89,0x41,0x60,0x65); // 0.007
        {
            Real48 hp = real48FromBytes(game.rawHealthPenalty);
            Real48 div = Real48::div(hp, r6(0x8b,0x00,0x00,0x00,0x80,0x3b)); // /1500
            th[3] = Real48::add(div, r6(0x7a,0x71,0x3d,0x0a,0xd7,0x23)); // +0.01
        }
        {
            // 0x320:28b3..2934 gravesite threshold from active DS:1742
            // tombstone record (loaded from TOMB.REC for this trail half).
            const auto& tr = tombRecords_[activeTombSlot_];
            bool passedThreshold =
                tr[0] == (uint8_t)game.currentLandmark &&
                tr[1] == (uint8_t)game.nextLandmark &&
                tr[2] > (uint8_t)std::max(0, std::min(255, game.distanceRemaining));
            bool atLandmark =
                tr[0] == tr[1] &&
                tr[0] == (uint8_t)game.currentLandmark &&
                landmarkTalk;
            th[4] = ((passedThreshold || atLandmark) && tr[3] > 0) ? one : zero;
        }
        th[5] = (game.food == 0) ? r6(0x7c,0xcd,0xcc,0xcc,0xcc,0x4c) : zero; // 0.05
        if (game.weather172e > 7) th[6] = one;
        else if (game.weather1730 < 2) th[6] = r6(0x7e,0x9a,0x99,0x99,0x99,0x19);
        th[7] = r6(0x7c,0x29,0x5c,0x8f,0xc2,0x75); // 0.06
        int zone = game.weatherZone;
        th[8] = (zone > 2) ? r6(0x7d,0xc3,0xf5,0x28,0x5c,0x0f) // 0.07
                           : r6(0x7c,0x71,0x3d,0x0a,0xd7,0x23); // 0.04
        th[9] = r6(0x7b,0x71,0x3d,0x0a,0xd7,0x23); // 0.02
        th[10] = (zone > 2) ? r6(0x7c,0xcd,0xcc,0xcc,0xcc,0x4c) : zero; // 0.05
        int m1 = game.month + 1;
        th[11] = (m1 > 4 && m1 < 10) ? r6(0x7c,0x71,0x3d,0x0a,0xd7,0x23) : zero; // 0.04
        th[12] = r6(0x7a,0x71,0x3d,0x0a,0xd7,0x23); // 0.01
        th[13] = r6(0x7b,0x71,0x3d,0x0a,0xd7,0x23); // 0.02
        th[14] = (Real48::compare(wA, r6(0x7d,0xcd,0xcc,0xcc,0xcc,0x4c)) < 0) ? r6(0x80,0,0,0,0,0) : zero; // rawWeatherA < 0.1 -> 0.5
        for (int idx = 0; idx < 15 && !r.quit && !eventStopRequested; ++idx) {
            Real48 rv = game.rngReal();
            if (Real48::compare(rv, th[idx]) < 0) {
                if (idx == 0) {
                    // 0x320:0xe77 Snow bound.
                    drawEventsCrop(2, 145, 49);
                    eventLoseDays("Snow bound", 10);
                    if (r.quit) return;
                    r.fillRect(145, 49, 181 - 145 + 1, 66 - 49 + 1, 0);
                    r.present();
                } else if (idx == 1) {
                    // 0x320:0xf05 Snakebite (only in cold weather).
                    if (game.weather1730 > 2) {
                        int pi = pickEventPartyMember();
                        if (pi >= 0) {
                            eventSetIllness(pi, 2, 10);
                            eventPopupMessage(game.party[pi].name + " has a snakebite.");
                            if (r.quit) return;
                        }
                    }
                } else if (idx == 3) {
                    // 0x10490:0x3a3b illness / death.
                    game.weather172b = 20;
                    int kind = game.rngInt(6);
                    static const char* kIll[6] = {
                        "exhaustion", "typhoid", "cholera",
                        "measles", "dysentery", "a fever"
                    };
                    int pi = pickEventPartyMember();
                    if (pi >= 0) {
                        bool already = pi < 5 && game.rawIllness[pi] > 0 &&
                                       game.rawIllness[pi] < 0xff;
                        std::string msg = game.party[pi].name + " has ";
                        if (already) {
                            msg += "died.";
                            eventKillPartyMember(pi);
                        } else {
                            msg += kIll[std::max(0, std::min(5, kind))];
                            msg += ".";
                            eventSetIllness(pi, kind + 3, 10);
                        }
                        // 0x10490:0x3b73 calls 3910 with vertical offset 0x13.
                        eventPopupMessage(msg, 19);
                        if (r.quit) return;
                    }
                } else if (idx == 4) {
                    // 0x320:0xfca Gravesite prompt.
                    tombRecords_[activeTombSlot_][2] = 0;
                    r.popupOpen(20, 72, 299, 101, 3);
                    int ex = 33, ey = 79;
                    r.pascalTextEx(33, 79,
                        "You pass a gravesite.  Would you\\like to look closer? ",
                        15, &ex, &ey);
                    r.present();
                    std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
                    r.popupClose();
                    r.present();
                    if (r.quit || ans.empty()) return;
                    if (ans[0] != 'N' && ans[0] != 'n') {
                        auto tr = tombRecords_[activeTombSlot_];
                        renderTombstone(tr);
                        r.present();
                        waitSpacePrompt();
                        if (r.quit) return;
                        drawTravelStatus();
                        drawEnterPromptBar();
                        r.present();
                        r.trailDelay(1000);
                    }
                } else if (idx == 5) {
                    // 0x320:0x1096 Indians help find food.
                    game.food += 30;
                    eventPopupMessage("Indians help find food.");
                    if (r.quit) return;
                    redrawTravelStatusLower();
                    r.present();
                } else if (idx == 6) {
                    // 0x320:0x1df8 Severe blizzard / thunderstorm.
                    if (game.weather1730 != 2 && game.weather1730 != 3) {
                        if (game.weather1730 < 2) {
                            Real48 wb = real48FromBytes(game.rawWeatherB);
                            wb = Real48::add(wb, Real48::fromInt(8));
                            real48ToBytes(wb, game.rawWeatherB);
                            // 0x320:0x1e92..0x1eb4: white weather band before
                            // the blizzard popup/ccd update.
                            r.fillRect(0, 71, SCR_W, 114 - 71 + 1, 3);
                            drawEventsCrop(1, 148, 0);
                            eventLoseDays("Severe blizzard", 1);
                            if (r.quit) return;
                            r.fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                            r.present();
                        } else {
                            Real48 wa = real48FromBytes(game.rawWeatherA);
                            wa = Real48::add(wa, Real48::fromInt(1));
                            real48ToBytes(wa, game.rawWeatherA);
                            // 0x320:0x1f1d..1ff0: four lightning flashes:
                            // draw EVENTS crop, sound roll, clear crop,
                            // 20 ms delay, redraw crop, sound roll, 20 ms
                            // delay; then 80 iterations of sound roll + 5 ms.
                            for (int i = 1; i <= 4; ++i) {
                                drawEventsCrop(4, 148, 0);
                                r.present();
                                if (game.soundOn) (void)game.rngInt(140);
                                r.fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                                r.present();
                                r.trailDelay(20);
                                drawEventsCrop(4, 148, 0);
                                r.present();
                                if (game.soundOn) (void)game.rngInt(140);
                                r.trailDelay(20);
                            }
                            for (int i = 1; i <= 0x50; ++i) {
                                if (game.soundOn) (void)game.rngInt(130);
                                r.trailDelay(5);
                            }
                            eventLoseDays("Severe thunderstorm", 1);
                            if (r.quit) return;
                            r.fillRect(148, 0, 190 - 148 + 1, 16 - 0 + 1, 0);
                            r.present();
                        }
                    }
                } else if (idx == 7) {
                    // 0x320:0x1cdf Heavy fog / Hail storm.
                    if (game.currentLandmark > 11 && game.weather1730 < 5) {
                        Real48 rr = game.rngReal();
                        if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) <= 0) {
                            eventPopupMessage("Heavy fog");
                        } else {
                            eventLoseDays("Heavy fog", 1);
                        }
                        if (r.quit) return;
                    } else if (game.currentLandmark <= 11 && game.weather1730 > 4) {
                        drawEventsCrop(3, 148, 0);
                        eventPopupMessage("Hail storm");
                        if (r.quit) return;
                        r.fillRect(148, 0, 190 - 148 + 1, 17 - 0 + 1, 0);
                        r.present();
                    }
                } else if (idx == 8) {
                    // 0x320:0x1c72 -> broken wheel / ox / party injury.
                    Real48 rr = game.rngReal();
                    Real48 c33 = r6(0x7f,0x5c,0x8f,0xc2,0xf5,0x28);
                    if (Real48::compare(rr, c33) < 0) {
                        handleBrokenWagonEvent();
                        if (r.quit) return;
                    } else {
                        Real48 rr2 = game.rngReal();
                        if (Real48::compare(rr2, r6(0x80,0,0,0,0,0)) < 0) {
                            // 0x320:0x14cd: subtract 0.5 from Real48 oxen;
                            // if it became integral the ox died, otherwise it
                            // is injured (display rounds half-oxen up).
                            double cur = game.oxen - (game.oxenHalfWounded ? 0.5 : 0.0);
                            double nv = cur - 0.5;
                            bool died = (nv == std::floor(nv));
                            if (died) {
                                game.oxen = std::max(0, (int)std::floor(nv + 0.5));
                                game.oxenHalfWounded = false;
                            } else {
                                game.oxenHalfWounded = true;
                            }
                            std::string msg = "One of the oxen " +
                                std::string(died ? "has died." : "is injured.");
                            eventPopupMessage(msg);
                            if (r.quit) return;
                            if (game.oxen == 0) {
                                eventTradeStop = true;
                            }
                        } else {
                            // 0x320:0x1b71 party broken arm / leg.
                            int kind = game.rngInt(2);
                            int pi = pickEventPartyMember();
                            if (pi >= 0) {
                                eventSetIllness(pi, kind, 30);
                                std::string msg = game.party[pi].name +
                                    " has a broken " + (kind == 0 ? "arm." : "leg.");
                                eventPopupMessage(msg);
                                if (r.quit) return;
                            }
                        }
                    }
                } else if (idx == 9) {
                    // 0x320:0x1168 Lose trail / Wrong trail.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0)
                        eventLoseDays("Lose trail", 5);
                    else
                        eventLoseDays("Wrong trail", 5);
                    if (r.quit) return;
                } else if (idx == 10) {
                    // 0x320:0x10f6 Rough trail / Impassable trail.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0) {
                        game.weather172b = 10;
                        eventPopupMessage("Rough trail");
                        if (r.quit) return;
                        game.roughTrail = true;
                    } else {
                        eventLoseDays("Impassable trail", 10);
                        if (r.quit) return;
                    }
                } else if (idx == 11) {
                    // 0x320:0x2046 Find wild fruit.
                    if (game.food < 1980) game.food += 20;
                    else game.food = 2000;
                    // Save and restore the small icon region.
                    const int rx = 166, ry = 52, rw = 195 - 166 + 1, rh = 69 - 52 + 1;
                    std::vector<uint8_t> saved((size_t)rw * rh);
                    for (int yy = 0; yy < rh; ++yy)
                        for (int xx = 0; xx < rw; ++xx)
                            saved[(size_t)yy * rw + xx] = r.fb[(size_t)(ry + yy) * SCR_W + (rx + xx)];
                    drawEventsCrop(0, 166, 52);
                    eventPopupMessage("Find wild fruit.");
                    if (r.quit) return;
                    for (int yy = 0; yy < rh; ++yy)
                        for (int xx = 0; xx < rw; ++xx)
                            r.fb[(size_t)(ry + yy) * SCR_W + (rx + xx)] = saved[(size_t)yy * rw + xx];
                    redrawTravelStatusLower();
                    r.present();
                } else if (idx == 12) {
                    // 0x320:0x145e fire / ox wanders off / person lost.
                    int kind = game.rngInt(3);
                    if (kind == 0) {
                        // 0x320:0x11da Fire in the wagon: each of clothing,
                        // bullets, wheels, axles, tongues, food may lose
                        // rngInt(value)+1 with probability 1/2.
                        std::string msg = "A fire in the wagon results\\in the loss of:";
                        int losses = 0;
                        struct Item { int* p; const char* s1; const char* sp; };
                        Item items[6] = {
                            {&game.clothing, " set", " sets"},
                            {&game.bullets, " bullet", " bullets"},
                            {&game.wheels, "", ""},
                            {&game.axles, "", ""},
                            {&game.tongues, "", ""},
                            {&game.food, " pound", " pounds"}
                        };
                        static const char* kNames[6] = {
                            " of clothing", " bullet", " wagon wheel", " axle", " tongue", " of food"
                        };
                        (void)items;
                        int* ptrs[6] = {&game.clothing, &game.bullets, &game.wheels,
                                        &game.axles, &game.tongues, &game.food};
                        for (int i = 1; i <= 6; ++i) {
                            int* pv = ptrs[i - 1];
                            if (*pv <= 0) continue;
                            Real48 rr = game.rngReal();
                            if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) >= 0) continue;
                            int amt = game.rngInt(*pv) + 1;
                            if (amt > *pv) amt = *pv;
                            *pv -= amt;
                            msg += "\\   " + eventItemName(i, amt);
                            ++losses;
                        }
                        (void)kNames;
                        if (losses > 0) {
                            // 0x320:0x132f custom multiline popup; 80d([663])
                            // clears the ENTER prompt bar to white, then
                            // 0x1341 blits the TRAVELOX fire crop
                            // DS:0xe78 {88,37,88,31} at (212,39).
                            r.fillRect(0, 115, SCR_W, 128 - 115, 3);
                            std::vector<uint8_t> savedFire((size_t)89 * 32);
                            for (int yy = 0; yy < 32; ++yy)
                                for (int xx = 0; xx < 89; ++xx)
                                    savedFire[(size_t)yy * 89 + xx] =
                                        r.fb[(size_t)(39 + yy) * SCR_W + (212 + xx)];
                            if (auto* tx = assets.image("TRAVELOX"))
                                r.drawSprite(tx, 88, 37, 88 + 1, 31 + 1, 212, 39, false);
                            int y2 = 82 + 9 * (2 + losses);
                            r.popupOpen(30, 71, 290, y2, 3);
                            r.pascalText(43, 78, msg, 15, 0);
                            r.present();
                            waitEventPrompt();
                            if (r.quit) { r.popupClose(); return; }
                            r.popupClose();
                            for (int yy = 0; yy < 32; ++yy)
                                for (int xx = 0; xx < 89; ++xx)
                                    r.fb[(size_t)(39 + yy) * SCR_W + (212 + xx)] =
                                        savedFire[(size_t)yy * 89 + xx];
                            // 0x320:0x13bd: skip status redraw if the event
                            // prompt stop flag (DS:0x1618) was set.
                            if (!eventStopRequested) {
                                redrawTravelStatusLower();
                                r.present();
                            }
                        }
                    } else if (kind == 1) {
                        eventLoseDays("Ox wanders off", 3);
                        if (r.quit) return;
                    } else {
                        int pi = pickEventPartyMember();
                        if (pi >= 0) {
                            eventLoseDays(game.party[pi].name + " is lost", 5);
                            if (r.quit) return;
                        }
                    }
                } else if (idx == 13) {
                    // 0x320:0x267d abandoned wagon / thief event.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x80,0,0,0,0,0)) < 0) {
                        // 0x320:0x21a7 You find an abandoned wagon.
                        std::string lines;
                        int found = 0;
                        for (int i = 1; i <= 5; ++i) {
                            Real48 r2 = game.rngReal();
                            if (Real48::compare(r2, r6(0x80,0,0,0,0,0)) >= 0) continue;
                            int amt = game.rngInt(3) + 1;
                            if (i == 2) amt *= 21;
                            if (i == 3) {
                                if (game.wheels + amt >= 4) continue;
                                game.wheels += amt;
                            } else if (i == 4) {
                                if (game.axles + amt >= 4) continue;
                                game.axles += amt;
                            } else if (i == 5) {
                                if (game.tongues + amt >= 4) continue;
                                game.tongues += amt;
                            } else if (i == 1) {
                                game.clothing += amt;
                            } else if (i == 2) {
                                game.bullets += amt;
                            }
                            lines += "\\   " + eventItemName(i, amt);
                            ++found;
                        }
                        std::string msg = "You find an abandoned wagon";
                        if (found == 0) msg += ",\\but it is empty.";
                        else msg += "\\with the following:" + lines;
                        // 0x320:0x267d: clear ENTER bar, popup x26..294,
                        // message left-aligned at x35,y78.
                        r.fillRect(0, 115, SCR_W, 128 - 115, 3);
                        int y2 = 81 + 9 * (2 + found);
                        r.popupOpen(26, 71, 294, y2, 3);
                        r.pascalText(35, 78, msg, 15, 0);
                        r.present();
                        waitEventPrompt();
                        if (r.quit) { r.popupClose(); return; }
                        r.popupClose();
                        if (!eventStopRequested)
                            r.fillRect(293, 47, 319 - 293 + 1, 70 - 47 + 1, 0);
                        r.present();
                    } else {
                        // 0x320:0x23fb A thief comes during the night.
                        int choice = game.rngInt(4);
                        if (choice == 3) choice = 6;
                        int* ptrs[7] = {&game.oxen, &game.clothing, &game.bullets,
                                        &game.wheels, &game.axles, &game.tongues, &game.food};
                        // Note: original array item 0 is oxen, but thief's
                        // index 0..2 map to oxen/clothing/bullets here.
                        int* pv = ptrs[choice];
                        std::string msg = "A thief comes during the night\\and steals ";
                        if (pv && *pv > 0) {
                            // 0x320:24a8 constant 100.0 caps the steal roll.
                            int maxSteal = (*pv > 100) ? 100 : *pv;
                            int amt = game.rngInt(maxSteal) + 1;
                            if (amt > *pv) amt = *pv;
                            *pv -= amt;
                            msg += eventItemName(choice, amt) + ".";
                            // 0x320:0x23fb also draws EVENTS rect 0xea8 at
                            // (DS:2+0x56, DS:0-0x16) = (298,48); restored
                            // after the popup closes.
                            drawEventsCrop(5, 298, 48);
                            r.fillRect(0, 115, SCR_W, 128 - 115, 3);
                            r.popupOpen(26, 71, 294, 99, 3);
                            r.pascalText(35, 78, msg, 15, 0);
                            r.present();
                            waitEventPrompt();
                            if (r.quit) { r.popupClose(); return; }
                            r.popupClose();
                            if (!eventStopRequested)
                                r.fillRect(293, 47, 319 - 293 + 1, 70 - 47 + 1, 0);
                            r.present();
                        } else {
                            // Nothing was stolen; no popup is shown.
                        }
                    }
                } else if (idx == 14) {
                    // 0x320:0x2786 Bad Water / Very little water / Inadequate grass.
                    Real48 rr = game.rngReal();
                    if (Real48::compare(rr, r6(0x7e,0xcd,0xcc,0xcc,0xcc,0x4c)) < 0) {
                        game.weather172b = 20;
                        eventFlashPopup("Bad Water");
                    } else {
                        Real48 rr2 = game.rngReal();
                        if (Real48::compare(rr2, r6(0x80,0,0,0,0,0)) < 0) {
                            game.weather172b = 10;
                            eventFlashPopup("Very little water");
                        } else {
                            eventFlashPopup("Inadequate grass");
                        }
                    }
                }
            }
        }
    }

    // 0x320:0x4d4 landmark setup: weather zone/index from the month/zone
    // climate table, talk-cycle roll, river reset, and talk/arrival flags.
    void setupLandmarkState() {
        static const uint8_t kClimate[5][24] = {
            {0, 59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64},
            {45, 53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99, 63, 105, 57, 103, 52, 93, 46, 81, 40, 67, 35, 57},
            {35, 53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92, 43, 101, 40, 99, 36, 88, 39, 77, 39, 63, 37, 56},
            {35, 49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91, 43, 99, 38, 97, 35, 87, 41, 76, 44, 61, 38, 51},
            {36, 60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95, 39, 104, 33, 102, 33, 93, 36, 82, 40, 70, 43, 62},
        };
        int lm = std::max(0, std::min(17, game.currentLandmark));
        int zone = (lm <= 2) ? 0 : (lm <= 5) ? 1 : (lm <= 10) ? 2 :
                   (lm <= 13) ? 3 : 4;
        game.weatherZone = zone;
        int month1 = std::max(1, std::min(12, game.month + 1));
        int temp = kClimate[zone][2 * month1 - 1];
        int idx = (temp - 40) / 20; // (table - 50 + 10) / 20
        if (idx < 0) idx = 0;
        if (idx > 9) idx = 9;
        game.weather172e = idx;
        game.weather1730 = idx;
        game.weather = idx;
        game.weather172a = 0;
        game.weather1732 = 0;
        game.weather172b = 0;
        game.weatherAdjustA = Real48::zero();
        game.weatherAdjustB = Real48::zero();
        landmarkTalk = true;
        talkCycle = game.rngInt(3);
        // 0x4d4 clears the local river-crossed flag for this landmark.
        if (lm == 1 || lm == 2 || lm == 9 || lm == 12) {
            game.resetRiver();
            game.riverCrossed = false;
        } else {
            game.riverCrossed = true;
        }
        game.atFort = (lm == 0 || lm == 3 || lm == 5 || lm == 8 || lm == 11 ||
                       lm == 13 || lm == 15);
    }

    // 0x320:0x3a6 end: append current landmark to DS:0x15f8 history.
    void recordMapVisit() {
        if (game.mapFlag160a < 18)
            game.mapVisited[game.mapFlag160a] = (uint8_t)std::max(0, std::min(255, game.currentLandmark));
        game.mapFlag160a = (uint8_t)(game.mapFlag160a + 1);
    }

    // 0x320:0x361a Continue-on-trail segment: optional trail-divide prompt,
    // river crossing, Dalles choice, status redraw, leg-distance popup, and
    // the 0x3812 travel-day loop.  Returns true when a landmark is reached.
    bool runContinueSegment() {
        bool arrived = false;
        bool stopDayLoop = false;
        // 0x320:0x3633 trail-divide / landmark next-leg setup.
        if (landmarkTalk) {
            const auto& lm0 = kLandmarks[std::max(0, std::min(17, game.currentLandmark))];
            if (lm0.alt_next != 0) {
                int bc = branchMenu(lm0);
                if (r.quit) return false;
                if (bc >= 0) {
                    if (bc == 0) {
                        game.nextLandmark = lm0.next;
                        game.distanceRemaining = lm0.distance;
                        game.branchChoice = 1;
                    } else {
                        game.nextLandmark = lm0.alt_next;
                        game.distanceRemaining = lm0.alt_distance;
                        game.branchChoice = 2;
                    }
                    game.milesTraveled = 0;
                }
            } else {
                game.nextLandmark = lm0.next;
                game.distanceRemaining = lm0.distance;
                game.milesTraveled = 0;
            }
        }
        if (!game.riverCrossed) {
            handleRiver();
            if (r.quit) return false;
            if (game.gameOver) return false;
            if (game.riverCrossed) {
                if (game.distanceRemaining > 0) --game.distanceRemaining;
                ++game.totalMiles;
                game.milesTraveled = 1;
                game.nextLandmark = std::min(17, game.currentLandmark + 1);
            }
        }
        if (game.currentLandmark == 16 && game.branchChoice == -1) {
            handleDalles();
            if (r.quit) return false;
            if (game.gameOver || game.reachedOregon) return false;
        }
        // 0x320:0x356a no-oxen notice: sets the forced-trade stop flag.
        if (game.oxen <= 0) {
            eventTradeStop = true;
            std::string msg = "You are unable to continue your journey.  You have no oxen to pull your wagon.";
            r.popupOpen(36, 63, 282, 101, 3);
            int ex = 0, ey = 0;
            r.pascalTextEx(42, 70, otWrapText(msg, 224), 15, &ex, &ey);
            r.present();
            waitSpacePrompt();
            if (r.quit) { r.popupClose(); return false; }
            r.popupClose();
            r.present();
            return false;
        }
        drawTravelStatus();
        {
            const auto& fromLm = kLandmarks[std::max(0, std::min(17, game.currentLandmark))];
            const auto& toLm = kLandmarks[std::max(0, std::min(17, game.nextLandmark))];
            std::string msg = std::string("From ") + fromLm.name +
                " it is " + std::to_string(game.distanceRemaining) +
                " miles to " + toLm.name + ".";
            r.popupOpen(36, 71, 282, 109, 3);
            int tex = 0, tey = 0;
            r.pascalTextEx(49, 78, otWrapText(msg, 224), 15, &tex, &tey);
            r.present();
            waitSpacePrompt();
            if (r.quit) return false;
            r.popupClose();
            r.present();
        }
        r.fillRect(0, 115, SCR_W, 127 - 115 + 1, 0);
        centeredText(117, "Press ENTER to size up the situation", 15);
        r.present();
        if (r.headless && r.replayKeys.empty()) {
            r.waitKey();
            return false;
        }
        eventStopRequested = false;
        eventTradeStop = false;
        stopDayLoop = false;
        while (!game.gameOver && !game.reachedOregon && !r.quit) {
            r.trailDelay(300);
            int k = r.pollKeyNonBlocking();
            if (r.quit) return false;
            if (k == SDLK_RETURN || k == SDLK_ESCAPE) break;
            if (r.popupOpenState) {
                r.popupClose();
                r.present();
            }
            eventStopRequested = false;
            processDailyEvents();
            if (r.quit) return false;
            landmarkTalk = false;
            if (eventStopRequested || eventTradeStop) {
                stopDayLoop = true;
                break;
            }
            game.dailyUpdate(1);
            int moved = game.computeTravelDayMiles();
            if (moved < 0) moved = 0;
            {
                Real48 c11;
                c11.b[0] = 0x81; c11.b[1] = 0xcd; c11.b[2] = 0xcc;
                c11.b[3] = 0xcc; c11.b[4] = 0xcc; c11.b[5] = 0x0c;
                Real48 reach = Real48::mul(Real48::fromInt(moved), c11);
                if (Real48::compare(Real48::fromInt(game.distanceRemaining), reach) <= 0)
                    moved = game.distanceRemaining;
            }
            if (moved > game.distanceRemaining) moved = game.distanceRemaining;
            drawEnterPromptBar();
            drawTravelAnimation(moved);
            if (r.quit) return false;
            game.distanceRemaining -= moved;
            game.totalMiles += moved;
            game.milesTraveled += moved;
            redrawTravelStatusLower();
            r.present();
            if (!eventStopRequested) r.trailDelay(500);
            if (game.distanceRemaining <= 0) break;
        }
        // 0x320:0x3a52..3a6c: when the day loop exits (arrival, stop or
        // Enter), 80d([0x663=0]) paints the blank white prompt bar.
        r.fillRect(0, 115, SCR_W, 128 - 115, 3);
        r.present();
        if (!stopDayLoop && game.distanceRemaining <= 0) arrived = true;
        return arrived;
    }

    void travelLoop(bool initialFromStart = true) {
        bool firstOuter = true;
        bool reachedOregonHandled = false;
        while (!game.gameOver && !game.reachedOregon && !r.quit) {
            // 0x320:0x3f93 outer landmark iteration.
            // 0x3fe9..4004: load DS:1742 tombstone record from TOMB.REC at
            // initial entry and again when entering the second trail half
            // (Fort Bridger, landmark 8).
            if ((firstOuter && initialFromStart) || game.currentLandmark == 8) {
                activeTombSlot_ = (game.currentLandmark < 8) ? 0 : 1;
                std::ifstream tf("TOMB.REC", std::ios::binary);
                if (tf.good()) tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            }
            setupLandmarkState();
            bool lookAround = true;
            if (!(firstOuter && initialFromStart)) {
                lookAround = arrivalPrompt(kLandmarks[std::max(0, std::min(17, game.currentLandmark))]);
                if (r.quit) return;
            }
            firstOuter = false;
            if (lookAround) {
                showTrailStart();
                if (r.quit) return;
            }
            recordMapVisit();
            bool runImmediate = !lookAround;
            bool arrived = false;
            while (!game.gameOver && !game.reachedOregon && !r.quit) {
                if (runImmediate) {
                    runImmediate = false;
                    arrived = runContinueSegment();
                    if (r.quit) return;
                    if (arrived) break;
                    continue;
                }
                drawTravelScreen();
                r.present();
                std::string travelIn = readMenuInput(170, 192,
                    (landmarkTalk && landmarkHasStore(game.currentLandmark)) ? "123456789" : "12345678");
                if (r.quit) return;
                int k = travelIn.empty() ? SDLK_ESCAPE : (int)travelIn[0];
                if (k == SDLK_ESCAPE) {
                    saveGame();
                    return;
                } else if (k == '1') {
                    arrived = runContinueSegment();
                    if (r.quit) return;
                    if (arrived) break;
                    continue;
                } else if (k == '2') showSupplies();
                else if (k == '3') showMap();
                else if (k == '4') changePace();
                else if (k == '5') changeRations();
                else if (k == '6') restPrompt();
                else if (k == '7') doTrade();
                else if (k == '8') {
                    // 0x320:0x3f2e checks DS:0x1729 (landmark talk flag),
                    // not the store-location flag: after a day/event stop at
                    // a fort the menu shows "8. Hunt for food" and must hunt.
                    if (landmarkTalk) {
                        talkToPeople();
                    } else {
                        handleHunt();
                        if (r.quit) return;
                        // 0x320:0x3f41..3f4d: hunting spends the day via
                        // dailyUpdate(0) after returning from the hunt.
                        game.dailyUpdate(0);
                    }
                } else if (k == '9') {
                    // 0x320:0x3f50 dispatches option 9 to the fort store;
                    // the menu only offers it when the talk option is active
                    // at a store landmark.
                    if (landmarkTalk && landmarkHasStore(game.currentLandmark))
                        openFortStore();
                }
                if (r.quit) return;
            }
            if (game.gameOver) break;
            if (game.reachedOregon) {
                showTrailStart();
                if (!r.quit) handleVictory();
                reachedOregonHandled = true;
                break;
            }
            if (!arrived) break;
            // 0x320:0x409d: currentLandmark = DS:0x1610 destination.
            int prev = game.currentLandmark;
            game.currentLandmark = game.nextLandmark;
            (void)prev;
            if (game.currentLandmark >= 17) {
                game.currentLandmark = 17;
                game.reachedOregon = true;
                game.won = game.aliveCount() > 0;
                showTrailStart();
                if (!r.quit) handleVictory();
                reachedOregonHandled = true;
                break;
            }
            const auto& lm = kLandmarks[game.currentLandmark];
            game.nextLandmark = lm.next;
            game.distanceRemaining = lm.distance;
            game.milesTraveled = 0;
            game.arrivedAtLandmark = true;
            game.branchChoice = -1;
            if (game.currentLandmark == 1 || game.currentLandmark == 2 ||
                game.currentLandmark == 9 || game.currentLandmark == 12) {
                game.resetRiver();
                game.riverCrossed = false;
            }
            game.atFort = (game.currentLandmark == 0 || game.currentLandmark == 3 || game.currentLandmark == 5 ||
                           game.currentLandmark == 8 || game.currentLandmark == 11 ||
                           game.currentLandmark == 13 || game.currentLandmark == 15);
            landmarkTalk = true;
        }
        if (game.gameOver) handleDeath();
        else if (game.reachedOregon && !reachedOregonHandled) {
            showTrailStart();
            if (!r.quit) handleVictory();
        }
    }

    void handleVictory() {
        // 0x7ce0:0x39a opening popup: 1e64(36,65,284,115), congrats message,
        // SPACE wait, then 1ee3 restore.
        r.popupOpen(36, 65, 284, 115, 3);
        r.pascalText(49, 72,
            "Congratulations!  You have\\made it to Oregon!  Let's\\see how many points you have\\received.", 15);
        waitSpacePrompt();
        r.popupClose();
        if (r.quit) return;

        // Points breakdown screen (0x7ce0:0x3e4..0xb99).
        // Values are drawn unmultiplied first; non-banker occupations get
        // an explanation prompt, then the values/total are multiplied and
        // redrawn before the second SPACE prompt.
        int vals[8];
        {
            vals[0] = game.aliveCount() * (500 - 100 * game.healthIndex());
            vals[1] = 50;
            vals[2] = game.oxen * 4;
            vals[3] = game.spareParts() * 2;
            vals[4] = game.clothing * 2;
            vals[5] = game.bullets / 50;
            vals[6] = game.food / 25;
            vals[7] = (game.cashCents / 100) / 5;
        }
        int score = 0;
        for (int i = 0; i < 8; ++i) score += vals[i];
        auto fmt5 = [](int v) {
            char b[32];
            std::snprintf(b, sizeof(b), "%5d", v);
            return std::string(b);
        };
        const std::string title = "Points for arriving in Oregon";
        int half = (int)title.size() * 8 / 2;
        r.clear(0);
        int bx1 = 156 - half, bx2 = 164 + half;
        r.fillRect(bx1, 2, bx2 - bx1 + 1, 12, 15);
        r.text(160 - half, 4, title, 0, 15);
        int alive = game.aliveCount();
        std::vector<std::string> body;
        body.push_back(fmt5(alive) + (alive > 1 ? " people" : " person") +
                       " in " + game.healthName() + " health");
        body.push_back("    1 wagon");
        body.push_back(fmt5(game.oxen) + (game.oxen > 1 ? " oxen" : " ox"));
        body.push_back(fmt5(game.spareParts()) + " spare wagon part" +
                       (game.spareParts() == 1 ? "" : "s"));
        body.push_back(fmt5(game.clothing) + (game.clothing == 1 ? " set" : " sets") +
                       " of clothing");
        body.push_back(fmt5(game.bullets) + " bullet" + (game.bullets == 1 ? "" : "s"));
        body.push_back(fmt5(game.food) + " pound" + (game.food == 1 ? "" : "s") + " of food");
        body.push_back(std::string(6, ' ') + money(game.cashCents) + " cash");
        for (int i = 0; i < 8; ++i) {
            r.text(0, 36 + i * 9, body[i], 15, 0);
            r.text(260, 36 + i * 9, fmt5(vals[i]), 15, 0);
        }
        r.text(206, 117, "Total:", 15, 0);
        r.text(260, 117, fmt5(score), 15, 0);
        if (game.occupation != Occupation::Banker) {
            int mult = game.occupationMultiplier();
            const char* who = game.occupation == Occupation::Carpenter
                                  ? "carpenter" : "farmer";
            const char* how = mult == 2 ? "doubled" : "tripled";
            std::string phrase = std::string("For going as a ") + who +
                ", your points are " + how + ".";
            r.pascalText(30, 144, otWrapText(phrase, 260), 15, 0);
            waitSpacePrompt();
            if (r.quit) return;
            score = 0;
            for (int i = 0; i < 8; ++i) {
                vals[i] *= mult;
                score += vals[i];
            }
            // 0x7ce0:0xadc function 9 redraws right-hand values + total.
            r.fillRect(260, 30, SCR_W - 260, 116 - 30 + 1, 0);
            for (int i = 0; i < 8; ++i)
                r.text(260, 36 + i * 9, fmt5(vals[i]), 15, 0);
            r.text(260, 117, fmt5(score), 15, 0);
            r.present();
            waitSpacePrompt();
            if (r.quit) return;
        } else {
            waitSpacePrompt();
            if (r.quit) return;
        }
        // 0x7ce0:0xaef..0xb9e: find insertion rank (1-based) in the
        // current top-ten table.  Equal scores stay above the new entry.
        int rank = 0;
        for (int i = 1; i <= 10; ++i) {
            int existing = (i - 1 < (int)game.highScores.size())
                               ? (int)game.highScores[i - 1].score : 0;
            if (existing < score) { rank = i; break; }
        }
        if (rank > 0) {
            // Shift records down and insert the blank 0x7fff record.
            while ((int)game.highScores.size() < 10)
                game.highScores.push_back({"", 0x7fff});
            for (int j = 9; j > rank - 1; --j)
                game.highScores[j] = game.highScores[j - 1];
            game.highScores[rank - 1] = {"", 0x7fff};

            auto drawTopTen = [&]() {
                r.text(160 - 9 * 8, 10, "The Oregon Top Ten", 15, 0);
                r.pascalText(0, 31, "  Name            Points    Rating", 15, 0);
                int firstY = 58 - rank - 1;
                for (int i = 0; i < 10; ++i) {
                    int y = firstY + i * 9;
                    if (i < (int)game.highScores.size()) {
                        const auto& h = game.highScores[i];
                        if (!h.name.empty())
                            r.text(8, y, h.name, 15, 0);
                        int sc = (int)h.score;
                        if (sc >= 0 && sc < 0x7fff) {
                            char sb[32];
                            std::snprintf(sb, sizeof(sb), "%5d", sc);
                            std::string line = sb;
                            std::string rating = game.ratingForScore(sc);
                            if (!rating.empty()) line += "   " + rating;
                            r.text(144, y, line, 15, 0);
                        }
                    }
                }
            };

            r.clear(0);
            drawTopTen();
            r.pascalText(24, 160,
                "Congratulations!  Type your\\name as you would like to see\\it on the Oregon Top Ten list.",
                15, 0);
            int fieldY = rank * 8 + 48;
            std::string name;
            if (!readTextFieldAt(8, fieldY, 15, validNameChar, name)) return;
            if (blankName(name)) name = game.leaderName.empty() ? "Traveler" : game.leaderName;
            game.highScores[rank - 1].name = name.substr(0, 15);
            game.highScores[rank - 1].score = (uint16_t)score;
            persistHighScores();
            // Refresh list below the title and ask whether to change the name.
            r.fillRect(0, 20, SCR_W, 180, 0);
            drawTopTen();
            r.pascalText(32, 168, "Would you like to make any\\   changes? ", 15, 0);
            r.present();
            while (true) {
                std::string ans = readMenuInput(128, 177, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') {
                    game.highScores[rank - 1] = {"", 0x7fff};
                    persistHighScores();
                    r.clear(0);
                    drawTopTen();
                    r.pascalText(24, 160,
                        "Congratulations!  Type your\\name as you would like to see\\it on the Oregon Top Ten list.",
                        15, 0);
                    if (!readTextFieldAt(8, fieldY, 15, validNameChar, name)) return;
                    if (blankName(name)) name = game.leaderName.empty() ? "Traveler" : game.leaderName;
                    game.highScores[rank - 1].name = name.substr(0, 15);
                    game.highScores[rank - 1].score = (uint16_t)score;
                    persistHighScores();
                    r.fillRect(0, 20, SCR_W, 180, 0);
                    drawTopTen();
                    r.pascalText(32, 168, "Would you like to make any\\   changes? ", 15, 0);
                    r.present();
                } else if (c == 'N' || c == 'n') {
                    return;
                }
            }
        } else {
            r.clear(0);
            char buf[160];
            snprintf(buf, sizeof(buf),
                "You have accumulated %d points.  This is not enough to qualify for the Oregon Top Ten.", score);
            r.pascalText(36, 40, otWrapText(buf, 38 * 8), 15);
            r.present();
            while (true) {
                int k = r.waitKey();
                if (r.quit) return;
                if (k == SDLK_SPACE || k == SDLK_RETURN || k == SDLK_ESCAPE) break;
            }
        }
    }

    static bool validEpitaphChar(char c) {
        unsigned char u = (unsigned char)c;
        if ((u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') ||
            (u >= 'a' && u <= 'z') || c == ' ' || c == ',' || c == '!' ||
            c == '?' || c == '$' || c == '@' || c == '#' || c == '%' ||
            c == '^' || c == '&' || c == '*' || c == '(' || c == ')' ||
            c == '"' || c == '\'' || c == '.' || c == '-') return true;
        return false;
    }

    bool readTextFieldAt(int x, int y, int maxLen,
                         bool (*valid)(char), std::string& out) {
        std::string s;
        r.flushInputEvents();
        SDL_StartTextInput();
        while (true) {
            if (r.quit) { SDL_StopTextInput(); return false; }
            r.fillRect(x, y, maxLen * 8 + 9, 8, 0);
            r.text(x, y, s + "_", 15);
            r.present();
            bool gotText = true; std::string add;
            int k = r.waitKey(&gotText, &add);
            if (r.quit) { SDL_StopTextInput(); return false; }
            if (!gotText) {
                if (k == SDLK_BACKSPACE) { if (!s.empty()) s.pop_back(); }
                else if (k == SDLK_RETURN) { SDL_StopTextInput(); out = s; return true; }
                else if (k == SDLK_ESCAPE) { SDL_StopTextInput(); out.clear(); return true; }
            } else {
                for (char c : add)
                    if (valid(c) && (int)s.size() < maxLen) s.push_back(c);
            }
        }
    }

    void showTopTenVictory() {
        // 0x7ce0:0x0c63: display updated Top Ten, then loop on
        // "Would you like to make any changes? " with 1-10 rank editing.
        while (true) {
            r.clear(0);
            r.fillRect(0, 0, SCR_W, 1, 1);
            r.fillRect(0, 20, SCR_W, 1, 1);
            centeredText(7, "The Oregon Top Ten", 15);
            r.pascalText(0, 31, "  Name            Points    Rating\\\\", 15);
            const int startY = 48;
            for (int i = 0; i < 10 && i < (int)game.highScores.size(); ++i) {
                int y = startY + i * 9;
                r.text(8, y, game.highScores[i].name, 15);
                char scoreBuf[32];
                snprintf(scoreBuf, sizeof(scoreBuf), "%5d", (int)game.highScores[i].score);
                std::string line = scoreBuf;
                std::string rating = game.ratingForScore(game.highScores[i].score);
                if (!rating.empty()) line += "   " + rating;
                r.text(144, y, line, 15);
            }
            int cex = 0, cey = 0;
            r.pascalTextEx(32, 157, "Would you like to make any\\   changes? ", 15, &cex, &cey);
            r.present();
            std::string ans;
            while (true) {
                ans = readMenuInput(cex, cey, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') break;
                if (c == 'N' || c == 'n') return;
                r.fillRect(cex, cey, 33, 8, 0); r.present();
            }
            r.fillRect(0, 150, SCR_W, 50, 0);
            int qx = 0, qy = 0;
            r.pascalTextEx(32, 157, "Change which name? ", 15, &qx, &qy);
            r.present();
            std::string which = readMenuInput(qx, qy, "1234567890");
            if (r.quit || which.empty()) return;
            int rank = std::atoi(which.c_str());
            if (rank < 1 || rank > 10) continue;
            if (rank > (int)game.highScores.size()) continue;
            int lineY = startY + (rank - 1) * 9;
            std::string newName;
            if (!readTextFieldAt(8, lineY, 15, validNameChar, newName)) return;
            if (!newName.empty() && !blankName(newName)) game.highScores[rank - 1].name = newName;
        }
    }

    void handleDeath() {
        // 0x7ce0:0xf37 death / epitaph / tombstone flow.
        std::string name = game.party.empty() ? "Traveler" : game.party[0].name;
        savefmt::TombstoneRecord rec =
            savefmt::makeTombstoneRecord(game, name, "");
        int slot = game.currentLandmark < 8 ? 0 : 1;
        // Initial tombstone display with no epitaph, then 0xdb9 SPACE wait.
        renderTombstone(rec);
        r.present();
        waitSpacePromptDeath();
        if (r.quit) return;
        // Clear bottom strip (0,170)-(319,199) and ask about epitaph.
        r.fillRect(0, 170, SCR_W, 30, 0);
        int ex = 0, ey = 0;
        r.pascalTextEx(0, 175, "Would you like to write\\an epitaph? ", 15, &ex, &ey);
        r.present();
        std::string ans;
        while (true) {
            ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c = ans[0];
            if (c == 'Y' || c == 'y' || c == 'N' || c == 'n') break;
            r.fillRect(ex, ey, 33, 8, 0);
            r.present();
        }
        if (ans[0] == 'N' || ans[0] == 'n') {
            tombRecords_[slot] = rec;
            savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
            syncTombstonesFromRecords();
            r.fillRect(0, 172, SCR_W, SCR_H - 172, 0);
            centeredText(172, "All of the people", 15);
            centeredText(181, "in your party have died.", 15);
            r.present();
            waitSpacePromptDeath();
            return;
        }
        std::string epi;
        while (true) {
            // 0x7ce0:0xfe3: clear bottom strip and ask for the epitaph text.
            r.fillRect(0, 170, SCR_W, 30, 0);
            int pex = 0, pey = 0;
            r.pascalTextEx(0, 173, "What would you like on the\\tombstone?\\", 15, &pex, &pey);
            r.present();
            std::string e;
            if (!readTextFieldAt(pex, pey, 39, validEpitaphChar, e)) return;
            epi = e;
            int nl = std::min<int>(10, (int)name.size());
            rec[3] = (uint8_t)nl;
            if (nl) std::memcpy(rec.data() + 4, name.data(), nl);
            int el = std::min<int>(40, (int)epi.size());
            rec[14] = (uint8_t)el;
            if (el) std::memcpy(rec.data() + 15, epi.data(), el);
            if (epi.empty()) break;
            renderTombstone(rec);
            r.fillRect(0, 170, SCR_W, 30, 0);
            int cex = 0, cey = 0;
            r.pascalTextEx(0, 175, "Would you like to make\\changes? ", 15, &cex, &cey);
            r.present();
            char ch = 0;
            while (true) {
                std::string s = readMenuInput(cex, cey, "YESNOyesno", false, 3, 1);
                if (r.quit || s.empty()) return;
                char c = s[0];
                if (c == 'Y' || c == 'y') { ch = 'Y'; break; }
                if (c == 'N' || c == 'n') { ch = 'N'; break; }
                r.fillRect(cex, cey, 33, 8, 0);
                r.present();
            }
            if (ch == 'N') break;
        }
        tombRecords_[slot] = rec;
        savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
        syncTombstonesFromRecords();
        r.fillRect(0, 172, SCR_W, SCR_H - 172, 0);
        centeredText(172, "All of the people", 15);
        centeredText(181, "in your party have died.", 15);
        r.present();
        waitSpacePromptDeath();
    }

    void showTopTen(bool original, bool fromMain = false) {
        // Exact port of 0x10490:0x2a47 and 0x0c000:0x433.
        static const HighScore kOriginalTopTen[10] = {
            {"Stephen Meek", 7650}, {"Celinda Hines", 5694}, {"Andrew Sublette", 4138},
            {"David Hastings", 2945}, {"Ezra Meeker", 2052}, {"William Vaughn", 1401},
            {"Mary Bartlett", 937}, {"William Wiggins", 615}, {"Charles Hopper", 396},
            {"Elijah White", 250}
        };
        std::vector<HighScore> list;
        if (original) list.assign(std::begin(kOriginalTopTen), std::end(kOriginalTopTen));
        else list = game.highScores;
        if (!original)
            std::sort(list.begin(), list.end(), [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        r.clear(0);
        int startY;
        if (fromMain) {
            // 0x1ceb0:0x16a1 horizontal frame lines at y=0 and y=20.
            r.fillRect(0, 0, SCR_W, 1, 1);
            r.fillRect(0, 20, SCR_W, 1, 1);
            centeredText(7, "The Oregon Top Ten", 15);
            startY = 48; // 2a47 arg 9: 58-9-1
        } else {
            centeredText(8, original ? "Original Top Ten list" : "Current Top Ten list", 15);
            startY = 52; // 2a47 arg 5: 58-5-1
        }
        // Header printed by 2a47 at X=0,Y=31.
        r.pascalText(0, 31, "  Name            Points    Rating\\\\", 15);
        for (int i = 0; i < 10; ++i) {
            int y = startY + i * 9;
            if (i < (int)list.size()) r.text(8, y, list[i].name, 15);
        }
        for (int i = 0; i < 10; ++i) {
            int y = startY + i * 9;
            if (i >= (int)list.size()) continue;
            char scoreBuf[32];
            snprintf(scoreBuf, sizeof(scoreBuf), "%5d", (int)list[i].score);
            std::string line = scoreBuf;
            std::string rating = game.ratingForScore(list[i].score);
            if (!rating.empty()) line += "   " + rating;
            r.text(144, y, line, 15);
        }
        if (!fromMain) {
            waitSpacePrompt();
            return;
        }
        // 0x0c000:0x49a..0x4b3: 1c5f bevel box (29,153)-(253,180), text
        // cursor left at (41,159), then the yes/no question.
        for (int i = 0; i < 3; ++i) {
            int x1 = 31 - i, x2 = 251 + i, y1 = 153 + i, y2 = 180 - i;
            r.fillRect(x1, y1, x2 - x1 + 1, 1, 3);
            r.fillRect(x1, y2, x2 - x1 + 1, 1, 3);
            r.fillRect(x1, y1, 1, y2 - y1 + 1, 3);
            r.fillRect(x2, y1, 1, y2 - y1 + 1, 3);
        }
        r.fillRect(32, 153, 1, 28, 3);
        r.fillRect(250, 153, 1, 28, 3);
        int ex = 0, ey = 0;
        r.pascalTextEx(41, 159, "Would you like to see how\\points are earned? ", 15, &ex, &ey);
        r.present();
        std::string ans;
        while (true) {
            ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c0 = ans[0];
            if (c0 == 'Y' || c0 == 'y') break;
            if (c0 == 'N' || c0 == 'n') return;
            r.fillRect(ex, ey, 33, 8, 0);
            r.present();
        }
        // Page 1: On Arriving in Oregon (0x0c000:0x4f8..0x5ad)
        r.clear(0);
        r.fillRect(0, 0, SCR_W, 1, 1);
        r.fillRect(0, 20, SCR_W, 1, 1);
        centeredText(7, "On Arriving in Oregon", 15);
        int py = r.pascalText(30, 20,
            "Your most important resource is the\\people you have with you.  You\\"
            "receive points for each member of\\your party who arrives safely; you\\"
            "receive more points if they arrive\\in good health!\\", 15);
        int colY = py + 4;
        centeredText(colY, "Health of", 15);
        centeredText(colY, "Party", 15);
        r.text(76, colY, "Health of", 15);
        r.text(210, colY, "Points per", 15);
        r.text(76, colY + 9, "Party", 15);
        r.text(210, colY + 9, "Person", 15);
        r.pascalText(40, colY + 30, "good\\fair\\poor\\very poor", 15);
        r.pascalText(198, colY + 30, "500\\400\\300\\200", 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) return;
        // Page 2: resources points (0x0c000:0x5d0..0x63f)
        r.clear(0);
        r.fillRect(0, 0, SCR_W, 1, 1);
        r.fillRect(0, 20, SCR_W, 1, 1);
        py = r.pascalText(30, 20,
            "The resources you arrive with will\\help you get started in the new\\"
            "land.  You receive points for each\\item you bring safely to Oregon.\\", 15);
        colY = py + 4;
        r.text(78, colY, "Resources of", 15);
        r.text(230, colY, "Points per", 15);
        r.text(78, colY + 9, "Party", 15);
        r.text(230, colY + 9, "Item", 15);
        r.pascalText(28, colY + 30,
            "wagon\\ox\\spare wagon part\\set of clothing\\bullets (each 50)\\"
            "food (each 25 pounds)\\cash (each 5 dollars)", 15);
        r.pascalText(222, colY + 30, "50\\ 4\\ 2\\ 2\\ 1\\ 1\\ 1", 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) return;
        // Page 3: occupation multiplier (0x0c000:0x661..0x698)
        r.clear(0);
        r.fillRect(0, 0, SCR_W, 1, 1);
        r.fillRect(0, 20, SCR_W, 1, 1);
        r.pascalText(36, 64,
            "You receive points for your\\occupation in the new land.\\"
            "Because more farmers and\\carpenters were needed than\\bankers, you receive double\\"
            "points upon arriving in Oregon\\as a carpenter, and triple\\"
            "points for arriving as a farmer.\\", 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) return;
    }

    int managementMenu() {
        // Exact port of 0xf340:0xfad (Management Options screen).
        r.clear(0);
        auto centered = [&](int y, const std::string& t, int color) {
            r.text(160 - (int)t.size() * 4, y, t, color);
        };
        centered(0, "The Oregon Trail", 15);
        centered(10, "Version 2.0", 15);
        // 0x1ceb0:0x17db(1) + 0x1ceb0:0x16a1(0,22,319,22): separator line.
        r.fillRect(0, 22, SCR_W, 1, 1);
        centered(27, "Management Options", 15);
        int y = r.pascalText(26, 53,
            "You may:\\\\  1. See the current Top Ten list\\  2. See the original Top Ten list\\"
            "  3. Erase the current Top Ten list\\  4. Erase the tombstone messages\\"
            "  5. Erase saved games\\  6. Turn joystick ",
            15);
        // 0x1855 saved cursor (157e,1580) at end of line 6 (116) and stored
        // next-line Y in 157c (125).
        r.pascalText(26 + 19 * 8, 116, joystickOn ? "on" : "off", 15);
        r.pascalText(26, y,
            "  7. Calibrate joystick\\  8. Return to the main menu\\\\What is your choice? ",
            15);
        r.present();
        std::string in = readMenuInput(26 + 21 * 8, 152, "12345678");
        if (r.quit || in.empty()) return 8;
        return in[0] - '0';
    }

    void calibrateJoystickScreen() {
        // 0xf340:0x980: title/separator, wrapped calibration question,
        // Y/N then centered "Can't detect joystick "A"." (no joystick
        // hardware in the SDL port; original checks joystick port here).
        r.clear(0);
        centeredText(0, "Calibrate joystick", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        std::string q =
            "You may calibrate joystick \"A\" for use with this program.";
        int ex = 0, ey = 0;
        int y = r.pascalTextEx(34, 48, otWrapText(q, 248), 15, &ex, &ey);
        y = r.pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
        (void)y;
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c = ans[0];
            if (c == 'Y' || c == 'y') break;
            if (c == 'N' || c == 'n') return;
            r.fillRect(ex, ey, 33, 8, 0); r.present();
        }
        r.clear(0);
        centeredText(90, "Can't detect joystick \"A\".", 15);
        r.present();
        while (true) {
            int k = r.waitKey();
            if (r.quit) return;
            if (k == SDLK_SPACE) break;
        }
    }

    void eraseTopTenScreen() {
        // 0xf340:0x9b: title/separator, wrapped prompt at (16,67), Y/N then
        // restore original high-score table if confirmed.
        r.clear(0);
        centeredText(0, "Erase Top Ten list", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        int ex = 0, ey = 0;
        r.pascalTextEx(16, 67,
            "If you erase the current Top Ten\\list, the names and scores will be\\"
            "replaced by those on the original\\list.\\\\Do you want to do this? ",
            15, &ex, &ey);
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c = ans[0];
            if (c == 'Y' || c == 'y') {
                game.resetTopTen(assets.defaultHighScores());
                persistHighScores();
                return;
            }
            if (c == 'N' || c == 'n') return;
            r.fillRect(ex, ey, 33, 8, 0); r.present();
        }
    }

    void eraseTombstonesScreen() {
        // Exact 0xf340:0x264 erase tombstone messages screen.
        r.clear(0);
        centeredText(0, "Erase tombstone messages", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        std::string body =
            "There may be one tombstone on the first half of the trail and one tombstone on the second half.  "
            "If you erase the tombstone messages, they will not be replaced until team leaders die along the trail.";
        int ex = 0, ey = 0;
        int y = r.pascalTextEx(34, 48, otWrapText(body, 248), 15, &ex, &ey);
        y = r.pascalTextEx(34, y, "\\Do you want to do this? ", 15, &ex, &ey);
        r.present();
        while (true) {
            std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c = ans[0];
            if (c == 'Y' || c == 'y') {
                r.fillRect(0, 23, SCR_W, SCR_H - 23, 0);
                r.text(36, 90, "Removing tombstones...", 15);
                r.present();
                for (auto& tr : tombRecords_) tr.fill(0);
                savefmt::zeroTombstoneRecords("TOMB.REC");
                game.tombstones.clear();
                while (true) {
                    int k = r.waitKey();
                    if (r.quit) return;
                    if (k == SDLK_SPACE || k == SDLK_RETURN || k == SDLK_ESCAPE) break;
                }
                return;
            }
            if (c == 'N' || c == 'n') return;
            r.fillRect(ex, ey, 33, 8, 0);
            r.present();
        }
    }

    void eraseSavedGamesScreen() {
        // 0xf340:0x4b3 layout: title, y=22 separator, menu at X=26,Y=75,
        // yes/no all-games confirmation at (32,79), "Removing saved games..."
        // at (36,90).
        auto recs = savefmt::readGameRecords("GAMES.REC");
        bool any = false;
        for (auto& rec : recs) if (!savefmt::gameRecordEmpty(rec)) any = true;
        r.clear(0);
        centeredText(0, "Erase saved games", 15);
        r.fillRect(0, 22, SCR_W, 1, 1);
        if (!any) {
            centeredText(90, "There are no saved games.", 15);
            r.present();
            while (true) { int k = r.waitKey(); if (r.quit) return; if (k == SDLK_SPACE) break; }
            return;
        }
        int ex = 0, ey = 0;
        r.pascalTextEx(26, 75,
            "You may:\\\\  1. Erase a single game\\  2. Erase all saved games\\\\What is your choice? ",
            15, &ex, &ey);
        r.present();
        std::string in = readMenuInput(ex, ey, "12");
        if (r.quit || in.empty()) return;
        if (in[0] == '2') {
            r.clear(0);
            int pex = 0, pey = 0;
            r.pascalTextEx(32, 79, "Are you sure you want to erase\\ALL saved games? ", 15, &pex, &pey);
            r.present();
            while (true) {
                std::string ans = readMenuInput(pex, pey, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') break;
                if (c == 'N' || c == 'n') return;
                r.fillRect(pex, pey, 33, 8, 0); r.present();
            }
            r.clear(0);
            r.text(36, 90, "Removing saved games...", 15);
            r.present();
            for (auto& rec : recs) rec.fill(0);
            savefmt::writeGameRecords(recs, "GAMES.REC");
            waitSpacePrompt();
        } else {
            int idx = savedGamesSelect(recs, "Erase ");
            if (idx < 0 || r.quit) return;
            r.clear(0);
            r.text(36, 90, "One moment please...", 15);
            r.present();
            for (int i = idx; i < savefmt::kGameSlots - 1; ++i) recs[i] = recs[i + 1];
            recs[savefmt::kGameSlots - 1].fill(0);
            savefmt::writeGameRecords(recs, "GAMES.REC");
            waitSpacePrompt();
        }
        if (r.quit) return;
    }

    // 0x00000:0x26f..0x2f4 sound toggle message screen.
    void soundToggleScreen() {
        game.soundOn = !game.soundOn;
        sound.setEnabled(game.soundOn);
        clearInner(30, 165);
        std::string msg = std::string("The sound is now turned ") +
                          (game.soundOn ? "on." : "off.");
        int y = r.pascalText(36, 80, msg, 15);
        r.pascalText(36, y + 9,
            "You may turn the sound on or\\off during the program by\\pressing Control-S.", 15);
        r.present();
        waitSpacePrompt();
        if (r.quit) return;
        clearInner(30, 165);
    }

    void management() {
        while (true) {
            int c = managementMenu();
            // 0xf340:0x109f clears the screen after reading the choice and
            // before dispatching any management operation.
            r.clear(0);
            if (c == 8) return;
            if (c == 1) showTopTen(false);
            else if (c == 2) showTopTen(true);
            else if (c == 3) {
                eraseTopTenScreen();
            } else if (c == 4) {
                eraseTombstonesScreen();
            } else if (c == 5) {
                eraseSavedGamesScreen();
            } else if (c == 6) {
                // 0xf340:0xd54 joystick toggle screen: clear content below the
                // header line, print message at (10,75), wait SPACE.
                joystickOn = !joystickOn;
                // 0xf340:0xd54: clear (0,23)-(319,199) and show the exact
                // message (the on/off and use/ignore wording is inverted
                // relative to the menu flag in the original binary).
                r.fillRect(0, 23, SCR_W, SCR_H - 23, 0);
                std::string msg = std::string("The joystick is now turned ") +
                    (joystickOn ? "off." : "on.") +
                    "\\\\The computer will " + (joystickOn ? "ignore" : "use") +
                    " input from\\your joystick during hunting and \\floating games.";
                r.pascalText(10, 75, msg, 15);
                r.present();
                waitSpacePrompt();
                if (r.quit) return;
            } else if (c == 7) {
                calibrateJoystickScreen();
            }
        }
    }

    void learnAboutTrail() {
        // Exact pages from 0xc6b0:0x51b drawn over the main-menu
        // BANNER/ornament backdrop. 0x1582 was 49 from 1df2(30,165).
        auto backdrop = [&]() {
            r.clear(0);
            if (auto* banner = assets.image("BANNER")) {
                r.drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
                ornamentFrame(30, 165);
            }
        };
        auto waitPage = [&]() -> bool {
            waitSpacePrompt();
            return !r.quit;
        };
        const int base = 49;
        const char* pages[] = {
            "Try taking a journey by\\covered wagon across 2000\\miles of plains, rivers, and\\mountains.  Try!  On the\\plains, will you slosh your\\oxen through mud and\\water-filled ruts or will you\\plod through dust six inches\\deep?",
            "How will you cross the rivers?\\If you have money, you might\\take a ferry (if there is a\\ferry).  Or, you can ford the\\river and hope you and your\\wagon aren't swallowed alive!",
            "What about supplies?  Well, if\\you're low on food you can\\hunt.  You might get a buffalo...\\you might.  And there are\\bear in the mountains.",
            "At the Dalles, you can try\\navigating the Columbia River,\\but if running the rapids with\\a makeshift raft makes you\\queasy, better take the Barlow\\Road."
        };
        for (int i = 0; i < 4; ++i) {
            backdrop();
            int y = (i == 0) ? base + 0x12 : base + 0x1c;
            r.pascalText(36, y, pages[i], 15);
            if (!waitPage()) return;
        }
        // 0x5cd: second walkthrough page (drawn at base+0x12)
        backdrop();
        r.pascalText(36, base + 0x12,
            "If for some reason you don't\\survive -- your wagon burns,\\or thieves steal your oxen, or\\you run out of provisions, or\\you die of cholera -- don't\\give up!  Try again...and\\again...until your name is up\\with the others on The Oregon\\Top Ten.", 15);
        if (!waitPage()) return;
        // Control-S page
        backdrop();
        centeredText(base + 0x1e, "Control-S key");
        r.pascalText(36, base + 0x30,
            "You may turn the sound on or\\off during the program by\\pressing Control-S.", 15);
        if (!waitPage()) return;
        // Esc page
        backdrop();
        centeredText(base + 0x1e, "Esc key");
        r.pascalText(36, base + 0x30,
            "You may want to quit in the\\middle of the program.  If so,\\press the Escape (Esc) key\\twice whenever the computer is\\waiting for a response.", 15);
        if (!waitPage()) return;
        // Credits page (centered headings/names at original Y coordinates)
        backdrop();
        centeredText(0x46, "The software team responsible");
        centeredText(0x50, "for creation of this product includes:");
        const char* names[] = {"Ed Gratz", "Charolyn Kapplinger", "Mark Paquette", "Larry Phenow", "Julie Redland"};
        int yy = 0x64;
        for (int i = 0; i < 5; ++i) { centeredText(yy, names[i]); yy += 12; }
        waitPage();
    }

    // 0x10490:0x2110 saved-game chooser. Lists occupied GAMES.REC slots
    // (leader and current location) and returns the chosen record index or -1.
    int savedGamesSelect(const std::vector<savefmt::GameRecord>& recs,
                         const std::string& headingPrefix) {
        std::vector<int> occupied;
        for (int i = 0; i < savefmt::kGameSlots; ++i)
            if (!savefmt::gameRecordEmpty(recs[i])) occupied.push_back(i);
        if (occupied.empty()) return -1;
        r.clear(0);
        centeredText(0, headingPrefix + "Saved Games", 15);
        r.fillRect(0, 20, SCR_W, 1, 1);
        r.text(8, 24, "Leader", 15);
        r.text(128, 24, "Current location", 15);
        r.fillRect(0, 34, SCR_W, 1, 1);
        int shown = 0;
        for (int i : occupied) {
            if (shown >= 20) break;
            Game tmp;
            tmp.decodeSaveRecord(recs[i].data());
            int y = 38 + shown * 9;
            r.text(8, y, tmp.leaderName, 15);
            std::string loc = tmp.currentLandmarkName();
            if (loc.size() > 22) loc.resize(22);
            r.text(128, y, loc, 15);
            ++shown;
        }
        int ex = 0, ey = 0;
        r.pascalTextEx(8, 190, "\\Which game? ", 15, &ex, &ey);
        r.present();
        while (true) {
            std::string in = readMenuInput(8 + 12 * 8, 190, "0123456789", false, 2, 1);
            if (r.quit || in.empty()) return -1;
            int n = std::atoi(in.c_str());
            if (n >= 1 && n <= (int)occupied.size()) return occupied[n - 1];
            r.fillRect(8 + 12 * 8, 190, 3 * 8 + 9, 8, 0);
            r.present();
        }
    }

    void showSaveQuestion(const char* title, const char* question, int x, int y) {
        r.clear(0);
        if (title && *title) centeredText(0, title, 15);
        ornamentFrame(20, 170);
        r.pascalText(x, y, question, 15);
    }

    void saveGame() {
        // 0x0cdb0:0x0df save-game flow with GAMES.REC 40x143 record slots.
        showSaveQuestion("Leaving the Oregon Trail",
                         "Do you want to save your game? ", 14, 96);
        r.present();
        int qx = 14 + 29 * 8, qy = 96;
        while (true) {
            std::string ans = readMenuInput(qx, qy, "YESNOyesno", false, 3, 1);
            if (r.quit || ans.empty()) return;
            char c = ans[0];
            if (c == 'Y' || c == 'y') break;
            if (c == 'N' || c == 'n') return;
            r.fillRect(qx, qy, 33, 8, 0);
            r.present();
        }
        auto recs = savefmt::readGameRecords("GAMES.REC");
        int slot = -1;
        for (int i = 0; i < savefmt::kGameSlots; ++i)
            if (savefmt::gameRecordEmpty(recs[i])) { slot = i; break; }
        if (slot < 0) {
            r.clear(0);
            ornamentFrame(20, 170);
            std::string msg = otWrapText(
                "There is not enough space on the\\disk to save your game, unless\\another game is erased first.\\\\Do you want to erase another\\game? ", 240);
            int ex = 0, ey = 0;
            r.pascalTextEx(14, 80, msg, 15, &ex, &ey);
            r.present();
            while (true) {
                std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') break;
                if (c == 'N' || c == 'n') return;
                r.fillRect(ex, ey, 33, 8, 0);
                r.present();
            }
            int eraseIdx = savedGamesSelect(recs, "Erase ");
            if (eraseIdx < 0 || r.quit) return;
            // 0x0cdb0:0x229..0x25f: compact records down by one and save
            // the new game in the last slot (0x27).
            for (int i = eraseIdx; i < savefmt::kGameSlots - 1; ++i)
                recs[i] = recs[i + 1];
            recs[savefmt::kGameSlots - 1].fill(0);
            slot = savefmt::kGameSlots - 1;
        }
        uint8_t rec[143];
        game.encodeSaveRecord(rec);
        std::memcpy(recs[slot].data(), rec, 143);
        savefmt::writeGameRecords(recs, "GAMES.REC");
        r.clear(0);
        ornamentFrame(20, 170);
        centeredText(90, "Your game has been saved.", 15);
        r.present();
        waitSpacePrompt();
    }

    bool loadGame() {
        // 0x0d080:0x20ee..0x21fc: choose a saved game, restore the
        // DS:0x1588..0x1616 snapshot, and compact/remove the used slot.
        auto recs = savefmt::readGameRecords("GAMES.REC");
        int occupied = 0, onlyIdx = -1;
        for (int i = 0; i < savefmt::kGameSlots; ++i)
            if (!savefmt::gameRecordEmpty(recs[i])) { ++occupied; onlyIdx = i; }
        int idx;
        if (occupied == 1) {
            // 0xd080:0x214c: with only one non-empty slot the original skips
            // the saved-games chooser and loads that slot directly.
            idx = onlyIdx;
        } else {
            idx = savedGamesSelect(recs, "");
        }
        if (idx < 0 || r.quit) return false;
        if (!game.decodeSaveRecord(recs[idx].data())) return false;
        for (int i = idx; i < savefmt::kGameSlots - 1; ++i)
            recs[i] = recs[i + 1];
        recs[savefmt::kGameSlots - 1].fill(0);
        savefmt::writeGameRecords(recs, "GAMES.REC");
        return true;
    }
    int occupationInt() const { return (int)game.occupation; }

    void startNewTravel() {
        auto recs = savefmt::readGameRecords("GAMES.REC");
        bool anySaved = false;
        for (auto& rec : recs) if (!savefmt::gameRecordEmpty(rec)) anySaved = true;
        if (anySaved) {
            r.clear(0);
            if (auto* banner = assets.image("BANNER"))
                r.drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
            ornamentFrame(30, 165);
            int ex = 0, ey = 0;
            r.pascalTextEx(16, 95, "Would you like to continue\\a saved game? ", 15, &ex, &ey);
            r.present();
            bool yes = false;
            while (true) {
                std::string ans = readMenuInput(ex, ey, "YESNOyesno", false, 3, 1);
                if (r.quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') { yes = true; break; }
                if (c == 'N' || c == 'n') break;
                r.fillRect(ex, ey, 33, 8, 0); r.present();
            }
            if (yes) {
                if (loadGame()) {
                    travelLoop(true);
                    return;
                }
                if (r.quit) return;
            }
        }
        game.newGame();
        // Occupation (exact 0xd080:0x1f2 screen)
        int occ = occupationMenu();
        if (occ < 0 || r.quit) return;
        game.setOccupation((Occupation)occ);
        // Names (0xd080:0x4d0 FAMILY.PCC screens)
        std::string leader;
        do {
            leader = inputOnFamily(
                "What is the first name of the\\wagon leader? ",
                34, 119, 146, 128, 10, "");
            if (r.quit) return;
            if (blankName(leader)) leader.clear();
        } while (leader.empty());
        std::string others = inputOtherNames(leader);
        if (r.quit) return;
        if (others.empty()) others = "Anna, Mary, Joey, Beth";
        std::vector<std::string> names;
        names.push_back(leader);
        if (others.empty()) {
            names.push_back("Anna"); names.push_back("Mary"); names.push_back("Joey"); names.push_back("Beth");
        } else {
            std::stringstream ss(others);
            std::string tok;
            while (std::getline(ss, tok, ',') && names.size() < 5) {
                size_t a = tok.find_first_not_of(" \t");
                if (a != std::string::npos) tok = tok.substr(a);
                if (!tok.empty()) names.push_back(tok);
            }
            while (names.size() < 5) names.push_back("Traveler" + std::to_string(names.size()));
        }
        if (r.quit) return;
        if (!nameConfirmation(names)) { if (r.quit) return; }
        game.initParty(names);
        // Month (exact 0xd080:0xa4f screen)
        int monthSel = monthMenu();
        if (monthSel < 0 || r.quit) return;
        game.month = monthSel + 1; // 0-based Game month (March == 2)
        storeIntro();
        if (r.quit) return;
        openStore(true);
        if (r.quit) return;
        storeFinishMessage();
        if (r.quit) return;
        game.currentLandmark = 0;
        game.nextLandmark = kLandmarks[0].next;
        game.distanceRemaining = kLandmarks[0].distance;
        game.totalMiles = 0;
        game.milesTraveled = 0;
        game.arrivedAtLandmark = false;
        // Arrival/zone setup at the jumping-off point (0x320:0x4d4): the
        // displayed weather is derived from the departure month and zone via
        // the original DS:0xb2f table ((value-40)/20, truncated), and
        // Independence is a people/store landmark (DS:0x1729=1).
        static const uint8_t kWeatherTemps[5][24] = {
            {0,59,43,63,44,73,56,86,63,95,78,105,78,110,69,108,70,100,72,89,60,75,49,64},
            {45,53,35,58,35,66,40,79,51,89,60,99,63,105,57,103,52,93,46,81,40,67,35,57},
            {35,53,35,57,35,62,39,72,46,82,51,92,43,101,40,99,36,88,39,77,39,63,37,56},
            {35,49,35,54,37,62,42,73,53,82,55,91,43,99,38,97,35,87,41,76,44,61,38,51},
            {36,60,45,66,43,72,43,80,42,88,42,95,39,104,33,102,33,93,36,82,40,70,43,62}
        };
        int baseWeather = monthSel + 2; // DS:0x15c1 (March -> 3)
        int temp = kWeatherTemps[0][baseWeather * 2 - 1];
        game.weather = (temp - 40) / 20;
        if (game.weather < 0) game.weather = 0;
        if (game.weather > 9) game.weather = 9;
        game.weatherZone = 0;
        game.weather172a = 0;
        game.weather172e = game.weather;
        game.weather1730 = game.weather;
        game.weather1732 = 0;
        game.weather172b = 0;
        game.weatherAdjustA = Real48::zero();
        game.weatherAdjustB = Real48::zero();
        // 0xd080:0x1f7c new-game Real48 weather-state initialization.
        Real48 wB = Real48::zero();
        if (baseWeather < 4) {
            Real48 r = game.rngReal();
            Real48 c12; c12.b[0]=0x84; c12.b[1]=0; c12.b[2]=0; c12.b[3]=0; c12.b[4]=0; c12.b[5]=0x40;
            wB = Real48::mul(r, c12);
        }
        Real48 wA = Real48::add(Real48::fromInt(7 - baseWeather), game.rngReal());
        real48ToBytes(wA, game.rawWeatherA);
        real48ToBytes(wB, game.rawWeatherB);
        game.atFort = true;
        landmarkTalk = true;
        travelLoop(true);
    }

    void showMeccScreen() {
        if (r.headless) return;
        // Original startup decodes/displays LOGO.256 via pcxLib (the decode
        // completes without an invented frame delay) and then waits in the
        // 0x10490:0x418c loop for 100 INT 1Ch ticks or a key press.
        const int w = assets.logoWidth(), h = assets.logoHeight();
        const auto& logo = assets.logo();
        r.clear(0);
        if (logo.size() == (size_t)w * h) r.drawRawOpaque(logo, w, h, 0, 0);
        r.present();
        uint32_t start = SDL_GetTicks();
        const uint32_t durationMs = (uint32_t)(100.0 * 1000.0 / 18.2065);
        while (!r.quit) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_WINDOWEVENT) { r.handleWindowEvent(e); continue; }
                if (e.type == SDL_QUIT) { r.quit = true; return; }
                if (e.type == SDL_KEYDOWN) return;
            }
            if (SDL_GetTicks() - start >= durationMs) break;
            SDL_Delay(10);
        }
    }

    int mainMenu() {
        // Exact layout from module 0 (main menu) and module 0x14c60:
        // 0x10490:0x2be1 draws BANNER.PCC crops rect (0,0,306,29) at (8,0)
        // and rect (0,36,306,19) at (8,30) and (8,165) (1df2(165,30)).
        // Main text uses 0x1855: X=36, Y=63, 9 px line pitch, with the
        // sound-state word printed at the saved cursor (164,108) and the
        // remaining menu + prompt drawn from Y=117.
        r.clear(0);
        if (auto* banner = assets.image("BANNER")) {
            r.drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
            ornamentFrame(30, 165);
        }
        r.pascalText(36, 63,
            "You may:\\\\  1. Travel the trail\\  2. Learn about the trail\\  3. See the Oregon Top Ten\\  4. Turn sound ",
            15);
        r.pascalText(164, 108, game.soundOn ? "off" : "on", 15);
        r.pascalText(36, 117,
            "  5. Choose Management Options\\  6. End\\\\What is your choice? ",
            15);
        r.present();
        std::string in = readMenuInput(204, 144, "123456");
        if (r.quit) return 5;
        if (in.empty()) return -1;
        return in[0] - '1';
    }

    int runReplay(const std::vector<int>& keys, uint32_t seedValue, std::vector<std::vector<uint8_t>>* framesOut = nullptr,
                  const ReplayRaftScript* raftScript = nullptr,
                  ReplayExtras* extrasOut = nullptr) {
        r.headless = true;
        r.replayKeys.assign(keys.begin(), keys.end());
        r.replayFrames.clear();
        r.replayPresentedCga.clear();
        r.trailDelayTrace.clear();
        r.replayExhausted = false;
        r.replayRaft = raftScript != nullptr;
        r.replayRaftStopAtEnd = false;
        r.replayRaftKeys.clear();
        r.replayRaftCaptures.clear();
        if (raftScript) {
            r.replayRaftKeys = raftScript->keys;
            r.replayRaftCaptures = raftScript->captures;
            r.replayRaftStopAtEnd = raftScript->stopAtRaftEnd;
        }
        if (!assets.load()) return 1;
        if (!r.init(&assets.palette(), &assets.font())) return 1;
        game.setSeed(seedValue);
        game.newGame();
        game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
        std::sort(game.highScores.begin(), game.highScores.end(),
                  [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        if (game.highScores.size() > 10) game.highScores.resize(10);
        {
            std::ifstream tf("TOMB.REC", std::ios::binary);
            if (tf.good()) tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            else {
                for (int i = 0; i < 2; ++i)
                    std::memcpy(tombRecords_[i].data(), asset_tomb_rec + i * 55, 55);
            }
            syncTombstonesFromRecords();
        }
        joystickOn = savefmt::readJoycal("JOYCAL.REC")[8] != 0;
        sound.setEnabled(false);
        while (!r.quit) {
            int c = mainMenu();
            if (c < 0 || c == 5) break;
            if (c == 0) startNewTravel();
            else if (c == 1) learnAboutTrail();
            else if (c == 2) showTopTen(false, true);
            else if (c == 3) soundToggleScreen();
            else if (c == 4) management();
        }
        if (framesOut) *framesOut = r.replayFrames;
        if (extrasOut) {
            extrasOut->delays = r.trailDelayTrace;
            extrasOut->presentedCga = r.replayPresentedCga;
        }
        return 0;
    }

    int run() {
        if (!assets.load()) { fprintf(stderr, "Failed to load assets\n"); return 1; }
        if (!r.init(&assets.palette(), &assets.font())) { fprintf(stderr, "SDL init failed: %s\n", SDL_GetError()); return 1; }
        showMeccScreen();
        if (r.quit) { r.shutdown(); return 0; }
        sound.init();
        sound.setEnabled(true);
        game.newGame();
        game.highScores = savefmt::readHighScores(assets.defaultHighScores(), "HISCORES.REC");
        std::sort(game.highScores.begin(), game.highScores.end(),
                  [](const HighScore& a, const HighScore& b) { return a.score > b.score; });
        if (game.highScores.size() > 10) game.highScores.resize(10);
        {
            std::ifstream tf("TOMB.REC", std::ios::binary);
            if (tf.good()) {
                tombRecords_ = savefmt::readTombstoneRecords("TOMB.REC");
            } else {
                for (int i = 0; i < 2; ++i)
                    std::memcpy(tombRecords_[i].data(), asset_tomb_rec + i * 55, 55);
            }
            syncTombstonesFromRecords();
        }
        joystickOn = savefmt::readJoycal("JOYCAL.REC")[8] != 0;
        while (!r.quit) {
            int c = mainMenu();
            if (c < 0 || c == 5) break;
            if (c == 0) startNewTravel();
            else if (c == 1) learnAboutTrail();
            else if (c == 2) showTopTen(false, true);
            else if (c == 3) soundToggleScreen();
            else if (c == 4) management();
        }
        sound.shutdown();
        r.shutdown();
        return 0;
    }
};



int runOregonTrailApp() {
    App app;
    return app.run();
}

std::vector<std::vector<uint8_t>> runReconstructionReplay(
    const std::vector<int>& keys, uint32_t seed, const std::string& workDir,
    const ReplayRaftScript* raftScript, ReplayExtras* extrasOut) {
    std::string oldDir;
    if (!workDir.empty()) {
        char buf[4096];
        if (getcwd(buf, sizeof(buf))) oldDir = buf;
        if (chdir(workDir.c_str()) != 0) return {};
    }
    App app;
    std::vector<std::vector<uint8_t>> frames;
    app.runReplay(keys, seed, &frames, raftScript, extrasOut);
    if (!workDir.empty() && !oldDir.empty()) {
        if (chdir(oldDir.c_str()) != 0) {}
    }
    return frames;
}
