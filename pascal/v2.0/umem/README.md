# UMEM low-level helper object

This directory contains the low-level DOS interrupt-vector and file/path
search helper linked into The Oregon Trail at image base `0x1ce10` (`0x94`
bytes).

Files:

- `umem.c` — plain C implementation of `GetInterruptVector`,
  `SetInterruptVector`, and `ResolveFilePath` used by the default build.
- `umem.asm` — byte-exact assembly reconstruction selected by
  `build.bat /asm`.

`umem.pas` is the Turbo Pascal interface wrapper in this directory and links `umem.obj` via `{$L umem.obj}`.
