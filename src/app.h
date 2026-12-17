#pragma once
#include <SDL.h>
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "asset_loader.h"
#include "game.h"
#include "save_format.h"
#include "sound.h"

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
    std::vector<uint8_t> popupSaved;
    int popupX1 = 0, popupY1 = 0, popupX2 = -1, popupY2 = -1;
    bool popupOpenState = false; // original DS:0x1578 popup-open flag

    bool init(const Palette* p, const BitmapFont* f);
    void shutdown();
    void popupOpen(int x1, int y1, int x2, int y2, int borderColor = 3);
    void rRect(int x, int y, int w, int h, int c);
    void popupClose();
    void clear(int idx = 0);
    void setClip(int x1, int y1, int x2, int y2);
    void resetClip();
    void pixel(int x, int y, int c);
    void fillRect(int x, int y, int w, int h, int c);
    void line(int x1, int y1, int x2, int y2, int c);
    void rect(int x, int y, int w, int h, int c);
    void panel(int x, int y, int w, int h, int bg = 0, int border = 15);
    void drawImageRect(const IndexedImage* img, int dx, int dy, int clipX, int clipY, int clipW, int clipH);
    void drawImage(const IndexedImage* img, int dx, int dy);
    void drawRaw(const std::vector<uint8_t>& px, int w, int h, int dx, int dy, int clipY, int clipH);
    void drawImageOpaque(const IndexedImage* img, int dx, int dy);
    void drawSprite(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, bool transparent = true);
    void drawSpriteKey(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, int keyColor);
    void drawRawOpaque(const std::vector<uint8_t>& px, int w, int h, int dx, int dy);
    void glyph(int x, int y, unsigned char ch, int color, int bg = -1);
    void text(int x, int y, const std::string& s, int color = 15, int bg = 0);
    int pascalTextEx(int x, int y, const std::string& s, int color, int* endX, int* endY, int bg = 0);
    int pascalText(int x, int y, const std::string& s, int color = 15, int bg = 0);
    std::vector<std::string> wrap(const std::string& text, int maxChars);
    int textWrapped(int x, int y, const std::string& s, int color, int maxChars, int lineHeight = 9);
    std::vector<uint8_t> composeCgaDisplay() const;
    void trailDelay(int ms);
    void present();
    void cgaSet(int x, int y, int on);
    void cgaClear(int on = 0);
    void cgaText(int x, int y, const std::string& s, int color = 15);
    bool isEnterKey(SDL_Keycode k);
    void handleWindowEvent(const SDL_Event& e);
    void flushInputEvents();
    int waitKey(bool* gotText = nullptr, std::string* textOut = nullptr);
    int pollKeyNonBlocking();
};

// Original DS:0x1618 / DS:0x177c day-loop stop flags.
extern bool eventStopRequested;
extern bool eventTradeStop;
extern bool landmarkTalk; // original DS:0x1729
extern Renderer r;
extern AssetStore assets;
extern OplSound sound;
extern Game game;
extern bool joystickOn; // DS:0x1411
extern int talkCycle;   // DS:0x1740
extern std::array<savefmt::TombstoneRecord, 2> tombRecords_;
extern int activeTombSlot_;
