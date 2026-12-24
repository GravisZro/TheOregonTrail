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
  `UMEM`, `GRAPH`, `CRT` **and `SYSTEM`** match byte-for-byte. `UINIT`
  (formerly `UGLOBALS`) emits **0 bytes of code** and 1442 bytes of data
  (`LibraryTail` plus mutable BSS). `InitData`, the init helpers and every typed constant are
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
  (`Rec=bp-0x216`, `Prompt=bp-0x316`, `Choices=bp-0x434`), `upcx.tpu` was
  rebuilt so
  `GetImageHeader`/`LoadImage` take value `Pointer` parameters (allowing
  `@Header`/`@ImageData` and the 8-byte DX:AX pointer pushes), and
  `WriteLn(#3#7)` became `WriteLn('^C')`. `UIMAGE`'s empty `begin end.`
  initialization block was removed; it had emitted a 7-byte empty far
  procedure at `+0x4B5`. `ULICENSE`'s `begin end.` was also removed and the
  7-byte stub appended to `ulicense.asm` at `0x9E5`; rebuilding
  `ulicense.obj`/`ulicense.tpu` makes it exact and also removes the extra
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
byte-identical; the remaining linked-unit work is tracked in [`differences.md`](differences.md).

## v2.1 data segment

The shared data unit is now `uinit.pas` (formerly `uglobals.pas`).  Its
variables are named for the memory they map to and are declared in the
original `0x1572..0x1B13` order with `{$A-}`.  Game units alias their own
variables to `UInit.<name>`; in v2.1, `UInit` is listed before `UUI` in each
unit's `uses` clause so UUI's exported typed aliases keep precedence over
`UInit`'s raw storage declarations (the later unit wins in TP5).

