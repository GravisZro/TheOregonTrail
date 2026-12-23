# Platform backends

`src/pascal/lib/` is platform-neutral.  Game units and shared library code
must depend only on the neutral APIs there:

- `lib/platform.h` — timing, text input, periodic timer, neutral key codes
- `lib/render.h` — software framebuffer/render API
- `lib/sound.h` — OPL sound API

Everything that needs an operating-system or windowing library lives under
`src/pascal/platform/<name>/`.  A backend implements those APIs and provides
the process entry point.

## sdl2

`platform/sdl2/` is the first backend:

| File | Purpose |
|---|---|
| `platform.cpp` | SDL2 implementation of `platform::ticks/delay/text input/timer` |
| `render.cpp` | SDL2 window, texture, input, joystick, and presentation backend |
| `sound.cpp` | SDL2 audio device feeding the platform-neutral OPL emulator |
| `main.cpp` | SDL2 process entry point: initialise DS/assets, run `oregon::main()` |

The CMake target `ot_pascal_core` contains only game/library code and has no
SDL include path.  `ot_pascal_sdl2` contains this directory and is the only
target that includes or links SDL.  `oregontrail_pascal` links both.

## Adding a backend

Create `platform/<name>/`, implement the three neutral headers, and provide a
`main` that initialises the backend and calls `oregon::main()`.  Add a CMake
target analogous to `ot_pascal_sdl2`; no game or `lib/` source should need to
change.
