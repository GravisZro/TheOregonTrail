# Reconstructed Turbo Pascal source

This directory contains the reconstructed Turbo Pascal 5.0 source for the
original modules of *The Oregon Trail* (1990 DOS v2.0). The sources were
reconstructed from `re/oregon_annotated.asm`, `re/oregon_unpacked.bin` and the
original resource data only, and are kept separate from the C++/SDL port in
`src/`.

The matching Turbo Pascal 5.0 compiler toolchain (`TPC.EXE`, `TURBO.TPL`,
`GRAPH.TPU`) is in `other/compiler/` in the working tree. See
`other/RECONSTRUCTION.md` for the compiler identification, original executable
layout and the latest compilation/instruction-parity verification notes.

Compiler flags/directives and exact parity-build records are in
`pascal/COMPILER_SETTINGS.md`. All parity builds use TPC defaults with only the
source-level directives documented there.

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
  recorded in `other/RECONSTRUCTION.md`.
- `UFONT.C` is the only non-Pascal source file in this directory; it is a
  companion reconstruction of `UFONT.PAS`’s module and is not part of the
  Turbo Pascal compilation.
