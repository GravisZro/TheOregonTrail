# Platform backends

`src/lib/` is platform-neutral.  Game units and shared library code must
depend only on the neutral APIs there:

- `lib/platform.h` — timing, text input, periodic timer, neutral key codes
- `lib/render.h` — software framebuffer/render API
- `lib/sound.h` — OPL sound API

Everything that needs an operating-system or windowing library lives under
`src/platform/`.  Video, input and audio are split into independent
directories, and each host directory provides the platform services and
process entry point.

## input

`platform/input/` contains the input backends:

| File | Purpose |
|---|---|
| `glfw.cpp` | GLFW key/char callbacks, joystick and event pump |
| `sdl2.cpp` | SDL2 event pump, text input and joystick |
| `x11.cpp` | Xlib key mapping, event pump and expose handling |
| `coregraphics.mm` | AppKit `NSEvent` mapping and event pump |

The renderers pass their native window/display to `input::init()` and
delegate `waitKey`, `pollKey`, `flushInputEvents` and the joystick calls to
the selected input backend.  The native Windows/GDI renderer keeps its
user32 input code.

## video

`platform/video/` contains the renderers.  Each implements the `render::`
API from `lib/render.h`:

| File | Purpose |
|---|---|
| `opengl.cpp` | GLFW window, aspect-preserving resize and OpenGL textured-quad presentation |
| `sdl2.cpp` | SDL2 window, texture and presentation |
| `gdi.cpp` | Win32 window, aspect-preserving resize, `WM_SIZE` redraw, `WM_KEYDOWN`/`WM_CHAR` input, GDI `StretchDIBits` and WinMM joystick |
| `x11.cpp` | native X11 window and `XPutImage` presentation |
| `coregraphics.mm` | native macOS AppKit window and Core Graphics `CGImage` presentation |

## x11

`platform/x11/` is the native X11 host:

| File | Purpose |
|---|---|
| `platform.cpp` | standard C++ clock/delay, text-input no-op, threaded periodic timer |
| `main.cpp` | X11 process entry point |

The X11 video and input backends are:

```text
platform/video/x11.cpp
platform/input/x11.cpp
```

The executable is optional and is built on request when the X11 development
libraries are available:

```sh
cmake --build build --target oregontrail_x11
```

## macos

`platform/macos/` is the native macOS host:

| File | Purpose |
|---|---|
| `platform.cpp` | standard C++ clock/delay, text-input no-op, threaded periodic timer |
| `main.cpp` | macOS process entry point |

The macOS video and input backends are:

```text
platform/video/coregraphics.mm
platform/input/coregraphics.mm
```

AppKit provides the window and keyboard events; Core Graphics presents the
960x600 framebuffer via `CGImage`/`CGContextDrawImage`.  Core Graphics forces
Core Audio.  The executable is built on request:

```sh
cmake --build build --target oregontrail_macos
```

`oregontrail_coregraphics` is retained as a compatibility target.

## freebsd, openbsd, netbsd

The BSD targets share the X11 video and input backends:

| Target | Video/input | Audio |
|---|---|---|
| `oregontrail_freebsd` | `platform/video/x11.cpp`, `platform/input/x11.cpp` | OSS |
| `oregontrail_openbsd` | `platform/video/x11.cpp`, `platform/input/x11.cpp` | sndio, with audio(4) fallback |
| `oregontrail_netbsd` | `platform/video/x11.cpp`, `platform/input/x11.cpp` | audio(4) |

## sdl2

`platform/sdl2/` uses SDL2:

| File | Purpose |
|---|---|
| `platform.cpp` | SDL2 implementation of `platform::ticks/delay/text input/timer` |
| `main.cpp` | SDL2 process entry point: initialise DS/assets, run `oregon::main()` |

The SDL2 backends are:

```text
platform/video/sdl2.cpp
platform/input/sdl2.cpp
platform/audio/sdl2.cpp
```

SDL2 is portable and `oregontrail_sdl2` can be built on any platform with
SDL2 available.  `ot_sdl2` is the only target that includes or links SDL.

## gl

`platform/gl/` uses GLFW and OpenGL:

| File | Purpose |
|---|---|
| `platform.cpp` | standard C++ clock/delay, text-input no-op, threaded periodic timer |
| `main.cpp` | GLFW process entry point |

The GLFW/OpenGL backends are:

```text
platform/video/opengl.cpp
platform/input/glfw.cpp
```

GLFW/OpenGL are portable.  On Windows the native Win32 backend is
`oregontrail` and the GLFW/OpenGL executable is `oregontrail_gl`; on other
platforms `oregontrail` is the GLFW/OpenGL executable and `oregontrail_gl`
is an alias target.

Audio is selected from `platform/audio/`:

