# The Oregon Trail (1990) — C++ reconstruction

This repository reconstructs the 1990 MECC release of *The Oregon Trail*
(Version 2.0, `OREGON.EXE`) as a portable C++17 application, built with
CMake.  The original DOS executable is unpacked, disassembled and analysed
in `re/`; all resource files from `original/` are embedded as C arrays in
`src/lib/assets_data.{h,cpp}` for the portable implementation.

The platform layer is split into independent video, input and audio
backends:

- video: GLFW/OpenGL, SDL2, Win32 GDI, X11 and macOS Core Graphics
- input: GLFW, SDL2, X11 and macOS Core Graphics (AppKit)
- audio: miniaudio backends, with SDL2 audio for the SDL2 target

## Layout

- `original/` — original DOS distribution files grouped by release
  (`original/v2.0/`, `original/v2.1/`, `original/v3.0/`,
  `original/win1.0/`; kept out of git by `.gitignore`, used to regenerate
  assets and the unpacked image).
- `tools/` — reproducible reverse-engineering helpers:
  - `unpack_lzexe.py` runs the original LZEXE v0.91 decompressor stub in
    Unicorn and writes `re/oregon_unpacked.bin` (flat loaded image,
    0x23830 bytes).
  - `disassemble.py` produces `re/oregon.asm` with NASM's `ndisasm` plus
    `re/oregon_annotated.asm` and `re/functions.txt` for v2.0, and
    `re/oregon_v21*.asm` / `re/oregon_v21_functions.txt` for v2.1
    (`python3 tools/disassemble.py v21`).
  - `extract_lzexe.py` drives the verified `UNLZEXE.EXE` (DOSBox) and writes
    the flat relocated load image for any LZEXE v0.91 executable
    (`re/oregon_v21_unpacked.bin` for v2.1).
  - `compare_literals.py` extracts numeric/string literals from a Pascal
    unit and its C++ translation (or every v2.0 pair with `--pairs`),
    normalising `$A0`/`0xA0`, `#13`/`'\r'`, and C++ string escapes so
    mis-copied values show up as differences.
  - `compare_constants.py` compares named Pascal/C++ string constants
    (`DallesText`, `BankerDescription`, ...) directly; `audit_literals.py`
    filters the harmless literal differences and reports only unexplained
    ones.  See `src/LITERAL_AUDIT.md`.
  - `audit_port.py` checks that every non-library Pascal routine has a C++
    counterpart, flags empty/stub bodies, local static shadows and missing
    definitions.  See `src/PORT_AUDIT.md`.
  - `generate_assets.py` converts every resource file in `original/v2.0/` to
    C arrays (`src/lib/assets_data.cpp`).
  - `generate_game_data.py` extracts the original landmark, month and
    hunting tables from the unpacked image.
  - `verify_module_bytes.py` compares each rebuilt v2.1 module against the
    image and reports byte-identity modulo link/data addresses;
    `true_code_diff.py` gives the per-instruction detail and
    `instruction_set_diff.py` compares instruction sets.
  - `reconstruct_v20_layout.py` (historical) built the v2.0 shared-data
    layout table (`re/v20_unit_vars.tsv`) from the old `UGLOBALS`
    order/sizes, the v2.0 aliases, the v2.1 owner/type table and the
    v2.0↔v2.1 offset map; the current source now uses
    `pascal/v2.0/uinit.pas`; `verify_v20_layout.py` checks the table against
    a TP5 `OREGON.MAP`, and `segment_v20_blocks.py` infers a candidate
    unit-block order.  See `re/v20_data_layout_status.md`.
  - `extract_miniaudio_backends.py` copies the miniaudio backend
    implementations from an external `miniaudio/` clone into
    `src/platform/audio/*.c` and regenerates the checked-in, trimmed
    `src/platform/audio/miniaudio_core.h`.
  - `package-deb.sh` builds one Debian package and derives its shared-library
    dependencies with `dpkg-shlibdeps`.
  - The renderers load the decoded original `BIT8X8.GFT` font directly; no
    generated/substitute artwork is used.
- `packaging/` — Linux desktop entry and macOS application-bundle metadata.
- `.github/workflows/release.yml` — release build matrix for Linux, Windows,
  macOS, FreeBSD, OpenBSD, NetBSD and the source tarball.
- `re/` — unpacked image, full NASM disassembly, annotated disassembly,
  function map, complete audit (`re/AUDIT.md`, `re/function_map.tsv`),
  function-level C++/Pascal audit (`re/CPP_PASCAL_FUNCTION_AUDIT.md`),
  rendering audit (`re/GRAPHICS_AUDIT.md`, `re/RENDER_ORDER_AUDIT.md`),
  reconstructed v2.0 shared-data layout (`re/v20_unit_vars.tsv`,
  `re/v20_data_layout_status.md`) and reverse-engineering notes
  (`re/NOTES.md`).
