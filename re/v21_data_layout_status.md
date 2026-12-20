# v2.1 DATA segment reconstruction ledger

Rule: a declaration is **LOCKED** once its `DATA+offset` content has been
verified byte-identical against `re/oregon_v21_unpacked.bin`. Locked
declarations are never moved/edited again. Only declarations in the current
(PENDING) unit are reordered/inserted.

Addresses below are `DATA`-relative; DATA base must be `0x23480` in the final
image (`DS=0x3358`).

## LOCKED (verified byte-identical, `DATA+0x0000..0x0D17`)

| range | unit | contents |
|---|---|---|
| `0x0000..0x0031` | UTRAVEL | BaseWord0/2/4, FillPattern, SceneTable, ShowSuppliesFlag |
| `0x0032..0x0079` | URIVER | RiverInfo, AnimRects |
| `0x007A..0x03C5` | UHUNT | HunterFrames, AnimalInitial, AnimalFrames, Facing/DirectionVelocity, RegionChoices, BulletOffsets, SpawnTable |
| `0x03C6..0x05F9` | UARRIVAL | EmptyScore, KeyWaitText, ShowSuppliesFlag, ItemNames, ItemSuffix, AnimRects, AnimRectsTail, WaveX/Y, PatternB/A |
| `0x05FA..0x0637` | USETUP (early) | SuggestedNames, StoreX=75 |
| `0x0638..0x0663` | UOPTIONS | PositionPrompt + pad/flag; `PanelDefaultOn/Off` = `0x0662/0x0663` |
| `0x0664..0x0D17` | **UUI** | PressSpace, prompt/layout, MonthNames, DefaultHighScores, ResourceNames, DaysInMonth, Landmarks, TempTable, NoteFreq, DrawRect, TombstonePoly, BannerRect, Weather/Health/Pace/Ration/Illness names |

UUI data is complete: the built DATA prefix `0x0000..0x0D17` is byte-identical to
the image. First mismatch is at `0x0D4C` (a later USETUP block).

Locked cross-unit moves already applied:
- UTRAVEL SceneRects/AllRects/SmallRects -> UIMAGE (aliased)
- UHUNT SuppliesRect -> UIMAGE (aliased)
- UARRIVAL TradeRect1..4, BasePrices -> UIMAGE (qualified)
- USETUP ImageRects -> UIMAGE (aliased)
- KeyWaitText/EmptyScore/PositionPrompt -> writable typed-const overlays

Do not reorder or edit any declaration contributing to the locked ranges.

## UUI final order (LOCKED, `0x0664..0x0D17`)

| offset | size | item |
|---|---:|---|
| `0x0664` | 28 | `PressSpace: string[27]` |
| `0x0680` | 72 | `LocGlobals` = prompt + frame words + 6-entry layout + Real |
| `0x06CC` | 132 | `MonthNames` |
| `0x0750` | 180 | `DefaultHighScoresInit` |
| `0x0804` | 133 | `ResourceNames` |
| `0x088A` | 12 | `DaysInMonth` (`0x0889` pad from word alignment) |
| `0x0896` | 666 | `LocationNames: array[0..17] of TLandmarkRec` |
| `0x0B30` | 144 | `TempTable: array[0..5,1..24] of Byte` |
| `0x0BC0` | 24 | `NoteFreq` |
| `0x0BD8` | 8 | `DrawRectInit` |
| `0x0BE0` | 16 | `TombstonePoly` |
| `0x0BF0` | 8 | `BannerRectInit` |
| `0x0BF8` | 110 | `WeatherNames` |
| `0x0C66` | 44 | `HealthNames` |
| `0x0C92` | 33 | `PaceNames` |
| `0x0CB4` | 33 | `RationNames` (`0x0CB3` pad) |
| `0x0CD6` | 66 | `IllnessNames` (`0x0CD5` pad) |

`PanelDefaultOn/Off` alias `DS:0x0662/0x0663` (not separate typed constants);
the original `SetPanelMode` compiles to `mov al,[0x662]`.

## NEXT

