# C++ vs. Pascal function-level audit

Scope: compare the implementation routines in `pascal/*.PAS` with the actual
production code paths in `src/*.{h,cpp}`.  This is a **source-function**
audit, not the address-coverage audit in `re/AUDIT.md`: a C++ symbol existing
somewhere in the tree is not treated as equivalent unless the production flow
actually calls it.

## Method and caveats

- Reference functions were extracted from the `implementation` sections of
  `pascal/*.PAS` (375 routine definitions, including nested procedures and
  forwards; 359 unique names).  `OREGON.PAS` and `UGDATA.PAS` have no implementation routines
  (program flow and data respectively).
- Each Pascal routine was traced to the C++ production path by reading the call
  graph, not by name matching alone.
- Status categories used below:
  - **direct/verified** — direct port or equivalent helper with a matching
    parity/pixel test;
  - **adapted** — same behaviour through a different C++ decomposition/helper;
  - **partial** — implemented but missing branches, state, layout fidelity, or
    only tested on a subset;
  - **stub/missing** — no real implementation or only a dead/unreferenced
    helper;
  - **library-replacement** — low-level library surface is intentionally
    replaced by a smaller C++ implementation for the assets used by the game.
- Pascal itself is the reference here.  Earlier Turbo Pascal verification in
  this repository found `UARRIVAL`, `UUI`, `UFONT`, `UPCX` and `UMEM` are not
  yet byte-identical to the original modules, so C++ differences inherited
  from those Pascal transcriptions are included in that caveat.

## Headline findings

1. **The existing address coverage map overstates function-level equivalence.**
   `re/function_map.tsv` has 513 rows, but **191 rows point into the
   `re_graphics` (76) and `re_runtime` (115) namespaces, which are never
   referenced anywhere in `src/` production code** (and are not called by
   tests either).  `tests/audit_test.cpp` only checks that the file exists and
   that the symbol token appears in the file; it does not check reachability or
   semantics.
2. **Several rows point to the wrong routine entirely**, for example:
   - `0x0c000:0x0000` (UMGMT `DrawHeading`) maps to `src/uoptions.cpp
     management` instead of the `ShowTopTen`/heading code in `src/umgmt.cpp`.
   - `0x0c000:0x0433` (UMGMT `ShowTopTenScreen`) maps to
     `src/ulearn.cpp learnAboutTrail`.
   - `0x00320:0x0005` (UTRAVEL `AtFort`) and `0x00320:0x0051`
     (`DailyMiles`) both map to `src/utravel.cpp handleArrival`; the actual
     implementations are inline landmark/store checks and
     `Game::baseMilesForDay`.
   - `0x00320:0x0655` (`MilesPastLandmarkMessage`) maps to
     `Game::travelOneDay`, which is dead code; the screen is **not implemented**
     in the active travel loop.
   - `0x00320:0x2786` (FoodWaterGrassEvent) maps to `Game::consumeFood`, while
     the active branch is the `idx == 14` path in `processDailyEvents`.
   - `0x07ce0:0x11c3` (`TradeWithEmigrant`) maps to `src/umgmt.cpp showTopTen`;
     the actual code is `doTrade`/`uarrival::tradeWithEmigrant`.
   - `0x04420` Ford/Float/Ferry/Guide/Wait map to dead `Game::crossRiver` /
     `Game::waitAtRiver` core methods, while the UI used by the game is the
     duplicate lambdas/inline flow in `handleRiver()`.
   - `0x10490:0x3be4` (`UUI.AddDay`) maps to `src/utravel.cpp showSupplies`
     instead of `Game::dailyUpdate` in `src/uui.cpp`.
   - Many `0x10490` rows map generic text/input routines to
     `render::textWrapped` (itself unused) or `showSupplies`/`showMessage`
     rather than the actual Pascal routine.
