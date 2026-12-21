# v2.1 reconstructed Pascal sources

This directory holds the Turbo Pascal 5.0 reconstruction of **The Oregon Trail
v2.1** (1991, MECC) game units.  It is a copy of the v2.0 sources with the
v2.1 changes applied; the statically linked library modules (`UFONT`, `UPCX`,
`UMEM`, `GRAPH`/BGI) are *not* reconstructed here — the v2.0 library
reconstructions and the compiler-supplied `GRAPH.TPU` are used unchanged.

## Status

Sizes below are the current 2026-12-20 build; they supersede the earlier table.

| Unit | v2.1 image base | Compiled | v2.1 target | Delta |
|---|---:|---:|---:|---:|
| `OREGONTRAIL` | `0x00000` | `0x323` | `0x330` | `-0xD` |
| `UTRAVEL` | `0x00330` | `0x3F95` | `0x3FA0` | `-0xB` |
| `URIVER` | `0x042D0` | `0x1BF4` | `0x1C00` | `-0xC` |
| `UHUNT` | `0x05ED0` | `0x1C86` | `0x1C90` | `-0xA` |
| `UARRIVAL` | `0x07B60` | `0x433F` | `0x4340` | `-0x1` |
| `UMGMT` | `0x0BEA0` | `0x69B` | `0x6A0` | `-0x5` |
| `ULEARN` | `0x0C540` | `0x6F6` | `0x700` | `-0xA` |
| `USAVE` | `0x0CC40` | `0x358` | `0x360` | `-0x8` |
| `USETUP` | `0x0CFA0` | `0x2359` | `0x2360` | `-0x7` |
| `UOPTIONS` | `0x0F300` | `0x1112` | `0x1120` | `-0xE` |
| `UIMAGE` | `0x14D00` | `0x4B5` | `0x4C0` | `-0xB` |
| `UUI` | `0x10420` | `0x48D8` | `0x48E0` | `-0x8` |

Module code byte parity (modulo far-call targets and DS-relative addresses) is
reproduced with:

```sh
python3 tools/verify_module_bytes.py /tmp/tp-build/OREGON.EXE /tmp/tp-build/OREGON.MAP
python3 tools/verify_module_bytes.py /tmp/tp-build/OREGON.EXE /tmp/tp-build/OREGON.MAP --linked
```

As of 2026-12-20:

- **OK:** every game module except `OREGONTRAIL` matches modulo link/data
  addresses: `UTRAVEL`, `URIVER`, `UHUNT`, `UARRIVAL`, `UMGMT`, `ULEARN`,
  `USAVE`, `USETUP`, `UOPTIONS`, `UUI`, `UIMAGE`.
- **`OREGONTRAIL`:** all module spans are exact, but the explicit
  `ULicense.Init` call lands after the main-program prologue instead of before
  it (`+0x123`, 4/803 bytes).
- **Linked units:** every linked unit is now OK: `ULICENSE`, `UFONT`, `UPCX`,
  `UMEM`, `GRAPH`, `CRT` **and `SYSTEM`** match byte-for-byte. `UGLOBALS`
  emits **0 bytes of code** and `0x4CC` bytes of data (`LibraryTail` plus
  mutable BSS). `InitData`, the init helpers and every typed constant are
  gone. `LocationPrompt`, `ScreenMargin`, `HeaderTop`, `SecondMargin`,
  `Landmarks` and the panel defaults use UUI's storage at their original DS
  offsets.
