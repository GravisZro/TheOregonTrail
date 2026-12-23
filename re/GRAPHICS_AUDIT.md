# Graphics rendering audit — original vs. C++/SDL reconstruction

Scope: the original executable `original/v2.0/OREGON.EXE` (unpacked image
`re/oregon_unpacked.bin`), its resident graphics/image/text modules
(`0x14c60` image blit, `0x150c0` Genus font/PCX, `0x182e0` pcxLib glue,
`0x1ceb0` BGI driver, `0x10490` text/UI wrappers), and the reconstruction in
`src/asset_loader.cpp`, `src/re_graphics.cpp`, and the `Renderer`/`App` code in
`src/main.cpp`.  This document distinguishes **verified matches** from
**known/ suspected mismatches**; no claim of pixel parity is made unless a
parity test or direct resource comparison backs it.

## Verified matches / fixed issues

| Area | Evidence | Status |
|---|---|---|
| Resource arrays | `src/lib/assets_data.cpp` arrays compared byte-for-byte against all files in `original/v2.0/` (including `DIALOGS.REC`, `OTMCGA.PCL`, `PAL.256`) | Match |
| PCL image extraction | Original `OTMCGA.PCL` contains 29 PCX images; parser previously skipped metadata blocks that began with `0x0c` and lost every other image (`FAMILY`, `HUNTER`, `EVENTS`, `FLOAT`, `SCENERY`, `P1`…`P16`). Fixed to scan `0x0c 0x01 <name>` after RLE data | Fixed |
| BIT8X8.GFT decoding | `tests/parity_test.cpp` executes original loader `0x150c0:0x0f32` in Unicorn and compares all 256 widths/8 glyph rows | Match (decoded data) |
| Text metrics / wrapping | `e17` (`len*8`) and `0x1938` wrap parity-tested against original in Unicorn | Match for those helpers |
| PCX decoding | 8-bit 1-plane, 1-bit, 2-bit, 4-bit RLE paths; PAL.256 6-bit DAC values scaled to 8-bit | Partial (see G-09) |
| MECC startup image | `LOGO.256` decoded and displayed; reveal animation top-to-bottom and 100-tick/key wait | Approximate timing (see G-12) |
| Main menu / travel / management / occupation / month / pace / rations / river / Dalles / store dialogs | Exact ornament crops, strings/coordinates transcribed from assembly (see `re/NOTES.md` §7, `re/MENUS.md`); store intro/main/item overlays, crops, color-40 bars, money formatter and error prompts match `0xd080`; fort trading posts (`0x7ce0:0x1d3c`) use their own white header box, centered landmark/date, 8-item menu, price column and validation prompts | Match; see per-screen rows in `re/MENUS.md` |
| Window expose/restore | `SDL_WINDOWEVENT_EXPOSED/SHOWN/RESTORED/SIZE_CHANGED` now calls `present()` | Fixed |

## Mismatches identified

### G-01 — Image transparency / copy semantics are guessed
- Original image display goes through `0x14c60:0x3ea` and pcxLib putimage
  (`0x283e:0x3f65`); its masking/transparency behavior depends on the PCX
  image/operation arguments, not a global “skip palette index 0” rule.
- Reconstruction:
  - `Renderer::drawImageRect()` skips index 0 unconditionally (`src/main.cpp`).
  - `Renderer::drawSprite(..., transparent)` lets callers choose, and callers
    mix `true`/`false` inconsistently (e.g. ornaments/arrival true, FAMILY and
    supplies opaque, menus with image true).
- Impact: overlapping images/ornaments may show black background or retain
  pixels where the original overwrote/masked them.  Needs parity extraction of
  `0x14c60:0x3ea` and pcxLib putimage semantics.

### G-02 — MAP.PCX rendered at native 640×200 CGA geometry (resolved)
- `MAP.PCX` is a 640×200 1-bit PCX decoded by original pcxLib and drawn at its
  native geometry (`0x320:0x2d16`, `MAP.PCX`) in BGI CGAHI mode.
- `App::showMap()` now draws the original 1-bit map into the 640×200 CGA
  surface and overlays the original visited-route segments and fractional
  current-position marker.  The SDL presentation scales this 640×200 surface
  to fill the same 960×600 window area as the 320×200 MCGA screens (rather
  than letterboxing it to 960×300).
- Libunicorn scenarios `map_history_route` and `map_blank_route` compare both
  the raw 640×200 CGA buffer and the presented 960×600 scaled output against
  the original emulator.