3. **Two C++ families of implementations exist for several subsystems.**
   Some are tested helper libraries, while the production UI has a duplicate
   implementation:
   - `Game::maybeEvent` / `Game::travelOneDay` / `Game::loseDaysEvent` vs.
     active `processDailyEvents` / `eventLoseDays` / `runContinueSegment`;
   - `Game::crossRiver` / `Game::waitAtRiver` vs. active lambdas in
     `handleRiver`;
   - `uarrival::tradeWithEmigrant`, `arrivalScore`, `topTenRank` and the
     `fortstore::*` helpers vs. actual `doTrade`, `handleVictory`,
     `openFortStore`, and `USETUP` code;
   - `showTopTenVictory` vs. `handleVictory`;
   - `showMessage` fallback vs. specific event/dialogue screens.
   Tests exercise some of the helper versions, so a passing unit test does not
   prove that the production UI path uses the same logic.
4. **Unused/dead C++ functions found:** `Game::travelOneDay`,
   `Game::continueJourney`, `Game::maybeEvent`, `Game::loseDaysEvent`,
   `Game::takeDamageOrLose`, `Game::crossRiver`, `Game::waitAtRiver`,
   `handleArrival`, `distancePopup`, `drawStatus`, `showTopTenVictory`,
   `showSaveQuestion`, `storeNotice`, `ferryCrossing`, `rngOrFalse`,
   `render::drawRaw`, `render::drawImageOpaque`, `render::textWrapped`,
   `render::panel`, `render::rRect`, and the complete `re_graphics` and
   `re_runtime` namespaces.

## Per-unit function-level findings

### OREGON.PAS — program flow (no routines)
- **C++:** `run`, `mainMenuLoop`, `drawMainMenuScreen`, `soundToggleScreen` in
  `src/oregon.cpp`, with startup split across `AssetStore::load`,
  `render::init`, `showMeccScreen`, `sound.init`, and save/JOYCAL setup.
- **Status:** adapted.
- **Gaps:** no memory check, no CGA/`LOGO.004` fallback, no missing-archive
  disk prompt, no interrupt-vector installation.  Main menu choices 2/3/4/5/6
  are pixel-tested; choice 1 combines Pascal `StartNewTravel` +
  `TravelTheTrail` inside one C++ call, and quit/save control flow differs
  from `OREGON.PAS`.

### ULEARN.PAS
- `LearnAboutTrail` -> `learnAboutTrail` (`src/ulearn.cpp`).
- **Status:** adapted / direct; all pages tested pixel-perfect in
  `main_menu_learn_sound`.  C++ redraws the backdrop per page instead of using
  Pascal's partial `HideCursor` clear, with identical tested frames.

### UMGMT.PAS
- `ShowTopTenScreen`, nested `DrawHeading` -> `showTopTen` and its internal
  heading lambda (`src/umgmt.cpp`).
- **Status:** adapted / tested (`top_ten_screen`, `top_ten_points_pages`).
- **Gap:** arrival Top Ten rendering is duplicated in `handleVictory` rather
  than sharing `showTopTen`/`DrawTopTenTable`, so the two can diverge.

### UOPTIONS.PAS
- `ManagementOptions` -> `management` + `drawManagementOptions` — direct/adapted.
- `EraseTopTenList` -> `eraseTopTenScreen` — direct/adapted.
- `EraseTombstoneMessages` -> `eraseTombstonesScreen` — direct/adapted.
- `EraseSavedGames` -> `eraseSavedGamesScreen` — adapted; depends on
  `savedGamesSelect` and lacks Pascal disk-error retries.
- `SaveJoystickCalibration` -> inlined partially in `joystickToggleScreen` /
  calibration; no separate routine.
- `CalibrateJoystick` -> `calibrateJoystickScreen` — **stub**: after the Y/N
  prompt it only clears and says `Can't detect joystick "A".`; the original
  calibration positioning/readings/OK prompts are absent.
- `ToggleJoystickMessage` -> `joystickToggleScreen` — message matches; only
  the enable flag is written to `JOYCAL.REC`, not calibration positions.
- **Coverage:** `management_options` covers menu options 1, 2, 6, 8; erase
  Top Ten, erase tombstones, erase saved games and calibration are not
  pixel-tested.

### USAVE.PAS
- `SaveGame` -> `saveGame` (`src/usave.cpp`) using `savefmt` record I/O and
  `savedGamesSelect`.
