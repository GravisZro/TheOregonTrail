# The Oregon Trail (1990) — C++/SDL reconstruction

This repository reconstructs the 1990 MECC release of *The Oregon Trail*
(Version 2.0, `OREGON.EXE`) as a portable C++17/SDL2 application built with
CMake.  The original DOS executable is unpacked, disassembled and analysed in
`re/`; all resource files from `original/` are converted into C arrays in
`src/assets_data.{h,cpp}`; and pure reconstructed routines plus data tables are
unit-tested against the original machine code running under the Unicorn CPU
emulator.

## Layout

- `original/` — original DOS distribution files grouped by release (`original/v2.0/`, `original/v2.1/`, `original/v3.0/`, `original/win1.0/`; kept out of git by `.gitignore`, used to regenerate assets and unpacked image).
- `tools/` — reproducible reverse-engineering helpers:
  - `unpack_lzexe.py` runs the original LZEXE v0.91 decompressor stub in Unicorn
    and writes `re/oregon_unpacked.bin` (flat loaded image, 0x23830 bytes).
  - `disassemble.py` produces `re/oregon.asm` with NASM's `ndisasm` plus
    `re/oregon_annotated.asm` and `re/functions.txt` for v2.0, and
    `re/oregon_v21*.asm` / `re/oregon_v21_functions.txt` for v2.1
    (`python3 tools/disassemble.py v21`).
  - `extract_lzexe.py` drives the verified `UNLZEXE.EXE` (DOSBox) and writes
    the flat relocated load image for any LZEXE v0.91 executable
    (`re/oregon_v21_unpacked.bin` for v2.1).
  - `compare_literals.py` extracts numeric/string literals from a Pascal unit
    and its C++ translation (or every v2.0 pair with `--pairs`), normalising
    `$A0`/`0xA0`, `#13`/`'\r'`, and C++ string escapes so mis-copied values
    show up as differences.
  - `compare_constants.py` compares named Pascal/C++ string constants
    (`DallesText`, `BankerDescription`, ...) directly; `audit_literals.py`
    filters the harmless literal differences and reports only unexplained
    ones.  See `src/pascal/LITERAL_AUDIT.md`.
  - `audit_port.py` checks that every non-library Pascal routine has a C++
    counterpart, flags empty/stub bodies, local static shadows and missing
    definitions.  See `src/pascal/PORT_AUDIT.md`.
  - `generate_assets.py` converts every resource file in `original/v2.0/` to C arrays
    (`src/assets_data.cpp`).
  - `generate_game_data.py` extracts the original landmark, month and hunting
    tables from the unpacked image.
  - `verify_module_bytes.py` compares each rebuilt v2.1 module against the
    image and reports byte-identity modulo link/data addresses;
    `true_code_diff.py` gives the per-instruction detail and
    `instruction_set_diff.py` compares instruction sets.
  - `reconstruct_v20_layout.py` (historical) built the v2.0 shared-data
    layout table (`re/v20_unit_vars.tsv`) from the old `UGLOBALS` order/sizes,
    the v2.0 aliases, the v2.1 owner/type table and the v2.0↔v2.1 offset map;
    the current source now uses `pascal/v2.0/uinit.pas`;
    `verify_v20_layout.py` checks the table against a TP5 `OREGON.MAP`, and
    `segment_v20_blocks.py` infers a candidate unit-block order.
    See `re/v20_data_layout_status.md`.
  - The SDL renderer loads the decoded original `BIT8X8.GFT` font directly;
    no generated/substitute artwork is used.
- `re/` — unpacked image, full NASM disassembly, annotated disassembly, function
  map, complete audit (`re/AUDIT.md`, `re/function_map.tsv`), function-level
  C++/Pascal audit (`re/CPP_PASCAL_FUNCTION_AUDIT.md`), rendering audit
  (`re/GRAPHICS_AUDIT.md`, `re/RENDER_ORDER_AUDIT.md`), reconstructed v2.0
  shared-data layout (`re/v20_unit_vars.tsv`, `re/v20_data_layout_status.md`)
  and reverse-engineering notes (`re/NOTES.md`).