- `pascal/` — reconstructed Turbo Pascal 5.0 sources:
  - `pascal/v2.0/` — v2.0 source units and main program.  The reconstructed
    sources build a byte-identical `0x23710` load image (0 unmasked differing
    bytes, sha256
    `fa5b0814ac7a593d08b04bece1e19b69aea6188642770ee436d88d509d474cde`)
    with no masking or post-link transform.  See `pascal/v2.0/README.md` and
    `pascal/v2.0/reconstruction.md`.
  - `pascal/v2.1/` — v2.1 source tree.  Its initialized DATA prefix
    (`0x0000..0x157F`) is byte-identical, every module span is exact, DATA
    links at the original `0x23480`, and the stack is at `SS=0x274A`.
    The unmasked flat image differs in only 12 bytes: the `ULicense.Init`
    call is emitted after the main-program prologue instead of before it.
    The earlier 22-byte `Move` residual was fixed with the same
    record/string-assignment source change used for v2.0.  See
    `pascal/v2.1/README.md` and `re/v21_data_layout_status.md`.
- `src/` — C++ translation of the Pascal units, organised one module per
  unit:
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
  - `platform/video/` — renderers: `opengl.cpp`, `sdl2.cpp`, `gdi.cpp`,
    `x11.cpp`, `coregraphics.mm`.
  - `platform/input/` — input backends: `glfw.cpp`, `sdl2.cpp`, `x11.cpp`,
    `coregraphics.mm`, plus `input_backend.h`.
  - `platform/audio/` — extracted miniaudio backend files, the checked-in
    trimmed `miniaudio_core.h`, `opl_sound.cpp`, `miniaudio_impl.c`, and the
    SDL2 audio backend (`sdl2.cpp`).
  - `platform/gl/` — GLFW/OpenGL host, platform services and entry point.
  - `platform/sdl2/` — SDL2 host, platform services and entry point.
  - `platform/x11/` — native X11 host, platform services and entry point.
  - `platform/macos/` — native macOS host, platform services and entry point.
  - `platform/win32/` — native Windows GDI host, user32 input and entry
    point.
- `tests/` — `ufont_test.c` and `bgi_test.c`, which compile the original
  Pascal library C sources directly.

> **Status:** this is a behavioral reconstruction, not yet an
> instruction-for-instruction 1:1 port.  See `re/FIDELITY.md` for the exact
> parity coverage and remaining approximations.

## Build

Prerequisites:

