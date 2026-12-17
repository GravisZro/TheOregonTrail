# Reconstructed Turbo Pascal source

This directory contains the reconstructed Turbo Pascal 5.0 source for the
original modules of *The Oregon Trail* (1990 DOS v2.0). The sources were
reconstructed from `re/oregon_annotated.asm`, `re/oregon_unpacked.bin` and the
original resource data only, and are kept separate from the C++/SDL port in
`src/`.

The matching Turbo Pascal 5.0 compiler toolchain (`TPC.EXE`, `TURBO.TPL`,
`GRAPH.TPU`) is in `other/compiler/` in the working tree. See
`pascal/RECONSTRUCTION.md` for the compiler identification, original executable
layout and the latest compilation/instruction-parity verification notes.

Compiler flags/directives and exact parity-build records are in
`pascal/COMPILER_SETTINGS.md`. All parity builds use TPC defaults with only the
source-level directives documented below; **no TPC command-line compiler
switches are used** for any unit.

## Compiler flags and source directives

The toolchain is the bundled Turbo Pascal 5.0 (`TPC.EXE`, `TURBO.TPL`,
`GRAPH.TPU`). Compile units with plain `TPC UNIT.PAS`; `OREGON.PAS` is compiled
as `TPC OREGON.PAS /GP` (the `/GP` option only emits the `.MAP`). The exact
per-unit flag/directive record is:

| Unit | Command line | File-scope directives | Local directives (exact placement) |
|---|---|---|---|
| `OREGON.PAS` | `TPC OREGON.PAS /GP` | none | none |
| `UGDATA.PAS` | `TPC UGDATA.PAS` | none | none |
| `UTRAVEL.PAS` | `TPC UTRAVEL.PAS` | none | `{$I-} Reset(SongFile); {$I+}` at line 325 in `ShowArrivalPicture` |
| `URIVER.PAS` | `TPC URIVER.PAS` | none | none |
| `UHUNT.PAS` | `TPC UHUNT.PAS` | none | local `{$B+}` at line 274 and `{$B-}` at line 289 around `CheckCollision` (complete boolean evaluation required for original branch shape) |
| `UARRIVAL.PAS` | `TPC UARRIVAL.PAS` | none | local `{$I-}` at line 628 immediately after `Assign(DlgFile, S_DialogsRec);` and `{$I+}` at line 633 immediately after the `until (IOResultCode = 1) or (IOResultCode = 3);` loop in `TalkToPeople` |
| `UMGMT.PAS` | `TPC UMGMT.PAS` | none | none |
| `ULEARN.PAS` | `TPC ULEARN.PAS` | none | none |
| `USAVE.PAS` | `TPC USAVE.PAS` | none | none |
| `USETUP.PAS` | `TPC USETUP.PAS` | none | none |
| `UOPTIONS.PAS` | `TPC UOPTIONS.PAS` | none | local `{$I-}`/`{$I+}` pairs around `Rewrite`: lines 156/158 in `EraseTombstoneMessages` (`TOMB.REC`) and lines 237/239 in `SaveJoystickCalibration` (`JOYCAL.REC`) |
| `UUI.PAS` | `TPC UUI.PAS` | none | local `{$I-}`/`{$I+}` pairs around all file I/O: lines 1155/1157 (`ReadGameRecords`), 1178/1180 (`WriteGameRecords`), 1264/1266 (`ReadHighScores`), 1287/1289 (`WriteHighScores`), 1315/1317 and 1344/1346 (`ReadWriteTombstone`), 1951/1953 (`ReadJoyCalFile`) |
| `UIMAGE.PAS` | `TPC UIMAGE.PAS` | none | local `{$F+}` at line 44 and `{$F-}` at line 55 around `DetectGraphicsDriver` inner far-function declaration (original TP 5.0 far call convention) |
| `UFONT.PAS` | `TPC UFONT.PAS` | `{$S-}` at line 11 and `{$F+}` at line 12, before `interface` | none |
| `UPCX.PAS` | `TPC UPCX.PAS` | `{$S-}` at line 8 and `{$F+}` at line 9, before `interface` | none |
| `UMEM.PAS` | `TPC UMEM.PAS` | `{$S-}` at line 1 | none |
| `USOUND.PAS` | `TPC USOUND.PAS` | none | none |

