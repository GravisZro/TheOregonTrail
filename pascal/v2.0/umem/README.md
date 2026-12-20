# UMEM low-level helper object

This directory contains the low-level DOS interrupt-vector and file/path
search helper linked into The Oregon Trail at image base `0x1ce10` (`0x94`
bytes).

Files:

- `UMEM.C` — plain C implementation of `GetInterruptVector`,
  `SetInterruptVector`, and `ResolveFilePath` used by the default build.
- `UMEM.ASM` — byte-exact assembly reconstruction selected by
  `BUILD.BAT /asm`.

`UMEM.PAS` is the Turbo Pascal interface wrapper in this directory and links `UMEM.OBJ` via `{$L UMEM.OBJ}`.
