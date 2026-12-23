#include "render.h"

#include <SDL.h>

#include <algorithm>
#include <cstring>
#include "helpers.h"

namespace render
{

  static void handleWindowEvent(const SDL_Event& e);

  static SDL_Window* win = nullptr;
  static SDL_Renderer* ren = nullptr;
  static SDL_Texture* tex = nullptr;
  static SDL_Joystick* joystick = nullptr;
  static bool joystickDetected = false;
  static int joyXMin = 6, joyXMax = 15, joyYMin = 6, joyYMax = 15;
  static int lastJoyX = 0, lastJoyY = 0;
  static int lastJoyButton1 = 0, lastJoyButton2 = 0;
  uint8_t fb[SCR_W * SCR_H] {};
  static uint32_t rgba[SCR_W * SCR_H] {};
  static const Palette* pal = nullptr;
  static const BitmapFont* font = nullptr;
  bool quit = false;
  bool headless = false;
  std::deque<int> replayKeys;
  std::vector<std::vector<uint8_t>> replayFrames;
  std::vector<std::vector<uint8_t>> replayPresentedCga;
  std::vector<int> trailDelayTrace;
  std::vector<std::vector<uint8_t>> trailDelayFrames;
  bool replayExhausted = false;
  bool replayRaft = false;
  bool replayRaftStopAtEnd = false;
  std::map<int, int> replayRaftKeys;
  std::set<int> replayRaftCaptures;
  int clipX1 = 0, clipY1 = 0, clipX2 = SCR_W - 1, clipY2 = SCR_H - 1;
  bool cgaMode = false;
  std::vector<uint8_t> cgaFb = std::vector<uint8_t>(640 * 200, 0);
  static SDL_Texture* cgaTex = nullptr;
  static std::vector<uint32_t> cgaRgba = std::vector<uint32_t>(640 * 200, 0);
  struct PopupState
  {
    int x1 = 0, y1 = 0, x2 = -1, y2 = -1;
    std::vector<uint8_t> saved;
  };
  static std::vector<PopupState> popupStack;
  bool popupOpenState = false; // original DS:0x1578 popup-open flag

  static std::vector<std::vector<uint8_t>> animationFramesStorage;
  static std::vector<std::vector<uint8_t>> transitionFrames;
  static bool transitionRecording = false;
  static bool transitionPlaying = false;
  static bool captureTransitionsFlag = false;
  static std::vector<std::vector<std::vector<uint8_t>>> capturedTransitionStorage;

  static void recordTransitionFrame()
  {
    if ((headless && !captureTransitionsFlag) || cgaMode || transitionPlaying || !transitionRecording)
      return;
    if (transitionFrames.size() < 512)
      transitionFrames.emplace_back(fb, fb + SCR_W * SCR_H);
  }

  void beginTransition()
  {
    if ((headless && !captureTransitionsFlag) || cgaMode || transitionPlaying)
      return;
    transitionFrames.clear();
    transitionRecording = true;
    transitionFrames.emplace_back(fb, fb + SCR_W * SCR_H);
  }

  static std::vector<std::vector<uint8_t>> sampledTransition(
      const std::vector<std::vector<uint8_t>>& history, const std::vector<uint8_t>& finalFrame, size_t maxSteps)
  {
    std::vector<std::vector<uint8_t>> frames = history;
    if (frames.empty() || frames.back() != finalFrame)
      frames.push_back(finalFrame);
    std::vector<std::vector<uint8_t>> unique;
    for (auto& f : frames)
      if (unique.empty() || unique.back() != f)
        unique.push_back(std::move(f));
    if (unique.size() <= maxSteps)
      return unique;
    std::vector<std::vector<uint8_t>> out;
    for (size_t i = 0; i < maxSteps; ++i)
    {
      size_t idx = (size_t)((uint64_t)i * (unique.size() - 1) / (maxSteps - 1));
      if (out.empty() || out.back() != unique[idx])
        out.push_back(unique[idx]);
    }
    return out;
  }

  void setCaptureTransitions(bool enable)
  {
    captureTransitionsFlag = enable;
    if (!enable)
    {
      transitionRecording = false;
      transitionFrames.clear();
    }
  }

  void clearCapturedTransitions()
  {
    capturedTransitionStorage.clear();
    transitionFrames.clear();
    transitionRecording = false;
  }

