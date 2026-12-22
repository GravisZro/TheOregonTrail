# Turbo Pascal source reconstruction

## Compiler identified

The original binary was built with **Turbo Pascal 5.0** (not 4.0 or 5.5).
The compiler files in `other/compiler/` are the matching TP 5.0 toolchain:

- `TPC.EXE`
- `TURBO.EXE`
- `TURBO.TPL`
- `GRAPH.TPU`
- `GRAPH.DOC`

Evidence for TP 5.0:

- Original Graph module call targets and code layout match TP 5.0 `GRAPH.TPU`
  exactly (`GRAPHResult 0xa5`, `DetectGraph 0x3c8`, `InitGraph 0x799`,
  `InstallUserDriver 0x123a`, `Line 0x16a1`, `Bar 0x16e9`, ...).
- TP 5.5 produces different helper code and a different Graph segment size.
- TP 4.0 does not provide `InstallUserDriver`.
- The original startup/CRT/System sequences match TP 5.0 output.

The original `0x150C0` UFONT module (and the other high-level `8B EC` modules
such as UPCX) is not a TP5 unit body: it is a **Turbo C 2.01** C/assembly
object linked into a TP-style unit stub using Borland's `{$L}` C/Pascal
interface (Pascal calling convention, TP-compatible segment names, no Turbo C
runtime library dependencies). `pcx_text/UFONT.PAS` implements that invocation
stub. The default `BUILD.BAT` uses the prebuilt root TPU/OBJ artifacts generated
from the byte-exact assembly; `BUILD.BAT /C` rebuilds with the plain high-level
C implementation `pcx_text/UFONT.C` (including C callbacks, bank helpers, and
the INT wrapper); `BUILD.BAT /ASM` rebuilds the byte-exact reconstruction in the
readable macro-based `pcx_text/UFONT.ASM` assembled with TASM 2.01. The
assembly preserves original instruction bytes and offsets modulo relocated
data/code-segment operands.
See `pascal/v2.0/README.md` for the version evidence: Turbo C 1.0/1.5 are excluded
by frame/shift code generation, Turbo C 2.0 and 2.01 produce identical code
for the reconstructed UFONT module, and the external source report identifies
2.01 specifically.

## Original executable layout

- Load segment used by the Unicorn harness: `0x1010`.
- Shared data segment: `DS = 0x3241`, image offset `0x22310`.
- Original TPC load image before LZEXE compression: `0x23710` bytes
  (`0x22310` code + `0x1400` initialized data).
- Data segment layout reconstructed from code references and TP 5.0 map files:
  - `0x0000..0x1179`: game/unit typed constants
  - `0x117a..0x13c3`: TP 5.0 Graph unit typed constants (`0x24a` bytes)
  - `0x13c4..0x13ff`: runtime fixed globals (heap/IO/interrupt state)
  - `0x1400..0x375b`: game unit static variables (BSS)
  - `0x375c..0x393f`: Graph unit variables
  - `0x3940..0x3953`: Crt unit variables
  - `0x3954..`: System unit I/O globals

## Source tree

The Pascal source lives in `pascal/v2.0/` by original module (see
`pascal/v2.0/README.md` for a file-by-file guide):

