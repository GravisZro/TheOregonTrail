# Genus PCX Text 1.01 (`UFONT`)

This directory contains the reconstructed Genus PCX Text 1.01 font/text
library linked into The Oregon Trail at image base `0x150c0` (through
`0x182dd`).  The original executable carries the copyright notice:

> PCX Text 1.01  
> Copyright (c) Genus Microprogramming, Inc. 1988-89  
> All Rights Reserved.  
> Christopher A. Howard

Files:

- `UFONT.ASM` — readable macro-based byte-exact assembly reconstruction
- `UFONT.C` — plain C implementation
- `UFONT.PAS` — Turbo Pascal 5.0 interface wrapper linked by the build
- `UFONT.NORMALIZE.json` — legacy normalization metadata
- `video/` — per-video-card C backend files included by `UFONT.C`
