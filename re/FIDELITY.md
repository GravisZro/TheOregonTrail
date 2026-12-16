# Fidelity status: reconstructed vs. approximate

The C++/SDL implementation is a behavioral reconstruction of *The Oregon Trail*
(1990).  It is **not yet a byte-for-byte / instruction-for-instruction 1:1
port**.  This file records the honest status of each subsystem.

## Verified against the original binary (Unicorn parity tests)

- **Disassembly and address coverage** — every reachable function/instruction is
  mapped in `re/function_map.tsv` (`re/AUDIT.md`); this proves coverage, not
  behavioral equality.
- **Landmark table** — all 18 records (`DS:0x896`, stride `0x25`, names, next
  indices, fork fields, distances, map coordinates) match the emulated image.
- **BIT8X8.GFT font decoding** — executed the original loader at
  `0x150c0:0x0f32` with hooked DOS file calls; all 256×8 glyph rows and widths
  match the C++ `BitmapFont` decoder.
- **Text metrics and word wrap** — `otStringWidthPx` matches `0x10490:0x0e17`;
  `otWrapText` matches `0x10490:0x1938` over real menu strings, widths and
  random word streams.
- **Pure helpers** — `ot_min`/`ot_max` (`0x6060:0x07e8`/`0x0815`), AABB test
  (`0x7ce0:0x2a16`), hunting aim step (`0x6060:0x0eec`), hunting facing update
  (`0x201`), collision/bounds test (`0x131`), aim velocity table (`0x2c9`),
  turn-animation step (`0xda4`), and the result meat halving rule (`0x1a13`).
- **Hunting tables and runtime** — hunter frames (`DS:0xda`, 24 frames),
  animal frames (`DS:0x1c2`, 48 frames), terrain objects (`DS:0x13a`), terrain
  spawn lists (`DS:0x364`), spawn/reward records (`DS:0x3a2`) and muzzle offsets
  (`DS:0x382`) are transcribed byte-for-byte from the DS segment and compared
  against the emulated original data. The hunting play loop is now a direct port
  of `0x6060:0x5ae/0x1480/0x1968`: random scenery/hunter placement, two animal
  lanes with spawn/despawn/bounce/facing/animation, walk/aim/fire/bullet
  collision, carcass/capacity/meat rewards, 565-tick (~31 s) timer, keypad and
  comma/period controls, and exact result-screen meat division/caps/messages.
- **Columbia River raft mini-game** — direct port of `0x7ce0:0x2a83..0x412e`
  into `src/raft.{h,cpp}`: FLOAT.PCC sprite/wave rect tables (`DS:0x522`,
  `DS:0x592`, offsets `DS:0x5ba/0x5ce`), river-bank line/splash drawing,
  steering input/timer (`0x3d89`, `0x3e78`), `0x2d9d` movement with `/2`
  clamp, obstacle spawn/advance/collision/removal (`0x3602`, `0x3399`,
  `0x3554`), 600-frame direction signs and 2000/2015/2100 trail/landing/
  missed-landing checkpoints (`0x31ec`, `0x32fa`), rock/shore/missed-landing
  damage rolls and resource/party losses (`0x2f03`, `0x10490:0x2e57..0x358f`),
  exact popup text/layout/restore delays, and P16.PCC instruction overlays.
  `0x3399` collision geometry, FLOAT tables, `0x3244` loss-line labels and
  `0x1938` popup wrapping are parity-tested against the emulated original.
- **Store prices/checkout rules** — prices ($40/yoke, 20¢/lb, $10/set, $2/box,
  $10/part), caps (20 oxen, 2000 lb food, 3 parts each) and bill accumulation
  followed by checkout validation are implemented from the original store text
  and code.

## Still approximate (requires further instruction-level porting)

- **Original numeric model** — the original is Turbo-Pascal-style code using
  48-bit `Real` (6-byte software floating point) arithmetic for event
  probabilities, travel/health/weather updates, prices and river odds.  The C++
  simulation currently uses integer/LCG approximations instead of the original
  Real48 sequences and the original global-variable layout.
- **Daily travel & events** — original event threshold construction at
  `0x320:0x27f3` and event handlers/effects are not transcribed instruction by
  instruction; probabilities, duration/health decrements and supplies losses
  differ from the binary.
- **River crossings** — original river width/depth generation and ford/caulk/
  ferry/guide outcome rolls in `0x4420` are approximated.
- **Screen layout and rendering** — main menu and travel status/menu screens
  now use exact coordinates and strings transcribed from the disassembly
  (`re/NOTES.md` section 7): exact `BANNER.PCC` crops at (8,0)/(8,30)/(8,165),
  exact `0x1855` 9-px line/backslash/cursor layout for the main menu, exact
  white status box `bar(2,28,310,72)` with black-on-white status lines at
  (14,32) and exact menu/prompt coordinates. Original resource files are
  embedded verbatim and original sprite sheets are blitted as frame cells.
  Other screens (occupation, month/advice, store main layout with SUPPLIES,
  river menu with landmark/date/ornament frame, pace/rations with ornament
  frames, Dalles choice, Learn-about-the-trail pages) now use original
  strings/decorations/coordinates.  Remaining approximate menus/dialogs are
  itemised in `re/MENUS.md` (name-entry family screens, store sub-dialogs,
  yes/no dialogs, branch popup, map/supplies/hunting/Top Ten screens). Font glyphs
  0x01-0x1f are rendered from the original GFT, not replaced.
- **Save files** — `GAMES.REC` record layout is not yet matched; saving uses a
  custom `ot_save.dat` format.
- **Top Ten / tombstone / dialogue IO** — defaults and parsers are implemented,
  but exact scoring/rating thresholds and file-update bytes are not all
  verified against original routines.
- **Sound** — OPL2 voice/jingle uses the vendored OPL3 core, but the original
  `SONGS.TXT` playback/control flow is not reproduced exactly.
- **BGI/PCX/runtime equivalents** — `re_graphics.cpp` and `re_runtime.cpp`
  provide semantically equivalent C++ operations; they are not cycle-accurate
  ports of the original library code.

## Path to 1:1

1. Implement a C++ `Real48` type matching the runtime helpers at image
   `0x20a40:0xa29..0xb89` (normalize, compare, add/sub/mul/div, conversions).
2. Recreate the original data-segment globals/BSS layout and port each game
   function from `re/oregon_annotated.asm` in dependency order.
3. Add randomized differential tests comparing original functions in Unicorn
   against the C++ equivalents on full state snapshots (not just helper
   outputs), including the event threshold builder, travel update, river
   outcomes, store checkout and scoring.
4. Match original record formats (`GAMES.REC`, `HISCORES.REC`, `TOMB.REC`,
   `DIALOGS.REC`) and playback of `SONGS.TXT`.

See `re/GRAPHICS_AUDIT.md` for the graphics-rendering mismatch audit (font color/background/XOR, PCX blit transparency, BGI primitives, map/sprite layout, timing, palette).