- **Fixed 2026-12-20:** `UMEM.FindFirst` now takes `Attr: Word` (the ASM reads
  a word; `TSearchRec.Attr` stays `Byte`); `USETUP` nests the `QuitRequested`
  check inside `if DosError = 0`; `UOPTIONS` passes `PascalText`'s X/Y in the
  original order and has `Exit` inside the `if IOResult > 0` block;
  `UTRAVEL`/`UARRIVAL`/`UOPTIONS` reset the word `DiskRetry` rather than a
  local or `GraphicsColourFlag`; `SceneTable` is declared `array[1..17]` at
  `0x0E`, so the 1-based lower bound folds the `-1` into the displacement and
  reproduces the original `[di+0x0C]` access without extra code. This removed
  the five `SceneTable` offset bytes. The remaining `UTRAVEL` byte was in the
  `UUI.ClearRegion` block (not `FireInWagonEvent`); rewriting that block as
  `if (QuitRequested <> 0) or (DialogStopped <> 0) then Exit;` makes
  `UTRAVEL` fully byte-identical. `UHUNT` uses the v2.1 image offsets
  (`Y=$63/$45`), checks global `QuitRequested` instead of `DebugFlag2` in
  `ShowHuntingInstructions` and the result screen, has `#27` as a `case`
  branch without `Exit`, uses `UUI.PressSpace` instead of a local duplicate,
  and calls `PascalText($2A,$5A,NoBulletsText)`. `UUI.ReadChoice` resets `S`
  inside the loop and a failed font load calls `Halt(2)`. `UUI`'s
  `SelectSavedGame` locals were reordered to reproduce the original frame
  (`Rec=bp-0x216`, `Prompt=bp-0x316`, `Choices=bp-0x434`), `UPCX.TPU` was
  rebuilt so
  `GetImageHeader`/`LoadImage` take value `Pointer` parameters (allowing
  `@Header`/`@ImageData` and the 8-byte DX:AX pointer pushes), and
  `WriteLn(#3#7)` became `WriteLn('^C')`. `UIMAGE`'s empty `begin end.`
  initialization block was removed; it had emitted a 7-byte empty far
  procedure at `+0x4B5`. `ULICENSE`'s `begin end.` was also removed and the
  7-byte stub appended to `ULICENSE.ASM` at `0x9E5`; rebuilding
  `ULICENSE.OBJ`/`ULICENSE.TPU` makes it exact and also removes the extra
  unit-initializer call from `OREGONTRAIL`. Every game module is now
  byte-identical.

All units compile with the v2.1-wide `{$S-}` directive (v2.1 contains no
runtime stack checks).  Verified against the v2.1 image:

- **`ULEARN`** — exact (753/753 instructions).
- **`UMGMT`** — exact (724/724) after adding the v2.1 `UUI.ReadHighScores` call.
- **`URIVER`** — all 9 functions identical; size exact.
- **`UTRAVEL`** — all 46 functions identical; size exact.
- `UTRAVEL`/`UARRIVAL` now include the v2.1 `Status := 0` /
  `IOResultCode := 0` initialisers before their file-retry loops.

Function-level status is produced by `tools/func_diff.py MODULE` (pairs the two
annotated disassemblies function by function). Every game module is now
byte-identical; the remaining work is the linked `SYSTEM`/`UGLOBALS` items — the exact functions are
listed in [`DIFFERENCES.md`](DIFFERENCES.md).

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
far-call targets masked): the compiled code uses essentially the same set of
instructions as the original; remaining gaps correspond to the functions and
codegen deltas above. Padding bytes are counted as instructions by this tool,
so the image counts are slightly higher than the annotated counts.

| Module | compiled | image | common | coverage |
|---|---:|---:|---:|---:|
| `OREGONTRAIL` | 295 | 299 | 293 | 98.0% |
| `UTRAVEL` | 6144 | 6149 | 6144 | 99.9% |
| `URIVER` | 2754 | 2761 | 2752 | 99.7% |
| `UHUNT` | 2676 | 2681 | 2676 | 99.8% |
| `UARRIVAL` | 6546 | 6546 | 6545 | 100.0% |
| `UMGMT` | 724 | 726 | 724 | 99.7% |
| `ULEARN` | 753 | 758 | 753 | 99.3% |
| `USAVE` | 340 | 344 | 340 | 98.8% |
| `USETUP` | 3573 | 3576 | 3573 | 99.9% |
| `UOPTIONS` | 1819 | 1826 | 1819 | 99.6% |
| `UUI` | 7227 | 7232 | 7224 | 99.9% |
| `UIMAGE` | 478 | 483 | 478 | 99.0% |

Per-instruction byte equality (`tools/true_code_diff.py`; annotated
instructions only, so this is a detail view rather than a module verdict):