Why these are required:

- `UFONT.PAS` and `UPCX.PAS` need `{$S-}` (no stack-check calls) and `{$F+}`
  (far calls/unit-init far return) to match the original low-level library
  conventions.
- `UARRIVAL.PAS`, `UUI.PAS`, `UOPTIONS.PAS` and `UTRAVEL.PAS` need the local
  `{$I-}`/`{$I+}` pairs around `Reset`/`Rewrite`; removing or relocating them
  changes code length and branch targets. `UHUNT.PAS` needs its local `{$B+}`/
  `{$B-}` pair around `CheckCollision`; `UIMAGE.PAS` needs its local `{$F+}`/
  `{$F-}` pair around the nested driver-detection function.
- No `{$R+}`, `{$B+}` (outside UHUNT's local pair), `{$F+}` (outside UFONT/
  UPCX/UIMAGE), `{$N+}` or file-scope `{$I-}` flag improves parity; `{$Q+}`/
  `{$Q-}` are rejected by TP 5.0. Experiment details and per-unit parity results
  are in `pascal/COMPILER_SETTINGS.md`.
- `pascal/RECONSTRUCTION.md` records the resulting instruction/offset parity
  status. `UMEM.PAS` is compiled with its original by-value `ResolveFilePath`
  interface because UUI's original call sites pass string literals; changing it
  to `var` parameters improves UMEM's code size but breaks UUI parity and the
  full source link.

## Building

These sources target **Borland Turbo Pascal 5.0** for DOS. The original Borland
5.0 compiler disk images are available on the Internet Archive:

- https://archive.org/details/borland-turbo-pascal-v-5.0-1988-08-29

The working tree contains the matching extracted files in `other/compiler/`:
`TPC.EXE` (command-line compiler), `TURBO.TPL` (standard units) and
`GRAPH.TPU` (graphics unit). You need an MS-DOS environment or DOSBox with a
mounted directory containing those three files plus the `.PAS` sources to
compile.

Basic use with `TPC.EXE` from the DOS prompt (or via DOSBox `-c` commands):

```bat
rem Compile a unit (no external unit dependencies), producing UMEM.TPU
TPC UMEM.PAS

rem Compile the main program and produce OREGON.EXE plus a public map
TPC OREGON.PAS /GP
```

For a headless DOSBox run, for example:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /path/to/build-dir" -c "c:" \
  -c "TPC UMEM.PAS" -c "exit"
```

Compile units before the units/program that use them. `OREGON.PAS` is the main
program (`program OregonTrail`); all other files are units. `TPC` emits a
`.TPU` for units and an `.EXE` (plus `.MAP` when `/GP` is given) for a program.
`UFONT.C` is a reference C reconstruction and is not compiled by Turbo Pascal.

The cross-unit interfaces are reconciled, so the full program links once all
units have been compiled in dependency order:

```bat
TPC UGDATA.PAS
TPC UMEM.PAS
TPC UFONT.PAS
TPC UPCX.PAS
TPC USOUND.PAS

rem UUI and UIMAGE reference each other in their implementation sections.
rem Bootstrap with an interface-compatible UIMAGE.TPU, compile UUI, then
rem compile the real UIMAGE and recompile UUI so both TPUs use the real units.

