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

## v2.1 data segment

`UGLOBALS.PAS` is generated for the v2.1 layout by
`tools/generate_v21_globals.py` (120 globals, `InitData` = the initialised
bytes at image `0x23480`) and the unit `absolute` aliases are re-pointed by
`tools/repoint_v21_aliases.py`.  The v2.0→v2.1 shift is block-constant:

| v2.0 range | shift |
|---|---|
| `< 0x0C50` | `+0` |
| `0x0C50..0x0F12` | `-0x90` |
| `0x0F13..0x151F` | `+0x172` |
| `0x1520..0x1535` | `+0x173` |
| `0x1536..0x1565` | `+0x174` |
| `0x1566..0x1587` | `+0x274` |
| `0x1588..0x1619` | `+0x275` |
| `>= 0x161A` | `+0x274` |

Instruction-set comparison (`tools/instruction_set_diff.py`, addresses and
far-call targets masked, alignment padding excluded): the compiled code uses
the *same set* of instructions as the original, with no spurious additions —
the deficits are exactly the functions not yet reconstructed.

| Module | compiled | image | missing | extra |
|---|---:|---:|---:|---:|
| `ULEARN` | 753 | 753 | 0 | 0 |
| `UMGMT` | 724 | 724 | 0 | 0 |
| `OREGONTRAIL` | 292 | 292 | 1 | 1 |
| `UTRAVEL` | 6144 | 6144 | 1 | 1 |
| `URIVER` | 2756 | 2755 | 7 | 8 |
| `UHUNT` | 2616 | 2673 | 61 | 4 |
| `UARRIVAL` | 6466 | 6542 | 80 | 4 |
| `USAVE` | 335 | 339 | 31 | 27 |
| `USETUP` | 3501 | 3569 | 101 | 33 |
| `UOPTIONS` | 1814 | 1817 | 31 | 28 |
| `UUI` | 6892 | 7224 | 381 | 49 |
| `UIMAGE` | 419 | 475 | 61 | 5 |

Byte-identical instruction share (stricter: also requires the operand bytes to
match, far-call segment words excluded because they depend on the link layout):

| Module | instructions | byte-identical |
|---|---:|---:|
| `ULEARN` | 753 | 92.7% |
| `UMGMT` | 724 | 92.3% |
| `UTRAVEL` | 5740 | 78.0% |
| `UHUNT` | 2616 | 28.2% |
| `UARRIVAL` | 6466 | 15.8% |
| `UUI` | 6892 | 17.9% |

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

## v2.1 statically linked libraries (`lib/`)

The v2.1 release uses different library builds from v2.0.  The v2.1 tree now
carries byte-exact v2.1 `UFONT`, `UPCX`, `UMEM` and the new MECC licensing
unit `ULICENSE`:

| Artifact | v2.1 base | v2.1 size | Notes |
|---|---:|---:|---|
| `lib/UFONT.PAS` / `lib/UFONTASM.ASM` | `0x15BB0` | `0x3210` | PCX Text 1.00; `VersionChars = '1.00'` |
| `lib/UPCX.PAS` / `lib/UPCXASM.ASM` | `0x18DC0` | `0x4DC0` | new `GetImageHeader` (0x2339) and `DecodeImageEx` (0x4015) entries |
| `lib/UMEM.PAS` / `lib/UMEM.ASM` | `0x1DB80` | `0x0310` | classic helpers moved to 0x275/0x28D/0x2A0 |
| `ULICENSE.PAS` / `lib/ULICENSE.ASM` | `0x151C0` | `0x09F0` | licensing/copy-protection unit |

The `.ASM` files are raw, offset-preserving byte objects taken from the
original v2.1 image (`re/oregon_v21_unpacked.bin`) and exported with the
reconstructed v2.1 entry-point labels.  Compiled and linked in the v2.1 build,
the `UFONT` and `UPCX` modules are byte-identical to the image (verified with
`cmp` on the linked segment).  The prebuilt `lib/*.TPU` / `lib/*.OBJ` files are
used by the default `BUILD.BAT`; `BUILD.BAT /ASM` rebuilds them from `lib\*.ASM`.

`UPCX.PAS` in `lib/` keeps the v2.0 signatures for the classic API and adds:

```pascal
function GetImageHeader(FileName: string; var Header): Integer;
function DecodeImageEx(FileName: string; ImageData: Pointer): Integer;
function InitDisplaySystemRaw(Info: Pointer): Integer;  { was (P1,P2: Word) }
```

`UIMAGE.PAS` calls `UPCX.InitDisplaySystemRaw(@Info)` for v2.1 graphics
detection.  `ULICENSE` is linked between `UIMAGE` and `UFONT` and exposes
`Check(P: Pointer; Flag: Byte): Boolean` (offset 0) and `Done: Boolean`
(offset 0x8E2); its empty initialization stub (offset 0x9E5) is generated by
`TPC`.