| Module | instructions | byte-identical | share |
|---|---:|---:|---:|
| `OREGONTRAIL` | 181 | 181 | **100%** |
| `UTRAVEL` | 5280 | 5280 | **100%** |
| `URIVER` | 1934 | 1934 | **100%** |
| `UHUNT` | 2412 | 2412 | **100%** |
| `UARRIVAL` | 5304 | 5304 | **100%** |
| `UMGMT` | 348 | 348 | **100%** |
| `ULEARN` | 173 | 173 | **100%** |
| `USAVE` | 231 | 231 | **100%** |
| `USETUP` | 2080 | 2080 | **100%** |
| `UOPTIONS` | 1088 | 1088 | **100%** |
| `UUI` | 6697 | 6697 | **100%** |
| `UIMAGE` | 419 | 419 | **100%** |
| **TOTAL** | **26147** | **26147** | **100%** |

## What compiles today

The whole tree compiles and links with Turbo Pascal 5.0 against the v2.1
`lib/` `.TPU`/`.OBJ` files and the compiler-supplied `GRAPH.TPU`:

```sh
TPC UGlobals.PAS
TPC USOUND.PAS
# UUI/UIMAGE two-pass bootstrap, then
TPC UHUNT.PAS
TPC USAVE.PAS
...
TPC OREGON.PAS /GP
```

## Status (2026-12-21)

The initialized DATA segment (`0x0000..0x157F`) is byte-identical, DATA links
at the original `0x23480`, every module span is exact, and every original
module verifies byte-identical **modulo masked link/data addresses**.