### G-03 — Raft and hunting sprite cuts/gameplay resolved
- Hunting uses the original tables (`HUNTER` DS:0xda 24-frame table,
  `ANIMALS` DS:0x1c2 48-frame table, `TERRAIN` DS:0x13a objects, DS:0x344 aim
  velocity, DS:0x382 muzzle offsets, DS:0x3a2 spawn/reward records) and opaque
  `0x3ea`-style blits, with exact strip clearing, hit/death frames, timers and
  collision/bounds checks; parity-tested against `0x6060:0x201/0x2c9/0xda4/0x131`.
- The Dalles raft (`0x7ce0:0x2a83..0x412e`, `src/raft.cpp`) uses the original
  `FLOAT.PCC` frame rects (`DS:0x522` entries 0..13), wave offsets (`DS:0x5ba/
  0x5ce`), splash crops (`DS:0x592`), opaque blits, bank lines, steering
  timers, obstacle/collision geometry (`0x3399` parity-tested), 600-frame
  direction sign, 2000/2015/2100 trail/landing checkpoints, and exact popup
  text/layout/delays.  No guessed raft sprites or timings remain.

### G-04 — Per-screen image placement and event images remain approximate
- Original event screens call `0x14c60:0x3ea` with `EVENTS.PCC` crops and
  specific coordinates; many reconstruction messages use generic
  `showMessage()` (clears screen, draws an optional image centered at top, and
  wraps text at X=12).
- `guideList`/MENUS audit still marks arrival captions, event screens,
  supplies, top-ten, river info/outcome screens and hunting as approximate.
- Impact: missing `EVENTS.PCC`/`P<n>.PCC` crops, wrong text placement, wrapping
  at guessed 38 chars instead of original 1855/1938 layouts.

### G-05 — Font glyph advance and alignment differ from original font engine
- Original `0x150c0:0x301f`:
  - uses the loaded GFT width table per glyph to advance X and compute
    alignment (horizontal center/right via font-style fields; vertical
    top/bottom/middle via font fields);
  - supports style/mode bits from the font object (`+8`, `+0xa`, `+0xe`,
    `+0x10`) and calls the provider renderer (`0x150c0:0x191e`) via far jump.
- Reconstruction `Renderer::glyph()` always draws an 8×8 cell and `text()`
  always advances `cx += 8`; alignment helpers (`centeredText`) manually use
  `160 - len*4` instead of font align logic.
- Note: `e17` string width is indeed `len*8` (parity-tested), but that is the
  wrapper metric; the drawing loop still reads glyph widths.
- Impact: 7-px-wide glyphs and aligned text can drift by 1 px per character;
  vertical alignment/justification flags are not implemented.

### G-06 — Text background / color translation / XOR modes not implemented
- Original font provider callback (`0x150c0:0x191e`, not reached by recursive
  disassembly because called through `ljmp es:[di+0x24]`) reads font colour
  attributes at font-object `+8/+0xa`, translates them through the font library
  translation table at `DS:0x1cb4` (initialized to `00 55 aa ff` by
  `0x150c0:0x2ba`), and supports background/opaque and XOR/test modes (font
  flags `+0xe/+0x10`, style flags at [bp-0x2a]).
- Reconstruction `glyph()` writes only set bitmap bits to the requested palette
  index; it never fills the glyph background cell, never XORs, and does not
  translate colors through the original table.
- Impact: white status box text works only because the box is pre-filled;
  text over images/ornaments and any original XOR/background draw differs.
  The control/colour bytes seen in some strings are rendered as GFT glyphs;
  any font styling encoded through the font object attributes is lost.

### G-07 — BGI palette/color behavior is bypassed
- Original BGI wrappers set drawing/fill colors and palette through the driver
  dispatch (`0x1ceb0:0xcda/0x17db/0x1904`, etc.); screens call BGI
  `bar`/`rectangle`/`line` with specific color indices/patterns.
- Reconstruction `Renderer` hardcodes color indices (15/3/0/1) per screen and
  does not implement BGI `setpalette`/`setrgbpalette`/pattern fills; `re_graphics`
  keeps an internal 256-color palette that is never connected to `Renderer`.
- Impact: colors are only correct where ad-hoc values happened to match the
  target look; patterned fills/line styles and palette changes are missing.