- **Status:** adapted / partial.
- **Gaps:** no disk-error retry/dialog path; no parity scenario exercises the
  save flow (normal, no-space/erase, or saved confirmation).  `showSaveQuestion`
  is an unused dead helper.

### USETUP.PAS
Mapping:
- `StartNewTravel` / `NewGameSetup` -> `startNewTravel` / `newGameSetup`
  (combined entry also runs `travelLoop`).
- `ChooseOccupation` -> `occupationMenu`; `InputFamilyNames` / `ReadName` ->
  `inputOnFamily`, `inputOtherNames`, `nameConfirmation`, `readNameFieldAt`.
- `ChooseMonth` -> `monthMenu`.
- `StoreSession` / `StoreIntro` / `ShowBill` / `OpenStore` and
  `BuyOxen`/`BuyFood`/`BuyClothing`/`BuyAmmunition`/`BuySpareParts`/
  `BuyWagonPart` -> `openStore`, `storeIntro`, `storeMenu`, `storeBackdrop`,
  `drawStoreItemBase`, `storeReadQuantity`.
- `LoadOrCreateGame` -> `loadOrCreateGame` + `loadGame`.
- **Status:** mostly adapted/direct; setup + advice + normal store paths are
  pixel-tested.
- **Gaps:** `storeBackdrop`/`drawStoreItemBase` redraw the full backdrop where
  Pascal only clears a region (final tested frames match, primitive order does
  not); BuyFood >2000, spare-part >3, insufficient-cash and other error
  branches use approximated clear rectangles and are not covered by current
  paythrough scenarios; no disk-error retry handling; `storeNotice` is dead.

### UHUNT.PAS
- `HuntForFood` -> `handleHunt` + `runHuntingGame` (split UI/loop).
- `CheckCollision`/`Overlap` -> `Simulation::checkCollision` / `huntOverlap`
  (parity-tested).
- `ApplyFacing` -> `huntApplyFacing` / `Simulation::applyFacing`;
  `UpdateVelocity` -> `Simulation::updateVelocity`.
- `ShowHuntingInstructions` -> `showHuntingInstructions`.
- `StartGame`/`PlaceEntity` -> `Simulation::start` / `placeEntity`.
- `MoveEntity`/`Min`/`Max`/`EmitFillBlack` -> `moveEntity`/`minInt`/`maxInt`/
  `emitFillBlack` (plus parity-tested `ot_min`/`ot_max`).
- `DrawBullet`/`StepBullet`/`Fire` -> `drawBullet`/`stepBullet`/`fire`.
- `TurnStep`/`WalkStep`/`AimStep` -> `turnStep`/`walkStep`/`aimTo`.
- `HandleKey`/`TargetStep`/`SpawnTarget`/`FrameStep` ->
  `handleKey`/`targetStep`/`spawnTarget`/`frameStep` (loop prologue split into
  `start`, timer wait split into `timerSyncDue`/`addTimerTicks`).
- **Status:** close direct port for rules/tables; instruction/result wait frames
  tested.
- **Gaps:** intermediate hunting gameplay frames are not compared
  pixel-by-pixel against the original timer loop; `FrameStep` repeat/timing
  structure is represented as single-step calls rather than the original
  nested repeat loop.

### UIMAGE.PAS
- `InitialiseGraphics` -> `AssetStore::load` / `decodePcxAt` / `render::init`
  (no direct function); no driver probe/CGA fallback/archive-open sequence.
- `LoadAndShowImage` -> `showTrailStart` / `showMeccScreen` / asset lookup.
- `LoadImage` -> `AssetStore::parsePcl` / preload (no per-image handle).
- `DrawImage` -> `render::drawImageRect` / `drawSprite` (transparency semantics
  remain G-01 partial).
- `FreeImage` -> absent (assets persist for app lifetime).
- **Status:** library-replacement/partial.  Logo reveal is implemented
  progressively; `LOGO.004`/CGA startup path is not.

### UMEM.PAS
- `GetInterruptVector` / `SetInterruptVector` -> absent; SDL event loop replaces
  interrupt vectors.
