# v2.0 DATA/BSS layout reconstruction

This is the first-pass reconstruction of the v2.0 shared-data layout, built
from the surviving evidence rather than from an original symbol table.

## Inputs

| Input | Use |
|---|---|
| `pascal/v2.0/UGLOBALS.PAS` | canonical v2.0 store order and exact store sizes |
| `pascal/v2.0/*.PAS` | `absolute UGlobals.G_XXXX` aliases: candidate names/types/units |
| `re/v21_unit_vars.tsv` | v2.1 owner/name/type table |
| `re/v21_global_map.tsv` | v2.0 offset -> v2.1 offset mapping |

## Generated table

Owner/name/type come from the v2.0 aliases first; the v2.1 table is used as a
cross-check (and as the only source where v2.0 has no alias). This keeps the
table v2.0-centric while still using the verified v2.1 layout as evidence.

`re/v20_unit_vars.tsv` has one row per v2.0 store:

```text
off     size  owner     name           type      init  source      notes
0x1400  0x004 UHUNT     HunterImage    Pointer   BSS   v21-offset
0x1410  0x001 UTRAVEL   SoundFlag      Byte      BSS   v21-offset  aliases: ...
0x1520  0x001 UTRAVEL   QuitRequested  Byte      BSS   v21-offset  aliases: ...
```

Regenerate with:

```sh
python3 tools/reconstruct_v20_layout.py
```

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
0x1554  0x002  OREGON  Choice  Word  v20-alias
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

1. **Verify the table against the v2.0 build.** The owner/type rows are
   inferred for the 20 name-matched stores and the one alias-only store.
   Rebuild and compare the DS image against `re/oregon_unpacked.bin`.
2. **Resolve shared ownership.** For each ambiguous store, decide which unit
   owns the storage and which units use a qualified reference or an
   `absolute` alias.
3. **Reconstruct link/declaration order.** The `G_XXXX` order gives the
   desired DS order; TP5's link order and per-unit declaration order must be
   arranged to reproduce it.
4. **Test cross-unit `absolute`.** Confirm TP5 accepts
   `Name: Type absolute Unit.Var` and how it affects data allocation.
5. **Move one unit at a time.** After each move, verify the DS image and the
   byte-identical load image before continuing.

## Why this is a useful first step

The reconstructed table gives a complete, contiguous, zero-unknown v2.0
layout with exact offsets and sizes. It does not yet prove original
ownership for every store, but it turns the move into a verification problem:
each owner/type decision can be checked against the reference DS image and
the byte-identical build.