### G-08 — BGI primitive layer (`src/re_graphics.cpp`) is a stub/semantic approximation
- Not cycle- or pixel-accurate for:
  - `setviewport`/`clearviewport`: both no-ops in `re_graphics.cpp`, whereas
    original `0x1ceb0:0xb86` validates/stores viewport and `0xc1d` clears the
    clipped viewport (used by `0x10490:0x155e` and `0x1e43` to clear the
    center of ornament screens and input boxes).
  - `putimage`: hardcoded 8×8 copy, ignoring image size/op; original
    `0x1ceb0` getimage/putimage pair is used by `0x10490:0x1e64` popup windows
    (menu overlays, rest popup, branch menu).
  - `outtextxy`/`outtext` no-ops; `fillpoly` no-op; `bar3d` simplified;
    `ellipse`/`fillellipse` sampled loops not BGI rasterization; `imagesize`
    heuristic; `bar` uses different clipping semantics.
- Reconstruction App mostly bypasses `re_graphics` and paints via `fillRect`/
  `rect`/text, so screens using line/bar3d/popup restore (management
  separator, rest popup, branch popup, 3D boxes) are approximations.

### G-09 — PCX decoder coverage and palette handling incomplete
- `decodePcxAt()` supports only single-plane 1/2/4/8 bpp PCX.  It rejects
  4-plane planar PCX images and does not parse per-image PCX palettes (uses
  global `PAL.256` tail).  `OTCGA.PCL` is embedded but never selected; CGA/VGA
  mode selection (`0x14c60:0x0000/0x007d`) is not modeled.
- PCL parser now loads all 29 MCGA entries, but names come from metadata heuristics
  rather than original pcxLib handle/IDs; duplicate/alternate frames and
  P-frame ordering (`P7` appears last in archive) are untested against
  original lookup order.
- Impact: fine for current MCGA 8-bit art, but not a general pcxLib port; CGA
  fallback and any planar asset would differ.

### G-10 — Palette conversion is an approximation at the display boundary
- Original `PAL.256` stores 6-bit VGA DAC values (loaded via
  `0x150c0`/startup path); the reconstruction converts to 8-bit with
  `(v6 << 2) | (v6 >> 4)`.  This is the standard VGA 6→8 expansion but is not
  bit-exact to any specific VGA DAC/CRT rendering; SDL then scales 320×200 to
  960×600 with nearest filtering and `SDL_RenderSetLogicalSize`.
- Original may change palette registers during screens (BGI palette calls);
  reconstruction has no runtime palette list, only the static PAL.256 copy.

### G-11 — Rendering mode/architecture mismatch
- Original uses VGA/MCGA mode 0x13-style indexed 320×200 plus BGI text/primitive
  paths (and planar-style font callback writes), with hardware palette and
  page/viewport state.
- Reconstruction maintains a linear 320×200 `uint8_t fb[]`, converts every
  pixel to ARGB8888 on each `present()`, and uses SDL logical scaling.  This is
  visually equivalent only where palette indices and draw order match; there
  is no VGA write-mode/latch/XOR behavior, no palette animation, and no
  original BGI `getimage`/`putimage` screen save/restore for popups.
- `Renderer::present()` is full-frame upload every time; expose/restore now
  repaints correctly, but any palette/state changes during a frame are not
  modeled.

### G-12 — Timing and animation differences
- MECC reveal uses a fixed 200 ms progressive scanline reveal, then waits
  `100 * 1000 / 18.2065` ms.  Original PCX decoder writes scanlines as fast as
  it decodes and the wait loop counts INT 1Ch ticks; the 200 ms reveal is an
  invented visual timing (the 100-tick duration is faithful).
- Travel loop delays 35 ms between days; rest advances days with 30 ms delays;
  hunting uses 30 ms loops and 600 iterations.  The raft now uses the original
  55 ms timer-tick pacing, `0x2d9d` 6 ms idle delays, 600-frame sign cycle and
  2000 (trail), 2015 (landing window), 2100 (missed landing) checkpoints;
  other travel/rest timings still use approximations.
- `showMeccScreen` keypress handling and `showMessage` waits are simplified
  (Enter/Space/Esc accepted where original `0x10490:0x15a0` uses SPACE-terminated
  line input at `DS:0x664`).

### G-13 — Remaining approximate screens affect rendering
`re/MENUS.md` still lists approximate drawing for:
- arrival/landmark captions and map/branch popup,
- supplies screen text layout,
- trade/talk and event message panels,
- Top Ten list/credits layout,
- victory/points/death/tombstone screens,
- save/erase/joystick calibration dialogs.
These are graphics mismatches in addition to any logic mismatch: they use
generic text wrapping/panels and invented placement rather than transcribed
`0x1855`/`0x1938`/`0x3ea` calls.

