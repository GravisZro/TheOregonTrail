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
| `UTRAVEL` | `0x00330` | `0x40F7` | `0x3FA0` | `+0x157` |
| `URIVER` | `0x042D0` | `0x1C3B` | `0x1C00` | `+0x3B` |
| `UHUNT` | `0x05ED0` | `0x1C99` | `0x1C90` | `+0x9` |
| `UARRIVAL` | `0x07B60` | `0x431A` | `0x4340` | `-0x26` |
| `UMGMT` | `0x0BEA0` | `0x6A6` | `0x6A0` | `+0x6` |
| `ULEARN` | `0x0C540` | `0x6FE` | `0x700` | `-0x2` |
| `USAVE` | `0x0CC40` | `0x35F` | `0x360` | `-0x1` |
| `USETUP` | `0x0CFA0` | `0x22CF` | `0x2360` | `-0x91` |
| `UOPTIONS` | `0x0F300` | `0x114D` | `0x1120` | `+0x2D` |
| `UIMAGE` | `0x14D00` | `0x45E` | `0x4C0` | `-0x62` |
| `UUI` | `0x10420` | `0x47C5` | `0x48E0` | `-0x11B` |

`UHUNT` and `USAVE` already carry their verified v2.1 changes (hunting
instruction text and the named-save flow); their compiled sizes are within a
few bytes of the v2.1 module sizes.  The other units still compile at their
v2.0 sizes, so their v2.1 edits are not yet applied (see
[`DIFFERENCES.md`](DIFFERENCES.md)).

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