- `pascal/` — reconstructed Turbo Pascal 5.0 sources:
  - `pascal/v2.0/` — v2.0 source units and main program.  The reconstructed
    sources build a byte-identical `0x23710` load image (0 unmasked differing
    bytes, sha256 `fa5b0814ac7a593d08b04bece1e19b69aea6188642770ee436d88d509d474cde`)
    with no masking or post-link transform.  See `pascal/v2.0/readme.md` and
    `pascal/v2.0/reconstruction.md`.
  - `pascal/v2.1/` — v2.1 source tree. Its initialized DATA prefix
    (`0x0000..0x157F`) is byte-identical, every module span is exact, DATA
    links at the original `0x23480`, and the stack is at `SS=0x274A`.
    The unmasked flat image differs in only 12 bytes: the `ULicense.Init`
    call is emitted after the main-program prologue instead of before it.
    The earlier 22-byte `Move` residual was fixed with the same
    record/string-assignment source change used for v2.0. See
    `pascal/v2.1/readme.md` and `re/v21_data_layout_status.md`.
- `src/` — C++/SDL reconstruction, organised one C++ module per Pascal unit:
  - `ugdata.{h,cpp}` — reconstructed `ugdata.pas`: shared tables, Real48
    constants, calendar/climate data and pure helpers.
  - `uui.{h,cpp}` — reconstructed `uui.pas`: PRNG, date/health/ration logic,
    text layout, prompts, tombstones, saved-game chooser and shared UI helpers.
  - `usetup.{h,cpp}` — reconstructed `usetup.pas`: new game setup, party,
    occupation and Matt's General Store flow.
  - `utravel.{h,cpp}` — reconstructed `utravel.pas`: travel simulation,
    calendar, weather, health, daily events, map and landmark handling.
  - `uriver.{h,cpp}` — reconstructed `uriver.pas`: river conditions and
    ford/float/ferry/guide/wait crossings.
  - `uarrival.{h,cpp}` — reconstructed `uarrival.pas`: arrival scoring, death,
    trade/dialogue, fort store, pace/rations/rest and the Columbia River raft
    simulation.
  - `uhunt.{h,cpp}` — reconstructed `uhunt.pas`: hunting simulation, targets,
    collisions, bullets and render operations.
  - `uoptions.cpp`, `umgmt.cpp`, `ulearn.cpp`, `usave.cpp`, `uimage.cpp` —
    reconstructed `uoptions.pas`, `umgmt.pas`, `ulearn.pas`, `usave.pas` and
    `uimage.pas` UI screens.
  - `oregon.cpp` — reconstructed `oregon.pas` main menu/loop.
  - `main.cpp` — thin SDL2 320x200 front-end/replay driver around the modules.
  - `game.h` / `globals.h` — shared `Game` and front-end state/declarations.
  - `asset_loader.{h,cpp}` — verbatim embedded original resource arrays, PCL
    archive/PCX decoder, original BIT8X8.GFT decoder, palette, high scores,
    dialogues, tombstones and songs.  Original sprite sheets are blitted as
    individual original frame cells rather than being stretched or replaced.
  - `assets_data.{h,cpp}` — all original resource files as C arrays.
  - `game_data.h` — landmark table extracted from `DS:0x896` of the original.
  - `real48.{h,cpp}` — Borland 48-bit software real arithmetic (parity-tested).
  - `save_format.{h,cpp}` — original GAMES.REC/HISCORES.REC/TOMB.REC/JOYCAL.REC formats.
  - `re_runtime.{h,cpp}`, `re_graphics.{h,cpp}` — C++ equivalents for the
    original runtime/string/math/file helpers and BGI graphics library.
  - `sound.{h,cpp}`, `opl_emu.cpp`, `nuked/` — OPL2/OPL3 emulation, used for
    OPL sound effects/jingle.
  - `pascal/` — structural Pascal-mirroring C++ units: one namespace per
    `pascal/v2.0/*.pas` unit, the same records, fields, variable and procedure
    names and the same control flow, a `pascal::String<N>` short-string type,
    and a shared DS overlay generated from the original data layout.  The
    library units are pragmatic SDL/asset shims.  The tree is self-contained
    (its reused backend lives in `src/pascal/lib/`), and builds the
    `oregontrail_pascal` executable, which runs the translated
    `oregon::main()`; the default `oregontrail` path remains the behavioural
    SDL reconstruction while the migration completes.  See
    `src/pascal/README.md`.
- `tests/` — C++ core unit tests (`probe.cpp`), C++ parity tests using
  libunicorn directly (`parity_test.cpp`, `/usr/include/unicorn/x86.h`), and
  the complete assembly-to-C++ coverage auditor (`audit_test.cpp`).