| Module | Original base | Source |
|---|---:|---|
| Main / menu | `0x00000` | `OREGON.PAS` |
| Travel / events | `0x00320` | `UTRAVEL.PAS` (reconstructed; verified below) |
| River crossings | `0x04420` | `URIVER.PAS` (fully reconstructed; instruction sequence verified) |
| Hunting | `0x06060` | `UHUNT.PAS` (reconstructed; verified below) |
| Arrival / Top Ten / store | `0x07ce0` | `UARRIVAL.PAS` (reconstructed; verified below) |
| Management / help data | `0x0c000`, `0x0c6b0` | `UMGMT.PAS` (reconstructed), `ULEARN.PAS` (reconstructed) |
| Save game | `0x0cdb0` | `USAVE.PAS` |
| New game / Matt's store | `0x0d080` | `USETUP.PAS` |
| Joystick / options | `0x0f340` | `UOPTIONS.PAS` (reconstructed) |
| UI/text wrappers | `0x10490` | `UUI.PAS` |
| Image loader | `0x14c60` | `UIMAGE.PAS` (reconstructed; verified below) |
| Font library | `0x150c0` | Prebuilt root `UFONT.TPU` / `pcx_text/UFONT.C` (`/C` plain C implementation) / `pcx_text/UFONT.ASM` (`/ASM` byte-exact assembly) + `pcx_text/UFONT.PAS` (TP5 interface wrapper) |
| PCX library | `0x182e0` | Prebuilt root `UPCX.TPU` / `pcx_tool/UPCXASM.C` (`/C` plain C port) / `pcx_tool/UPCXASM.ASM` (`/ASM` byte-exact raw assembly) + `pcx_tool/UPCX.PAS` (TP5 interface wrapper) |
| BGI graphics | `0x1ceb0` | `bgi/BGI.C` (standalone plain C BGI/Graph port) + `bgi/BGI.ASM` (annotated disassembly; executable links compiler `GRAPH.TPU`) |
| Memory/interrupt helpers | `0x1ce10` | Prebuilt root `UMEM.TPU` / `umem/UMEM.C` (`/C` plain C implementation) / `umem/UMEM.ASM` (`/ASM` byte-exact assembly) + `umem/UMEM.PAS` (interface wrapper) |
| Shared mutable globals | shared DS | `UINIT.PAS` (typed, semantic names) |

`URIVER.PAS` has been reconstructed through all nine original procedures
(1,954 instructions) and verified by standalone Turbo Pascal 5.0 compilation:
the code segment is `0x1c3b` bytes, all function offsets match the original
module (`0x0000`, `0x02be`, `0x0695`, `0x09ef`, `0x0e2c`, `0x1090`, `0x126f`,
`0x1321`, `0x18bb`), and the normalized instruction sequence matches exactly.
The only remaining operand differences are linked external call targets and
shared data-segment addresses outside this unit. All game Pascal units have
now been reconstructed and checked against `re/oregon_unpacked.bin` /
`re/oregon_annotated.asm`; the verification table below records the current
status, including the documented shared-state integration deltas.

## Verification build (Turbo Pascal 5.0, fresh rebuild)

Each current `pascal/v2.0/*.PAS` was compiled freshly with the bundled TP 5.0
toolchain and linked with interface-only stubs where needed (the historical
cross-unit identifiers are not always named consistently across independently
reconstructed units).  The resulting unit code segments were compared against
`re/oregon_unpacked.bin` / `re/oregon_annotated.asm` instruction by instruction:
mnemonics, operand shapes, registers, stack-frame displacements, branch
targets, literals and function offsets were compared; only absolute DS/code
segment addresses and external far-call link targets were allowed to differ.

