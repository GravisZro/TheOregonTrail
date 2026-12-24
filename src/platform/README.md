# Platform backends

`src/lib/` is platform-neutral.  Game units and shared library code
must depend only on the neutral APIs there:

- `lib/platform.h` — timing, text input, periodic timer, neutral key codes
- `lib/render.h` — software framebuffer/render API
- `lib/sound.h` — OPL sound API

Everything that needs an operating-system or windowing library lives under
`src/platform/<name>/`.  A backend implements those APIs and provides
the process entry point.

## sdl2

`platform/sdl2/` uses SDL2:

| File | Purpose |
|---|---|
| `platform.cpp` | SDL2 implementation of `platform::ticks/delay/text input/timer` |
| `render.cpp` | SDL2 window, texture, input, joystick, and presentation backend |
| `sound.cpp` | SDL2 audio device feeding the platform-neutral OPL emulator |
| `main.cpp` | SDL2 process entry point: initialise DS/assets, run `oregon::main()` |

The CMake target `ot_pascal_core` contains only game/library code and has no
SDL/GLFW/OpenGL include path.  `ot_pascal_sdl2` contains the SDL2 directory
and is the only target that includes or links SDL.

## gl

`platform/gl/` uses GLFW for input/windowing and OpenGL for presentation:

| File | Purpose |
|---|---|
| `platform.cpp` | standard C++ clock/delay, text-input no-op, threaded periodic timer |
| `render.cpp` | GLFW window/input/joystick and OpenGL textured-quad presentation |
| `main.cpp` | GLFW process entry point |

Audio is selected from `platform/audio/`:

| File | Purpose |
|---|---|
| `opl_sound.cpp` | backend-neutral `OplSound` implementation over the OPL emulator |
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

Each backend file compiles the miniaudio implementation with only that
backend enabled.  CMake selects exactly one.  On Linux the order is ALSA,
PulseAudio, JACK, OSS, then null; on BSD it prefers sndio/audio(4); on
Windows WASAPI/DSound/WinMM; on macOS CoreAudio; on Android
AAudio/OpenSL; on Emscripten WebAudio.  Override with
`-DOT_AUDIO_BACKEND=<name>`.

Dependencies:

- OpenGL: shared system library (`OpenGL::GL`)
- GLFW: shared system library (`glfw`)
- miniaudio: required externally at `miniaudio/miniaudio.h` (the clone is
  not tracked in this repository)

CMake targets:

- `ot_pascal_gl` — the GLFW/OpenGL backend object library
- `oregontrail` — executable linking `ot_pascal_core` + `ot_pascal_gl`
- `oregontrail_sdl2` — executable linking `ot_pascal_core` + `ot_pascal_sdl2`

The neutral core is identical for both backends; only the platform target
and executable change.  LTO is enabled by default for the core, backend
objects and executables (`-DOT_ENABLE_LTO=OFF` disables it), and both
executables are packed with UPX after linking (`-DOT_ENABLE_UPX=OFF`
disables packing).

Either backend can be disabled at configure time:

```sh
cmake -S . -B build                         # GL-only default build
cmake --build build --target oregontrail_sdl2  # SDL2 on request
cmake --build build --target all_backends      # every available backend
```

## win32

`platform/win32/` is the native Windows backend:

| File | Purpose |
|---|---|
| `platform.cpp` | `GetTickCount64`/`Sleep`, text-input no-op, threaded timer |
| `render.cpp` | Win32 window, aspect-preserving resize, `WM_SIZE` redraw, `WM_KEYDOWN`/`WM_CHAR` input, GDI `StretchDIBits`, WinMM joystick |
| `main.cpp` | `WinMain` entry point |

Audio comes from `platform/audio/` using the selected backend (WinMM by
default for Windows 2000 compatibility; WASAPI/DSound can be selected with
`-DOT_AUDIO_BACKEND`).  It links `user32`, `gdi32` and the selected audio
libraries.  The
graphics/input translation unit is compiled with `_WIN32_WINNT=0x0500`
(Windows 2000) so only GDI/user32 APIs present on Windows 2000 are used.
CMake sets `WIN32_EXECUTABLE` and, for MinGW, statically links the compiler
runtime so the executable does not need MinGW DLLs beside it.

Cross-compile from Linux:

```sh
cmake -S . -B build-win \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/mingw-w64-x86_64.cmake
cmake --build build-win --target oregontrail
```

The toolchain file is `cmake/toolchains/mingw-w64-x86_64.cmake`.

## Adding a backend

Create `platform/<name>/`, implement the three neutral headers, and provide a
`main` that initialises the backend and calls `oregon::main()`.  Add a CMake target analogous to `ot_pascal_sdl2`/`ot_pascal_gl`; no game or
`lib/` source should need to change.
