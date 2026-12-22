# C++ vs. Pascal function-level audit

Scope: compare implementation routines in `pascal/v2.0/*.pas` with the actual
production code paths in `src/*.{h,cpp}` and with the address map
`re/function_map.tsv`.  This is a source-function audit, not the
address-coverage audit in `re/AUDIT.md`.

## Method and status

- Pascal implementation bodies were extracted from `pascal/v2.0/*.pas`
  (375 routine definitions including nested procedures and forwards; 359
  unique names).  `oregon.pas` and `ugdata.pas` have no implementation
  routines (program flow and data respectively).
- Every game routine was compared with the C++ production call graph, not just
  symbol names.  Library-heavy units (`UFONT`, `UPCX`, `UIMAGE`, `UMEM`) are
  additionally grouped by replacement layer.
- Pascal itself is the reference here.  Updated Turbo Pascal verification
  (`pascal/v2.0/RECONSTRUCTION.md`, `pascal/v2.0/COMPILER_SETTINGS.md`) now has
  `UARRIVAL` and `UUI` at exact instruction-level parity modulo allowed
  DS/link operands, `UFONT` as a functionally linkable Turbo C 2.01 object plus
  TP5 invocation stub with documented instruction-level residuals, `UPCX` with
  all original function entries/offsets and documented compiler-emission
  residuals, and `UMEM` with a TP5 prologue/value-string ABI residual.

## Remediation completed in this pass

### Function map corrected and statuses made honest

- Wrong game-module mappings in `re/function_map.tsv` were corrected, e.g.:
  - UMGMT `DrawHeading` / `ShowTopTenScreen` -> `src/umgmt.cpp showTopTen`
    (previously `uoptions.cpp management` / `ulearn.cpp learnAboutTrail`).
  - UTRAVEL `AtFort` -> `landmarkHasStore`; `DailyMiles` ->
    `Game::baseMilesForDay`; `MilesPastLandmarkMessage` ->
    `milesPastLandmarkMessage`; `InitialiseTerrain` ->
    `setupLandmarkState`; `TravelDayOrLandmark` -> `runContinueSegment`.
  - UTRAVEL/DailyUpdate event routines -> `processDailyEvents` (previously
    `Game::maybeEvent`, which was dead).
  - UARRIVAL `TradeWithEmigrant` -> `doTrade` (previously `umgmt showTopTen`).
  - URIVER Ford/Float/Ferry/Guide/Wait -> active `handleRiver` implementation
    (previously dead `Game::crossRiver`/`waitAtRiver` stubs).
  - UUI `AddDay` -> `Game::dailyUpdate`; event/status helpers remapped to the
    active UI functions.
- The 191 rows that reference the retained low-level `re_graphics` /
  `re_runtime` reference helpers are now explicitly marked
  `library-replacement` and annotated as unused reference helpers; they are no
  longer counted as behavioural `equivalent` coverage.
- Current map counts: **513/513 functions mapped** — 129 `reconstructed`,
  193 `equivalent`, 191 `library-replacement`.

### Duplicate/dead game implementations removed

- Removed dead legacy UTRAVEL core duplicates and UI paths:
  `Game::travelOneDay`, `Game::arriveAtLandmark`, `Game::continueJourney`,
  `Game::restDays`, `Game::maybeEvent`, `Game::loseDaysEvent`,
  `Game::consumeFood`, `Game::updateHealthDaily`, `Game::rollWeather`,
  `Game::paceMiles`, `Game::takeDamageOrLose`, `handleArrival`,
  `distancePopup`, `drawStatus`.
- Removed duplicate river core paths `Game::crossRiver` / `Game::waitAtRiver`
  and dead stubs `ferryCrossing` / `rngOrFalse`; the active `handleRiver`
  implementation now matches Pascal's local river routines.
- Removed unused parallel UARRIVAL helper implementations/types
  (`tradeWithEmigrant`, `selectDialogue`, `arrivalScore`, `topTenRank`,
  `occupationBonusPhrase`, `makeTombstoneInfo`, `paceForChoice`,
  `rationForChoice`, `restDaysForDigit`, `isValidEpitaphChar`, and the
  `uarrival::setup::*` / `Order` / `CheckoutError` duplicates) and dead
  `showTopTenVictory`.
- Removed dead helpers `showSaveQuestion`, `storeNotice`, `showMessage` (and
  the non-Pascal missing-dialogue fallback), plus unused render helpers
  `drawRaw`, `drawImageOpaque`, `rRect`, `textWrapped`.

### Functional discrepancies fixed

- **`MilesPastLandmarkMessage` implemented** (`utravel.cpp`) and wired into
  the initial travel path when resuming a saved game between landmarks
  (`initialEntry && milesTraveled > 0 && nextLandmark != currentLandmark`),
  clearing `landmarkTalk` as Pascal clears `AtLandmarkFlag`.  New
  `continue_mid_leg` scenario passes pixel-perfect.