  const std::vector<std::vector<std::vector<uint8_t>>>& capturedTransitions()
  {
    return capturedTransitionStorage;
  }

bool init(const Palette* p, const BitmapFont* f)
  {
    pal = p;
    font = f;
    if (headless)
      return true;
    // Use the default OS SIGINT/SIGTERM behavior so Ctrl+C at the
    // command line always terminates immediately.
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
      return false;
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0 && SDL_NumJoysticks() > 0)
    {
      joystick = SDL_JoystickOpen(0);
      joystickDetected = joystick != nullptr;
      if (joystickDetected)
        SDL_JoystickEventState(SDL_ENABLE);
    }
    if (SDL_CreateWindowAndRenderer(SCR_W * 3, SCR_H * 3, SDL_WINDOW_SHOWN, &win, &ren) != 0)
      return false;
    SDL_SetWindowTitle(win, "The Oregon Trail");
    SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_W, SCR_H);
    cgaTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCR_W * 3, SCR_H * 3);
    return tex != nullptr && cgaTex != nullptr;
  }

  void setPalette(const Palette* p)
  {
    if (p)
      pal = p;
  }

  void shutdown()
  {
    if (headless)
      return;
    platform::stopTimer();
    if (joystick)
    {
      SDL_JoystickClose(joystick);
      joystick = nullptr;
      joystickDetected = false;
    }
    if (cgaTex)
      SDL_DestroyTexture(cgaTex);
    if (tex)
      SDL_DestroyTexture(tex);
    if (ren)
      SDL_DestroyRenderer(ren);
    if (win)
      SDL_DestroyWindow(win);
    SDL_Quit();
  }

  // 0x10490:0x1e64 popup window: save region, clear it, draw border.
  void popupOpen(int x1, int y1, int x2, int y2, int borderColor)
  {
    popupOpenState = true;
    PopupState state;
    state.x1 = std::max(0, x1);
    state.y1 = std::max(0, y1);
    state.x2 = std::min(SCR_W - 1, x2);
    state.y2 = std::min(SCR_H - 1, y2);
    int w = state.x2 - state.x1 + 1, h = state.y2 - state.y1 + 1;
    state.saved.resize((size_t)w * h);
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        state.saved[(size_t)y * w + x] = fb[(state.y1 + y) * SCR_W + (state.x1 + x)];
    resetClip();
    fillRect(state.x1, state.y1, w, h, 0);
    // Exact 0x10490:0x1c5f three-pass beveled border inside the rect:
    // stepped horizontal corners plus 3-px angled sides and two inner
    // vertical edge bars at x1+4 / x2-4.
    int A = state.x1, B = state.y1, C = state.x2, D = state.y2;
    for (int i = 0; i < 3; ++i)
    {
      int xl = A + 3 - i, xr = C - 3 + i;
      int yt = B + 1 + i, yb = D - 1 - i;
      fillRect(xl, yt, xr - xl + 1, 1, borderColor);
      fillRect(xl, yb, xr - xl + 1, 1, borderColor);
      fillRect(A + 3 - i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
      fillRect(C - 3 + i, B + 1 + i, 1, (D - 1 - i) - (B + 1 + i) + 1, borderColor);
    }
    fillRect(A + 4, B + 1, 1, D - B - 1, borderColor);
    fillRect(C - 4, B + 1, 1, D - B - 1, borderColor);
    popupStack.push_back(std::move(state));
  }

  void popupClose()
  {
    if (popupStack.empty())
    {
      popupOpenState = false;
      return;
    }
    PopupState state = std::move(popupStack.back());
    popupStack.pop_back();
    popupOpenState = !popupStack.empty();
    if (state.x2 < state.x1 || state.y2 < state.y1)
      return;
    resetClip();
    int w = state.x2 - state.x1 + 1, h = state.y2 - state.y1 + 1;
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        fb[(state.y1 + y) * SCR_W + (state.x1 + x)] = state.saved[(size_t)y * w + x];
    recordTransitionFrame();
  }

  void clear(int idx)
  {
    std::memset(fb, idx, sizeof(fb));
    if ((!headless || captureTransitionsFlag) && !cgaMode && !transitionPlaying)
    {
      transitionFrames.clear();
      transitionRecording = true;
      recordTransitionFrame();
    }
  }

  void setClip(int x1, int y1, int x2, int y2)
  {
    clipX1 = std::max(0, std::min(SCR_W - 1, x1));
    clipY1 = std::max(0, std::min(SCR_H - 1, y1));
    clipX2 = std::max(clipX1, std::min(SCR_W - 1, x2));
    clipY2 = std::max(clipY1, std::min(SCR_H - 1, y2));
  }

  void resetClip()
  {
    clipX1 = 0;
    clipY1 = 0;
    clipX2 = SCR_W - 1;
    clipY2 = SCR_H - 1;
  }

  void pixel(int x, int y, int c)
  {
    if (x >= clipX1 && x <= clipX2 && y >= clipY1 && y <= clipY2)
      fb[y * SCR_W + x] = (uint8_t)c;
  }

  void fillRect(int x, int y, int w, int h, int c)
  {
    int x0 = std::max({ 0, clipX1, x }), y0 = std::max({ 0, clipY1, y });
    int x1 = std::min({ SCR_W, clipX2 + 1, x + w }), y1 = std::min({ SCR_H, clipY2 + 1, y + h });
    for (int yy = y0; yy < y1; ++yy)
      for (int xx = x0; xx < x1; ++xx)
        fb[yy * SCR_W + xx] = (uint8_t)c;
    recordTransitionFrame();
  }

  void line(int x1, int y1, int x2, int y2, int c)
  {
    int dx = std::abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -std::abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    while (true)
    {
      pixel(x1, y1, c);
      if (x1 == x2 && y1 == y2)
        break;
      int e2 = 2 * err;
      if (e2 >= dy)
      {
        err += dy;
        x1 += sx;
      }
      if (e2 <= dx)
      {
        err += dx;
        y1 += sy;
      }
    }
    recordTransitionFrame();
  }

  void rect(int x, int y, int w, int h, int c)
  {
    fillRect(x, y, w, 1, c);
    fillRect(x, y + h - 1, w, 1, c);
    fillRect(x, y, 1, h, c);
    fillRect(x + w - 1, y, 1, h, c);
  }

  void panel(int x, int y, int w, int h, int bg, int border)
  {
    fillRect(x, y, w, h, bg);
    rect(x, y, w, h, border);
  }

  void drawImageRect(const IndexedImage* img, int dx, int dy, int clipX, int clipY, int clipW, int clipH)
  {
    if (!img)
      return;
    for (int y = 0; y < img->height; ++y)
    {
      int sy = dy + y;
      if (sy < clipY || sy >= clipY + clipH || sy < 0 || sy >= SCR_H)
        continue;
      for (int x = 0; x < img->width; ++x)
      {
        int sx = dx + x;
        if (sx < clipX || sx >= clipX + clipW || sx < clipX1 || sx > clipX2)
          continue;
        if (sy < clipY1 || sy > clipY2)
          continue;
        uint8_t c = img->pixels[(size_t)y * img->width + x];
        if (c != 0)
          fb[sy * SCR_W + sx] = c;
      }
    }
    recordTransitionFrame();
  }

  void drawImage(const IndexedImage* img, int dx, int dy)
  {
    drawImageRect(img, dx, dy, 0, 0, SCR_W, SCR_H);
  }

  void drawSprite(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, bool transparent)
  {
    drawSpriteKey(img, sx0, sy0, sw, sh, dx, dy, transparent ? 0 : -1);
  }

  void drawSpriteKey(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, int keyColor)
  {
    if (!img)
      return;
    for (int y = 0; y < sh; ++y)
    {
      int sy = sy0 + y, ty = dy + y;
      if (sy < 0 || sy >= img->height || ty < clipY1 || ty > clipY2)
        continue;
      for (int x = 0; x < sw; ++x)
      {
        int sx = sx0 + x, tx = dx + x;
        if (sx < 0 || sx >= img->width || tx < clipX1 || tx > clipX2)
          continue;
        uint8_t c = img->pixels[(size_t)sy * img->width + sx];
        if (keyColor >= 0 && c == keyColor)
          continue;
        fb[ty * SCR_W + tx] = c;
      }
    }
    recordTransitionFrame();
  }

  void drawRawOpaque(const std::vector<uint8_t>& px, int w, int h, int dx, int dy)
  {
    for (int y = 0; y < h; ++y)
    {
      int sy = dy + y;
      if (sy < clipY1 || sy > clipY2)
        continue;
      for (int x = 0; x < w; ++x)
      {
        int sx = dx + x;
        if (sx < clipX1 || sx > clipX2)
          continue;
        fb[sy * SCR_W + sx] = px[(size_t)y * w + x];
      }
    }
    recordTransitionFrame();
  }

  struct FontState
  {
    int fg = 15;
    int bg = 0;
    int style = 0;                // 0 set, 1 AND, 2 OR, 3 XOR
    int field0c = 0;
    uint16_t flags = 0;           // bit0 bold, bit2 underline, bit5 transparent
    int fixedAdvance = 0;         // used when flags & 0x10
    int spacing = 0;
    int yAdjust = 0;
    int xScale = 1, yScale = 1;
    bool aspectActive = false;
    uint16_t attr = 0x0108;
  };
  static FontState fontState;

  void fontSetColors(int fg, int bg)
  {
    fontState.fg = fg;
    fontState.bg = bg;
  }
  void fontSetStyle(int a, int b)
  {
    fontState.attr = (uint16_t)(((a << 8) | (a >> 8)) | b);
  }
  void fontSetField0C(int value)
  {
    fontState.field0c = value;
  }
  void fontSetFlags(int value)
  {
    fontState.flags = (uint16_t)value;
  }
  void fontSetField14(int value)
  {
    fontState.fixedAdvance = value;
  }
  void fontSetSpacing(int value)
  {
    fontState.spacing = value;
  }
  void fontSetYAdjust(int value)
  {
    fontState.yAdjust = value;
  }
  void fontSetRenderMode(int mode)
  {
    fontState.style = std::max(0, std::min(3, mode));
  }
  void fontSetScale(int xScale, int yScale)
  {
    fontState.xScale = xScale;
    fontState.yScale = yScale;
    fontState.aspectActive = !(xScale == 1 && yScale == 1);
  }

  static uint8_t fontGetPixel(int x, int y)
  {
    if (x < clipX1 || x > clipX2 || y < clipY1 || y > clipY2 || x < 0 || x >= SCR_W || y < 0 || y >= SCR_H)
      return 0;
    return fb[(size_t)y * SCR_W + x];
  }

  static void fontPutPixel(int x, int y, int color)
  {
    if (x < clipX1 || x > clipX2 || y < clipY1 || y > clipY2 || x < 0 || x >= SCR_W || y < 0 || y >= SCR_H)
      return;
    fb[(size_t)y * SCR_W + x] = (uint8_t)color;
  }

  static void drawGlyphEx(int x, int y, unsigned char ch, int fg, int bg, bool allowBold)
  {
    if (!font || !font->valid)
      return;
    if (ch < font->firstChar || ch > font->lastChar)
      return;
    int widthBits = std::max(1, std::min(16, (int)font->charWidth(ch)));
    bool transparent = (fontState.flags & 0x20) != 0;
    for (int row = 0; row < font->height && row < 8; ++row)
    {
      uint8_t g = font->glyphRow(ch, row);
      for (int col = 0; col < widthBits; ++col)
      {
        int gb = (g >> (7 - col)) & 1;
        int px = x + col, py = y + row;
        // Render callback 0x150C0:224E (VGA 256-colour mode): transparent
        // glyph pixels are skipped in every render mode; opaque background
        // pixels use the background colour as the pattern value.
        if (!gb && transparent)
          continue;
        uint8_t pat = (gb != 0) ? (uint8_t)(fg & 0xff) : (uint8_t)(bg & 0xff);
        if (fontState.style == 0)
        {
          fontPutPixel(px, py, pat);
          continue;
        }
        uint8_t old = fontGetPixel(px, py);
        uint8_t val = (fontState.style == 1) ? (old & pat)
                    : (fontState.style == 2) ? (old | pat)
                                             : (old ^ pat);
        fontPutPixel(px, py, val);
      }
    }
    int heightOffset = font->height - (int)font->descent + fontState.yAdjust;
    if ((fontState.flags & 4) != 0)
      for (int col = 0; col < widthBits; ++col)
        fontPutPixel(x + col, y + heightOffset, fg);
    if (allowBold && (fontState.flags & 1) != 0)
    {
      uint16_t oldFlags = fontState.flags;
      fontState.flags = 0x20;
      drawGlyphEx(x + 1, y, ch, fg, bg, false);
      fontState.flags = oldFlags;
    }
  }

  void glyph(int x, int y, unsigned char ch, int color, int bg)
  {
    bool transparent = bg < 0;
    uint16_t oldFlags = fontState.flags;
    if (transparent)
      fontState.flags |= 0x20;
    else
      fontState.flags &= (uint16_t)~0x20;
    drawGlyphEx(x, y, ch, color, bg < 0 ? 0 : bg, true);
    fontState.flags = oldFlags;
    recordTransitionFrame();
  }

  void text(int x, int y, const std::string& s, int color, int bg)
  {
    if (!font || !font->valid)
      return;
    if (fontState.aspectActive)
    {
      x *= fontState.xScale;
      y *= fontState.yScale;
    }
    auto advanceFor = [&](unsigned char ch) -> int
    {
      if ((fontState.flags & 0x10) != 0 && fontState.fixedAdvance != 0)
        return fontState.fixedAdvance;
      return (int)font->charWidth(ch) + fontState.spacing;
    };
    auto measure = [&](const std::string& line) -> int
    {
      int total = 0;
      size_t len = std::min<size_t>(line.size(), 0x80);
      for (size_t i = 0; i < len; ++i)
      {
        unsigned char ch = (unsigned char)line[i];
        if (ch < font->firstChar || ch > font->lastChar)
          continue;
        if ((fontState.flags & 0x10) != 0 && fontState.fixedAdvance != 0)
          total += fontState.fixedAdvance;
        else
          total += (int)font->charWidth(ch) + (i + 1 < len ? fontState.spacing : 0);
      }
      return total;
    };
    auto applyAlign = [&](int lineY, int totalWidth) -> std::pair<int, int>
    {
      int dx = 0, dy = 0;
      if (fontState.attr != 0x0108)
      {
        int hx = (fontState.attr >> 8) & 0xff, ly = fontState.attr & 0xff;
        if (hx == 2)
          dx = -(totalWidth >> 1);
        else if (hx == 4)
          dx = -totalWidth;
        if (ly == 1)
          dy = -font->height;
        else if (ly == 2)
          dy = -((int)font->ascent);
        else if (ly == 4)
          dy = -(font->height >> 1);
      }
      return { dx, lineY + dy };
    };
    int cx = x, cy = y;
    std::string line;
    auto flushLine = [&]()
    {
      int total = measure(line);
      auto off = applyAlign(cy, total);
      int px = cx + off.first;
      int py = off.second;
      bool transparent = bg < 0;
      uint16_t oldFlags = fontState.flags;
      if (transparent)
        fontState.flags |= 0x20;
      else
        fontState.flags &= (uint16_t)~0x20;
      size_t len = std::min<size_t>(line.size(), 0x80);
      for (size_t i = 0; i < len; ++i)
      {
        unsigned char ch = (unsigned char)line[i];
        if (ch < font->firstChar || ch > font->lastChar)
          continue;
        drawGlyphEx(px, py, ch, color, bg < 0 ? 0 : bg, true);
        // DrawString 0x150C0:31D1 tests slot Field0C bit 3 for vertical
        // stacking (incrementing Y instead of advancing X).
        if ((fontState.field0c & 8) != 0)
          py += font->height;
        else
          px += advanceFor(ch);
      }
      fontState.flags = oldFlags;
      line.clear();
    };
    for (char rawCh : s)
    {
      if (rawCh == '\n')
      {
        flushLine();
        cx = x;
        cy += 9;
      }
      else
        line.push_back(rawCh);
    }
    if (!line.empty() || s.empty())
      flushLine();
    recordTransitionFrame();
  }

  int pascalTextEx(int x, int y, const std::string& s, int color, int* endX, int* endY, int bg)
  {
    int finalY = y, ex = x, ey = y;
    auto lines = otPascalLines(s, x, y, &finalY, &ex, &ey);
    for (auto& ln : lines)
      text(ln.x, ln.y, ln.text, color, bg);
    if (endX)
      *endX = ex;
    if (endY)
      *endY = ey;
    return finalY;
  }

  int pascalText(int x, int y, const std::string& s, int color, int bg)
  {
    return pascalTextEx(x, y, s, color, nullptr, nullptr, bg);
  }

  std::vector<std::string> wrap(const std::string& text, int maxChars)
  {
    return wrapDisplayLines(text, maxChars);
  }

  std::vector<uint8_t> composeCgaDisplay()
  {
    // The original CGAHI map mode is 640x200, which fills the same 4:3
    // display area as the 320x200 MCGA screens (non-square pixels).  In
    // the SDL window (960x600) it must therefore be stretched to the full
    // window rather than letterboxed at 960x300.  Use deterministic
    // nearest-neighbor sampling into 960x600.
    const int OW = SCR_W * 3, OH = SCR_H * 3;
    std::vector<uint8_t> out((size_t)OW * OH, 0);
    for (int y = 0; y < OH; ++y)
    {
      int sy = y * 200 / OH;
      for (int x = 0; x < OW; ++x)
      {
        int sx = x * 640 / OW;
        out[(size_t)y * OW + x] = cgaFb[(size_t)sy * 640 + sx] ? 15 : 0;
      }
    }
    return out;
  }

  void trailDelay(int ms)
  {
    if (ms <= 0)
      return;
    if (headless)
    {
      trailDelayTrace.push_back(ms);
      trailDelayFrames.emplace_back(fb, fb + SCR_W * SCR_H);
      return;
    }
    SDL_Delay((Uint32)ms);
  }

  void delay(int ms)
  {
    if (ms <= 0 || headless)
      return;
    SDL_Delay((Uint32)ms);
  }

  static void presentFrame()
  {
    if (headless)
      return;
    if (cgaMode)
    {
      const int OW = SCR_W * 3, OH = SCR_H * 3;
      std::vector<uint8_t> disp = composeCgaDisplay();
      if ((int)cgaRgba.size() < OW * OH)
        cgaRgba.resize((size_t)OW * OH);
      for (int i = 0; i < OW * OH; ++i)
      {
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
    SDL_RenderSetLogicalSize(ren, SCR_W, SCR_H);
    for (int i = 0; i < SCR_W * SCR_H; ++i)
    {
      uint8_t c = fb[i];
      rgba[i] = 0xff000000u | ((uint32_t)pal->rgb[c][0] << 16) | ((uint32_t)pal->rgb[c][1] << 8) | pal->rgb[c][2];
    }
    SDL_UpdateTexture(tex, nullptr, rgba, SCR_W * 4);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, nullptr, nullptr);
    SDL_RenderPresent(ren);
  }

  void present()
  {
    presentFrame();
    transitionRecording = false;
    transitionFrames.clear();
  }

  void presentReveal(int durationMs)
  {
    if (headless)
    {
      if (captureTransitionsFlag && !transitionFrames.empty())
      {
        std::vector<uint8_t> finalFb(fb, fb + SCR_W * SCR_H);
        auto frames = sampledTransition(transitionFrames, finalFb, 24);
        if (frames.size() >= 2)
          capturedTransitionStorage.push_back(std::move(frames));
      }
      transitionRecording = false;
      transitionFrames.clear();
      return;
    }
    if (durationMs <= 0 || cgaMode || transitionFrames.empty())
    {
      transitionRecording = false;
      transitionFrames.clear();
      presentFrame();
      return;
    }
    std::vector<uint8_t> finalFb(fb, fb + SCR_W * SCR_H);
    auto history = std::move(transitionFrames);
    transitionFrames.clear();
    transitionRecording = false;
    auto steps = sampledTransition(history, finalFb, 60);
    transitionPlaying = true;
    uint32_t start = SDL_GetTicks();
    bool skipped = false;
    for (size_t i = 0; i < steps.size() && !quit && !skipped; ++i)
    {
      uint32_t target = (uint32_t)((uint64_t)i * (uint32_t)durationMs / (uint32_t)steps.size());
      while (!quit && !skipped && (uint32_t)(SDL_GetTicks() - start) < target)
      {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
          if (e.type == SDL_QUIT)
          {
            quit = true;
            break;
          }
          if (e.type == SDL_WINDOWEVENT)
          {
            handleWindowEvent(e);
            continue;
          }
          if (e.type == SDL_KEYDOWN)
          {
            SDL_PushEvent(&e);
            skipped = true;
            break;
          }
        }
        if (!quit && !skipped)
          SDL_Delay(1);
      }
      if (quit || skipped)
        break;
      std::memcpy(fb, steps[i].data(), sizeof(fb));
      presentFrame();
    }
    if (!quit && !skipped)
    {
      while ((uint32_t)(SDL_GetTicks() - start) < (uint32_t)durationMs)
      {
        SDL_Event e;
        bool done = false;
        while (SDL_PollEvent(&e))
        {
          if (e.type == SDL_QUIT)
          {
            quit = true;
            done = true;
            break;
          }
          if (e.type == SDL_WINDOWEVENT)
          {
            handleWindowEvent(e);
            continue;
          }
          if (e.type == SDL_KEYDOWN)
          {
            SDL_PushEvent(&e);
            skipped = true;
            done = true;
            break;
          }
        }
        if (quit || skipped || done)
          break;
        SDL_Delay(1);
      }
    }
    transitionPlaying = false;
    if (!quit)
    {
      std::memcpy(fb, finalFb.data(), sizeof(fb));
      presentFrame();
    }
  }

  void cgaSet(int x, int y, int on)
  {
    if (x >= 0 && x < 640 && y >= 0 && y < 200)
      cgaFb[(size_t)y * 640 + x] = on ? 1 : 0;
  }

  void cgaClear(int on)
  {
    std::fill(cgaFb.begin(), cgaFb.end(), (uint8_t)(on ? 1 : 0));
  }

  void cgaText(int x, int y, const std::string& s, int color)
  {
    if (!font || !font->valid)
      return;
    int cx = x;
    for (char ch : s)
    {
      if (ch == '\n')
      {
        cx = x;
        y += 8;
        continue;
      }
      for (int row = 0; row < font->height && row < 8; ++row)
      {
        uint8_t g = font->glyphRow((unsigned char)ch, row);
        for (int col = 0; col < 8; ++col)
          if (g & (1 << (7 - col)))
            cgaSet(cx + col, y + row, color != 0);
      }
      cx += 8;
    }
  }

  bool joystickPresent()
  {
    return joystickDetected && joystick != nullptr;
  }

  void joystickLoadCalibration(const std::array<uint8_t, 9>& data)
  {
    joyXMin = data[0] | (data[1] << 8);
    joyXMax = data[2] | (data[3] << 8);
    joyYMin = data[4] | (data[5] << 8);
    joyYMax = data[6] | (data[7] << 8);
  }

  void joystickStoreCalibration(std::array<uint8_t, 9>& data, bool enabled)
  {
    data[0] = (uint8_t)(joyXMin & 0xff);
    data[1] = (uint8_t)((joyXMin >> 8) & 0xff);
    data[2] = (uint8_t)(joyXMax & 0xff);
    data[3] = (uint8_t)((joyXMax >> 8) & 0xff);
    data[4] = (uint8_t)(joyYMin & 0xff);
    data[5] = (uint8_t)((joyYMin >> 8) & 0xff);
    data[6] = (uint8_t)(joyYMax & 0xff);
    data[7] = (uint8_t)((joyYMax >> 8) & 0xff);
    data[8] = enabled ? 1 : 0;
  }

  void joystickSetCalibration(int xMin, int xMax, int yMin, int yMax)
  {
    joyXMin = std::max(0, std::min(65535, xMin));
    joyXMax = std::max(0, std::min(65535, xMax));
    joyYMin = std::max(0, std::min(65535, yMin));
    joyYMax = std::max(0, std::min(65535, yMax));
    lastJoyX = lastJoyY = 0;
    lastJoyButton1 = lastJoyButton2 = 0;
  }

  void joystickGetCalibration(int& xMin, int& xMax, int& yMin, int& yMax)
  {
    xMin = joyXMin;
    xMax = joyXMax;
    yMin = joyYMin;
    yMax = joyYMax;
  }

  void joystickGetPosition(int channel, int& x, int& y, int& b1, int& b2)
  {
    x = 0;
    y = 0;
    b1 = 0;
    b2 = 0;
    if (channel != 1 || !joystick)
      return;
    SDL_JoystickUpdate();
    int ax = SDL_JoystickGetAxis(joystick, 0);
    int ay = SDL_JoystickGetAxis(joystick, 1);
    // Map SDL's signed 16-bit axes to the original 0..200 pulse-count range:
    // left/up = 0, right/down = 200.
    x = (int)(((int64_t)ax + 32768) * 200 / 65535);
    y = (int)(((int64_t)ay + 32768) * 200 / 65535);
    b1 = SDL_JoystickGetButton(joystick, 0) ? 1 : 0;
    b2 = SDL_JoystickGetButton(joystick, 1) ? 1 : 0;
  }

  int joystickPollKey(bool enabled)
  {
    if (!enabled || !joystickPresent())
      return 0;
    int x = 0, y = 0, b1 = 0, b2 = 0;
    joystickGetPosition(1, x, y, b1, b2);
    int nx, ny;
    if (joyXMin <= joyXMax)
      nx = (x <= joyXMin) ? 0 : (x < joyXMax ? 1 : 2);
    else
      nx = (x >= joyXMin) ? 0 : (x > joyXMax ? 1 : 2);
    if (joyYMin <= joyYMax)
      ny = (y <= joyYMin) ? 0 : (y < joyYMax ? 1 : 2);
    else
      ny = (y >= joyYMin) ? 0 : (y > joyYMax ? 1 : 2);
    int key = 0;
    if (nx < 200 && ny < 200)
    {
      if (nx != lastJoyX || ny != lastJoyY)
        key = 0x37 - ny * 3 + nx;
      lastJoyX = nx;
      lastJoyY = ny;
      if (b2 != 0 && lastJoyButton2 == 0)
        key = 0x0d;
      lastJoyButton2 = b2;
      if (b1 != 0 && lastJoyButton1 == 0)
        key = 0x20;
      lastJoyButton1 = b1;
    }
    return key;
  }

  static int mapKeyCode(SDL_Keycode k)
  {
    switch (k)
    {
      case SDLK_ESCAPE: return platform::KeyEscape;
      case SDLK_RETURN:
      case SDLK_KP_ENTER: return platform::KeyReturn;
      case SDLK_SPACE: return platform::KeySpace;
      case SDLK_BACKSPACE: return platform::KeyBackspace;
      case SDLK_TAB: return platform::KeyTab;
      case SDLK_UP: return platform::KeyUp;
      case SDLK_DOWN: return platform::KeyDown;
      case SDLK_LEFT: return platform::KeyLeft;
      case SDLK_RIGHT: return platform::KeyRight;
      case SDLK_HOME: return platform::KeyHome;
      case SDLK_END: return platform::KeyEnd;
      case SDLK_PAGEUP: return platform::KeyPageUp;
      case SDLK_PAGEDOWN: return platform::KeyPageDown;
      case SDLK_INSERT: return platform::KeyInsert;
      case SDLK_DELETE: return platform::KeyDelete;
      case SDLK_KP_0: return platform::KeyKp0;
      case SDLK_KP_1: return platform::KeyKp1;
      case SDLK_KP_2: return platform::KeyKp2;
      case SDLK_KP_3: return platform::KeyKp3;
      case SDLK_KP_4: return platform::KeyKp4;
      case SDLK_KP_5: return platform::KeyKp5;
      case SDLK_KP_6: return platform::KeyKp6;
      case SDLK_KP_7: return platform::KeyKp7;
      case SDLK_KP_8: return platform::KeyKp8;
      case SDLK_KP_9: return platform::KeyKp9;
      case SDLK_F12: return platform::KeyF12;
      default:
        if (k >= 32 && k < 127)
          return (int)k;
        return platform::KeyNone;
    }
  }

  static bool isEnterKey(SDL_Keycode k)
  {
    return k == SDLK_RETURN || k == SDLK_KP_ENTER;
  }

  static void handleWindowEvent(const SDL_Event& e)
  {
    if (headless)
      return;
    if (e.type == SDL_WINDOWEVENT)
    {
      if (e.window.event == SDL_WINDOWEVENT_CLOSE)
      {
        quit = true;
        return;
      }
      if (e.window.event == SDL_WINDOWEVENT_EXPOSED || e.window.event == SDL_WINDOWEVENT_SHOWN ||
          e.window.event == SDL_WINDOWEVENT_RESTORED || e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
      {
        present();
      }
    }
  }

  void flushInputEvents()
  {
    if (headless)
      return;
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_TEXTINPUT);
    SDL_FlushEvent(SDL_KEYDOWN);
    SDL_FlushEvent(SDL_KEYUP);
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_TEXTINPUT);
  }

  int waitKey(bool* gotText, std::string* textOut)
  {
    const bool textMode = gotText && textOut;
    if (headless)
    {
      if (cgaMode)
      {
        std::vector<uint8_t> frame(640 * 200);
        for (size_t i = 0; i < frame.size(); ++i)
          frame[i] = cgaFb[i] ? 15 : 0;
        replayFrames.push_back(std::move(frame));
        replayPresentedCga.push_back(composeCgaDisplay());
      }
      else
      {
        replayFrames.emplace_back(fb, fb + SCR_W * SCR_H);
        replayPresentedCga.emplace_back();
      }
      if (replayKeys.empty())
      {
        replayExhausted = true;
        quit = true;
        if (textMode)
          *gotText = false;
        return platform::KeyEscape;
      }
      int k = replayKeys.front();
      replayKeys.pop_front();
      if (textMode)
      {
        if (k >= 32 && k < 127)
        {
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
    while (true)
    {
      if (quit)
        return platform::KeyEscape;
      if (textMode)
      {
        // Text input mode: let SDL generate SDL_TEXTINPUT for printable
        // characters and only act on editing/control keys here.
        if (!SDL_WaitEvent(&e))
          continue;
        if (e.type == SDL_WINDOWEVENT)
        {
          handleWindowEvent(e);
          continue;
        }
        if (e.type == SDL_QUIT)
        {
          quit = true;
          return platform::KeyEscape;
        }
        if (e.type == SDL_TEXTINPUT)
        {
          std::string t = e.text.text;
          bool newline = (t.find('\r') != std::string::npos || t.find('\n') != std::string::npos);
          if (newline)
          {
            t.erase(std::remove_if(t.begin(), t.end(),
                                   [](unsigned char c)
                                   {
                                     return c == '\r' || c == '\n';
                                   }),
                    t.end());
            if (!t.empty())
              *textOut += t;
            *gotText = false;
            return platform::KeyReturn;
          }
          if (!t.empty())
          {
            *textOut += t;
            *gotText = true;
            return 0;
          }
          continue;
        }
        if (e.type == SDL_KEYDOWN)
        {
          SDL_Keycode k = e.key.keysym.sym;
          if (k == SDLK_F12)
          {
            quit = true;
            return platform::KeyEscape;
          }
          if (k == SDLK_BACKSPACE)
          {
            *gotText = false;
            return platform::KeyBackspace;
          }
          if (isEnterKey(k))
          {
            *gotText = false;
            return platform::KeyReturn;
          }
          if (k == SDLK_ESCAPE)
          {
            *gotText = false;
            return platform::KeyEscape;
          }
          {
            int Digit = -1;
            if (k == SDLK_KP_0)
              Digit = 0;
            else if (k >= SDLK_KP_1 && k <= SDLK_KP_9)
              Digit = 1 + static_cast<int>(k - SDLK_KP_1);
            if (Digit >= 0)
            {
              // With NumLock on SDL also emits SDL_TEXTINPUT for the same
              // keypress; let that event deliver the digit instead of
              // counting the keydown twice.
              if (e.key.keysym.mod & KMOD_NUM)
                continue;
              *gotText = true;
              *textOut = std::string(1, static_cast<char>('0' + Digit));
              return 0;
            }
          }
          // Ignore other keydowns so the matching SDL_TEXTINPUT
          // event is not skipped or dropped.
        }
      }
      else
      {
        if (SDL_WaitEvent(&e))
        {
          if (e.type == SDL_WINDOWEVENT)
          {
            handleWindowEvent(e);
            continue;
          }
          if (e.type == SDL_QUIT)
          {
            quit = true;
            return platform::KeyEscape;
          }
          if (e.type == SDL_KEYDOWN)
          {
            SDL_Keycode k = e.key.keysym.sym;
            if (k == SDLK_F12)
            {
              quit = true;
              return platform::KeyEscape;
            }
            if (isEnterKey(k))
              return platform::KeyReturn;
            return mapKeyCode(k);
          }
        }
      }
    }
  }

  int pollKeyNonBlocking()
  {
    if (headless)
    {
      if (replayKeys.empty())
      {
        if (cgaMode)
        {
          std::vector<uint8_t> frame(640 * 200);
          for (size_t i = 0; i < frame.size(); ++i)
            frame[i] = cgaFb[i] ? 15 : 0;
          replayFrames.push_back(std::move(frame));
        }
        else
        {
          replayFrames.emplace_back(fb, fb + SCR_W * SCR_H);
        }
        replayExhausted = true;
        quit = true;
      }
      return 0;
    }
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
      if (e.type == SDL_QUIT)
      {
        quit = true;
        return platform::KeyEscape;
      }
      if (e.type == SDL_WINDOWEVENT)
      {
        handleWindowEvent(e);
        continue;
      }
      if (e.type == SDL_KEYDOWN)
        return mapKeyCode(e.key.keysym.sym);
    }
    return 0;
  }


void clearAnimationFrames()
{
  animationFramesStorage.clear();
}

const std::vector<std::vector<uint8_t>>& capturedAnimationFrames()
{
  return animationFramesStorage;
}

void animationDelay(int ms)
{
  if (headless)
  {
    animationFramesStorage.emplace_back(fb, fb + SCR_W * SCR_H);
    return;
  }
  present();
  if (ms > 0)
    SDL_Delay((Uint32)ms);
}

} // namespace render
