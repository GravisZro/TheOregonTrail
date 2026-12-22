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
- **Real48 software floating point** — `src/real48.{h,cpp}` implements the
  6-byte Borland real conversion, add/subtract/multiply/divide and int32
  truncate/round routines `0x20a40:0xa29..0xb20`; parity-tested over random
  values against the emulated runtime helpers.  The original PRNG seed
  advance (`0x20a40:0xb89`), high-word integer `random(n)` (`0x10490:0x8c` /
  `0x20a40:0xb3a`) and Real48 random (`0x20a40:0xb50`) are also implemented
  and parity-tested; `Game::rngInt` now uses the original sequence.
- **Record formats / save files** — `src/save_format.{h,cpp}` matches the
  original `GAMES.REC` 40×143-byte DS:0x1588..0x1616 snapshot (including
  Real48 oxen/cash/health/weather fields, names, health/illness arrays, map
  flags, miles/landmark state), slot compaction/removal on continue/erase, the
  `HISCORES.REC` 10×18-byte table, `TOMB.REC` 2×55-byte tombstone records
  (fixed parser: name at +3/+4, epitaph at +14/+15, landmark/next/distance at
  +0..2) and `JOYCAL.REC` 9-byte calibration data.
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
- **Matt's General Store dialogs** — `0xd080` intro/session wrapper/main store
  and all five item dialogs are transcribed from the original: exact SUPPLIES
  crops and portrait, color-40 separator bars, two-decimal `$D.CC` money
  formatter (`0x10490:0x2ccc`, parity-tested with flag-0/flag-1 width-8
  padding), per-item price/total columns at X=225, exact prompt/error strings
  and coordinates, food >2000 and spare-parts >3 clear/waits/re-ask flows,
  `Bill so far`, dynamic input cursor, and checkout validation for oxen and
  cash before deduction.
- **Fort trading-post stores** — `0x7ce0:0x1d3c`/`0x19cf` ported separately
  from Matt's store: per-landmark Real48 price multipliers (1.25x Fort Kearney
  through 2.5x Fort Walla Walla), white header box with centered location/date,
  8-item menu with width-5 two-decimal price column at X=164, per-purchase cash
  deduction, inventory snapshot restored via `0x318d` on exit, exact
  affordability/cap validation order and error strings (including `" many"`
  suffix and 270px wrapped food/parts errors), and option-9 travel routing to
  the fort store.  Price formatting parity-tested against `0x20a40:0x107c` and
  store rules covered by unit tests.


- **Function-level deduplication and ordering fixes** — dead duplicate travel/
  river/UARRIVAL helper paths and the unused `showMessage` fallback were
  removed; `MilesPastLandmarkMessage` was added and is covered by the
  `continue_mid_leg` scenario; popup save/restore is stack-based so synchronous
  illness notices nest correctly; leader removal sets `partyAbort` without
  mutating party slots; and the Top Ten Y-change loop matches Pascal.  The
  address map now marks retained low-level reference helpers as
  `library-replacement` instead of claiming equivalence.  See
  `re/CPP_PASCAL_FUNCTION_AUDIT.md`.
- **Menu system structure** — the reconstruction's menu loops and screen
  procedures are organised after the original Pascal units and procedures
  (main menu `0x00000` loop/case dispatch, management `0x0f340`, travel menu
  `0x00320:0x3cb3/0x3ec5`, setup/store `0x0d080`, pace/rations/rest/trade
  `0x7ce0`, shared `0x10490` input/dialog wrappers) rather than a generic menu
  framework; dead approximation helpers were removed.
