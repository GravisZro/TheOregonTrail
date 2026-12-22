# v2.0 DATA/BSS layout reconstruction

This is the first-pass reconstruction of the v2.0 shared-data layout, built
from the surviving evidence rather than from an original symbol table.

## Inputs

| Input | Use |
|---|---|
| `pascal/v2.0/UINIT.PAS` | canonical v2.0 store order, sizes, and semantic names |
| `pascal/v2.0/*.PAS` | `absolute UInit.<name>` aliases: candidate names/types/units |
| `re/v21_unit_vars.tsv` | v2.1 owner/name/type table |
| `re/v21_global_map.tsv` | v2.0 offset -> v2.1 offset mapping |

## Generated table

Owner/name/type come from the v2.0 aliases first; the v2.1 table is used as a
cross-check (and as the only source where v2.0 has no alias). This keeps the
table v2.0-centric while still using the verified v2.1 layout as evidence.

`re/v20_unit_vars.tsv` has one row per v2.0 store:

```text
store   off     size  owner     name           type      init  source
G_1400  0x1400  0x004 UHUNT     HunterImage    Pointer   BSS   v20-alias+v21-offset
G_1410  0x1410  0x001 UUI       SoundFlag      Byte      BSS   v20-alias+v21-offset
G_1520  0x1520  0x001 OREGON    QuitRequested  Byte      BSS   v20-alias+v21-offset
```

Regenerate with:

```sh
python3 tools/reconstruct_v20_layout.py
```

## Verification

The table was checked against a real v2.0 build map produced by
`TPC OREGON.PAS /GP`:

```sh
python3 tools/verify_v20_layout.py /path/to/OREGON.MAP
```

Result:

```text
table: 99 G_ stores
map:   99 G_ stores at or above 0x1400
offset mismatches: 0
missing from map: 0
extra in map: 0
range: 0x1400..0x189e
gaps/overlaps: 0
PASS
```

So every `G_XXXX` store is at the expected v2.0 offset and the range is
contiguous. The remaining uncertainty is owner/type inference, not the
offset layout.

## Coverage

| Source | Rows |
|---|---:|
| `v20-alias+v21-offset` (v2.0 alias, direct offset cross-check) | 78 |
| `v20-alias+v21-name` (v2.0 alias, name cross-check) | 20 |
| `v20-alias` (v2.0 alias only; no v2.1 match) | 1 |
| `padding` (explicit `Pad_XXXX` stores) | 16 |
| `unknown` | 0 |
| **Total** | **115** |

The table is contiguous from `0x1400` to `0x189E` with no gaps or overlaps.
All UGLOBALS stores are BSS; the initialized v2.0 DS prefix is
`0x0000..0x13FF` (`src/pascal/ds.cpp`).

The only alias-only row is:

```text
G_1554  0x1554  0x002  OREGON  Choice  Word  v20-alias
```

v2.1 has no equivalent store, so the v2.0 alias is the best available owner.

## Important caveat: v2.1 sizes are block sizes

`re/v21_unit_vars.tsv` often records a block size rather than the variable
size. For example, v2.1 `QuitRequested` is a 1-byte `Byte` but its row spans
`0x17` bytes, including the following padding/other stores. The v2.0 table
uses the exact `UGLOBALS` store size, so size differences in the `notes`
column are expected and are not errors.

## Overlays that must be preserved

These stores are intentionally shared by different types or ranges:

| Offset | Aliases | Note |
|---|---|---|
| `0x1588` | `Occupation: Byte`; `CurrentSaveRecord: TSaveRecord` | The save record overlays `0x1588..0x1616`, spanning many following stores. |
| `0x1589` | `PartyNames`; `FamilyNames`; `LeaderName` | 55-byte block, also inside `CurrentSaveRecord`. |
| `0x161A` | `EventThreshold`; `Thresholds` | 90-byte `array[0..14] of Real`. |
| `0x1586` | `WaitAbortFlag`; `AbortFlag`; `PartyAbort` | Same 1-byte abort flag. |
| `0x179C` | `ArchiveFileName`; `CurrentArchiveName` | Same 256-byte string. |
| `0x1410` | `SoundFlag`; `SoundEnabled` | Same byte, `Byte` vs `Boolean` alias. |
| `0x1520` | `QuitRequested`; `GameQuitFlag` | Same byte, `Byte` vs `Boolean` alias. |

The complete alias list for every store is in the `notes` column of
`re/v20_unit_vars.tsv`.

## What is still needed

1. **Verify owner/type rows against the v2.0 build.** The offsets are
   verified, but the owner/type rows are inferred for the 20 name-matched
   stores and the one alias-only store. Rebuild and compare the DS image
   against `re/oregon_unpacked.bin`.
2. **Resolve shared ownership.** For each ambiguous store, decide which unit
   owns the storage and which units use a qualified reference or an
   `absolute` alias.
3. **Reconstruct link/declaration order.** The `G_XXXX` order gives the
   desired DS order. TP5 lays unit data blocks out in the reverse of the main
   program's `uses` order, so the target block order can be produced by
   reversing the `uses` list or controlling the link order.