- CMake ≥ 3.16 and a C++17 compiler.
- No external audio dependency is needed for a normal build: the miniaudio
  core and backend implementations are checked in under
  `src/platform/audio/`.  An external `miniaudio/` clone is only needed to
  regenerate them (see [Regenerating derived files](#regenerating-derived-files)).
- GLFW and OpenGL for the GLFW/OpenGL backend.
- SDL2 for the optional SDL2 backend.
- X11 development libraries for the X11 and BSD targets.
- Platform SDKs/frameworks for macOS and Windows.

Default build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/oregontrail
```

`oregontrail` is the default executable:

- Linux, macOS and BSD: GLFW/OpenGL video and input.
- Windows: native GDI video and user32 input.

The video backend selects its input backend automatically:

```text
GL             -> GLFW
Core Graphics  -> Core Graphics (AppKit)
X11            -> X11
SDL2           -> SDL2
```

Core Graphics forces Core Audio for the macOS target.

### Targets

| Target | Platform | Video/input | Audio |
|---|---|---|---|
| `oregontrail` | Linux | GLFW/OpenGL | selected Linux backend |
| `oregontrail` | macOS | GLFW/OpenGL | Core Audio |
| `oregontrail` | BSD | GLFW/OpenGL | platform backend |
| `oregontrail` | Windows | GDI/user32 | WinMM by default |
| `oregontrail_gl` | Windows | GLFW/OpenGL | selected Windows backend |
| `oregontrail_sdl2` | any with SDL2 | SDL2 | SDL2 audio |
| `oregontrail_x11` | Linux | X11 | selected Linux backend |
| `oregontrail_macos` | macOS | Core Graphics | Core Audio |
| `oregontrail_freebsd` | FreeBSD | X11 | OSS |
| `oregontrail_openbsd` | OpenBSD | X11 | sndio, audio(4) fallback |
| `oregontrail_netbsd` | NetBSD | X11 | audio(4) |

Build optional targets explicitly:

```sh
cmake --build build --target oregontrail_sdl2
cmake --build build --target oregontrail_x11
cmake --build build --target oregontrail_macos
cmake --build build --target oregontrail_freebsd
cmake --build build --target oregontrail_openbsd
cmake --build build --target oregontrail_netbsd
cmake --build build --target all_backends
```

`all_backends` builds every backend that was enabled at configure time.
The GL backend can be disabled with `-DOT_BUILD_GL=OFF`; the X11 backend
with `-DOT_BUILD_X11=OFF`.  SDL2 is used when found and its target is
built on request.  The macOS and BSD targets are only defined on their
respective hosts.

### Audio selection

`-DOT_AUDIO_BACKEND=<name>` overrides the automatic selection:

- Linux: ALSA → PulseAudio → JACK → OSS → null
- FreeBSD/DragonFly: OSS
- OpenBSD: sndio → audio(4) → null
- NetBSD: audio(4)
- Windows: WinMM by default; WASAPI/DSound can be selected explicitly
- macOS: Core Audio (forced for Core Graphics)
- Android: AAudio → OpenSL
- Emscripten: WebAudio

The backend implementations and the generated miniaudio core live in
`src/platform/audio/`.  They are checked in, so a normal build does not
need an external `miniaudio` clone.  The checked-in core is trimmed to the
low-level device I/O layer used by the game; decoders, encoders, the
resource manager, node graph, engine and waveform/noise generation are not
copied.  `tools/extract_miniaudio_backends.py` regenerates both the
per-backend `.c` files and the trimmed `miniaudio_core.h` from an external
clone when updating miniaudio.

### Cross-compiling

Windows from Linux:

```sh
cmake -S . -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake
cmake --build build-win --target oregontrail
```

When cross-compiling, host SDL2/GLFW packages are ignored.  Configure a
target package explicitly or build those backends natively on the target
platform.  The native platform target still builds.

Link-time optimization is enabled by default for the static core, backend
objects and executables (`-DOT_ENABLE_LTO=OFF` disables it).  Executables
are packed with UPX after linking (`-DOT_ENABLE_UPX=OFF` disables it); the
default Linux GL binary is about 1.3 MiB before packing and about 480 KiB
after.

## Packaging and releases

`.github/workflows/release.yml` builds packages on `v*` tags and can also be
started manually with **workflow_dispatch**.  The matrix produces:

- Linux, built in `debian:bookworm-slim`: Debian packages for the GLFW/OpenGL
  (`oregontrail`), X11 (`oregontrail-x11`) and SDL2 (`oregontrail-sdl2`)
  backends, plus matching x86-64 tarballs.
- Windows: native GDI `oregontrail.exe` for x86_64 and i686, statically
  linked against the MinGW runtime.
- macOS: universal (arm64 + x86_64) Core Graphics `.app`, `.zip` and `.dmg`.
- FreeBSD and OpenBSD: native X11 builds using OSS and sndio.
- NetBSD: SDL2 build; the native X11/audio(4) target remains available on
  a full NetBSD install.
- A source tarball.

The BSD jobs run in `vmactions` virtual machines and are marked
`continue-on-error`; a VM outage does not block a release, and their
artifacts are published when the build succeeds.

Individual Debian packages can be built with:

```sh
tools/package-deb.sh <binary> <package> <version> <arch> <description> \
  <output-dir> [extra-deps]
```

The script generates `Depends` from the binary's ELF dependencies with
`dpkg-shlibdeps`; shared-library packages are not hard-coded.  Pass extra
dependencies for libraries that are loaded with `dlopen`.  The Linux GL and
X11 packages add `libasound2` because miniaudio loads ALSA at runtime.  The
default `oregontrail` package also installs the desktop entry from
`packaging/linux/`; the X11 and SDL2 variants are command-line alternatives.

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

## Controls

- Menus: arrow keys + Enter/Space, or number keys; Esc goes back.
- In-game travel menu: numeric keys 1–9 (same numbering as the original).
- Hunting: arrow keys aim, Space fires, Enter stops.
- Columbia River rafting: Left/Right steer, Enter stops.
- Joystick (platform backend): when enabled/calibrated in Management
  Options, axes map to the original 1–9 aiming/steering grid and buttons
  map to Space/Enter during hunting and rafting; calibration is saved in
  `JOYCAL.REC`.
- F12 or window close quits.

## Regenerating derived files

```sh
python3 tools/unpack_lzexe.py            # v2.0 flat image -> re/oregon_unpacked.bin
python3 tools/disassemble.py             # v2.0 disassembly (re/oregon*.asm)
python3 tools/extract_lzexe.py --source original/v2.0/OREGON.EXE --output re/oregon_unpacked.bin
python3 tools/extract_lzexe.py --source original/v2.1/OREGON.EXE --output re/oregon_v21_unpacked.bin
python3 tools/disassemble.py v21         # v2.1 disassembly (re/oregon_v21*.asm)
python3 tools/generate_assets.py
python3 tools/generate_game_data.py
python3 tools/extract_miniaudio_backends.py miniaudio/miniaudio.h src/platform/audio src/platform/audio/miniaudio_core.h --extract
```

The miniaudio command rewrites the per-backend `.c` files and the
checked-in `miniaudio_core.h`; the core header uses relative includes, so it
is relocatable.  It trims the core to the low-level device I/O layer by
default; `--no-trim` keeps the full miniaudio core for inspection.  Run it
only when updating the external `miniaudio` clone.

`tools/extract_lzexe.py` drives the verified `tools/UNLZEXE.EXE` through
headless DOSBox and applies the MZ relocation table for the standard load
segment `0x1010`; `tools/disassemble.py` accepts `v20` or `v21` to
regenerate the corresponding `re/oregon*` / `re/oregon_v21*`
disassemblies.

## License

GNU General Public License version 2.  See `LICENSE`.

The miniaudio code under `src/platform/audio/` is public domain or MIT-0;
see the license statement in `src/platform/audio/miniaudio_core.h`.