- `ResolveFilePath` -> absent; resources are embedded and save files use fixed
  relative names without search-path/error handling.
- **Status:** missing (native platform replacement).

### USOUND.PAS
- Pascal `SoundCommand` is an empty interface stub.
- C++ `OplSound` implements OPL audio independently; no Pascal body exists to
  compare function-by-function, and sound timing/voices are not parity-tested
  against Pascal.  **Status:** not comparable / independent implementation.

### UFONT.PAS — 52 unique implementation routines
Only a small subset of the font library has C++ counterparts:
- `Initialize`/font loading -> `BitmapFont::decodeGft` + `AssetStore::load`
  (one fixed bitmap font, no font handles/slots/drivers/EMS allocation).
- `DrawGlyph`/`DrawString`/`RenderGeneric`/callbacks/`GetGlyphBit`/
  `Get/PutPixelKind` -> simplified `render::glyph`/`render::text`/`cgaText`.
- State setters (`SetFontColors`, `SetFontStyle`, fields, flags, spacing,
  YAdjust, render mode, scale) -> **not ported as state**; callers pass only
  foreground/background to `render::text`.
- `GetCurrentMode`, `SetDisplayMode`, `SetPage`, `SelectFont`, `GetActiveFont`,
  `CopyFontRecord`, slot register/clone/unregister, `LoadFont`,
  `CreateBuiltinFont`, `UnloadFont`, `InstallDrivers`, `InitLibrary`,
  `SetMdaCrtcMode`, `SetVideoControl`, `ResolveDriverRecord`,
  `CheckEmsDriver`, `CalcFontFileSize`, `GetAvailableMemory`,
  `AllocateBlock`, `FreeBlock`, `LockBlock`, `LoadFontData`, `SwitchTsengBank`
  -> **missing / library-replacement**.
- **Consequences:** no per-glyph width advance in `render::text` (advances 8
  px), no font style flags/scale/alignment, no color translation/XOR/opaque
  modes, no multiple fonts or driver modes.  See `re/GRAPHICS_AUDIT.md`
  G-05/G-06.

### UPCX.PAS — 84 unique implementation routines
- Archive/PCL/PCX subset represented by `AssetStore::parsePcl`,
  `extractPclName`, `decodePcxAt`, `AssetStore::load`, and render blits:
  `OpenArchive`, `FindPackEntryRaw`, `ReadPackHeaderRaw`, `GetImageInfo`,
  `LoadImage`, `FreeImage`, `DecodeImage`, `DecodePcxDataRaw`, `DecodeProc1..7`,
  `RefillBufferRaw`, `DecoderHelperA/B`, `SpanHelperRaw`, `PutImage`,
  `LoadMapScreen` are **partial/library-replacement**.  In particular: PCL
  names are heuristic-scanned, only single-plane 1/2/4/8 bpp plus 4-plane
  1-bit PCX are decoded, per-image palettes/operation flags are not modelled,
  and archive handle IDs/lookup order are not preserved.
- `WritePackHeaderRaw`, `GetVersion`, `SetDisplayPage`, `GetCurrentModeRaw`,
  `SetBuffer`, `GetModeInfo`, `CopyModeInfo`, `InternalInit`,
  `LegacyModeSetupRaw`, `SetCgaPalette`, `Initialize`, `DisplayBufferRaw`,
  `InitBlitProcs`, `BLITPROC1..7`, `DetectImageModeRaw`, `CheckHeaderRaw`,
  `CopyHeader1/2Raw`, `DisplayImage`, `LoadArchiveImage2Raw`,
  `ConvertPaletteRaw1/2`, `ApplyPalette`, `ApplyPaletteExRaw`,
  `SetPaletteModeRaw1/2`, `LoadPalette`, `LoadRawImageFileRaw`,
  `LoadImageFile2Raw`, `InitDisplaySystemRaw`, `DETECTVGA/MONO/VGAMODE/
  MONOCARD/DAC`, `SWAPCURSORRAW`, `SETCURSORRAW`,
  `DetectGraphicsAdapterRaw`, `ConfigureDisplay`, `LegacyVideoSetup`,
  printer/capture/no-op/format routines, and `RelocateRawCode`/`PatchRawWord`
  -> **mostly missing** or replaced by static asset loading and the simplified
  `render`/`re_graphics` model (which is itself unused by the active app).