- **Popup nesting and synchronous illness notices**: `render::popupOpen` /
  `popupClose` now use a stack instead of one global saved buffer.  This
  matches Pascal's nested `DrawResultPanel`/`RestorePalette` behavior when
  `RandomIllness` pops up inside `AddDay`.  `eventLoseDays`,
  `handleBrokenWagonEvent`, `RestPrompt`, ferry waits and other `dailyUpdate`
  callers now drain pending illness messages immediately after the update, in
  Pascal's order.
- **`RemovePartyMember(0)`** now sets `partyAbort` (and C++ `gameOver`) and
  returns without swapping/mutating party slots or health, matching Pascal's
  `PartyAbort := 1; Exit;`.
- **Arrival Top Ten Y-change loop**: `handleVictory` now clears the list
  region, redraws the table, and loops straight back to name input without
  regenerating the name prompt, matching `ArrivalInOregon`.
- **Broken-wagon WaitDays pacing** and **render ordering fixes** remain in
  place from `1cb3b6c` / `de091da` (`re/RENDER_ORDER_AUDIT.md`).
- **UUI music parser parity**: `ParseLength` now parses dot suffixes even
  without leading digits and no longer force-clamps a parsed zero length;
  `AdjustNote` checks the original symbol for sharp/flat; `PlayNote` halves
  the base frequency once per octave step as the original `0x10490:0445`
  division does.  The matching Pascal `uui.pas` line was corrected from
  `* 2.0` to `/ 2.0` so its Real48 divide call target now matches too.
- **UARRIVAL/UUI panel and loss text parity** confirmed in C++: rest-popup
  and all-dead/crash panel rectangles use the corrected Pascal coordinates,
  raft destruction appends the destroyed message to the main text, and
  obstacle clearing uses `LineColor`.

## Remaining platform/library gaps

These are not duplicate implementations and are limited to low-level library
or hardware/error paths; they are documented rather than claimed exact:

- **UFONT (52 unique implementation routines):** C++ provides
  `BitmapFont::decodeGft`, `render::glyph`, `render::text` and `cgaText`.
  The VGA `DrawString`/`DrawGlyph` path (`0x150C0:0x301F` and callback
  `0x150C0:0x224E`) is now reproduced: width-table advance with spacing/
  Field14 fixed-advance rules, first/last-char range checks, 128-char cap,
  horizontal/vertical alignment with ascent/descent/Y-adjust, ScaleX/Y,
  Field0C bit-3 vertical stacking, underline/bold flags, and SET/AND/OR/XOR
  render modes with transparent-background skipping.  Font handles/slots,
  driver install/mode switching, EMS/memory blocks, non-VGA planar/Tseng
  provider callbacks, palette color-translation tables and raw blitters remain
  replaced (`re/GRAPHICS_AUDIT.md` G-05/G-06).
- **UPCX (84 unique implementation routines):** `AssetStore::parsePcl`,
  `decodePcxAt` and `render` blits cover the shipped VGA/CGA assets
  (1/2/4-bit single-plane, 8-bit single-plane and 4-plane planar PCX, plus
  optional embedded PCX palette trailers).  Archive handles/IDs, refill
  buffering, general operation/transparency flags, video-mode detection/
  switching, cursor/printer routines and raw relocation helpers are replaced or
  omitted (`re/GRAPHICS_AUDIT.md` G-01/G-07..G-10).
- **UMEM / disk errors:** interrupt-vector and search-path helpers are replaced
  by embedded assets, fixed relative save filenames and SDL timing.  Pascal's
  `HandleDiskError`/`FatalDiskError` retry dialogs are not modelled.
- **Joystick:** implemented with SDL (`SDL_INIT_JOYSTICK`, `SDL_JoystickOpen`,
  axis/button polling).  Calibration writes/loads the full 9-byte
  `JOYCAL.REC` record (four axis threshold words + enabled flag), the
  calibration screen runs the original left/right/up/down position prompts
  when a device is present, and hunting/raft loops translate axis edges and
  buttons through `render::joystickPollKey` using the Pascal
  `Chr($37 - Y*3 + X)` grid/Enter/Space mapping.  `calibration_no_joystick`
  covers the no-device path; hardware/SDL device behavior is implemented but
  not exercised in the headless Unicorn comparison.
- **USOUND:** Pascal `usound.pas` is an empty interface stub; the C++ OPL
  layer is an independent audio implementation, not a transcription of a
  Pascal body.
- **UUI global text state:** `GetTextPos`/`SetTextPos`/`SetTextMode`/
  `SetTextAttr` are represented by explicit coordinates/colors and render
  state rather than the original global cursor/font state; tested layouts
  match at the checked screens.
