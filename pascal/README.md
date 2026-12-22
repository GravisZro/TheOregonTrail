# Pascal reconstruction builds

This directory contains the reconstructed Turbo Pascal 5.0 sources for the two
game releases:

- `v2.0/`
- `v2.1/`

## CMake targets

The standalone `CMakeLists.txt` builds either tree through headless DOSBox:

```sh
cmake -S pascal -B pascal/build
cmake --build pascal/build --target v20
cmake --build pascal/build --target v21
```

`pascal_all` builds both:

```sh
cmake --build pascal/build --target pascal_all
```

Outputs:

```text
pascal/build/out/v2.0/OREGON.EXE
pascal/build/out/v2.1/OREGON.EXE
```

Each output directory also contains `OREGON.MAP` and a `logs/` directory with
the per-unit compiler logs.

## Requirements

- DOSBox (`dosbox` on `PATH`, or pass `-DDOSBOX_EXECUTABLE=/path/to/dosbox`)
- Turbo Pascal 5.0 toolchain: `TPC.EXE`, `TURBO.TPL`, `GRAPH.TPU`

The configured defaults are:

```text
DOSBOX_EXECUTABLE   the dosbox found on PATH (normally /usr/bin/dosbox)
TP5_COMPILER_DIR    ../other/compiler, relative to this pascal/ directory
```

Override either if needed:

```sh
cmake -S pascal -B pascal/build -DTP5_COMPILER_DIR=/path/to/tp5
```

The default build uses the byte-exact prebuilt library `.TPU`/`.OBJ` artifacts
stored in each version tree; the CMake targets do not run the `/C` or `/ASM`
library rebuild modes.
