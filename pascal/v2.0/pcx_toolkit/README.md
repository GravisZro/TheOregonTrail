# Genus PCX Programmer's Toolkit 3.55 (`UPCX`)

This directory contains the reconstructed Genus PCX Programmer's Toolkit 3.55
image/PCX library linked into The Oregon Trail at image base `0x182e0`
(through `0x1ce0a`).  The original executable carries the copyright notice:

> PCX Programmer's Toolkit 3.55  
> Copyright (c) Genus Microprogramming, Inc. 1988-89  
> All Rights Reserved.  
> Christopher A. Howard

Files:

- `upcxasm.c` — plain C implementation used by the default build.
- `upcxasm.asm` — complete byte-exact raw assembly reconstruction selected by
  `build.bat /asm`.

`upcx.pas` is the Turbo Pascal interface wrapper in this directory that supplies `CDATA`/`BDATA`, declares the 49 public functions, links
`upcxasm.obj` with `{$L upcxasm.obj}`, and initializes the library.