- Palette is the static decoded `PAL.256`; no runtime palette changes.

### UARRIVAL.PAS — 25 implementation routines
Mapping:
- `ArrivalInOregon` / nested `ComputeScore` -> `handleVictory` (opening popup,
  scoring, occupation multiplier, Top Ten insertion/name entry) plus dead
  helper duplicates (`uarrival::arrivalScore`, `topTenRank`, `showTopTenVictory`).
- `HandleDeath` / `PressSpaceBar` -> `handleDeath` + `renderTombstone` +
  `waitSpacePromptDeath`; death/tombstone scenarios pass.
- `TradeWithEmigrant` -> `doTrade` (UI) and `uarrival::tradeWithEmigrant`
  (separate pure helper); trade scenarios pass.
- `TalkToPeople` -> `talkToPeople` using parsed `DIALOGS.REC`.
- `FortStore` / `ValidatePurchase` -> `openFortStore` +
  `fortstore::{price*,validate,applyPurchase}`; normal store path is tested,
  error branches are not exhaustively covered.
- `ChangePace`/`ChangeFoodRations`/`RestPrompt` -> `changePace`,
  `changeRations`, `restPrompt`; pace/rations/rest tests pass, but rest
  `dailyUpdate` pending illness popups are deferred until after popup close
  whereas Pascal shows `RandomIllness` synchronously inside the day loop.
- `HandleDalles` + raft nested routines (`RectIntersect`, `DrawScene`,
  `MoveRaft`, `BuildDamage`, `UpdateSpecials`/`UpdateSpecial`,
  `UpdateObstacles`, `CollisionGeometry`, `RemoveObstacle`, `CaptureFrames`,
  `InitSimulation`, `HandleKey`, `FrameStep`) -> `handleDalles`,
  `raft::Simulation::{start,drawScene,moveRaft,handleKey,rectsOverlap,
  removeObstacle,collisionGeometry,updateObstacles,updateSpecials,
  updateSpecial,buildDamage,frameStep}`, `showRaftDamage`,
  `showRaftInstructions`, `applyRaftOps`.  Per-frame raft tests pass.
  `CaptureFrames` is not ported as a pre-extraction step (direct sprite rects
  are used instead).
- **Status:** main UI flows direct/adapted and heavily pixel-tested; helper
  duplication and `PressSpaceBar` music omission (`waitSpacePromptDeath` waits
  directly) remain.  Top Ten name-change Y-branch redraw order differs from
  Pascal (`handleVictory`); `showTopTenVictory` is dead divergent code.

### URIVER.PAS
- `UpdateRiverConditions` -> `Game::updateRiverConditions` (Real48 geometry).
- `FordRiver`, `FloatRiver`, `FerryRiver`, `HireGuide`, `WaitAtRiver` ->
  **both** dead core methods `Game::crossRiver`/`waitAtRiver` **and** active
  duplicate lambdas/inline code in `handleRiver`; UI paths tested across river
  outcomes/animation, but the duplicated core methods can drift.
- `ShowRiverInformation`, `PlayCrossingAnimation` -> `showRiverInfo`,
  `showRiverCrossingAnimation`; animation frames tested pixel-perfect.
- `RiverCrossing` -> `handleRiver` + `riverMenu`; **status:** direct/adapted.
- **Gaps:** deferred `showPendingMessages()` after `dailyUpdate` where Pascal
  `AddDay` can synchronously show illness; `SetMapMode`-like initialization is
  replaced by `render::cgaMode`; no disk-error handling.

### UTRAVEL.PAS — 46 implementation routines
Direct/adapted coverage:
- Travel loop/menu: `TravelTheTrail` -> `travelLoop`; `AtFort` -> inline
  `landmarkHasStore`/setup checks; `DailyMiles` -> `Game::baseMilesForDay` +
  `computeTravelDayMiles`; `DrawTravelMenu` -> `drawTravelScreen` +
  `dispatchTravelMenuChoice`; `ShowArrivalPicture` -> `showTrailStart`;
  `LandmarkArrivalPrompt` -> `arrivalPrompt`/`travelLoop`/`recordMapVisit`;
  `InitialiseTerrain` -> `setupLandmarkState`; `ShowMap`/`DrawMapRoute`/
  `SetMapMode` -> `showMap` (map tests pass).
