# Render-ordering audit — original vs. C++/SDL

Scope: the order in which screens, backgrounds, ornaments, images, primitives,
text, popups, delays and frame captures are issued in the reconstructed C++
(`src/`) compared with the reconstructed Pascal (`pascal/v2.0/`, verified against
the original 16-bit image) and the original executable under Unicorn.

This audit is about **draw/present/delay ordering**, including overwrite and
clear ordering.  It is separate from `re/GRAPHICS_AUDIT.md` (pixel semantics of
font/PCX/BGI primitives and missing screen layouts).  A screen can have the
right primitives in the wrong order and still look identical at a blocking
prompt if the final overwrite happens to hide the difference; the intermediate
frames below specifically look for that class of bug.

## Verification method

1. Compared each C++ screen/animation sequence with the corresponding Pascal
   procedure, which is the verified transcription of the original disassembly.
2. Relied on the Unicorn playthrough suite (`tests/playthrough_test.cpp`),
   which compares the original framebuffer and reconstruction framebuffer in
   palette RGB at every blocking key wait.
3. Added capture of **framebuffers immediately before every trail delay** in
   the original (`Delay` hook, caller CS/base `0x1042`) and in headless
   `render::trailDelay`.  `event_snowbound` now compares all **212 intermediate
   trail-delay frames** as well as the delay trace (including ox-team animation
   frames, dust delays, status refreshes, popups and LoseDays day updates).
4. Extended river/raft coverage already captured at intermediate delays/raft
   frame headers (river crossing animation frames and per-frame raft capture).
5. Added missing screen scenarios for occupation advice, month advice and the
   Top Ten "points are earned" pages.

## Render-ordering defects found and fixed

### 1. Occupation explanation drawn over the previous menu — fixed

- Original `USETUP.ChooseOccupation` (`0x0d080:0x01f2`) calls `UUI.HideCursor`
  (`ClearRegion(0, 19, 319, 170)`) immediately after `ReadChoice`, before drawing
  the option-4 explanation.  This erases the menu text/input field while
  preserving the top and bottom ornament strips.
- Reconstruction (`src/usetup.cpp`, `occupationMenu()`): after choosing option 4
  it drew the explanation without that inner clear, leaving the old menu text
  visible underneath.
- Fixed with `clearInner(0, 170)` before drawing the explanation.
- Regression: new `occupation_advice` scenario passes pixel-perfect (it failed
  with 1,129 differing pixels before the fix).

### 2. Trail ox animation overwrote in the wrong order — fixed

- Original `UTRAVEL.AnimateOxTeam` (`0x320:0x31df`) order per frame:
  1. draw `TRAVELOX` frame `SmallRects[I mod 3]` at `(212, 39)`;
  2. draw the black ground line `(244,39)-(292,39)`;
  3. if the previous frame scheduled dust, `Delay(50)`;
  4. on a dust roll, save `(244,40)-(292,70)`, draw the dust line at `y=70`,
     then `PutImage` the saved block back at `(244,39)`;
  5. poll keys;
  6. draw the moving `SCENERY` crop **last**;
  7. `Delay(60)`.
- Reconstruction previously drew the `SCENERY` crop **first**, then the ox and
  ground line, and it only scheduled a delay for dust without executing the
  save/line/shifted-restore sequence.  The blocking-frame test did not catch
  this because the animation ends by restoring the static ox frame.
- Fixed `drawTravelAnimation()` to follow the original order, including the
  dust strip save/line/PutImage sequence and the 50 ms delay after the next
  frame's ox/ground line.
- Regression: all intermediate trail-delay frames in `event_snowbound` are now
  pixel-perfect (212/212), including animation dust delays.

### 3. Status-panel pacing delay and redraw order — fixed

- Original `UTRAVEL.DrawStatusLine` (`0x320:0x88e`) paints the background/status
  bars (and, in the non-popup refresh, only the right-hand value column at
  `x=168..319`) and **then** calls `Delay(50)`, then draws the six right-hand
  values.  `DrawStatusPanel` draws the left labels after `DrawStatusLine`.
- Reconstruction called `trailDelay(50)` before clearing/drawing the status
  background, interleaved labels and values, and in `redrawTravelStatusLower()`
  cleared the whole width `x=0..319` (erasing the left labels before the delay
  and redrawing them afterwards).
- Fixed ordering in `drawTravelStatus()`, `redrawTravelStatusLower()` and
  `updateTravelStatusValuesOnly()`: background bars/right column first, then
  `trailDelay(50)`, then values; full status panel draws values before labels;
  incremental refresh fills only the original right-hand column and leaves the
  labels untouched.
- Regression: intermediate delay frames in `event_snowbound` exposed this as
  missing label pixels at `(120,132)` during the delay; after the fix all
  frames match.

### 4. LoseDays white prompt strip missing before the 1000 ms wait — fixed

- Original `UTRAVEL.LoseDays` -> `WaitDays` starts with
  `UpdateEnterPrompt(GameTick663)`, which paints the white status-bar strip
  `(0,115)-(319,127)` before `Delay(1000)`, then later `LoseDays` repaints the
  black ENTER-prompt strip with `UpdateEnterPrompt(GameTick662)` before
  `WaitEnter`.
- Reconstruction opened the popup and immediately delayed 1000 ms, so the
  intermediate frame retained the previous black prompt bar; the final wait
  frame happened to match because the black prompt bar was drawn afterwards.
- Fixed by painting the white strip before the 1000 ms delay in
  `eventLoseDays()`.