- USETUP late `ImageRects` starts at `DATA+0x0D18`; the built prefix diverges at
  `0x0D4C`. `ImageRects[5]` shares 8 bytes with `SceneRects[0]`.
- Remaining units / library data through `0x157F`.

## Discoveries (DATA tables, 2026-12-19)

### `0x0896` is `TLandmark`, not a string array
`UTRAVEL.Landmarks` and `UUI.LocationNames` are the **same storage** (`DS:0x0896`,
map symbol `235D:0896 LOCATIONNAMES`). It is an array of `TLandmark` (stride
`0x25` = 37: `Name: string[27]` = 28 bytes + `Field0/NextLandmark/Distance/
MapX/MapY` = 9 bytes). `LocationNames[Index]` is `Landmarks[Index].Name`, the
first field of the struct — not a parallel `string[36]` array. Next landmark
name begins at `0x08BB` (`0x896 + 0x25`).

### `0x0B30..0x0BF7`
- `0x0B30..0x0BBF` (`0x90` bytes): **`TempTable[0..5,1..24]`**, the climate
  temperature table (6 rows x 24 columns). Read by `UUI 0x10420:2C80`
  and `:2CD0`:
  `mov al, byte ptr [di + 0xB2F]` with
  `di = ClimateZone*24 + (Month*2-1)` (or `Month*2`). The base shows as
  `0xB2F` because the columns are 1-based, so the compiler subtracts 1 from
  a declaration located at `0xB30`. There is no overlap and no dead blob.
  Row 0 is `59,43,63,44,73,56,86,63,95,78,105,78,110,69,108,70,100,72,89,
  60,75,49,64,45`; the earlier 7x24 model's leading `0` was the high byte of
  `Landmarks[17].MapY`.
- `0x0BC0..0x0BD7` (`0x18` bytes): **`NoteFreq[0..11]`**, the 12 chromatic
  semitone frequencies for C7..B7:
  `2093, 2218, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951`.
  Read by `UUI 0x10420:03DC  mov ax, word ptr [di + 0xbc0]`
  (`di = NoteMode << 1`); `PlayNote` halves the frequency per octave step.
  (`src/uui.cpp` `kNoteFreq` is exactly these 12 numbers.)
- `0x0BD8..0x0BDF`: `DrawRect[0..3]` = `(0, 36, 306, 19)`.
- `0x0BE0..0x0BEF`: `TombstonePoly[0..7]` =
  `94, 98, 100, 100, 100, 165, 94, 157` (8 words, starts at `0x0BE0`).
- `0x0BF0..0x0BF7`: `BannerRect[0..3]` = `(0, 0, 306, 29)`.

### Boundaries
- `WeatherNames` starts at `0x0BF8` (`09 "very cold"`), size `0x6E`.
- `HealthNames` starts at `0x0C66`, size `0x2C`.
- `PaceNames 0x0C92`, `RationNames 0x0CB4`, `IllnessNames 0x0CD6` (1-byte
  alignment pads at `0x0CB3`/`0x0CD5`); IllnessNames ends exactly at `0x0D18`.
- `USETUP.ImageRects` late block at `0x0D18`; `ImageRects[5]=(0,0,53,32)`
  shares its 8 bytes with `SceneRects[0]`.

### UUI tiling
Complete: built `DATA+0x0000..0x0D17` is byte-identical. First mismatch is
`0x0D4C` in the next USETUP block.

Investigation dumps: `/tmp/v21_data_tables/` (README.txt + .bin files).

### Cross-references (0xB2F / 0xBC0)
- `DS:0xB30..0xBBF`: **is referenced** via base `0xB2F`:
  `UUI 0x10420:2C80  mov al, byte ptr [di + 0xB2F]` with
  `di = ClimateZone*24 + (Month*2-1)`; likewise `:2CD0` for `Month*2`.
  Because the table's columns are 1-based, the declaration sits at `0xB30`
  while the compiled base is `0xB2F`. The earlier scan for `0xB30` / bytes
  `30 0B` correctly found nothing, which is what hid the reference.