| Module | Original base | Code bytes orig/compiled | Function offsets | Result |
|---|---:|---:|---:|---|
| OREGON | `0x00000` | `0x319 / 0x319` | entry `0x10a` matches | **Match** modulo DS addresses after removing the UGLOBALS init call |
| UTRAVEL | `0x00320` | `0x40f7 / 0x40f7` | `46/46` functions | **Match** modulo DS addresses; the `0x272d` jump-threading target is fixed by using the `(QuitRequested <> 0) or (DialogStopped <> 0)` form |
| URIVER | `0x04420` | `0x1c3b / 0x1c3b` | `9/9` | Match modulo DS table/string addresses |
| UHUNT | `0x06060` | `0x1c7e / 0x1c7e` | `22/22` | Match modulo DS table/string addresses |
| UARRIVAL | `0x07ce0` | `0x431a / 0x431a` | `25/25` | **Match** modulo allowed DS/link addresses; 5272/5272 instructions, 0 disallowed differences |
| UMGMT | `0x0c000` | `0x6a6 / 0x6a6` | `2/2` | Match modulo DS addresses |
| ULEARN | `0x0c6b0` | `0x6fe / 0x6fe` | `1/1` | Exact instruction match (0 differences) |
| USAVE | `0x0cdb0` | `0x2c5 / 0x2c5` | `1/1` | **Match** modulo DS addresses; direct `Move` from `DS:0x1588` |
| USETUP | `0x0d080` | `0x22bb / 0x22bb` | `17/17` | **Match** modulo DS addresses; direct load to `DS:0x1588` and direct threshold stores |
| UOPTIONS | `0x0f340` | `0x114d / 0x114d` | `7/7` | Match modulo DS addresses |
| UUI | `0x10490` | `0x47c5 / 0x47c5` | `82/82` starts + interrupt wrapper | **Match** modulo allowed DS/link addresses; 83/83 functions, 6575/6575 instructions, zero data/string-gap differences; PlayNote uses the original Real48 division target (`Round(Freq / 2.0)` at `0x10490:0445`) |
| UIMAGE | `0x14c60` | `0x45e / 0x45e` | `6/6` | Match modulo DS/code-segment addresses after fixing `TPCXHeader` to 128 bytes, parameter order and reserved local frame layout |
| UFONT (`pcx_text/UFONT.ASM` + TP `pcx_text/UFONT.PAS` wrapper; `pcx_text/UFONT.C` plain C implementation) | `0x150c0` | original `0x321e` / U data `0xc6e`; reconstruction code `0x321e` / U data `0xc6e` (+6 bytes VersionChars unit data) | all 23 public entries and internal offsets match; TP-init stub exact | **Instruction-identical modulo relocated operands**: TASM assembles the macro-based `pcx_text/UFONT.ASM` (5144 instructions, original order/encodings); differences from the original binary are limited to relocated U/VersionChars offsets and code-segment operands in far calls/callback tables. Full project builds `OREGON.EXE` |
| UPCX (`pcx_tool/UPCXASM.ASM` + TP `pcx_tool/UPCX.PAS` wrapper; `pcx_tool/UPCXASM.C` plain C port) | `0x182e0` | original `0x4b2a`; reconstruction code `0x4b2a` | 49/49 public entries and internal offsets match; TP-init wrapper exact | **Assembly path instruction-identical modulo relocated operands** (prebuilt default TPU and `BUILD.BAT /ASM`): complete original module code span reconstructed as raw assembly in `pcx_tool/UPCXASM.ASM`; linked code segment is exactly `0x4b2a` bytes. `BUILD.BAT /C` compiles the plain C port `pcx_tool/UPCXASM.C`; all modes produce a runnable `OREGON.EXE` |
| BGI (`bgi/BGI.C` plain C port; `bgi/BGI.ASM` disassembly; compiler `GRAPH.TPU`) | `0x1ceb0` | compiler-supplied TP 5.0 `GRAPH.TPU` runtime | Graph unit entry points link unchanged | Standalone `bgi/BGI.C` (not compiled by `BUILD.BAT`) compiles with Turbo C 2.01 and hosted C; host unit tests cover initialization, graphics primitives, viewport, palette, text, images, and polygons. The DOS executable links the matching compiler `GRAPH.TPU` implicitly through `uses Graph;` with no library path specified |
| UMEM (`umem/UMEM.C` `/C` / `umem/UMEM.ASM` default-prebuilt and `/ASM` + TP `umem/UMEM.PAS` wrapper) | `0x1ce10` | original `0x94` / assembly reconstruction `0x94` | function offsets `0x00`, `0x18`, `0x2b` match | **Assembly path exact code**: assembled helper object matches original `0x1ce10..0x1cea4` bytes; `/C` path matches the original interrupt-vector and path/attribute behavior; wrapper lives in `pascal/v2.0/umem/` |