4. **Move one unit at a time.** After each move, verify the DS image and the
   byte-identical load image before continuing.

TP5 cross-unit `absolute` is confirmed: `Name: Type absolute Unit.Var` is
accepted, the alias unit allocates 0 bytes of data, and the alias reads/writes
the owning unit's store. See `re/tp5/README.md` for the controlled
experiments.

A first real move (the four UHUNT image pointers) preserved every data offset
but changed the code segment order because `UHUNT` had to move in the main
program's `uses` list.  The resulting executable was not byte-identical.  The
data/code order coupling is now the blocking issue for the actual move.

TP5's loader keeps two unit lists: `DS:0x18D0` (walked by the data-layout
routine at `CS:0x772A`) and `DS:0x18CE` (a second list updated alongside it).
The v2.0 map already has different code and data orders, so the two lists can
carry different orders.  The remaining RE target is the insertion logic at
`CS:0x0B75`/`0x0BBB`; if code and data are fed from different traversals, a
data-only reorder is possible.

A data-order unit (`UDataOrd`) referencing the UHUNT interface pointers
preserved every data offset and kept UHUNT after URIVER in code order, but
the unit's own 0x5D-byte code segment shifted all later code.

A controlled split-unit experiment resolved this: a code unit (procedures,
0 data) and a data unit (variables, 0 code) can be placed in different parts
of the main `uses` list.  The data units have no code, so they do not shift
the code segments; the code units have no data, so they do not shift the data
blocks.  Code and data order are therefore independently controllable:

```text
uses <code units in reverse desired code order>,
     <data units in reverse desired data order>;
```

The real v2.0 UHUNT was split this way (`UHUNTD` data unit, `UHUNT` code
unit, four `G_1400..G_140C` stores removed from UGLOBALS).  The code order
was unchanged, the data offsets were unchanged, and `OREGON.EXE` was
**byte-identical** to the reference.  The split is now applied in
`pascal/v2.0/` and built by `BUILD.BAT`; this is the path to removing
`UGLOBALS` without changing either layout.

The split was later collapsed back into a single shared unit, `UINIT.PAS`,
which works like the original `UGLOBALS` but names every variable for the
memory it maps to (`SoundFlag`, `HighScores`, `SaveName`, `Pad_1414`, ...).
It keeps the original `0x1400..0x189E` declaration order, uses `{$A-}`, and
carries 0 bytes of code.  `UTypes.PAS` supplies the shared record types.

`UINIT` is placed after the libraries but before the game code units in the
main `uses` list.  All 115 declarations land at their documented offsets and
the resulting `OREGON.EXE` is byte-identical to the pre-split build
(sha256 `d76bc10e...` uncompressed; LZEXE-compressed form matches the original modulo the DOS memory-request header fields).

## Why this is a useful first step

The reconstructed table gives a complete, contiguous, zero-unknown v2.0
layout with exact offsets and sizes. It does not yet prove original
ownership for every store, but it turns the move into a verification problem:
each owner/type decision can be checked against the reference DS image and
the byte-identical build.

## Review queue: owner/type inference

These rows have verified offsets but their owner/name/type is
inferred from a v2.0 alias and cross-checked by name, or has no
v2.1 counterpart. They are the remaining manual decisions.

