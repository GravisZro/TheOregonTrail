# Borland Graphics Interface (BGI) code

This directory isolates the Borland BGI / Turbo Pascal 5.0 `Graph` unit code
statically linked into `OREGON2.EXE` at image base `0x1ceb0` (through
`0x2041f`).

Files:

- `BGI.ASM` — annotated disassembly extracted from `re/oregon_annotated.asm`.
- `BGI.C` — plain C implementation of the Graph/BGI API used by the game for
  standalone C builds and reference. The DOS executable build still uses the
  matching compiler-supplied Turbo Pascal 5.0 `GRAPH.TPU` unit, whose runtime
  code is the source of `BGI.ASM`.

The BGI device drivers themselves are external runtime files shipped with the
game:

- `original/v2.0/CGA.BGI`
- `original/v2.0/VGA256.BGI`

The surrounding game code calls this library through Turbo Pascal's `Graph`
unit (`InitGraph`, `PutImage`, `GetImage`, `SetFillStyle`, `FillPoly`, etc.).