The fixes in `UIMAGE.PAS`, `USAVE.PAS`, `USETUP.PAS`, `UARRIVAL.PAS` and
`UUI.PAS` bring those modules to instruction-level parity modulo allowed
absolute/link addresses. `UFONT`, `UPCX`, and `UMEM` are available as prebuilt root TPU/OBJ artifacts
from the byte-exact assembly (default `BUILD.BAT`), as plain C implementations
(`BUILD.BAT /C`), or rebuilt from byte-exact assembly (`BUILD.BAT /ASM`). The
default and `/ASM` paths use `pcx_text/UFONT.ASM`, `pcx_tool/UPCXASM.ASM`, and
`umem/UMEM.ASM` through their interface wrappers, with exact original code
spans, instruction encodings and offsets modulo relocated data/code-segment
operands. `bgi/BGI.C` provides a standalone plain C BGI/Graph
port; the executable build keeps the matching compiler `GRAPH.TPU` runtime
linked by unit name with no explicit library path. Runtime fixes include the
main program `{$M 40000,0,163840}` directive (the original `0x9C40` stack
plus enough DOS memory for UFONT allocations), canonical shared data storage in `UGLOBALS.PAS`
(including full 4-byte pointers and explicit save-state/event-threshold overlay
helpers), sharing `UUI.GraphicsColourFlag` with `UIMAGE` so CGA fallback uses
`LOGO.004`/`OTCGA.PCL`, preserving both ornament/banner crop rectangles in
`UUI`, and replacing hardcoded Graph far-call inline bytes in `UUI`/`UARRIVAL`
with relocatable `FillPoly` calls (the inline polygon points had been
misidentified as fill-pattern data), and restoring the hunting timer
interrupt installation through `UMem.SetInterruptVector` (previously routed to
the no-op `USound.SoundCommand` stub).
Exact compiler flags, directives, hashes and build commands are recorded in
`pascal/v2.0/COMPILER_SETTINGS.md`.

## 2026-12-21 verification status

`tools/verify_module_bytes.py --v20` compares the rebuilt v2.0 executable
against `re/oregon_unpacked.bin` with the v2.0 module bases and masks only
link/data addresses.

The 2026-12-21 rebuild (BUILD.BAT /ASM) has:

- `USAVE` back to the original `0x2c5` bytes: the save record is copied
  directly from `DS:0x1588`, matching the original `Move` at `0x0cdb0:0x266`.
- `USETUP` back to the original `0x22bb` bytes: the load path copies directly
  to `DS:0x1588`, and the six event thresholds are direct
  `Thresholds[...] := ...` stores instead of `SetThreshold` calls.
- `OREGON.PAS` now uses `UUI` before `UIMAGE`, restoring the original module
  order (`UUI` at `0x10490`, `UIMAGE` at `0x14c60`, `UFONT` at `0x150c0`).

Remaining v2.0 differences:

| item | status |
|---|---|
| `OREGONTRAIL` | exact `0x319` |
| `UGLOBALS` | **0 bytes of code**; `InitData`/`InitGlobals` removed, values emitted as static constants |
| `SYSTEM` | one DS-offset data table difference at `+0xb79` |
| DATA | base is now the original `0x22310`; initialized bytes are duplicated after the unit constants |

The initialized DS image is currently emitted twice: once by the unit-local
typed constants and once by the packed `UGLOBALS` constant block. See the
global-block-first plan below; the v2.1 ledger in
`re/v21_data_layout_status.md` remains the reference for the per-offset
mapping.

## 2026-12-21: UGLOBALS static-initialization migration

`UGLOBALS.PAS` no longer has `InitData`, `InitGlobals`, `StateBuffer`,
`PackState`, `UnpackState`, or `SetThreshold`.

- All `G_XXXX` globals below `DS:0x1400` are now typed constants emitted
  directly from the original initialized DS image, tiled at their target
  offsets.
- Globals at/above `DS:0x1400` are packed BSS declarations, with the same
  odd-offset `_hi` padding trick used for v2.1.
- `UGLOBALS` now emits **0 bytes of code**.

Result with `BUILD.BAT /ASM` and `--v20`:

- `OREGONTRAIL` is back to the original `0x319` bytes and verifies **793/793**.
- DATA now links at the original `0x22310`.
- Every game module is byte-identical modulo link/data addresses.
- `SYSTEM` still has its `+0xB79` DS data-table difference.

The initialized bytes are now duplicated: the `UGLOBALS` const block lands
after the units' own typed constants, so the flat image is `0x25AA0` instead
of `0x23830` and DATA `0..0x1400` still differs. The next step is the
global-block-first absorption described below.

### Next data step: absorb unit constants into the global block

Unlike v2.1, the v2.0 image's DS offset `0x0000` already contains the shared
global block (`G_0000`..: `46 00 d4 00 1f 00 aa ...`). The v2.0 unit typed
constants therefore belong *after* that block, not before it.

The current build emits the unit constants first, so the global block starts
at DATA+`0x0CF6`. The correct v2.0 direction is therefore the reverse of the
v2.1 migration: keep the single global constant block, expose named slices at
the unit constants' target offsets, and replace the unit-local typed
constants with absolute aliases into those slices. That removes the duplicate
initialized data and should move the global block to DATA+`0x0000`.

