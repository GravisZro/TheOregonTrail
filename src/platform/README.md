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

`platform/gl/` uses GLFW for input/windowing, OpenGL for presentation, and
miniaudio for audio:

| File | Purpose |
|---|---|
| `platform.cpp` | standard C++ clock/delay, text-input no-op, threaded periodic timer |
| `render.cpp` | GLFW window/input/joystick and OpenGL textured-quad presentation |
| `sound.cpp` | miniaudio playback device feeding the neutral OPL emulator |
| `main.cpp` | GLFW process entry point |

Dependencies:

- OpenGL: shared system library (`OpenGL::GL`)
- GLFW: shared system library (`glfw`)
- miniaudio: static library compiled from `platform/miniaudio/miniaudio.c`

CMake targets:

- `ot_pascal_gl` — the GLFW/OpenGL backend object library
- `oregontrail` — executable linking `ot_pascal_core` + `ot_pascal_gl`
- `oregontrail_sdl2` — executable linking `ot_pascal_core` + `ot_pascal_sdl2`

The neutral core is identical for both backends; only the platform target
and executable change.  LTO is enabled by default for the core, miniaudio,
backend objects and executables (`-DOT_ENABLE_LTO=OFF` disables it).

Either backend can be disabled at configure time:

```sh
cmake -S . -B build                        # GL-only (default)
cmake -S . -B build -DOT_BUILD_SDL2=ON     # GL + SDL2
cmake -S . -B build -DOT_BUILD_GL=OFF -DOT_BUILD_SDL2=ON  # SDL2-only
cmake --build build --target all_backends  # every configured backend
```

## Adding a backend

Create `platform/<name>/`, implement the three neutral headers, and provide a
`main` that initialises the backend and calls `oregon::main()`.  Add a CMake target analogous to `ot_pascal_sdl2`/`ot_pascal_gl`; no game or
`lib/` source should need to change.