### G-14 — Right/bottom clipping and font baseline approximations
- Original font draw subtracts font-height/width fields for alignment and
  clips through its renderer; `1855`'s `+6` baseline offset is cancelled in the
  reconstruction by drawing at Y directly (empirically matches main menu), but
  vertical alignment flags and any non-default font style are not handled.
- `drawSprite`/`drawImageRect` clip to screen bounds and rectangle; original
  BGI/pcxLib clipping uses viewport/clip settings.  Off-by-one edges (e.g.
  widths 306 vs 307/320, bar inclusive bounds) must be checked per screen.

## Priority recommendations for true 1:1 graphics

1. Implement an Unicorn parity harness that runs original draw routines
   (`0x14c60:0x3ea`, `0x150c0:0x301f`/provider, `0x1ceb0` primitives) against a
   mode-13h framebuffer and compare pixels with the SDL `fb[]`.  This will
   resolve transparency (G-01), font width/color/background/XOR (G-05/G-06),
   and BGI bar/viewport/popup behavior (G-07/G-08) objectively.
2. Port `0x14c60:0x3ea` / pcxLib putimage exactly (source/dest rect, masking,
   clipping) and route all images through it instead of ad-hoc `drawSprite`.
3. Port the font renderer callback `0x150c0:0x191e` (width advance, alignment,
   colour xlat `DS:0x1cb4`, background/XOR flags) and replace `Renderer::text`.
4. Replace `re_graphics.cpp` stubs with faithful BGI state (viewport,
   clipping, fill styles, patterns, 3D bars, get/put image) and connect it to
   the framebuffer, or remove it from the rendering path after porting its
   callers.
5. Transcribe remaining screen draw calls from `re/oregon_annotated.asm`
   (events `EVENTS.PCC`, `P<n>.PCC` captions, supplies/top-ten, map at native
   640×200, hunting/raft sprite rects) and use the raw C-array resources
   verbatim.

## Progress log (recent fixes)

- `render` now matches the VGA UFONT path (`0x150C0:0x301F` DrawString and callback `0x150C0:0x224E`): per-glyph width-table advance with last-char spacing rule and Field14 fixed advance (gated by Flags bit `0x10`), first/last-char range handling and 128-char cap, horizontal/vertical alignment using the GFT ascent/descent fields, ScaleX/Y, Field0C bit-3 vertical stacking, underline/bold flags, and SET/AND/OR/XOR render modes where transparent glyph background pixels are skipped. `re_graphics::outtext/outtextxy` use the decoded BIT8X8 font.
- PCX decoding now recognizes standard embedded 768-byte palette trailers on standalone PCX files, and `LOGO.004` is decoded for the `oregontrail cga` startup path with the CGA mode-4 palette.
- `UUI` music parsing now matches `ParseLength`/`AdjustNote`/`PlayNote` (dot suffixes with no leading digits, no artificial zero-length clamp, original-character sharp/flat checks, and repeated Real48 `Round(Freq / 2.0)` per octave step).
- `UARRIVAL` raft deletion text and all-dead/rest popup geometry plus `UUI` tombstone/panel details were rechecked against the corrected Pascal modules; C++ already matched the corrected coordinates/text, with obstacle clearing using `LineColor`.
- Full-screen menu/screen transitions now replay the recorded draw-operation order (clear, image blits, fills/lines, text lines) over the same ~200 ms window as the MECC reveal, so the progression follows the Pascal drawing order rather than a synthetic wipe. Headless parity captures remain synchronous and pixel-identical; key/window events can skip the replay.
- Libunicorn playthrough tests now capture and validate the draw-order transition sequences for every menu family (main menu/Learn/sound, Top Ten and points pages, Management and erase dialogs, calibration, setup/occupation/month/store, travel menu/supplies/pace/rations/rest/store/map/talk/trade, fort store, hunting instructions/result, river menu/info/crossing, branch menus, Dalles/Barlow/raft, arrival/victory, death/epitaph). Direct transition-mechanics checks also cover non-progressive `present()` screens (no captured transition) and the CGA map path. The new erase-saved-games transition scenario exposed and fixed a missing `ClearRegion(0,$17,$13f,$c7)` before the erase-all confirmation.

- Real48 6-byte floating point library parity-tested against runtime helpers
  0xa29..0xb20; GAMES.REC 40×143 snapshot, HISCORES.REC 10×18, TOMB.REC 2×55
  (corrected name/epitaph offsets) and JOYCAL.REC 9-byte formats implemented;
  month menu off-by-one fixed; original PRNG seed/integer/Real48 random
  parity-tested and wired into Game::rngInt; river info pages/camp screen and
  ferry/guide availability/cost match 0x4420 tables.