## 2026-12-21: UUI constant absorption pilot

The UUI public/private typed constants are now absolute aliases into the
global constant block instead of separate initialized data:

- `PressSpace`, `PanelDefaultOn/Off`, `MonthNames`, `DefaultHighScores`,
  `ResourceNames`, `DaysInMonth`, `LocationNames`, `TempTable`, `NoteFreq`,
  `TombstonePoly`, and the weather/health/pace/ration/illness name tables.
- `UGLOBALS` was split at the corresponding target offsets
  (`0x66C`, `0x750`, `0x804`, `0x88A`, `0x896`, `0xB30`, `0xC50`, `0xC70`,
  `0xC88`, `0xCF6`, `0xD22`, `0xD44`, `0xD66`) so the aliases have symbols at
  the exact original DS addresses.

Result:

- every module still verifies byte-identical modulo link/data addresses;
- the flat image shrank from `0x25AA0` to `0x254E0`;
- the initialized global block moved from DATA+`0x0CF6` to DATA+`0x0738`.

The block still needs to move to DATA+`0x0000`. The remaining duplicate
initialized data belongs to `UTRAVEL`, `URIVER`, `UHUNT`, `UARRIVAL`,
`USETUP`, and `UOPTIONS`; absorbing those constant blocks the same way will
move the global block to the start and make the initialized DATA image match.

### Key data finding: UPCX.CDATA is the original DS image

The exact `0x1400`-byte initialized DS image already exists as
`pcx_toolkit/UPCX.PAS` `CDATA: array[0..$13FF] of Byte`. In the current build
it is the block at DATA+`0x0738` whose first `0x1400` bytes match
`re/oregon_unpacked.bin` perfectly.

`UGLOBALS` currently emits a second copy at DATA+`0x1D82`, and the remaining
unit constants emit further copies before `CDATA`. The shortest path to an
exact initialized image is therefore to make `UPCX.CDATA` the first/only
initialized block and turn both the unit constants and the `UGLOBALS` slices
into aliases into it, rather than maintaining a separate global constant
block.

## 2026-12-21: UPCX.CDATA becomes the canonical initialized block

The global constant tiling moved out of `UGLOBALS` and into
`pcx_toolkit/UPCX.PAS`:

- `{$A-}` keeps the split constant declarations at exact offsets.
- The split slices are exported as `G_XXXX` constants in the UPCX interface.
- `CDATA: array[0..$13FF] of Byte absolute G_0000` preserves the library's
  original `CDATA` view over the whole block.
- `UGLOBALS` no longer emits initialized data; it only declares the mutable
  BSS globals at `DS:0x1400+`.
- Game units alias initialized globals directly to `UPCX.G_XXXX`.

Result:

- all modules still verify byte-identical modulo link/data addresses;
- `UPCX` itself remains OK;
- flat image shrank from `0x254E0` to `0x240D0`;
- DATA shrank to `0x5F0A` with a single copy of the `0x1400` DS image.

The canonical `0x1400` block now sits at DATA+`0x0738`. The only remaining
initialized data before it is the private constant block of UTRAVEL, URIVER,
UHUNT, UARRIVAL, USETUP, and the residual UUI data. Absorbing those blocks
will move the canonical image to DATA+`0x0000` and finish the initialized
DATA match.

## 2026-12-21: UTRAVEL/URIVER/UHUNT constants absorbed

The UTRAVEL rect tables, URIVER river tables, and all UHUNT constant tables
now alias slices of `UPCX.CDATA`:

- UTRAVEL: `SceneRects` (`0x0DD0`), `AllRects` (`0x0DB0`), `SmallRects`
  (`0x0E58`)
- URIVER: `AnimRects` (`0x005A`), `RiverInfo` (`0x007A`)
- UHUNT: the facing/velocity/frame/animal/bullet/spawn/region tables
  (`0x0342..0x0680`)

`UPCX` was split at all those target offsets. Result:

- all module code remains byte-identical modulo link/data addresses;
- flat image shrank from `0x240D0` to `0x23C20`;
- the canonical DS image moved to DATA+`0x0280`.