> **Status:** this is a behavioral reconstruction, not yet an
> instruction-for-instruction 1:1 port. See `re/FIDELITY.md` for the exact
> parity coverage and remaining approximations.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/oregontrail
```

Dependencies: CMake ≥ 3.16, a C++17 compiler, SDL2 (`pkg-config sdl2`) and
libunicorn (`libunicorn.so` + `/usr/include/unicorn/`) for the parity test.
Python 3 with `capstone` is only needed to regenerate the annotated `re/`
disassembly; Python 3 with `unicorn` is only needed to re-run `tools/unpack_lzexe.py`.

## Tests

```sh
cd build && ctest --output-on-failure
```

The CTest suite runs:

1. `original_comparison` — `tests/parity_test.cpp` links libunicorn directly,
   emulates the original 16-bit routines, and compares them against the
   reconstructed C++ functions:
   - `min`/`max` helpers (`0x6060:0x7e8`, `0x6060:0x815`) over 80 random pairs,
   - AABB intersection predicate (`0x7ce0:0x2a16`) over 100 random rectangles,
   - hunting target step/facing update (`0x6060:0xeec`) over 100 random cases,
   - all 18 landmark records against the emulated image's `DS:0x896` data,
   - BIT8X8.GFT font decoding by running the original loader at
     `0x150c0:0x0f32` with hooked DOS int 21h file calls and comparing all
     256 glyphs (8 rows each) plus the width table,
   - string pixel-width (`0x10490:0x0e17`) and word-wrapping
     (`0x10490:0x1938`) against the original routines,
   - menu/font layout metrics for the actual menu strings used by the UI,
   - Real48 conversions/add/subtract/multiply/divide against runtime helpers,
   - hunting tables/aim/turn/meat rules and raft FLOAT tables/collision/movement/loss labels.
2. `core_unit_tests` — sanity tests for calendar, scoring, assets and helpers.
3. `assembly_audit` — verifies every one of the 513 disassembled functions
   (and all 39,343 decoded instructions) maps to an existing C++ source symbol
   listed in `re/function_map.tsv` (`re/AUDIT.md`).
4. `unicorn_playthrough_validation` — runs the full-frame and intermediate
   animation/delay parity suite. It supports focused runs such as
   `OT_SCENARIO='event_snowbound,event_wheel_nospare' ./build/playthrough_test
   original re/oregon_unpacked.bin` (`*` prefix match supported) and parallel
   workers via `OT_JOBS` (default: available cores, capped at 8).
   `OT_LIST_SCENARIOS=1` lists scenario names.
   Setting `OT_DUT_EXE=/path/to/OREGON2.EXE` switches the scenario runner to
   compare the original binary directly against that 16-bit MZ executable in a
   second Unicorn instance (frame-for-frame and for raft/trail delay captures)
   instead of the SDL reconstruction, e.g.
   `OT_DUT_EXE=original/v2.0/OREGON2.EXE ./build/playthrough_test
   original re/oregon_unpacked.bin`.  The current `OREGON2.EXE` build passes
   all 145 scenarios pixel-perfect against the original binary (including
   raft/trail animation and delay captures).

## Regenerating derived files

```sh
python3 tools/unpack_lzexe.py            # v2.0 flat image -> re/oregon_unpacked.bin
python3 tools/disassemble.py             # v2.0 disassembly (re/oregon*.asm)
python3 tools/extract_lzexe.py --source original/v2.0/OREGON.EXE --output re/oregon_unpacked.bin
python3 tools/extract_lzexe.py --source original/v2.1/OREGON.EXE --output re/oregon_v21_unpacked.bin
python3 tools/disassemble.py v21         # v2.1 disassembly (re/oregon_v21*.asm)
python3 tools/generate_assets.py
python3 tools/generate_game_data.py
```

`tools/extract_lzexe.py` drives the verified `tools/UNLZEXE.EXE` through
headless DOSBox and applies the MZ relocation table for the standard load
segment `0x1010`; `tools/disassemble.py` accepts `v20` or `v21` to regenerate
the corresponding `re/oregon*` / `re/oregon_v21*` disassemblies.

## Controls

- Menus: arrow keys + Enter/Space, or number keys; Esc goes back.
- In-game travel menu: numeric keys 1–9 (same numbering as the original).
- Hunting: arrow keys aim, Space fires, Enter stops.
- Columbia River rafting: Left/Right steer, Enter stops.
- Joystick (SDL): when enabled/calibrated in Management Options, axes map to
  the original 1-9 aiming/steering grid and buttons map to Space/Enter during
  hunting and rafting; calibration is saved in `JOYCAL.REC`.
- F12 or window close quits.