- Status/animation/pacing: `UpdateEnterPrompt` -> `drawEnterPromptBar`/inline
  white bars; `DrawStatusLine` -> `redrawTravelStatusLower`/
  `updateTravelStatusValuesOnly`; `DrawStatusPanel` -> `drawTravelStatus`;
  `WaitDays` -> inline in `eventLoseDays`/`handleBrokenWagonEvent`;
  `AnimateOxTeam` -> `drawTravelAnimation` (delay-frame tests pass).
- Daily events: `DailyUpdate` and nested event routines
  (`SnowBoundEvent`, `SnakebiteEvent`, `GravesiteEvent`, `IndiansFoodEvent`,
  `RoughTrailEvent`, `LostTrailEvent`, `LoseOxEvent`/`FireInWagonEvent`/
  `OxWandersEvent`/`OxLostEvent`, `InjuryEvent`/`OxDiedInjuredEvent`/
  `BrokenWagonEvent`/`BrokenLimbEvent`, `FogHailEvent`, `SevereStormEvent`,
  `WildFruitEvent`, `NightEvent`/`AbandonedWagonEvent`/`ThiefEvent`,
  `FoodWaterGrassEvent`) -> active `processDailyEvents` plus dead/core
  `Game::maybeEvent`; `LoseDays` -> `eventLoseDays` + dead
  `Game::loseDaysEvent`.  Many branches are tested by seeded scenarios, but
  rare fire/thief/wild-fruit/ox edge branches and several `showPendingMessages`
  paths remain uncovered.
- Menus/mini-flows: `TravelDayOrLandmark` -> `runContinueSegment`/`travelLoop`;
  `TrailDivideMenu` -> `branchMenu`; `DallesMenu` ->
  `dallesMenu`/`barlowPrompt`/`handleDalles`; `NoOxenCheck` -> inline +
  `mustTradePrompt`; `ShowSuppliesScreen` -> `showSupplies`;
  `MustTradePrompt` -> `mustTradePrompt`.
- **Missing:** `MilesPastLandmarkMessage` has no active C++ implementation.
- **Dead/legacy:** `Game::travelOneDay`, `arriveAtLandmark`, `continueJourney`,
  `maybeEvent`, `loseDaysEvent`, `takeDamageOrLose`, `handleArrival`,
  `distancePopup`, `drawStatus`.  These are not on the main path but
  `function_map.tsv` maps several Pascal routines to them.

### UUI.PAS — 83 implementation routines
- **Exact/direct core helpers:** `RandomInt` -> `Game::rngInt`/
  `ot_random_int`; `StringWidth` -> `otStringWidthPx`; `WrapText` ->
  `otWrapText`; `FormatMoney` -> `otFormatMoneyCents`; `CountLines` ->
  local lambdas; `PascalText`/`PascalTextXY` -> `render::pascalText*`
  (layout parity tested); `GetDateString`/`WeatherName`/`HealthName`/
  `PaceName`/`RationName`/`AliveCount` -> `Game`/`dateString` methods;
  `LoadResourceRecord`/`StoreResourceRecord`/`ResourceLossLine`/`DrownPeople`/
  `LoseOxen`/`LoseSupplies`/`SelectRandomPerson`/`AddDay` ->
  `Game::{loseSupplies,loseOxen,drownPeople,randomIllness,dailyUpdate}` and
  `uuiSupplyText`; `DrawTopTenTable` -> `showTopTen`/arrival draw lambda;
  `DrawMainMenu` -> `drawMainMenuScreen`; `GetLocationName` ->
  `landmarkDisplayName`; save/tombstone file routines -> `savefmt` +
  `savedGamesSelect`/`storeTombstone`; `ShowSupplies` ->
  `drawSuppliesTextBlock`/`showSupplies`; `DrawTombstone` -> `renderTombstone`;
  `ShowLogo`/`InitializeProgram`/`ShutdownProgram` -> split across
  `showMeccScreen`, `run`, `AssetStore`, `render`, `sound`.