Only the UARRIVAL, USETUP, and residual UUI constant blocks remain before
the canonical image. Absorbing those will place it at DATA+`0x0000`.

## 2026-12-21: UARRIVAL/USETUP/UFONT absorbed; DATA prefix exact

- UARRIVAL's rect/pattern/trade/item/price tables now alias CDATA slices.
- USETUP's suggested names, store X, image rects, and empty save record alias
  CDATA slices.
- UFONT's `VersionChars` aliases the `'1.01'` bytes already present at
  CDATA+`0x0EBA`; `BUILD.BAT` compiles UPCX before UFONT so the dependency is
  available.

Result:

- `DATA+0x0000..0x13FF` is now **byte-identical** to
  `re/oregon_unpacked.bin`.
- The canonical CDATA image starts at DATA+`0x0000`.
- All game modules verify byte-identical modulo link/data addresses.
- Flat image is `0x239A0`; DATA file length is `0x1690`.

The remaining `0x290` file bytes after `DS:0x1400` are duplicate linked
library data (font/Graph tables) emitted by the prebuilt library units.
`SYSTEM` still differs at `+0xB79`, where its runtime table points into that
post-`0x1400` area. Removing the duplicate library data is the remaining
step for full-file parity; the initialized DS image itself now matches.

## 2026-12-21: exact TPC load-image size and full DATA match

Trimmed the `UPCX` constant tiling at `DS:0x117A`; the remaining
`0x117A..0x13FF` range is supplied by the linked `GRAPH`/`CRT`/`SYSTEM`
units, whose data now lands exactly where the original image has it.

Result:

- flat image size is exactly `0x23710`, the original TPC load image
  (`0x22310` code + `0x1400` initialized data);
- `DATA+0x0000..0x13FF` is byte-identical;
- `SYSTEM` now verifies `6345/6345` — its `+0xB79` table resolved;
- every game and linked module verifies byte-identical modulo link/data
  addresses;
- only `UGLOBALS` remains as a zero-code reconstruction-only unit.

The reference `re/oregon_unpacked.bin` is `0x23830` because it also contains
the `0x120`-byte relocated LZEXE stub after the load image. The reconstructed
load image itself is complete at `0x23710`.

## 2026-12-21: BSS base fixed by unit link order

Moving `UGlobals` to the **end** of `OREGON.PAS`'s `uses` clause changes the
unit link order so the `UGLOBALS` BSS block is allocated first:

```text
G_1400: DS:0x4E66 -> DS:0x1400
G_1520: DS:0x4F86 -> DS:0x1520
```

This confirms the link/BSS addresses depend on source unit order, not just
the declarations. Raw flat-image differences dropped from `4901` to `1473`
while all modules still verify byte-identical modulo link/data addresses.

The remaining diffs are far-call/function-offset link values that the module
verifier masks; the modular code and initialized data are exact.

## 2026-12-21: BSS layout and the UPCX BDATA base

The unmasked flat-image difference started at **1473 bytes**, concentrated in
`GRAPH` (788), `UPCX` (412), `CRT` (146) and `SYSTEM` (12).

The v2.0 BSS blocks are sequential, not a single shared buffer:

```text
0x1400  game globals (UGLOBALS)
...     UFONT private U array
0x250C  UPCX BDATA
0x375C  Graph
0x3940  Crt
0x3954  System
0x3BA0  end of BSS (original stack SS=0x25EB)
```

The `UPCXASM.ASM` reconstruction had copied the toolkit's original
`BDATA + 110Ch` / `+ 19B8h`-style references, but those were relative to a
`BDATA` base of `DS:0x1400` in the toolkit's own data layout.  In the game
`BDATA` is at `DS:0x250C`, so the references were `0x110C` too high.
Rebasing every `BDATA + n` reference by `-0x110C` and shrinking `BDATA` from
`0x2C00` to `0x1250` made the whole BSS layout match (`DATA 0x3B9C`,
`STACK 0x25EB`, `FONTHANDLE 0x1798`, `GRAPHGETMEMPTR 0x375C`).  The unmasked
difference dropped from 1473 to 92 bytes.