- Renderer supports viewport/clip rectangles and save/restore popups with beveled borders.
- BGI equivalent now implements viewport clipping/clearing, `fillpoly`, self-describing `getimage`/`putimage`, fill patterns, line styles and thickness, and improved `bar3d`.
- PCX decoder supports 4-plane planar 16-color input.
- Map screen renders native `MAP.PCX` full-screen with route overlay.
- Supplies, store prompts, top ten, rest/branch/arrival/distance popups, victory, death/epitaph, talk, hunting instructions/result, and management erase/joystick screens use original layout/strings.
- Renderer font cells now paint opaque background attributes (black-on-white status text uses bg=3), matching the original fg/bg attribute model.
- 4-plane planar PCX decoding added; MAP.PCX now renders full-screen with route lines.
- BGI equivalent fill patterns, line styles/thickness, bar3d, viewport clipping, fillpoly and self-describing image ops implemented.
- Hunting instructions now use TERRAIN.PCC (DS:0x1404) with original rects; hunting result uses SUPPLIES.PCC crop (67,51,79,41) at (139,20) with 240px wrapped text.
- Management screens (erase Top Ten, erase tombstones, erase saved games, joystick toggle/calibrate), rest/branch/arrival/distance popups, victory, death/epitaph, talk, Top Ten/points pages, supplies/store prompts ported to original layouts.
- Rest timing uses original 1000ms/650ms delays.
- Added libunicorn pixel-parity event seed coverage (event_badwater plus
  seeds 85/89/96/98/9a) for 110% arrival clamping, Real48 half-ox travel
  speed, health-accumulator scaling, fire TRAVELOX crop/restore, popup-open
  status refresh, and prompt-bar restore. Map presentation fills the 960x600
  window with nearest-neighbor 640x200 scaling, and on-trail delays include
  event/repair day-loss pacing.
- Added libunicorn parity scenarios for landmark arrival (look-around
  Y/N), gravesite Y/N with active TOMB.REC state and exact tombstone artwork,
  and death/epitaph/tombstone flows (N, Y, and changes branches) including
  `0x7ce0:0xdb9` bottom prompt geometry. Severe thunderstorm flash/delay
  sequence and the full-width `0x31df` ox harness line were updated.


## Polygon drawing audit

An exhaustive scan of original Graph-segment calls (`lcall 0x2cfb, ...`)
finds exactly three polygon drawing call sites and no `DrawPoly` calls:

| Original location | Call | Polygon data in original DS | Active C++ counterpart | Pixel-perfect test |
|---|---|---|---|---|
| `0x07CE0:0x3C1F` (`UARRIVAL` raft init) | `FillPoly(3, DS:0x5EE)` | Triangle `(0,95), (190,0), (0,0)` | `src/uarrival.cpp` `Simulation::start()` left bank scanline fill | `raft_failure` check `raft_left_bank_fillpoly` (191x96) plus full raft frame suites |
| `0x07CE0:0x3C2D` (`UARRIVAL` raft init) | `FillPoly(3, DS:0x5E2)` | Triangle `(98,200), (319,89), (319,200)` | `src/uarrival.cpp` `Simulation::start()` right bank scanline fill | `raft_failure` check `raft_right_bank_fillpoly` (222x111) plus full raft frame suites |
| `0x10490:0x2933` (`UUI` tombstone) | `FillPoly(4, DS:0xC70)` | Quad `(94,98), (100,100), (100,165), (94,157)` (tombstone shadow) | `src/uui.cpp` `renderTombstone()` gray/white row-span renderer | `event_gravesite_yes` check `tombstone_shadow_fillpoly` (7x68), also exercised by death/epitaph scenarios |

The generic BGI-equivalent helpers in `src/re_graphics.cpp`
(`drawpoly`/`fillpoly`) now use vertex-count semantics (`count` points,
`2*count` coordinate ints), close the polygon, and honor fill patterns; they
are covered by `bgi_drawpoly`/`bgi_fillpoly` in `tests/probe.cpp`.
`re/function_map.tsv` maps original `0x1ceb0:0x16D2` (`FillPoly`) to
`re_graphics::fillpoly`.  The playthrough harness runs the named polygon
region checks for both the C++ reconstruction and the optional
`OT_DUT_EXE=original/v2.0/OREGON2.EXE` 16-bit executable comparison.