The former `uglobals.pas` was produced for the v2.1 layout by
`tools/generate_v21_globals.py` (120 globals, `InitData` = the initialised
bytes at image `0x23480`) and the unit `absolute` aliases were re-pointed by
`tools/repoint_v21_aliases.py`; both tools are historical and are superseded
by `uinit.pas`.  The v2.0→v2.1 shift is block-constant:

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
TPC uglobals.pas
TPC usound.pas
# UUI/UIMAGE two-pass bootstrap from stub/uimage.pas into OUT:
TPC /B /EOUT stub\uimage.pas
TPC /B /EOUT /UOUT uui.pas
TPC /B /EOUT /UOUT uimage.pas
TPC /B /EOUT /UOUT uui.pas
# then
TPC uhunt.pas
TPC usave.pas
...
TPC oregon.pas /GP
```

## Status (2026-12-21)

The initialized DATA segment (`0x0000..0x157F`) is byte-identical, DATA links
at the original `0x23480`, every module span is exact, and the linked
`ULICENSE`/`UFONT`/`UPCX`/`UMEM`/`GRAPH`/`CRT`/`SYSTEM` modules match
byte-for-byte.  The stack is at the original `SS=0x274A`.

A raw comparison of the relocated flat image against
`re/oregon_v21_unpacked.bin` now differs in **12 bytes**, all in
`OREGONTRAIL`: the `ULicense.Init` call is emitted after the main-program
prologue instead of before it.

The earlier 22-byte `Move` residual was a source construct, not compiler
codegen.  The original used record and string assignments, which TP 5.0
compiles to `SYSTEM:0x025D` (simple copy) and `SYSTEM:0x064E`
(length-clamped string copy); an explicit `Move` always uses the overlap-safe
`SYSTEM:0x19B7`.  Replacing the reconstructed `Move` calls with typed
assignments fixed all 11 sites (8 record copies, 3 string copies), and the
same change made v2.0 byte-identical.

The only remaining raw difference is the ULICENSE init placement; see the
`ULICENSE init call` section below.  `tools/fix_v21_init.py` is a validated
12-byte post-link stopgap, not part of the source-only build.

`re/oregon_v21_unpacked.bin` and `re/oregon_v21_annotated.asm` provide the
reference, and `tools/extract_lzexe.py` / `tools/disassemble.py v21` regenerate
them. Use `tools/verify_module_bytes.py` for the module verdict and
`tools/true_code_diff.py` for per-instruction detail.

`uinit.pas` now holds the v2.1 shared data block (DS base `0x23480`,
`DS=0x3358`); the unit `absolute` aliases reference `UInit.<name>`.  The DATA
prefix verifies byte-identical, so no further DATA re-derivation is pending.

## v2.1 statically linked libraries (`lib/`)

The v2.1 release uses different library builds from v2.0.  The v2.1 tree now
carries byte-exact v2.1 `UFONT`, `UPCX`, `UMEM` and the new MECC licensing
unit `ULICENSE`:

| Artifact | v2.1 base | v2.1 size | Notes |
|---|---:|---:|---|
| `lib/ufont.pas` / `lib/ufontasm.asm` | `0x15BB0` | `0x3210` | PCX Text 1.00; `VersionChars = '1.00'` |
| `lib/upcx.pas` / `lib/upcxasm.asm` | `0x18DC0` | `0x4DC0` | new `GetImageHeader` (0x2339) and `DecodeImageEx` (0x4015) entries |
| `lib/umem.pas` / `lib/umem.asm` | `0x1DB80` | `0x0310` | classic helpers moved to 0x275/0x28D/0x2A0 |
| `ulicense.pas` / `lib/ulicense.asm` | `0x151C0` | `0x09F0` | licensing/copy-protection unit |

The `.ASM` files are raw, offset-preserving byte objects taken from the
original v2.1 image (`re/oregon_v21_unpacked.bin`) and exported with the
reconstructed v2.1 entry-point labels.  Compiled and linked in the v2.1 build,
the `UFONT` and `UPCX` modules are byte-identical to the image (verified with
`cmp` on the linked segment).  The prebuilt `lib/*.TPU` / `lib/*.OBJ` files are
used by the default `build.bat`; `build.bat /ASM` rebuilds them from `lib\*.ASM`.

`ULICENSE` is now byte-identical: its `begin end.` was removed and the
7-byte init stub was appended to `lib/ulicense.asm` at `0x9E5`, then
`ulicense.obj`/`ulicense.tpu` were rebuilt. See
[`re/v21_data_layout_status.md`](../../re/v21_data_layout_status.md).

`lib/umem.tpu` was rebuilt after correcting `FindFirst`'s attribute parameter
to `Word` (matching `mov cx,[bp+0x0A]`). `TSearchRec.Attr` remains `Byte`;
changing that record field shifts `SR.Name` to offset `0x1F` and is wrong.

`upcx.pas` in `lib/` keeps the v2.0 signatures for the classic API and adds:

```pascal
function GetImageHeader(FileName: string; var Header): Integer;
function DecodeImageEx(FileName: string; ImageData: Pointer): Integer;
function InitDisplaySystemRaw(Info: Pointer): Integer;  { was (P1,P2: Word) }
```

`uimage.pas` calls `UPCX.InitDisplaySystemRaw(@Info)` for v2.1 graphics
detection.  `ULICENSE` is linked between `UIMAGE` and `UFONT` and exposes
`Check(P: Pointer; Flag: Byte): Boolean` (offset 0) and `Done: Boolean`
(offset 0x8E2); its empty initialization stub (offset 0x9E5) is generated by
`TPC`.

## Compiler check: TP 6.0 ruled out

The v2.1 tree was rebuilt with the Turbo Pascal 6.0 `TPC.EXE`, `TURBO.TPL`
and `GRAPH.TPU` from `other/TP6.0` using `build.bat /ASM`. The resulting
modules do **not** match the image:

```text
OREGONTRAIL  0x320  vs image 0x323
UTRAVEL      0x3F4D vs image 0x3F95
UHUNT        0x1C3B vs image 0x1C86
UARRIVAL     0x4318 vs image 0x433F
SYSTEM       0x1AA4 vs image 0x1A88
```

`UInit` BSS still lands around `UInit.HunterImage = 0x167A`, so the `+0x100` gap is
not a TP6-vs-TP5 artifact. TP 6.0 is ruled out; v2.1 remains a TP 5.0 build.
(The gap was later traced to `USAVE.GameName` and fixed; see below.)

## BSS layout fixed (2026-12-21)

The remaining `+0x100` BSS gap was caused by `USAVE.GameName: string`, a
256-byte global declared in USAVE. The original code references it at
`DS:0x16DA`, inside the shared global block.

`GameName` now aliases `UInit.SaveName` (the `0x16DA` 256-byte block). The
BSS layout now matches the original:

```text
UInit.HunterImage = 0x1572
UInit.QuitRequested = 0x1693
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

TP 5.0 cannot produce the target layout from source.  The TPU experiments and
the Turbo Pascal source reconstruction in `re/tp5/src/` show that adding a
`begin end.` inserts a compiler entry before the `{$L}` object, while
omitting it drops the init record and the call.  Adding `begin Init; end.`
(2026-12-21) emits a 0x10-byte unit-init stub and shifts the whole module, so
it does not reproduce the original either.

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
`re/oregon_v21_unpacked.bin` in **12 bytes**:

```text
OREGONTRAIL  12   ULICENSE init-call ordering
```

The 22-byte `Move` residual is gone.  It was a source construct, not compiler
codegen: the original used record and string assignments, not `Move`.  The
11 sites were:

```text
UHUNT     1   RegionChoices record copy
UARRIVAL  1   empty score record copy
UOPTIONS  1   high-score table copy
USETUP    3   family-name string assignments
UUI       4   saved-game name, high-score table, tombstone record
UIMAGE    1   clip-rectangle record copy
```

TP 5.0 compiles a record assignment to `SYSTEM:0x025D` and a string
assignment to `SYSTEM:0x064E`; an explicit `Move` uses the overlap-safe
`SYSTEM:0x19B7`.  `UIMAGE.DrawImage` needed a typed `TClipRect` parameter
(shared with the units via a variant record), and `UUI`'s interface
`DrawRect`/`BannerRect` arrays use typed absolute aliases for the three
`DrawImage` calls.

The remaining cause is compiler codegen:

- **ULICENSE init ordering.** TP 5.0 emits the `ULicense.Init` call after the
  main prologue; the original has it before.  Adding `begin Init; end.` makes
  TP 5.0 emit a 0x10-byte unit-init stub and shifts the module, so it does not
  reproduce the original.  See `re/tp5/`.

`tools/verify_raw.py` performs the unmasked comparison.  The post-link tool
`fix_v21_init.py` reaches 0 bytes but is a stopgap that conflicts with the
source-reconstruction goal.
