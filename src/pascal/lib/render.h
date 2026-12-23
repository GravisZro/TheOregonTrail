#pragma once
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
#include "platform.h"
#include "sound.h"

static constexpr int SCR_W = 320;
static constexpr int SCR_H = 200;

namespace render
{

  extern uint8_t fb[SCR_W * SCR_H];
  extern bool quit;
  extern bool headless;
  extern std::deque<int> replayKeys;
  extern std::vector<std::vector<uint8_t>> replayFrames;
  extern std::vector<std::vector<uint8_t>> replayPresentedCga;
  extern std::vector<int> trailDelayTrace;
  extern std::vector<std::vector<uint8_t>> trailDelayFrames;
  extern bool replayExhausted;
  extern bool replayRaft;
  extern bool replayRaftStopAtEnd;
  extern std::map<int, int> replayRaftKeys;
  extern std::set<int> replayRaftCaptures;
  extern int clipX1, clipY1, clipX2, clipY2;
  // Original map screen uses BGI CGAHI 640x200 2-color mode.  cgaFb holds
  // one byte (0/1) per pixel for that mode; normal screens use fb.
  extern bool cgaMode;
  extern std::vector<uint8_t> cgaFb;
  extern bool popupOpenState; // original DS:0x1578 popup-open flag

  bool init(const Palette* p, const BitmapFont* f);
  void setPalette(const Palette* p);
  void shutdown();
  void popupOpen(int x1, int y1, int x2, int y2, int borderColor = 3);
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
  void drawImageOpaque(const IndexedImage* img, int dx, int dy);
  void drawSprite(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, bool transparent = true);
  void drawSpriteKey(const IndexedImage* img, int sx0, int sy0, int sw, int sh, int dx, int dy, int keyColor);
  void drawRawOpaque(const std::vector<uint8_t>& px, int w, int h, int dx, int dy);
  // UFONT-compatible font state and drawing controls.
  void fontSetColors(int fg, int bg);
  void fontSetStyle(int a, int b);
  void fontSetField0C(int value);
  void fontSetFlags(int value);
  void fontSetField14(int value);
  void fontSetSpacing(int value);
  void fontSetYAdjust(int value);
  void fontSetRenderMode(int mode);
  void fontSetScale(int xScale, int yScale);
  void glyph(int x, int y, unsigned char ch, int color, int bg = -1);
  void text(int x, int y, const std::string& s, int color = 15, int bg = 0);
  int pascalTextEx(int x, int y, const std::string& s, int color, int* endX, int* endY, int bg = 0);
  int pascalText(int x, int y, const std::string& s, int color = 15, int bg = 0);
  std::vector<std::string> wrap(const std::string& text, int maxChars);
  std::vector<uint8_t> composeCgaDisplay();
  void trailDelay(int ms);
  void delay(int ms);
  void present();
  // Start recording draw operations for a progressive transition.  draw
  // primitives after this point are replayed in order by presentReveal().
  void beginTransition();
  // Present the screen by replaying the recorded draw order over durationMs.
  // Headless mode returns immediately so parity captures stay synchronous.
  void presentReveal(int durationMs = 200);
  // Headless test support: capture the draw-order snapshots that
  // presentReveal() would replay, without delaying presentation.
  void setCaptureTransitions(bool enable);
  void clearCapturedTransitions();
  const std::vector<std::vector<std::vector<uint8_t>>>& capturedTransitions();
  // Joystick support (original UUI.GetJoystickPosition / DetectJoystick /
  // GetKey joystick mapping and JOYCAL.REC calibration state).
  bool joystickPresent();
  void joystickLoadCalibration(const std::array<uint8_t, 9>& data);
  void joystickStoreCalibration(std::array<uint8_t, 9>& data, bool enabled);
  void joystickSetCalibration(int xMin, int xMax, int yMin, int yMax);
  void joystickGetCalibration(int& xMin, int& xMax, int& yMin, int& yMax);
  void joystickGetPosition(int channel, int& x, int& y, int& b1, int& b2);
  int joystickPollKey(bool enabled);
  void cgaSet(int x, int y, int on);
  void cgaClear(int on = 0);
  void cgaText(int x, int y, const std::string& s, int color = 15);
  void flushInputEvents();
  // Return a platform::KeyCode, printable ASCII, or 0 (no key).
  int waitKey(bool* gotText = nullptr, std::string* textOut = nullptr);
  int pollKeyNonBlocking();
void clearAnimationFrames();
const std::vector<std::vector<uint8_t>>& capturedAnimationFrames();
void animationDelay(int ms);

} // namespace render