- `DS:0xBC0..0xBF7`: **is referenced**:
  `UUI 0x10420:03DC  mov ax, word ptr [di + 0xbc0]`
  where `di = ss:[parent-0x20E] << 1` and the value at `parent-0x20E` is the
  **`NoteMode` (0..11)**. The 12 words are the note frequencies;
  `DrawRect`, `TombstonePoly`, `BannerRect` follow immediately.

### v2.0 vs v2.1 for the 0xB30 / 0xBC0 regions
- `0xB30..0xBBF`: **identical** in both releases (v2.0 file `0x22E40`,
  v2.1 file `0x23FB0`; 0 differing bytes). This is `TempTable` (6x24
  temperature data); it is live in both (read at base `0xB2F`).
- `0xBC0..0xBF7`: **v2.0 is all zeros** (these were uninitialized vars in
  v2.0, so they are absent from the initialized image). In v2.1 the same
  declaration slots became initialized typed constants (`NoteFreq`,
  `DrawRect`, `TombstonePoly`, `BannerRect`), so the image is populated
  here. Same layout, different initialization — not a layout change.

### `0x889` gap is `DaysInMonth`
```
0x889  00                                   alignment pad
0x88A  1F 1C 1F 1E 1F 1E 1F 1F 1E 1F 1E 1F   31,28,31,30,31,30,31,31,30,31,30,31
0x896  LocationNames / Landmarks
```
The 13-byte `Gap889` is `1 pad + DaysInMonth[1..12]`. `DaysInMonth` is
already declared in UUI; it belongs at `0x88A`, not later in the const list.
Replace the opaque `Gap889` blob with the real `DaysInMonth` constant.

### `0x0684` prompt region (v2.1)
`LocationPrompt` (OREGON) / `ChoicePrompt` (UOPTIONS) is a **short string**
(`0x15` = "What is your choice? ", ends `0x0699`), NOT a 256-byte string.
Real layout:
```
0x0684  15 "What is your choice? "
0x069A  00 00                       pad
0x069C  0000  FrameLeft (shared)
0x069E  00AA  HeaderTop (shared)
0x06A0  0024  ScreenMargin (shared)
0x06A2..0x06C5  six 3-word records:
        (0085,0000,2000) (0084,0000,2000) (0082,0000,0000)
        (0084,0000,2000) (0084,0000,2000) (0084,0000,2000)
0x06C6..0x06CB  6-byte TP Real
0x06CC  MonthNames
```
The six-record table is likely menu-option layout/coordinates (X-like values
133,132,130,132,132,132; attribute 0x2000). Declaring `LocationPrompt` as
`string[21]`/`string[23]` de-overlaps `G_0684`; then `0x69C` and the table sit
at their real offsets.

### Investigation dumps
`/tmp/v21_data_tables/` — regenerated. Only `0B30_unresolved.bin` remains as
a question; the reference image and README (with the full identified tiling)
are kept.

### 0x6A2 table is part of the 0x684 region (not separate)
`0x06A2..0x06C5` lies inside the `0x0684..0x06CB` prompt/layout record
(`0684_prompt_region`). It is the six-entry layout/coordinate table of that
record, so it is not a separate unidentified block. The redundant
`06A2_menu_table.bin` dump was removed.

### 0xBC0 table: IDENTIFIED as `NoteFreq` (music)
This is **not** a code-offset table. The 12 words are speaker frequencies in
Hz, C7..B7:
```
const NoteFreq: array[0..11] of Word =
  (2093, 2218, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951);
```
The earlier `0x082D..0x0F6F` reading was the same bytes interpreted as
little-endian offsets; as decimal frequencies they are the chromatic scale.
`src/uui.cpp` (`kNoteFreq`) independently has exactly these 12 values, and
`PlayNote` halves the value per octave step. Read by `UUI 0x10420:03DC
mov ax,[di+0xbc0]` with `di = NoteMode << 1`.

### 0xB30 is `TempTable` (not dead data)
- 144 bytes = 6 rows x 24 columns of climate temperatures, columns 1..24.
  Read by `GetTemperature`/`TempChangeProb` as `[di+0xB2F]` (see above).