| File | Purpose |
|---|---|
| `opl_sound.cpp` | backend-neutral `OplSound` implementation over the OPL emulator |
| `miniaudio_impl.c` | compiles the checked-in selected-backend miniaudio core |
| `miniaudio_core.h` | generated, trimmed miniaudio core; includes the selected backend file |
| `wasapi.c` | miniaudio WASAPI backend |
| `dsound.c` | miniaudio DirectSound backend |
| `winmm.c` | miniaudio WinMM backend |
| `coreaudio.c` | miniaudio CoreAudio backend |
| `sndio.c` | miniaudio sndio backend |
| `audio4.c` | miniaudio audio(4) backend |
| `oss.c` | miniaudio OSS backend |
| `pulseaudio.c` | miniaudio PulseAudio backend |
| `alsa.c` | miniaudio ALSA backend |
| `jack.c` | miniaudio JACK backend |
| `aaudio.c` | miniaudio AAudio backend |
| `opensl.c` | miniaudio OpenSL backend |
| `webaudio.c` | miniaudio WebAudio backend |
| `custom.c` | miniaudio custom backend |
| `null.c` | miniaudio null backend |
| `sdl2.cpp` | SDL2 audio backend used by `oregontrail_sdl2` |

Each miniaudio backend file contains the corresponding implementation
extracted from the upstream `miniaudio.h`.  The generated
`miniaudio_core.h` is checked in; it includes each backend file in place of
its original `MA_HAS_<BACKEND>` block, using a relative include.  The core
is trimmed to the low-level device I/O layer: decoders, encoders, the
resource manager, node graph, engine and waveform/noise generation are
removed.  `platform/audio/miniaudio_impl.c` compiles that core header.  Run
`tools/extract_miniaudio_backends.py` with `--extract` to regenerate both
the backend files and the trimmed core header when updating miniaudio.

Selection order:

- Linux: ALSA → PulseAudio → JACK → OSS → null
- FreeBSD/DragonFly: OSS
- OpenBSD: sndio → audio(4) → null
- NetBSD: audio(4)
- Windows: WinMM by default; WASAPI/DSound selectable
- macOS: Core Audio (forced for Core Graphics)
- Android: AAudio → OpenSL
- Emscripten: WebAudio

Override with `-DOT_AUDIO_BACKEND=<name>`.

Dependencies:

- OpenGL: shared system library (`OpenGL::GL`)
- GLFW: shared system library (`glfw`)
- miniaudio: core and backend files are checked in under
  `src/platform/audio/`; an external clone is only needed to regenerate them
- SDL2: optional, for the SDL2 target
- X11: for the X11 and BSD targets
- macOS: Cocoa, CoreGraphics, AudioToolbox, AudioUnit, CoreAudio,
  CoreFoundation

CMake targets:

- `ot_core` — game + platform-neutral `lib/` code
- `ot_gl` — GLFW/OpenGL video and GLFW input
- `ot_sdl2` — SDL2 video, input and audio
- `ot_x11` — X11 video and input
- `ot_coregraphics` — Core Graphics video/input
- `ot_win32` — native Windows GDI video, user32 input and selected audio
- `oregontrail` — default executable
- `oregontrail_gl` — Windows GLFW/OpenGL executable (alias elsewhere)
- `oregontrail_sdl2` — SDL2 executable
- `oregontrail_x11` — X11 executable
- `oregontrail_macos` — macOS Core Graphics + Core Audio
- `oregontrail_freebsd` — FreeBSD X11 + OSS
- `oregontrail_openbsd` — OpenBSD X11 + sndio/audio(4)
- `oregontrail_netbsd` — NetBSD X11 + audio(4)

LTO is enabled by default for the core, backend objects and executables
(`-DOT_ENABLE_LTO=OFF` disables it).  Executables are packed with UPX after
linking (`-DOT_ENABLE_UPX=OFF` disables packing).

The GL and SDL2 backends can be disabled or built on request:

```sh
cmake -S . -B build -DOT_BUILD_GL=OFF
cmake --build build --target oregontrail_sdl2
cmake --build build --target all_backends
```

## win32

`platform/win32/` is the native Windows host:

| File | Purpose |
|---|---|
| `platform.cpp` | `GetTickCount64`/`Sleep`, text-input no-op, threaded timer |
| `main.cpp` | `WinMain` entry point |

The GDI renderer is `platform/video/gdi.cpp`; it also contains the user32
keyboard input and WinMM joystick code.

Audio comes from `platform/audio/` using the selected backend (WinMM by
default for Windows 2000 compatibility; WASAPI/DSound can be selected with
`-DOT_AUDIO_BACKEND`).  The GDI translation unit is compiled with
`_WIN32_WINNT=0x0500`/`WINVER=0x0500` so only GDI/user32 APIs present on
Windows 2000 are used.  CMake sets `WIN32_EXECUTABLE` and, for MinGW,
statically links the compiler runtime so the executable does not need MinGW
DLLs beside it.

Cross-compile from Linux:

```sh
cmake -S . -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake
cmake --build build-win --target oregontrail
```

Host SDL2/GLFW packages are ignored while cross-compiling.  The toolchain
file is `cmake/toolchains/mingw-w64-x86_64.cmake`.

## Adding a backend

Add the renderer under `platform/video/`, the input backend under
`platform/input/`, and the audio backend under `platform/audio/`.  A host
directory provides `platform.cpp` and `main.cpp`.  CMake pairs the video
backend with its input backend (`GL` → GLFW, `Core Graphics` → Core Graphics,
`X11` → X11, `SDL2` → SDL2) and, for Core Graphics, forces Core Audio.  No
game or `lib/` source should need to change.