## 2026-12-21: v2.0 byte-identical (0 unmasked bytes)

The remaining 92 bytes were three source-level classes:

1. **Misplaced `UPCX` constant aliases.**  The `G_XXXX` names had been
   assigned from the v2.1 data map, not the v2.0 map.  The v2.0 constants
   are at `0x007A` (`HunterFrames`), `0x013A` (`AnimalInitial`),
   `0x01C2` (`AnimalFrames`), `0x0364` (`RegionChoices`), `0x0382`
   (`BulletOffsets`), `0x03A2` (`SpawnTable`), `0x050C` (`ItemSuffix`) and
   `0x0664` (`PressSpaceText`).  Splitting the `UPCX` byte blobs at those
   boundaries and repointing the aliases fixed the DS-relative operands.

2. **`Move` vs assignment.**  The original source used record and string
   assignments, not `Move`.  TP 5.0 compiles a record assignment to the
   simple forward copy (`SYSTEM:0x025D`) and a string assignment to the
   length-clamped copy (`SYSTEM:0x064E`); an explicit `Move` always uses the
   overlap-safe variant (`SYSTEM:0x17F7`).  Replacing the reconstructed
   `Move` calls with typed assignments (`Records[I] := Records[I+1]`,
   `FamilyNames[J] := Answer`, etc.) fixed all 36 `Move` bytes.  This also
   works for `UHUNT`'s six-byte region choice via a small record type, and
   for `UARRIVAL`'s empty score record.

3. **`DrawImage` rectangle type.**  `UIMAGE.DrawImage` must take a typed
   `var ClipRect: TClipRect` and do `Rect := ClipRect`; the untyped
   parameter plus `Move(ClipRect, Rect, 8)` produced the overlap-safe call.
   A variant record keeps the `A/B/C/D` and `X/Y/W/H` field spellings used by
   the different units on one 8-byte layout.  `UUI` keeps its interface
   `DrawRect`/`BannerRect` arrays and uses typed absolute aliases for the
   three `DrawImage` calls.

Two more small source fixes completed the image: `OREGON.PAS` calls
`UUI.ReadInput` (not `ReadChoice`), and `USETUP` uses `UUI.RandomInt(10)`
and the original `TongueParts`/`AxleParts` initialization order.

Result with both `BUILD.BAT` (prebuilt TPU/OBJ) and `BUILD.BAT /ASM`:

```text
flat image size 0x23710
unmasked differing bytes: 0
load-image sha256 fa5b0814ac7a593d08b04bece1e19b69aea6188642770ee436d88d509d474cde
```

The reference `re/oregon_unpacked.bin` is `0x23830`; its first `0x23710`
bytes are exactly the rebuilt load image, and the trailing `0x120` bytes are
the relocated LZEXE stub.  No masking or post-link transform is used.

`STUB/UIMAGE.PAS` is the isolated interface-only bootstrap stub (it was
previously staged as `UIMSTUB.PAS` in the source root).  Its interface must
mirror the real `UIMAGE.PAS` exactly; the two-pass `UUI`/`UIMAGE` bootstrap
fails with a unit-version mismatch otherwise.  The build compiles the stub
into `OUT` with `/B /E`, so the real `UIMAGE.PAS` is never renamed or
overwritten.

## 2026-12-22: UINIT replaces the UGLOBALS/UD split

The shared data unit is now `UINIT.PAS`.  It works like the original
`UGLOBALS.PAS` (one unit, one contiguous declaration block) but every
identifier is the semantic name of the memory it maps to: `SoundFlag`,
`HighScores`, `SaveName`, `ImageHandle`, and so on, with pads named
`Pad_<offset>`.  Declarations remain in the verified `DS:0x1400..0x189E`
order with `{$A-}`, and game units alias to `UInit.<name>`.

This replaces both `UGLOBALS.PAS` and the intermediate `UD00..UD16` data-unit
split.  A fresh build from the repository sources is byte-identical:

```text
v2.0 OREGON.EXE sha256
d76bc10ef8f138fb20b086553827ae076441dc18fc10d411aa9e8d27cb465585
```

Every `UINIT` symbol was checked against `re/v20_unit_vars.tsv` through
`OREGON.MAP`: all 115 declarations land at their documented offsets.