- **Remaining untested branches:** disk-error paths, save flow, erase dialogs,
  calibration hardware path, store error/cap branches, Top Ten Y-change and
  hunting intermediate animation frames are not all covered by differential
  scenarios.  `Tests` now support `OT_SCENARIO`, `OT_LIST_SCENARIOS` and
  `OT_JOBS`.

## Per-unit summary

| Pascal unit | C++ production mapping | Status / notes |
|---|---|---|
| `oregon.pas` | `run`, `mainMenuLoop`, `drawMainMenuScreen`, `soundToggleScreen`; startup split across providers | adapted; no memory/CGA-fallback/missing-archive prompts |
| `ulearn.pas` | `learnAboutTrail` | adapted, all pages pixel-tested |
| `umgmt.pas` | `showTopTen` + internal heading/table drawing | adapted, Top Ten and points pages tested |
| `uoptions.pas` | `management`, `drawManagementOptions`, `eraseTopTenScreen`, `eraseTombstonesScreen`, `eraseSavedGamesScreen`, `joystickToggleScreen`, `calibrateJoystickScreen` | game logic direct; calibration hardware path limited; erase branches not all pixel-tested |
| `usave.pas` | `saveGame` + `savefmt` + `savedGamesSelect` | adapted; no disk-error retries |
| `usetup.pas` | `startNewTravel`, `loadOrCreateGame`, `newGameSetup`, `occupationMenu`, `inputOnFamily`, `inputOtherNames`, `nameConfirmation`, `monthMenu`, `storeIntro`, `openStore`, `storeMenu`, `drawStoreItemBase` | adapted; normal setup/store/advice paths pixel-tested; some error/cap branches approximate |
| `uhunt.pas` | `handleHunt`, `runHuntingGame`, `hunting::Simulation` methods/tables | close direct port; rules/tables parity-tested; intermediate hunting frames not pixel-compared |
| `uimage.pas` | `AssetStore::load`, `decodePcxAt`, `render::drawImageRect`/`drawSprite`, `showMeccScreen`, `showTrailStart` | library-replacement; progressive LOGO reveal implemented; VGA `LOGO.256`/`PAL.256` and CGA `LOGO.004` startup paths implemented (`cga`/`CGA`/`-cga`) |
| `umem.pas` | SDL/asset/save replacements | native replacement; original interrupt/path helpers absent |
| `usound.pas` | `OplSound` | Pascal is empty stub; independent audio implementation |
| `UFONT.C` / `ufont.pas` | `BitmapFont::decodeGft`, `render::glyph`/`text`, `cgaText` | partial library-replacement (see above); TP stub invokes reconstructed C object |
| `upcx.pas` | `AssetStore`/`decodePcxAt`/`render` blits | partial library-replacement (see above) |
| `uriver.pas` | `Game::updateRiverConditions`/`resetRiver` + `handleRiver`, `riverIntro`, `riverMenu`, `showRiverInfo`, `showRiverCrossingAnimation` | active path ported and river matrix/animation tested; pending messages now synchronous; duplicate core methods removed |
| `uarrival.pas` | `handleVictory`, `handleDeath`, `renderTombstone`, `doTrade`, `talkToPeople`, `openFortStore`, `changePace`, `changeRations`, `restPrompt`, `handleDalles`, `raft::Simulation` | active UI path largely direct; duplicate pure helpers removed; `PressSpaceBar` music remains omitted; nested pops fixed |
| `utravel.pas` | `travelLoop`, `runContinueSegment`, `drawTravelScreen`, `drawTravelAnimation`, `drawTravelStatus`, `processDailyEvents`, `eventLoseDays`, `showMap`, `milesPastLandmarkMessage`, `showSupplies`, `branchMenu`, `handleDalles` | active path direct/pixel-tested; missing Miles message added; dead core duplicates removed; rare event branches/edge seeds remain unverified |
| `uui.pas` | `Game::{rngInt,rngReal,aliveCount,dailyUpdate,randomIllness,removePartyMember,...}`, `render`, `uui` helpers, `savefmt` | core math/layout/state largely direct; UI input/font/joystick/disk-error wrappers partial; nested pending illness fixed |

## Test evidence

- Full CTest suite: 4/4 tests passed; `unicorn_playthrough_validation` covers
  blocking frames, river animation frames, raft frames, map presentation and
  intermediate trail-delay frames (212 `event_snowbound`, 40
  `event_wheel_nospare`, 36 `event_badwater`), plus recorded draw-order
  transition validation across every menu family and direct checks for
  non-progressive `present()`/CGA paths. New management erase scenarios cover
  Top Ten, tombstones, and empty/populated saved-game erase flows.
- New `continue_mid_leg` scenario validates the restored
  `MilesPastLandmarkMessage` screen and post-message menu state.
- `occupation_advice`, `month_advice`, `top_ten_points_pages` cover newly
  added screen paths.