- **Unicorn full-app playthrough validation** — `tests/playthrough_test.cpp`
  (CTest `unicon_playthrough_validation`) runs the original unpacked 16-bit
  image in Unicorn and the SDL reconstruction headlessly with the identical
  scripted key sequence and PRNG seed, capturing the 320x200 framebuffer at
  every blocking key wait and comparing all pixels in RGB through PAL.256.
  The suite currently validates pixel-perfect: main menu + Learn about the
  trail pages + sound toggle screen, Oregon Top Ten layout/prompt, Management
  Options (current/original Top Ten, joystick toggle), complete banker setup
  (occupation, five family names, month, Matt's store intro/items/spare parts,
  final message), initial Independence arrival scene, first travel menu with
  its derived weather/zone state, Check supplies, Look at map (native CGA
  640x200 2-color mode captured from B800:0000/2000 and compared with the
  reconstruction's CGA map surface), Change pace, Change food rations, Stop to
  rest popup (exact 3-px beveled frame), Talk to people (landmark*3+cycle
  dialogue selection, exact header/quoted body layout), Attempt to trade
  (exact supplies backdrop, Real48 valuation/cap logic, offer layout, no/yes
  outcomes, supplies-after-trade, rest-day food/date updates, the fort/store
  entry screen, and the initial status screen + leg-distance popup + motion
  screen after Continue on trail. Further scenarios validate every saved-game
  landmark arrival/menu (Independence through The Dalles), travel scenery
  crop switching at Fort Kearney, all four river crossings (Kansas, Big Blue,
  Green, Snake) including exact weather Real48 width/depth generation, river
  intro/menu/info/wait screens, Real48 ford loss thresholds and loss helpers
  (supplies/oxen/drowning), float/caulk no-trouble outcome frame,
  ferry offer/decline/accept outcome, Shoshoni guide offer/decline/accept
  outcome, South Pass and Blue Mountains trail-divide choices, The Dalles
  choice menu, Barlow toll prompt/decline/accept/motion screen, shallow-river
  ford/float/ferry branches, failed ferry/guide offers (no cash / no clothing),
  and map route overlay with saved landmark history, plus multi-day rest status
  updates (3-day and 7-day rest runs validate calendar rollover, weather index
  changes, Real48 weather state, food consumption and health penalty updates
  from the exact `0x10490:0x3be4` port, plus new-game `0xd080:0x1f7c`
  Real48 weather-state initialization), and initial travel-day loop mechanics
  (`0x320:0x3812/0x27f3` threshold construction/dispatch, movement formula
  `0x320:0x51/0x38d4`, animation RNG polling, `0x88e` weather-colored status
  band and event prompt layout, including the Heavy fog event popup and
  post-event pre-redraw capture). The harness models DOS file
  I/O (including TB-cache invalidation when BGI drivers are overlaid),
  conventional-memory allocate/free, timer loops, VGA/CGA mode calls, and
  redirects original blocking waits to the scripted key stream while keeping
  nonblocking kbhit animation polls from consuming future prompt keys.

## Still approximate (requires further instruction-level porting)

- **Original numeric model in gameplay** — the Real48 arithmetic library is
  implemented and parity-tested (including the original PRNG), but the
  gameplay simulation still uses simplified event probabilities, daily travel/
  health/weather updates and river outcome rolls instead of the full original
  Real48 sequences and global variable layout.
- **Full-route playthrough simulation** — the current playthrough suite stops
  at the first travel menu; complete route/location playthroughs (landmark
  travel days, random events, river outcomes, Dalles/raft, hunting/trade/talk,
  victory/death/Top Ten insertion, and every branch) require the exact gameplay
  state port below and are not yet validated end-to-end.
- **Daily travel & events** — calendar/illness/weather/food/health-penalty
  daily update `0x10490:0x3be4`, the travel-day nonblocking loop skeleton
  (`0x320:0x361a`), movement calculation (`0x51`/`0x38d4`), event threshold
  construction/dispatch (`0x27f3`), weather-colored status band (`0x88e`),
  Broken wagon wheel prompt/repair/spare consumption (`0x320:0x1711` including
  the answer-Y success path and answer-N replacement path), Heavy fog,
  Rough/Impassable trail, and the arrival-victory/points/Top Ten insertion and
  name-entry flow (`0x7ce0:0x39a`), including non-banker explanation and
  multiplied redraw, are transcribed and pixel-parity tested on the Barlow
  route and carpenter-victory scenarios. Event prompt Enter-stop behavior
  (`DS:0x1618`), day-loop stop flags (`DS:0x177c`), and the landmark-talk flag
  (`DS:0x1729`) are now modeled, and health/illness state is synchronized
  between the original DS:0x15d8/0x15de/0x15e3 globals and party state.
  Handlers for Snow bound, snakebite, illness, gravesite prompt, Indians food,
  severe blizzard/thunderstorm, hail storm, ox death/injury, broken arm/leg,
  lost/wrong trail, wild fruit, fire/ox wandering/person lost, abandoned
  wagon/thief, and Bad Water/Very little water/Inadequate grass are ported.
  Pixel-perfect differential scenarios now cover Snow bound, abandoned-wagon
  empty popup, Heavy fog, illness offset popup, Severe blizzard, Impassable
  trail, Bad Water (including additional PRNG seeds), Broken wagon no-spare
  trade, non-banker victory, fractional-ox injury speed (`0x15c4` Real48
  half-ox), fire event TRAVELOX overlay/restore and multiline popup,
  abandoned-wagon/thief prompt-bar white/ENTER restore, popup-open status
  refresh behavior (`DS:0x1578`), 110% arrival-distance clamp
  (`0x320:0x397f..0x39c9`), and the daily health-accumulator add/halve branch.
  Landmark arrival flow (`0x320:0x11d`/`0x3f93`/`0x3a6`/`0x4d4`) including
  look-around scene, map-history appends, and no-look-around immediate travel
  segment is now pixel-perfect on libunicorn arrival scenarios.  The
  gravesite event (`0x320:0xfca` using the active `TOMB.REC` record and
  DS:0x1742..1745 threshold state), the `0x10490:0x274e` tombstone screen, and
  death/epitaph/tombstone/Top-Ten-name flow (`0x7ce0:0xf37`, `0x2fcb`
  compaction, N/Y/changes branches) are also pixel-perfect. Severe thunderstorm
  now includes the four flash/20 ms redraw cycles and 80×5 ms sound-loop timing
  plus its RNG stream. Exhaustive travel-menu scenarios now exercise every
  numeric option at store and non-store landmarks and between landmarks,
  including the complete hunting flow (instructions, timed hunt, result screen
  and hunting-day `dailyUpdate(0)`), pace-help layout, and the two-sentence
  trade offer calculations/wrapping/have-item check. Remaining gaps: non-empty
  fire/thief edge branches,
  remaining rare event seeds/branches, and full ox-team animation dust
  capture/restore flourishes (`0x31df`).
- **SDL joystick** — `SDL_INIT_JOYSTICK`/`SDL_JoystickOpen` axes and buttons
  are mapped through the original `GetKey` grid (`7`..`3`), Space/Enter and
  calibration thresholds; `JOYCAL.REC` stores the full calibration record and
  the calibration prompt flow uses the original left/right/up/down screens
  when a joystick is detected.  Covered by the `calibration_no_joystick`
  scenario and calibration round-trip check; physical-device input is not
  available in the headless harness.
- **On-trail timing** — day-loop 300 ms pacing, ox-team animation 60 ms
  steps + 50 ms dust delay, 50 ms status-band refresh, 500 ms post-day
  pacing, and event day-loss 1000 ms / 50 ms / 650 ms delays are implemented;
  the libunicorn `event_snowbound` test compares the full 212-delay timing
  trace against the original (36850 ms total) alongside pixel parity, and also
  compares all 212 framebuffers captured immediately before each trail delay
  (animation, dust, status refresh, popups and LoseDays frames); the
  `event_badwater` (36 frames) and `event_wheel_nospare` (40 frames) scenarios
  also compare all pre-delay frames.  See `re/RENDER_ORDER_AUDIT.md` for the
  draw/present/delay ordering audit.
- **Map display scaling** — the 640×200 CGA map fills the 960×600 SDL window
  instead of being aspect-letterboxed; libunicorn map scenarios verify both
  the native 640×200 framebuffer and the 960×600 presented scaling.
- **River crossings** — river geometry (Real48 weather-driven width/depth),
  intro/menu/info/wait screens, ford Real48 threshold rolls and loss helpers,
  float no-trouble outcome, ferry offer/decline/accept, guide offer/decline/
  accept and river crossing animation/outcome popups are now transcribed from
  `0x4420` and validated pixel-perfect for the shared-seed scenarios. Shallow/
  damaged river outcome branches, subsequent-day rerolls and exact daily
  `0x3be4` effects inside ferry/guide day waits still need full coverage.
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
  strings/decorations/coordinates.  Most remaining screens are listed in `re/MENUS.md`; save/continue/erase
  screens now use GAMES.REC/HISCORES.REC/TOMB.REC/JOYCAL.REC, river information
  and camp screens use the original 228px text pages, and family/store/branch/
  arrival/supplies/map/top-ten/lifecycle screens use transcribed layouts. Font glyphs
  0x01-0x1f are rendered from the original GFT, not replaced.
- **Top Ten / tombstone / dialogue IO** — HISCORES.REC, TOMB.REC and
  JOYCAL.REC now use the original record layouts and read/write flows;
  DIALOGS.REC remains the raw embedded byte array.  Scoring/rating thresholds
  are implemented but individual event-score details still follow the
  approximate travel/event simulation above.
- **Sound** — OPL2 voice/jingle uses the vendored OPL3 core.  `SONGS.TXT`
  note parsing (length/dots, sharp/flat adjustment) and octave halving now
  match `uui.pas`/original `0x10490`, but PC-speaker tone synthesis versus the
  OPL translation remains an approximation.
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