- Regression: delay frames with `delay=1000` in `event_snowbound` now match.

### 5. Unsuccessful broken-wagon repair missed WaitDays pacing/order — fixed

- Original `UTRAVEL.BrokenWagonEvent` calls `RestorePalette` and then
  `WaitDays(1)` on both the repaired and unsuccessful/no-spare paths.
  `WaitDays` paints the white prompt strip, delays 1000 ms, updates one day,
  redraws the status values (with the 50 ms delay before text), delays 650 ms,
  and then restores the static ox frame when `NoOxenFlag = 0`.
- The unsuccessful/no-spare reconstruction path previously called
  `dailyUpdate(0)` and a full `drawTravelStatus()` without those waits, so its
  trace was two delays short and the intermediate frames were wrong.
- Fixed by sharing the `WaitDays(1)` order with the repaired path and adding
  the conditional static-ox restore.
- Regression: enabling intermediate delay-frame checks on
  `event_wheel_nospare` exposed the mismatch and now passes all 40 frames;
  `event_badwater` also passes all 36 delay frames.

### 6. Nested popup restore and synchronous illness popups — fixed

- `render::popupOpen`/`popupClose` now use a stack of saved regions instead of
  one global save buffer, allowing a `RandomIllness` popup to open and restore
  inside an active rest/event/day-loss popup.
- `RestPrompt`, `eventLoseDays`, broken-wagon WaitDays, ferry/wait-at-river and
  travel-day loops now drain `pendingMessages` immediately after `dailyUpdate`,
  matching `UUI.AddDay -> RandomIllness -> DrawMessagePanel/WaitEnter/
  RestorePalette` ordering before the next status/date redraw.

## Verified matching order (at captured checkpoints)

| Area | Evidence |
|---|---|
| Main menu, Learn pages, sound toggle, Top Ten, management menus | wait-frame pixel comparison in existing scenarios |
| Top Ten "points are earned" pages (Y branch) | new `top_ten_points_pages` scenario passes all 9 frames pixel-perfect |
| Occupation menu + option-4 advice | new `occupation_advice` scenario passes 70 frames pixel-perfect after fix |
| Month menu + option-6 advice | new `month_advice` scenario passes 70 frames pixel-perfect |
| New game setup, family/name screens, Matt's General Store dialogs | existing `new_game_banker_setup`, supply/store scenarios |
| Travel status screen, status refresh, ox animation, dust loop, day/event popups, snowbound LoseDays | original and reconstruction match all 212 pre-delay frames and all 25 wait frames in `event_snowbound` |
| Bad Water/water/grass popup path and broken-wagon no-spare popup/WaitDays path | original and reconstruction match all 36 pre-delay frames in `event_badwater` and all 40 pre-delay frames in `event_wheel_nospare` |
| River intro/menu/info/wait/ford/caulk/ferry/guide screens and crossing animation frames | existing river scenarios including `checkRiverAnimation` per-delay frame comparison |
| Columbia River raft instructions, frame-by-frame gameplay and damage popups | existing `raft_success`, `raft_failure`, death scenarios compare all captured raft frames and wait frames |
| Map screen (640x200 CGA + overlay + presented scaling) | existing `map_history_route` / `map_blank_route` checks |

## Remaining ordering differences / unverified paths

These are known or plausible ordering-related differences that are not fully
closed by the current parity suite:

1. **Partial clear vs. full-backdrop redraw.** Several reconstruction helpers
   repaint the whole backdrop (`render::clear` + redraw portrait/ornaments/
   title/date) where the original only issues a `ClearRegion`/`HideCursor` and
   preserves the existing screen around it.  Examples: `USETUP.storeBackdrop`,
   `USETUP.drawStoreItemBase`, `URIVER.showRiverInfo`, and management
   list/prompt redraws.  Their final blocking frames tested so far are
   pixel-identical, but the primitive call sequence is not identical and any
   future partial/animated state could expose it.
2. **Pending illness messages** are now drained synchronously after each
   `dailyUpdate`/`AddDay` call site and popups use a nested save/restore stack,
   matching Pascal's rest/event popup nesting.  Rare illness-in-rest/ferry
   branches are still not separately captured for all scenarios.
3. **Rest day timing frames.** `UARRIVAL.RestPrompt` redraws the date after each
   `Delay(700)` + `AddDay(0)`.  Final rest status frames are pixel-tested, but
   the intermediate pre-delay frames of the rest day loop are not captured the
   way trail and river animation frames are.
4. **Hunting intermediate frames.** The hunting simulation emits render ops in
   Pascal order, but the headless test only compares the instruction/result
   wait frames; per-frame hunting draws (moving/erased sprites, bullet, spawn
   order) are not currently captured and compared pixel-by-pixel against the
   original timer loop.
5. **Dead/legacy reconstruction paths** (`handleArrival`, `distancePopup`,
   `showTopTenVictory`, duplicate core river/travel helpers) were removed in the
   function-level deduplication pass.
6. **Missing-dialogue fallback** was removed; `talkToPeople` now exits silently
   if the dialogue table is empty, matching the Pascal flow.
7. **Presentation granularity.** The original writes VGA memory immediately;
   SDL presents at explicit `present()` points (`animationDelay`, wait prompts,
   etc.).  Headless captures model the logical framebuffer at waits/delays, not
   mid-primitive scanout tearing, which is intentional for deterministic tests.

The ordering fixes and new tests do not change the remaining
`GRAPHICS_AUDIT.md` semantic gaps (font background/XOR, PCX transparency
operation details, BGI palette/pattern fidelity, approximate screens).
