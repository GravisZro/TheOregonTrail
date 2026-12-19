# v2.1 reconstructed Pascal sources

This directory holds the Turbo Pascal 5.0 reconstruction of **The Oregon Trail
v2.1** (1991, MECC) game units.  It is a copy of the v2.0 sources with the
v2.1 changes applied; the statically linked library modules (`UFONT`, `UPCX`,
`UMEM`, `GRAPH`/BGI) are *not* reconstructed here — the v2.0 library
reconstructions and the compiler-supplied `GRAPH.TPU` are used unchanged.

## Status

| Unit | v2.1 image base | Compiled | v2.1 target | Delta |
|---|---:|---:|---:|---:|
| `OREGON` | `0x00000` | `0x31E` | `0x330` | `-0x12` |
| `UTRAVEL` | `0x00330` | `0x3F96` | `0x3FA0` | exact |
| `URIVER` | `0x042D0` | `0x1BF4` | `0x1C00` | exact |
| `UHUNT` | `0x05ED0` | `0x1BEC` | `0x1C90` | `-0xA4` |
| `UARRIVAL` | `0x07B60` | `0x425A` | `0x4340` | `-0xE6` |
| `UMGMT` | `0x0BEA0` | `0x69B` | `0x6A0` | exact |
| `ULEARN` | `0x0C540` | `0x6FB` | `0x700` | exact |
| `USAVE` | `0x0CC40` | `0x35C` | `0x360` | rewrite pending |
| `USETUP` | `0x0CFA0` | `0x22CF` | `0x2360` | `-0x91` |
| `UOPTIONS` | `0x0F300` | `0x1115` | `0x1120` | size exact |
| `UIMAGE` | `0x14D00` | `0x42E` | `0x4C0` | `-0x92` |
| `UUI` | `0x10420` | `0x47C5` | `0x48E0` | `-0x11B` |

All units compile with the v2.1-wide `{$S-}` directive (v2.1 contains no
runtime stack checks).  Verified against the v2.1 image:

- **`ULEARN`** — exact (753/753 instructions).
- **`UMGMT`** — exact (724/724) after adding the v2.1 `UUI.ReadHighScores` call.
- **`URIVER`** — all 9 functions identical; size exact.
- **`UMGMT`** — 2/2 functions identical.
- **`ULEARN`** — 1/1 function identical.
- **`UTRAVEL`** — 45/46 functions identical, size exact (remaining function is
  the song-file retry loop, which in v2.1 starts with `Status := 0`).
- `UTRAVEL`/`UARRIVAL` now include the v2.1 `Status := 0` /
  `IOResultCode := 0` initialisers before their file-retry loops.

Function-level status is produced by `tools/func_diff.py MODULE` (pairs the two
annotated disassemblies function by function).  `UHUNT`, `UARRIVAL`, `USETUP`, `UUI`, `UIMAGE` still contain
unreconstructed v2.1 changes — the exact functions are listed in
[`DIFFERENCES.md`](DIFFERENCES.md).

## What compiles today

The whole tree compiles and links with Turbo Pascal 5.0 against the v2.0
library `.TPU`/`.OBJ` files and `GRAPH.TPU`:

```sh
TPC UGlobals.PAS
TPC USOUND.PAS
# UUI/UIMAGE two-pass bootstrap, then
TPC UHUNT.PAS
TPC USAVE.PAS
...
TPC OREGON.PAS /GP
```

## Remaining work

Byte-identical parity for v2.1 needs the same per-module iteration used for
v2.0: apply the identified changes, recompile, compare the resulting code
segment against the v2.1 image, and repeat.  `re/oregon_v21_unpacked.bin` and
`re/oregon_v21_annotated.asm` provide the reference, and
`tools/extract_lzexe.py` / `tools/disassemble.py v21` regenerate them.

`UGLOBALS.PAS` is still the v2.0 shared-data snapshot (DS base `0x22310`); the
v2.1 shared data lives at image `0x23480` (`DS=0x3358`) and its initialised
overlay must be re-derived before the absolute DS aliases line up.