TPC UARRIVAL.PAS
TPC UHUNT.PAS
TPC URIVER.PAS
TPC USETUP.PAS
TPC USAVE.PAS
TPC ULEARN.PAS
TPC UMGMT.PAS
TPC UOPTIONS.PAS
TPC UTRAVEL.PAS
TPC OREGON.PAS /GP
```

Because of the `UUI`/`UIMAGE` implementation cycle, a clean command-line build
needs a two-pass bootstrap for those two units (or an existing matching
`UIMAGE.TPU`/`UUI.TPU` pair); the other units compile in the order shown.

## Files

| File | Original module | Contents |
|---|---|---|
| `OREGON.PAS` | `0x00000` | Main program (`program OregonTrail`) and entry point at `0x10a`: program startup, main menu loop, sound toggle, options/travel/save dispatch and shutdown. |
| `UTRAVEL.PAS` | `0x00320` | Travel module: travel menu, calendar/weather/health updates, movement and landmarks, daily events and event dialogs, map display, trail branches and river/fort arrival dispatch. |
| `URIVER.PAS` | `0x04420` | River crossings: river menu, fording, caulking/floating, ferry, Shoshoni guide, waiting/camping, information pages and the crossing animation. |
| `UHUNT.PAS` | `0x06060` | Hunting mini-game: simulation state, animal/hunter placement, movement, aiming, bullets, collisions, timing and the meat/result flow. |
| `UARRIVAL.PAS` | `0x07ce0` | Arrival in Oregon, scoring, death/tombstone/epitaph flow, Top Ten entry, emigrant trading, dialogue reading, fort store, pace/rations/rest prompts and The Dalles raft mini-game. |
| `UMGMT.PAS` | `0x0c000` | Management/Top Ten module: Oregon Top Ten display and the “how points are earned” explanation screens. |
| `ULEARN.PAS` | `0x0c6b0` | “Learn about the trail” text pages shown from the options/main menu. |
| `USAVE.PAS` | `0x0cdb0` | Save-game flow: confirmation, free-slot search, erase/compaction, `GAMES.REC` record write and save confirmation screen. |
| `USETUP.PAS` | `0x0d080` | New-game setup: occupation, family/party names, starting month/advice, Matt’s General Store and its item purchase dialogs, and continue/new-game dispatch. |
| `UOPTIONS.PAS` | `0x0f340` | Management options screens: current/original Top Ten, tombstone removal, saved-game erasing, joystick calibration and related option toggles. |
| `UUI.PAS` | `0x10490` | Shared UI/runtime unit: input prompts (`ReadChoice`/`ReadInput`/`ReadLine`), text and wrapping helpers, centered text/panels, screens, PRNG, date/weather/health helpers, party/resource loss helpers, save/high-score/tombstone file wrappers and program initialization/shutdown. |
| `UIMAGE.PAS` | `0x14c60` | Graphics initialisation and image helpers: graphics driver detection, `InitGraph`, archive setup and PCX image load/show/clip/free wrappers around `UPCX` and `UFONT`. |
| `UFONT.PAS` | `0x150c0` | Genus GFT font library reconstruct: font slot management, EMS/DOS memory handling, GFT loader, font attribute/style setters, glyph rasterisers for the supported video modes and `DrawString`. |
| `UFONT.C` | `0x150c0` | Companion C source reconstruction of the same font library module, kept as an additional reference/alternate representation alongside `UFONT.PAS`. It is not compiled by the Pascal build. |
| `UPCX.PAS` | `0x182e0` | Genus PCX/PCL image library reconstruct: archive open/read, image info/load/decode/blit, palette handling, video-mode setup, printer/raw helper routines and display initialization. |
| `USOUND.PAS` | external sound unit | Minimal interface-compatible stub for the original `USound` unit: `SoundCommand(id: Byte; p: Pointer)`, called by the hunting module. |
| `UMEM.PAS` | `0x1ce10` | Low-level memory/interrupt helpers: `GetInterruptVector`, `SetInterruptVector` and `ResolveFilePath`, implemented with original machine-code `inline` fragments. |
| `UGDATA.PAS` | shared `DS` data | Reconstructed game data tables from the shared data segment: landmark records and distances/map coordinates, months/calendar, climate/temperature tables, pace/ration/illness names, hunting tables and related constants. This is a data-only unit with no code segment. |

## Notes

- `OREGON.PAS` is the Turbo Pascal main program; the other `.PAS` files are
  units whose names correspond to the original game modules.
- `USOUND.PAS` is a minimal interface-compatible stub for the original
  external sound unit; the reconstructed game units otherwise compile against
  each other's real interfaces. Reconstruction and verification details are
  recorded in `pascal/RECONSTRUCTION.md`.
- `UFONT.C` is the only non-Pascal source file in this directory; it is a
  companion reconstruction of `UFONT.PAS`’s module and is not part of the
  Turbo Pascal compilation.