- The previous 7x24 reconstruction was one byte off: its leading `0` was
  `Landmarks[17].MapY`'s high byte, and it ran into `NoteFreq`. With
  `array[0..5,1..24]` the bytes tile exactly: `Landmarks` ends at `0xB2F`,
  `TempTable` is `0xB30..0xBBF`, `NoteFreq` is `0xBC0..0xBD7`.
- Row 0 = 59,43,63,44,73,56,86,63,95,78,105,78,110,69,108,70,100,72,89,
  60,75,49,64,45 gives a plausible zone-0 monthly curve (9..60 after -50).

### Landmark record layout — verified (stride `0x25` = 37)
The 18 landmark records are `TLandmark` at `0x896 + k*0x25`, **name first**.
Proof from code (UTRAVEL, image `0x00000:034E`):
```
mov ax,[0x185f]      ; CurrentLandmark
mov dx,0x25 ; mul dx ; mov di,ax
add di,0x896         ; Landmarks[k]
```
and MapX/MapY are read as `[di+0x8B7]` / `[di+0x8B9]` (record `+0x21`/`+0x23`).

```
+0   Name: string[27]            28 bytes  (length byte + up to 27 chars)
+28  Field0: Byte                 1   daily-mileage factor (20 early, 12 later;
                                       UTRAVEL `DailyMiles := Field0*T*(Pace+2)/2`)
+29  NextLandmark[1..2]: Byte     2   branch targets (fork records have 2)
+31  Distance[1..2]: Byte         2   miles to those targets (0 when unused)
+33  MapX: Word                   2   trail-map x (pixels)
+35  MapY: Word                   2   trail-map y (pixels)
```

Full table (F0 / N1,N2 / D1,D2 / MapX,MapY):
```
 0 0x0896 Independence                  20  1, 0 /102,  0  579,149
 1 0x08BB the Kansas River crossing     20  2, 0 / 83,  0  551,145
 2 0x08E0 the Big Blue River crossing   20  3, 0 /119,  0  535,136
 3 0x0905 Fort Kearney                  20  4, 0 /250,  0  503,134
 4 0x092A Chimney Rock                  20  5, 0 / 86,  0  461,130
 5 0x094F Fort Laramie                  12  6, 0 /190,  0  414,123
 6 0x0974 Independence Rock             12  7, 0 /102,  0  371,111
 7 0x0999 South Pass                    12  9, 8 / 57,125  338,117
 8 0x09BE Fort Bridger                  12 10, 0 /162,  0  305,136
 9 0x09E3 Green River crossing          12 10, 0 /144,  0  306,121
10 0x0A08 Soda Springs                  12 11, 0 / 57,  0  292,116
11 0x0A2D Fort Hall                     12 12, 0 /182,  0  257,107
12 0x0A52 the Snake River crossing      12 13, 0 /114,  0  212,100
13 0x0A77 Fort Boise                    12 14, 0 /160,  0  194, 85
14 0x0A9C the Blue Mountains             12 15,16 / 55,125  165, 71
15 0x0AC1 Fort Walla Walla              12 16, 0 /120,  0  160, 57
16 0x0AE6 The Dalles                    12 17, 0 /100,  0  139, 62
17 0x0B0B the Willamette Valley         12 99, 0 /  0,  0  109, 62
```

The values that looked like "compact prefixes" in a 38-byte view are actually the
**tail of the preceding record**. Reading `14 01 00 66 ...` as `0x0114` merges
`Field0=0x14` with `Next[1]=0x01`; the real distance is `0x66=102`. `0x0243` and
`0x0095` are MapX/MapY and are the only genuinely correct words in that view.

Boundaries around the range:
```
0x804..0x884  ResourceNames (last entry 0x0E "pounds of food", ends 0x884)
0x885..0x889  5 zero pad bytes
0x88A..0x895  DaysInMonth[1..12]
0x896..0xB2F  Landmarks[0..17], stride 0x25
0xB30..0xBBF  TempTable[0..5,1..24] (climate temperatures)
0xBC0..0xBD7  NoteFreq[0..11]
```
