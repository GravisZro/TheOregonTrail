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

- `original/` — original DOS distribution files, kept out of git and used to
  regenerate assets and the unpacked images.
- [`tools/`](tools/README.md) — reverse-engineering, asset/data generation,
  verification and packaging helpers.
- [`re/`](re/README.md) — unpacked images, disassemblies, function maps and
  audits.
- [`pascal/`](pascal/README.md) — reconstructed Turbo Pascal 5.0 sources for
  v2.0 and v2.1.
- [`src/`](src/README.md) — C++17 translation, platform backends and library
  substitutes.
- [`tests/`](tests/README.md) — tests for the original library C sources.
- [`packaging/`](packaging/README.md) — Linux desktop entry and macOS
  application-bundle metadata.
- [`.github/workflows/`](.github/workflows/README.md) — release automation and packaging matrix.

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
after.  Compiler warnings are treated as errors by default
(`-DOT_WERROR=OFF` disables this).

## Packaging and releases

Release packages are built by `.github/workflows/release.yml`; see
[`.github/workflows/README.md`](.github/workflows/README.md) for the packaging matrix and
[`tools/README.md`](tools/README.md) for the Debian package builder.

## Tests

```sh
cmake --build build --target tests
cd build && ctest --output-on-failure
```

See [`tests/README.md`](tests/README.md) for the test coverage and the manual
Win32 window demos.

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
