# The Oregon Trail (1990) — C++ reconstruction

This repository reconstructs the 1990 MECC release of *The Oregon Trail*
(Version 2.0, `OREGON.EXE`) as a portable C++17 application with SDL2 and
GLFW/OpenGL/ALSA and native Windows platform backends, built with CMake.  The original DOS executable is unpacked, disassembled and analysed in
`re/`; all resource files from `original/` are embedded as C arrays in
`src/lib/assets_data.{h,cpp}` for the portable implementation.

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
    ones.  See `src/LITERAL_AUDIT.md`.
  - `audit_port.py` checks that every non-library Pascal routine has a C++
    counterpart, flags empty/stub bodies, local static shadows and missing
    definitions.  See `src/PORT_AUDIT.md`.
  - `generate_assets.py` converts every resource file in `original/v2.0/` to C arrays
    (`src/lib/assets_data.cpp`).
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
    with no masking or post-link transform.  See `pascal/v2.0/README.md` and
    `pascal/v2.0/reconstruction.md`.
  - `pascal/v2.1/` — v2.1 source tree. Its initialized DATA prefix
    (`0x0000..0x157F`) is byte-identical, every module span is exact, DATA
    links at the original `0x23480`, and the stack is at `SS=0x274A`.
    The unmasked flat image differs in only 12 bytes: the `ULicense.Init`
    call is emitted after the main-program prologue instead of before it.
    The earlier 22-byte `Move` residual was fixed with the same
    record/string-assignment source change used for v2.0. See
    `pascal/v2.1/README.md` and `re/v21_data_layout_status.md`.
- `src/` — C++ translation of the Pascal units, organised one module per unit:
  - `uui.{h,cpp}`, `usetup.{h,cpp}`, `utravel.{h,cpp}`, `uriver.{h,cpp}`,
    `uarrival.{h,cpp}`, `uhunt.{h,cpp}`, `uoptions.cpp`, `umgmt.cpp`,
    `ulearn.cpp`, `usave.cpp`, `uimage.cpp`, `oregon.cpp` — structural
    translations of the corresponding `pascal/v2.0/*.pas` units.
  - `pascal.h`, `ds.{h,cpp}`, `upcx_globals.h`, `bridge.{h,cpp}` — Pascal
    scalar/string types, shared DS overlay, UPCX constants and library
    bridge.
  - `lib/` — platform-neutral library code: assets, save formats, Real48,
    rendering API (`render.h`), sound API (`sound.h`), host API
    (`platform.h`), OPL emulator and helpers.
  - `platform/sdl2/` — SDL2 host, input, joystick and entry point.
  - `platform/gl/` — GLFW/OpenGL host, input, joystick and entry point.
  - `platform/x11/` — native X11 host and entry point.
  - `platform/macos/` — native macOS host and entry point.
  - `platform/video/` — renderers: OpenGL, SDL2, GDI, X11 and Core Graphics.
  - `platform/input/` — input backends: GLFW, SDL2, X11 and Core Graphics.
  - `platform/audio/` — one miniaudio backend file per backend, the SDL2
    audio backend, and the shared OPL sound implementation.
  - `platform/win32/` — native Windows GDI host, user32 input and the
    selected audio backend (WinMM by default).
- `tests/` — `ufont_test.c` and `bgi_test.c`, which compile the original
  Pascal library C sources directly.
- `tests/` — `ufont_test.c` and `bgi_test.c`, which compile the original
  Pascal library C sources directly.

> **Status:** this is a behavioral reconstruction, not yet an
> instruction-for-instruction 1:1 port. See `re/FIDELITY.md` for the exact
> parity coverage and remaining approximations.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/oregontrail
```

On Linux the default build is GLFW/OpenGL with ALSA audio, so
`cmake --build build` builds `oregontrail`.  GLFW/OpenGL and SDL2 are
available on every platform: on Windows the native Win32 backend remains
`oregontrail` and the GLFW/OpenGL executable is `oregontrail_gl`.
If ALSA is unavailable the
configure step falls back to PulseAudio and then JACK.  Select a backend
explicitly with `-DOT_AUDIO_BACKEND=alsa|pulseaudio|jack`.  On Windows the
default build uses the native Win32 backend.  SDL2 is discovered when
available, but `oregontrail_sdl2` is excluded from the default build:

```sh
# build the SDL2 backend on request
cmake --build build --target oregontrail_sdl2
./build/oregontrail_sdl2