That is not the same as a byte-identical executable. A raw comparison of the
relocated flat image against `re/oregon_v21_unpacked.bin` still differs in
`1032` bytes (after applying the reference's `0x1010` relocation base). The
module verifier masks far-call targets and DS-relative operands, so it reports
`OK` even where the raw bytes differ.

Remaining raw differences:

1. **ULICENSE data block.** The original `ULICENSE` unit owns a data/BSS block
   (the licence buffer) starting at `DS:0x1D09`. Our `ULICENSE.PAS` declares
   no data, so the statically linked library BSS (`UPCX`/`GRAPH`/`CRT`/
   `SYSTEM`) lands `0x20CC` lower than the original. The original stack is at
   `SS=0x274A`; ours is at `0x253E`. This is the dominant remaining gap.
2. **Link-address operands** that follow from (1) and from the different
   absolute segment bases.

Two real content differences were found and fixed on 2026-12-21:

- `USETUP` initialised `AxleParts`/`TongueParts` in the wrong order. The
  original order is `WheelParts`, `TongueParts`, `AxleParts`.
- `USETUP.SaveState` aliased `G_17FD`; the original writes the save record
  from `DS:0x17FC`, so it now aliases `Pad17FD`.

The stack size is also corrected to the original `0x9C40` (`{$M 40000,...}`).

The 2026-12-20 work items are otherwise done:

1. The `UGLOBALS` BSS block is back at the original offsets after
   `USAVE.GameName` was aliased to `UGlobals.G_16DA`.
2. The `ULICENSE` init call is moved before the main prologue by the
   post-link swap in `tools/fix_v21_init.py`.

TP 5.0 cannot emit the original ULICENSE TPU from source; see
`re/tp5/README.md` and `re/tp5/src/` for the language identification and the
Turbo Pascal reconstruction.

Next step for full byte identity: reconstruct the `ULICENSE` data block and
get the linker to place it before the library BSS, then re-check the raw
`cmp`.

`re/oregon_v21_unpacked.bin` and `re/oregon_v21_annotated.asm` provide the
reference, and `tools/extract_lzexe.py` / `tools/disassemble.py v21` regenerate
them. Use `tools/verify_module_bytes.py` for the module verdict and
`tools/true_code_diff.py` for per-instruction detail.

`UGLOBALS.PAS` is now generated for the v2.1 layout by
`tools/generate_v21_globals.py` (DS base `0x23480`, `DS=0x3358`) and the unit
`absolute` aliases are re-pointed by `tools/repoint_v21_aliases.py`; the DATA
prefix verifies byte-identical, so no further DATA re-derivation is pending.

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

`ULICENSE` is now byte-identical: its `begin end.` was removed and the
7-byte init stub was appended to `lib/ULICENSE.ASM` at `0x9E5`, then
`ULICENSE.OBJ`/`ULICENSE.TPU` were rebuilt. See
[`re/v21_data_layout_status.md`](../../re/v21_data_layout_status.md).

`lib/UMEM.TPU` was rebuilt after correcting `FindFirst`'s attribute parameter
to `Word` (matching `mov cx,[bp+0x0A]`). `TSearchRec.Attr` remains `Byte`;
changing that record field shifts `SR.Name` to offset `0x1F` and is wrong.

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

## Compiler check: TP 6.0 ruled out

The v2.1 tree was rebuilt with the Turbo Pascal 6.0 `TPC.EXE`, `TURBO.TPL`
and `GRAPH.TPU` from `other/TP6.0` using `BUILD.BAT /ASM`. The resulting
modules do **not** match the image:

```text
OREGONTRAIL  0x320  vs image 0x323
UTRAVEL      0x3F4D vs image 0x3F95
UHUNT        0x1C3B vs image 0x1C86
UARRIVAL     0x4318 vs image 0x433F
SYSTEM       0x1AA4 vs image 0x1A88
```

`UGLOBALS` BSS still lands around `G_1572 = 0x167A`, so the `+0x100` gap is
not a TP6-vs-TP5 artifact. TP 6.0 is ruled out; v2.1 remains a TP 5.0 build.
(The gap was later traced to `USAVE.GameName` and fixed; see below.)

## BSS layout fixed (2026-12-21)

The remaining `+0x100` BSS gap was caused by `USAVE.GameName: string`, a
256-byte global declared in USAVE. The original code references it at
`DS:0x16DA`, inside the shared global block.

`GameName` now aliases `UGlobals.G_16DA` (with the UGLOBALS pad split at
`0x16D9/0x16DA`). The BSS layout now matches the original:

```text
G_1572 = 0x1572
G_1693 = 0x1693
```

All modules still verify byte-identical modulo link/data addresses, and the
raw flat-image diff count dropped from 2716 to 1043. After the `OREGONTRAIL`
init-call swap (`tools/fix_v21_init.py`) the final count is 1035, all masked
link/data addresses.

## ULICENSE init call (2026-12-21)

The original `OREGONTRAIL` starts with the unit-init calls followed by the
main prologue:

```text
0x10A  lcall SYSTEM:0000
...
0x11E  lcall UFONT:0000
0x123  lcall ULICENSE:09E5
0x128  push bp; mov bp,sp; sub sp,0x100
```

TP 5.0 emits an explicit `ULicense.Init;` source statement *after* the main
prologue, so the 12 bytes are swapped:

```text
rebuilt: 0x123  prologue (7) + ULICENSE call (5)
target:  0x123  ULICENSE call (5) + prologue (7)
```

TP 5.0 cannot produce the target layout from source. The TPU experiments and
the Turbo Pascal source reconstruction in `re/tp5/src/` show that adding a
`begin end.` inserts a 7-byte compiler entry before the `{$L}` object, while
omitting it drops the init record and the call.

The validated fix is the deterministic 12-byte post-link swap, implemented in
`tools/fix_v21_init.py`:

```sh
python3 tools/fix_v21_init.py OREGON.EXE
```

It locates the prologue immediately followed by the `ULicense.Init` far call
and swaps the 12 bytes. It makes `OREGONTRAIL` verify `803/803` and leaves
every other module unchanged.

## Source-only status (2026-12-21)

Without the post-link fixups, the reconstructed flat image differs from
`re/oregon_v21_unpacked.bin` in **34 bytes**:

```text
OREGONTRAIL  12   ULICENSE init-call ordering
UUI           8   Move variants
USETUP        6   Move variants
UHUNT         2   Move variant
UARRIVAL      2   Move variant
UOPTIONS      2   Move variant
UIMAGE        2   Move variant
```

Both remaining causes are compiler codegen, not source constructs:

1. **ULICENSE init ordering.** TP 5.0 emits the unit-init call after the main
   prologue; the original has it before. TP 5.0 cannot produce the original
   TPU from source (see `re/tp5/`).
2. **Move variants.** TP 5.0 emits the overlap-safe `Move` (`SYSTEM:0x19B7`)
   for both explicit `Move` and string copies. The original uses the simple
   `Move` (`SYSTEM:0x025D`) or the length-clamped string copy
   (`SYSTEM:0x064E`).

`tools/verify_raw.py` performs the unmasked comparison. The post-link tools
(`fix_v21_init.py`, `fix_v21_move.py`) reach 0 bytes but are stopgaps that
conflict with the source-reconstruction goal. Removing them requires
reconstructing/patching the TP 5.0 compiler or its `TURBO.TPL` symbol table.