- **Adapted/partial UI wrappers:** `ReadInput`/`ReadChoice`/`ReadLine` ->
  `readMenuInput`/`readYesNo`/`readTextFieldAt`; `PascalText`/`CenteredText`/
  `ClearRegion`/`WaitSpace`/`WaitEnter`/`DrawResultPanel`/`RestorePalette`/
  `DrawRiverShape`/`InitScreen`/`HideCursor`/`DrawMessagePanel` ->
  `render`/`uui` helpers.  Partial-clear vs full-backdrop redraw differences
  and single saved-popup buffer remain as documented in
  `re/RENDER_ORDER_AUDIT.md`.
- **Partial/stub/missing:**
  - `QuitProgram` — no direct equivalent; `render::quit`/SDL quit; double-Esc
    `PollKeys` semantics are not ported.
  - `ReadInput`/`ReadChoice`/`PlayMusicAndWait` — split or simplified; music
    routine has no generic key/char/toggle interface.
  - `GetTextPos`/`SetTextPos`/`SetTextMode`/`SetTextAttr` — global text state
    replaced by explicit coordinates/colors; no text-mode switch.
  - `DrawFontText`/`LoadFont`/`UnloadFont` — simplified bitmap font path;
    no font handles/width advance/styles/flags (see UFONT/G-05/G-06).
  - `PlayTone`/`PlayRandomTone` — `sound.playTone`; random-tone sweep is
    reduced to RNG consumption/audio approximation.
  - `GetJoystickPosition`/`DetectJoystick` — no real joystick polling;
    calibration screen is stubbed.
  - `FatalDiskError`/`HandleDiskError` — no disk error dialogs/retries.
  - `RemovePartyMember` — C++ index-0 path sets `gameOver` and mutates party
    state; Pascal sets `PartyAbort` and returns without swapping party slots.
  - `RandomIllness` — C++ queues a pending message instead of synchronously
    opening the illness popup with WaitEnter/RestorePalette; production paths
    display it later via `showPendingMessages`.
  - `GetTemperature`/`TempChangeProb` — formulas are inlined into
    `Game::dailyUpdate`/landmark setup rather than named helpers.
  - `LossAnimation` — audio is approximate/independent; RNG consumption is
    retained.
  - `ReadGameRecords`/`WriteGameRecords`/`ReadHighScores`/`WriteHighScores`/
    `ReadWriteTombstone` — implemented through `savefmt` but without Pascal
    disk-error retry flow.

## Testing implications and recommended follow-up

The Unicorn playthrough suite is strong for screens and selected flows, but it
does not close the function-level gaps above.  Recommended order of work:

1. **Make the function map honest.** Replace dead/unreachable targets in
   `re/function_map.tsv` (especially the 191 `re_runtime`/`re_graphics` rows
   and the wrong game-module rows listed above) or mark them explicitly as
   `library-replacement`/`unverified`; extend `tests/audit_test.cpp` to reject
   mappings to unused namespaces and verify actual call reachability where
   possible.
2. **Consolidate duplicate implementations.** Pick the active production
   implementation for daily events, river crossings, trade/scoring, and setup
   helpers; either delete the dead/parallel core helpers or wire the
   production UI to them and delete the copies.  This prevents tests of one
   copy from masking drift in the other.
3. **Close missing functional routines:** implement `MilesPastLandmarkMessage`,
   real joystick calibration/polling (or explicitly document unsupported
   hardware), disk-error dialogs/retries, and the active font/PCX/palette
   modes required by all game screens.
4. **Add targeted tests for unverified functions/branches:** save-game flow,
   erase Top Ten/tombstones/saves, joystick calibration, store error/cap
   branches, no-oxen/must-trade, victory Top Ten Y-change and non-qualifying
   path, and hunting intermediate frames.  Use the existing `OT_SCENARIO`
   filters and delay-frame capture hooks to keep these deterministic.