# or build every available backend
cmake --build build --target all_backends
```

If SDL2 is not installed, the `oregontrail_sdl2` target reports that at
build time; configuring and building `oregontrail` still succeeds.

When cross-compiling, host SDL2/GLFW packages are not used.  Configure a
target SDL2/GLFW package explicitly, or build those backends natively on
the target platform; the native platform target still builds.

Platform-native targets are also provided:

```text
oregontrail_macos      macOS: Core Graphics video + Core Audio
oregontrail_freebsd    FreeBSD: shared X11 video/input + OSS audio
oregontrail_openbsd    OpenBSD: shared X11 video/input + sndio (audio(4) fallback)
oregontrail_netbsd     NetBSD: shared X11 video/input + audio(4)
```

On Linux and the BSDs the video and input code is the shared X11 backend.
macOS uses the native Core Graphics backend.  Build a platform target with,
for example:

```sh
cmake --build build --target oregontrail_macos
```

CMake reserves the lowercase `all` target for the default build; the
aggregate target is `all_backends`.

Dependencies: CMake ≥ 3.16 and a C++17 compiler.  Platform backends are
optional:

- SDL2 (`pkg-config sdl2`) for `oregontrail_sdl2`; optional, discovered
  automatically, and not part of the default build.
- GLFW (`glfw3`) and OpenGL for the Linux GL backend.
- miniaudio is required at `miniaudio/miniaudio.h` (clone
  `https://github.com/mackron/miniaudio.git` into `miniaudio/`; it is not
  tracked in this repository).
- Audio backend selection is automatic: ALSA, PulseAudio, JACK, OSS and
  null on Linux; sndio/audio(4) on BSD; WASAPI/DSound/WinMM on Windows;
  CoreAudio on macOS; AAudio/OpenSL on Android; WebAudio on Emscripten.
  Override with `-DOT_AUDIO_BACKEND=<name>`.
- Windows system libraries for the native Windows backend (`user32`,
  `gdi32`, and the selected audio backend, WinMM by default); the backend
  targets the Windows 2000 API surface.
  MinGW-w64 is supported for cross builds.

Cross-build the Windows executable on Linux with:

```sh
cmake -S . -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake
cmake --build build-win --target oregontrail
```
  disable with `-DOT_BUILD_GL=OFF`.

Link-time optimization is enabled by default for the static core, the
backend objects and executables (`-DOT_ENABLE_LTO=OFF` disables it).
Executables are also packed with UPX as a post-link step
(`-DOT_ENABLE_UPX=OFF` disables it); the default GL binary drops from
about 1.1 MiB to about 412 KiB.
Python 3 with `capstone` is only needed to regenerate the annotated `re/`
disassembly; Python 3 with `unicorn` is only needed to re-run `tools/unpack_lzexe.py`.

## Tests

```sh
cmake --build build --target tests
cd build && ctest --output-on-failure
```

The CTest suite currently covers the original library C sources:

1. `ufont_unit_tests` — compiles `pascal/v2.0/pcx_text/ufont.c` directly and
   exercises the font/raster helpers.
2. `bgi_unit_tests` — compiles `pascal/v2.0/bgi/bgi.c` directly and exercises
   the BGI-compatible graphics helpers.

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
- Joystick (platform backend): when enabled/calibrated in Management Options, axes map to
  the original 1-9 aiming/steering grid and buttons map to Space/Enter during
  hunting and rafting; calibration is saved in `JOYCAL.REC`.
- F12 or window close quits.
