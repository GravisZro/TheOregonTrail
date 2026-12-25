# Pascal reconstruction builds

This directory contains the reconstructed Turbo Pascal 5.0 sources for the two
game releases.

## Versions

- `v2.0/` — v2.0 source units and main program.  The reconstructed sources
  build a byte-identical `0x23710` load image (0 unmasked differing bytes,
  sha256
  `fa5b0814ac7a593d08b04bece1e19b69aea6188642770ee436d88d509d474cde`)
  with no masking or post-link transform.  See `v2.0/README.md` and
  `v2.0/reconstruction.md`.
- `v2.1/` — v2.1 source tree.  Its initialized DATA prefix
  (`0x0000..0x157F`) is byte-identical, every module span is exact, DATA
  links at the original `0x23480`, and the stack is at `SS=0x274A`.
  The unmasked flat image differs in only 12 bytes: the `ULicense.Init`
  call is emitted after the main-program prologue instead of before it.
  The earlier 22-byte `Move` residual was fixed with the same
  record/string-assignment source change used for v2.0.  See
  `v2.1/README.md` and `../re/v21_data_layout_status.md`.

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
