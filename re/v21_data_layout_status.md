# v2.1 DATA segment reconstruction ledger

Rule: a declaration is **LOCKED** once its `DATA+offset` content has been
verified byte-identical against `re/oregon_v21_unpacked.bin`. Locked
declarations are never moved/edited again. Only declarations in the current
(PENDING) unit are reordered/inserted.

Addresses below are `DATA`-relative; DATA base must be `0x23480` in the final
image (`DS=0x3358`).

## LOCKED (verified byte-identical, `DATA+0x0000..0x0663`)

| range | unit | contents |
|---|---|---|
| `0x0000..0x0031` | UTRAVEL | BaseWord0/2/4, FillPattern, SceneTable, ShowSuppliesFlag |
| `0x0032..0x0079` | URIVER | RiverInfo, AnimRects |
| `0x007A..0x03C5` | UHUNT | HunterFrames, AnimalInitial, AnimalFrames, Facing/DirectionVelocity, RegionChoices, BulletOffsets, SpawnTable |
| `0x03C6..0x05F9` | UARRIVAL | EmptyScore, KeyWaitText, ShowSuppliesFlag, ItemNames, ItemSuffix, AnimRects, AnimRectsTail, WaveX/Y, PatternB/A |
| `0x05FA..0x0637` | USETUP (early) | SuggestedNames, StoreX=75 |
| `0x0638..0x0663` | UOPTIONS | PositionPrompt + pad/flag |

Locked cross-unit moves already applied:
- UTRAVEL SceneRects/AllRects/SmallRects -> UIMAGE (aliased)
- UHUNT SuppliesRect -> UIMAGE (aliased)
- UARRIVAL TradeRect1..4, BasePrices -> UIMAGE (qualified)
- USETUP ImageRects -> UIMAGE (aliased)
- KeyWaitText/EmptyScore/PositionPrompt -> writable typed-const overlays

Do not reorder or edit any declaration contributing to the locked ranges.

## IN PROGRESS (UUI)

Tiled and verified by `data_placement.py` / `data_order_fix.py`:
PressSpace 0x664, LocationPrompt 0x684, MonthNames 0x6CC,
DefaultHighScores 0x750, ResourceNames 0x804, LocationNames 0x896.
Remaining: 1-byte alignment at 0x889 (TP word-aligns LocationNames, shifting
the 13-byte gap to 0x88A); then 0xB30..0xD17.

## PENDING (current unit: UUI, starts at `DATA+0x0664`)

Target order and sizes from the image:

| offset | size | item | source status |
|---|---:|---|---|
| `0x0664` | 28 | PressSpace (string[27]) | const; moving to first already puts it at `+0x665` |
| `0x0680` | 0x48 | LocationPrompt + `0x069C` shared-global block | currently UGLOBALS; needs writable typed consts in UUI |
| `0x06CC` | 132 | MonthNames | const |
| `0x0750` | 180 | DefaultHighScores | currently UGLOBALS (`G_0750`); needs writable typed const in UUI |
| `0x0804` | 133 | ResourceNames | const |
| `0x0889` | 13 | (unmodeled/gap) | identify |
| `0x0896` | 666 | LocationNames | const |
| ... | ... | ... | continue to `0x0D17` |

Next: insert the `0x0680` and `0x0750` shared-global blocks (writable typed
consts, from the image) in the above order, then order
`MonthNames -> ResourceNames -> LocationNames`. Rebuild and check each
`DATA+offset`; lock items as they match and move on.

## Then

- USETUP late `ImageRects` must land at `DATA+0x0D18` (currently blocked by the
  UUI block length; `ImageRects[5]` shares 8 bytes with `SceneRects[0]`).
- Remaining units / library data through `0x157F`.
