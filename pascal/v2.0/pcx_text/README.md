# Genus PCX Text 1.01 (`UFONT`)

This directory contains the reconstructed Genus PCX Text 1.01 font/text
library linked into The Oregon Trail at image base `0x150c0` (through
`0x182dd`).  The original executable carries the copyright notice:

> PCX Text 1.01  
> Copyright (c) Genus Microprogramming, Inc. 1988-89  
> All Rights Reserved.  
> Christopher A. Howard

Files:

- `ufont.asm` — readable macro-based byte-exact assembly reconstruction
- `ufont.c` — plain C implementation
- `ufont.pas` — Turbo Pascal 5.0 interface wrapper linked by the build
- `ufont.normalize.json` — legacy normalization metadata
- `video/` — per-video-card C backend files included by `ufont.c`