| Store | Off | Owner | Name | Type | Source | v2.1 note |
|---|---:|---|---|---|---|---|
| `G_140C` | `0x140c` | UHUNT | `SuppliesImage` | `Pointer` | `v20-alias+v21-name` |  |
| `G_1416` | `0x1416` | UUI | `InputResult` | `Word` | `v20-alias+v21-name` | v21 owner USETUP; v21 name KeyState; v21 block 0x4; aliases: KeyState:Word (USETUP), InputResult:Word (UUI) |
| `G_151C` | `0x151c` | UUI | `SavedExitProc` | `Pointer` | `v20-alias+v21-name` |  |
| `G_1554` | `0x1554` | OREGON | `Choice` | `Word` | `v20-alias` |  |
| `G_1558` | `0x1558` | UUI | `SettingsName` | `string[12]` | `v20-alias+v21-name` | v21 block 0x10e; aliases: StatusText:string[12] (OREGON), SettingsName:string[12] (UUI) |
| `G_1589` | `0x1589` | UUI | `PartyNames` | `array[0..4] of string[10]` | `v20-alias+v21-name` | v21 owner UTRAVEL; aliases: LeaderName:string[10] (UARRIVAL), FamilyNames:array[0..4] of string[10] (USETUP), PartyNames:array[0..4] of string[10] (UTRAVEL), PartyNames:array[0..4] of string[10] (UUI) |
| `G_15DE` | `0x15de` | UUI | `PartyStatus` | `array[0..4] of Byte` | `v20-alias+v21-name` | v21 owner UTRAVEL; v21 name PartyIllness; aliases: Byte15DE:array[0..4] of Byte (USETUP), PartyIllness:array[0..4] of Byte (UTRAVEL), PartyStatus:array[0..4] of Byte (UUI) |
| `G_15E3` | `0x15e3` | UUI | `PartyDays` | `array[0..4] of Byte` | `v20-alias+v21-name` | v21 owner UTRAVEL; v21 name PartyIllnessDays; aliases: Byte15E3:array[0..4] of Byte (USETUP), PartyIllnessDays:array[0..4] of Byte (UTRAVEL), PartyDays:array[0..4] of Byte (UUI) |
| `G_15F8` | `0x15f8` | UTRAVEL | `VisitedLandmarks` | `array[0..17] of Byte` | `v20-alias+v21-name` | aliases: Byte15F8:array[0..17] of Byte (USETUP), VisitedLandmarks:array[0..17] of Byte (UTRAVEL) |
| `G_1674` | `0x1674` | UUI | `HighScores` | `TScoreTable` | `v20-alias+v21-name` | v21 owner UARRIVAL; aliases: HighScores:TScoreTable (UARRIVAL), CurrentHighScores:TScoreTable (UOPTIONS), HighScores:TScoreTable (UUI) |
| `G_172A` | `0x172a` | UUI | `SickCount` | `Byte` | `v20-alias+v21-name` | v21 owner UTRAVEL; v21 name IllnessCount; aliases: IllnessCount:Byte (UTRAVEL), SickCount:Byte (UUI) |
| `G_1732` | `0x1732` | UUI | `WeatherChanged` | `Word` | `v20-alias+v21-name` |  |
| `G_1734` | `0x1734` | UUI | `WeatherFactor1` | `Real` | `v20-alias+v21-name` |  |
| `G_173A` | `0x173a` | UUI | `WeatherFactor2` | `Real` | `v20-alias+v21-name` |  |
| `G_1792` | `0x1792` | UUI | `TextCursorX` | `Word` | `v20-alias+v21-name` |  |
| `G_1794` | `0x1794` | UUI | `TextCursorY` | `Word` | `v20-alias+v21-name` |  |
| `G_1796` | `0x1796` | UUI | `SoundKey` | `Byte` | `v20-alias+v21-name` | v21 owner USETUP; v21 name InputChar; v21 block 0x2; aliases: InputChar:Byte (USETUP), SoundKey:Byte (UUI) |
| `G_1798` | `0x1798` | UUI | `FontHandle` | `Integer` | `v20-alias+v21-name` |  |
| `G_179A` | `0x179a` | UUI | `GraphicsColourFlag` | `Byte` | `v20-alias+v21-name` | v21 owner UTRAVEL |
| `G_179C` | `0x179c` | UIMAGE | `ArchiveFileName` | `string` | `v20-alias+v21-name` | v21 owner UTRAVEL; v21 name CurrentArchiveName; v21 block 0xfe; aliases: ArchiveFileName:string (UIMAGE), CurrentArchiveName:string (UTRAVEL) |
| `G_189C` | `0x189c` | UIMAGE | `ImageHandle` | `Word` | `v20-alias+v21-name` | v21 block 0x0 |

## Candidate unit-block segmentation

`re/v20_unit_blocks.tsv` is an inferred segmentation of the contiguous
UGLOBALS range into the smallest sequence of contiguous blocks whose owner
aliases every store in the block.  The objective also penalises assigning a
store to a non-preferred owner, so the result is more plausible than a pure
minimum-block split.

Regenerate with:

```sh
python3 tools/segment_v20_blocks.py
```

The result has 23 blocks:

```text
0x1400-0x1410 UHUNT
0x1410-0x151a UUI
0x151a-0x151c UARRIVAL
0x151c-0x1552 UUI
0x1552-0x1554 UTRAVEL
0x1554-0x1558 OREGON
0x1558-0x1570 UUI
0x1570-0x1574 UARRIVAL
0x1574-0x1587 UUI
0x1587-0x1588 UTRAVEL
0x1588-0x1589 UARRIVAL
0x1589-0x15f8 UUI
0x15f8-0x160f UTRAVEL
0x160f-0x1611 UARRIVAL
0x1611-0x1617 UUI
0x1617-0x1674 UTRAVEL
0x1674-0x1728 UUI
0x1728-0x172a UTRAVEL
0x172a-0x1740 UUI
0x1740-0x177a UTRAVEL
0x177a-0x178a UARRIVAL
0x178a-0x179c UUI
0x179c-0x189e UIMAGE
```

This is a hypothesis, not proof.  The DP can choose any owner that aliases
every store in a run; the largest blocks (`0x1589-0x15f8`, `0x1410-0x151a`,
`0x1674-0x1728`) are the most likely to split once the original declaration
order is known.  It is still useful as a candidate `uses`/link order and as a
checklist for the owner review queue.


## Current state (2026-12-22)

`UINIT.PAS` replaces both `UGLOBALS.PAS` and the intermediate `UD00..UD16`
data units.  A clean build from `pascal/v2.0/` is byte-identical to the
reference, and every `UINIT` symbol was checked against `re/v20_unit_vars.tsv`
through `OREGON.MAP` with zero missing or mismatched offsets.
