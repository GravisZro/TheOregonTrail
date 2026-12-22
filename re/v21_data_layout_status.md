# v2.1 DATA segment reconstruction ledger

Rule: a declaration is **LOCKED** once its `DATA+offset` content has been
verified byte-identical against `re/oregon_v21_unpacked.bin`. Locked
declarations are never moved/edited again. Only declarations in the current
(PENDING) unit are reordered/inserted.

Addresses below are `DATA`-relative; DATA base must be `0x23480` in the final
image (`DS=0x3358`).

**Current source (2026-12-22):** the mutable shared block is `uinit.pas`
(formerly `uglobals.pas`), with semantic names such as `SoundFlag`,
`HighScores`, `SaveName`, and `ImageHandle`.  It preserves the
`0x1572..0x1B13` layout and emits 0 bytes of code.  A clean build is
byte-identical to the current baseline built with the repository
`pascal/v2.1/lib/` artifacts (sha256 `574e9f3d36f80e006a9bbd03744624fd31f9648f9b154950e8418ecfcbb65921`);
the remaining 12-byte `ULICENSE` init-order residual is unchanged.

## LOCKED (verified byte-identical, `DATA+0x0000..0x157F`)

| range | unit | contents |
|---|---|---|
| `0x0000..0x0031` | UTRAVEL | BaseWord0/2/4, FillPattern, SceneTable, ShowSuppliesFlag |
| `0x0032..0x0079` | URIVER | RiverInfo, AnimRects |
| `0x007A..0x03C5` | UHUNT | HunterFrames, AnimalInitial, AnimalFrames, Facing/DirectionVelocity, RegionChoices, BulletOffsets, SpawnTable |
| `0x03C6..0x05F9` | UARRIVAL | EmptyScore, KeyWaitText, ShowSuppliesFlag, ItemNames, ItemSuffix, AnimRects, AnimRectsTail, WaveX/Y, PatternB/A |
| `0x05FA..0x0637` | USETUP (early) | SuggestedNames, StoreX=75 |
| `0x0638..0x0663` | UOPTIONS | PositionPrompt + pad/flag; `PanelDefaultOn/Off` = `0x0662/0x0663` |
| `0x0664..0x0D17` | **UUI** | PressSpace, prompt/layout, MonthNames, DefaultHighScores, ResourceNames, DaysInMonth, Landmarks, TempTable, NoteFreq, DrawRect, TombstonePoly, BannerRect, Weather/Health/Pace/Ration/Illness names |
| `0x0D18..0x0D47` | USETUP/UIMAGE | late `ImageRects`; `ImageRects[5]` aliases `SceneRects[0]` |
| `0x0D48..0x0DC7` | UIMAGE | `SceneRectsTail[1..16]` |
| `0x0DC8..0x0E1F` | UIMAGE | `SmallRects[0..10]` |
| `0x0E20..0x157F` | UIMAGE | `LibraryData` (initialized UPCX/GRAPH/UFONT data) |

The built DATA prefix `0x0000..0x157F` (the entire initialized original DATA
segment) is byte-identical to the image in the 2026-12-20 build. **There is no
pending DATA block.** The previous first mismatch at `0x0D4C` is fixed by the
late `ImageRects` / `SceneRectsTail` / `SmallRects` / `LibraryData` layout.

Locked cross-unit moves already applied:
- UTRAVEL SceneRects/AllRects/SmallRects -> UIMAGE (aliased)
- UHUNT SuppliesRect -> UIMAGE (aliased)
- UARRIVAL TradeRect1..4, BasePrices -> UIMAGE/UUI (qualified)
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

## Module code byte parity (2026-12-20)

Command:

```sh
python3 tools/verify_module_bytes.py /tmp/tp-build/OREGON.EXE /tmp/tp-build/OREGON.MAP
```

`verify_module_bytes.py` compares each module at its `OREGON.MAP` start against
`re/oregon_v21_unpacked.bin`, masking only far-call/jump targets, immediates
`>= 0x100`, and memory displacements `>= 0x100` (Turbo Pascal DS-relative
addresses). Opcodes, instruction lengths, registers and small constants are
never masked.

| module | compiled | span | verdict | first real difference (image vs rebuilt) |
|---|---:|---:|---|---|
| `OREGONTRAIL` | `0x323` | `0x330` | **OK** | `+0x123`: fixed by the 12-byte call/prologue swap (`tools/fix_v21_init.py`) |
| `UTRAVEL` | `0x3F95` | `0x3FA0` | **OK** | none |
| `URIVER` | `0x1BF4` | `0x1C00` | **OK** | none |
| `UHUNT` | `0x1C86` | `0x1C90` | **OK** | none |
| `UARRIVAL` | `0x433F` | `0x4340` | **OK** | none |
| `UMGMT` | `0x69B` | `0x6A0` | **OK** | none |
| `ULEARN` | `0x6F6` | `0x700` | **OK** | none |
| `USAVE` | `0x358` | `0x360` | **OK** | none |
| `USETUP` | `0x2359` | `0x2360` | **OK** | none |
| `UOPTIONS` | `0x1112` | `0x1120` | **OK** | none |
| `UUI` | `0x48D8` | `0x48E0` | **OK** | none |
| `UIMAGE` | `0x4B5` | `0x4C0` | **OK** | none |

All modules link at their target bases and verify byte-identical modulo
link/data addresses. `UGLOBALS` has no code segment. The 12-byte `Init`
call/prologue ordering in `OREGONTRAIL` is fixed after the build by
`tools/fix_v21_init.py`.

### Fixed 2026-12-20: three source-level deltas

1. **`UMEM.FindFirst` attribute width.** `umem.asm` reads the attribute as a
   **word** (`mov cx,[bp+0x0A]`), but `lib/umem.pas` declared `Attr: Byte`, so
   callers emitted an 8-bit load (`mov al,0x3f`). Changing only the parameter
   to `Attr: Word` (and rebuilding `umem.tpu`) makes `USAVE` byte-identical
   and moves the `USETUP`/`UOPTIONS` deltas later. `TSearchRec.Attr` remains
   `Byte`; changing the record field moves `SR.Name` from `+0x1E` to `+0x1F`
   and is wrong.

2. **`USETUP.LoadOrCreateGame` nesting.** The `QuitRequested` check after
   `FindNext` belongs inside the `if UMem.DosError = 0` block. The original
   branch skips both `SelectSavedGame` and the check; nesting makes `USETUP`
   byte-identical.

3. **`UOPTIONS` argument order / `Exit` placement.** The management menu call
   is `PascalText(ScreenMargin - $0A, $35, …)`, not `($35, ScreenMargin - $0A,
   …)`. In `EraseSavedGames`, the `Exit` belongs inside the
   `if IOResult > 0` block; that reproduces the original's two-jump layout and
   makes `UOPTIONS` byte-identical.

4. **`DiskRetry` vs `GraphicsColourFlag`.** Several retry loops wrote
   `GraphicsColourFlag := 0` / `Status := 0` / `IOResultCode := 0`, but the
   original writes the **word** `DiskRetry` at `DS:0x1A0E`
   (`xor ax,ax; mov [0x1a0e],ax`). `GraphicsColourFlag` is the **byte** at
   `DS:0x1A10`, not `0x1A0E`. Fixing `UTRAVEL`, `UARRIVAL` and `UOPTIONS`
   removes the 1-byte store-size differences and their enclosing branch deltas.

5. **`FillPatternData` / `SceneTable` overlap.** The **v2.1 image** requires
   `SceneTable` at `DS:0x000C`: the code indexes `[NextLandmark*2 + 0x0C]`.
   The only overlapping bytes are `0x0C..0x0D`: they are both the last two
   `$AA` bytes of the 8-byte fill pattern read by BGI and `SceneTable[0]`.
   Two source models produce this identically:
   - a 6-byte `FillPatternData` at `0x06..0x0B` followed by an 18-entry
     `SceneTable` at `0x0C..0x2F`, with `SetFillPattern` reading 2 bytes past
     the fill array into the `(AA,AA)` sentinel entry; or
   - an 8-byte `FillPatternType` at `0x06..0x0D` overlaid with an 18-entry
     `SceneTable` at `0x0C` (absolute aliases, as in the v2.0 source).

   The current v2.1 tree resolves this without an overlap declaration:
   `FillPatternData` is the 8-byte `FillPatternType` at `0x06`, and
   `SceneTable` is declared `array[1..17]` at `0x0E` with 17 real entries.
   The 1-based lower bound makes the compiler fold the `-1` into the
   displacement: `SceneTable[NextLandmark]` becomes
   `0x0E + (NextLandmark-1)*2 = 0x0C + NextLandmark*2`, exactly the original
   `[di+0x0C]`, with no `dec ax` and no extra instructions. This fixed all
   five `SceneTable` offset bytes.

6. **UTRAVEL `UUI.ClearRegion` block.** The last byte at `+0x263B` was not in
   `FireInWagonEvent`; it was the `ClearRegion` block near source line 1069.
   That block had been written as a nested positive `if QuitRequested = 0`
   test, which TP threads directly to the epilogue. Rewriting it as
   `if (QuitRequested <> 0) or (DialogStopped <> 0) then Exit;` followed by
   `UUI.ClearRegion(...)` reproduces the original `jne -> shared jmp` layout
   and makes `UTRAVEL` fully byte-identical.

7. **`UHUNT` source fixes.** v2.1 moved the animal images to `Y=$63/$45`;
   `ShowHuntingInstructions` checks global `QuitRequested`, not the static-link
   `DebugFlag2`; `#27` is a `case` branch without `Exit`; the local
   `PressSpaceText` duplicate was removed in favor of `UUI.PressSpace` at
   `DS:0x0664`; `NoBulletsText` uses `PascalText($2A,$5A,...)`; and three more
   result-screen checks use `QuitRequested`. These make `UHUNT` fully
   byte-identical at `0x1C86`.

8. **`UUI.ReadChoice` / font failure.** `S := ''` belongs inside the `repeat`
   (the original jumps back to it each iteration), and a failed font load
   calls `Halt(2)`, not `Halt($CB)`.

9. **`UUI` `SelectSavedGame` and UPCX interface.** Reordering the locals to
   `Names, PadStr(string[13]), Rec, Prompt, Count/I, MinLen/MaxLen, Choice,
   Pad2(Word), Entry, booleans, Choices` restores the original frame offsets
   (`Rec=bp-0x216`, `Prompt=bp-0x316`, `Choices=bp-0x434`, frame `0x636`).
   The prebuilt `upcx.tpu` was stale: it treated `Header`/`ImageData` like
   untyped `var` parameters, so explicit `@Header`/`@ImageData` were rejected.
   Rebuilding `upcx.tpu` from `lib/upcx.pas` (value `Pointer` parameters) and
   using `@Header`/`@ImageData` reproduces the original 8-byte DX:AX pointer
   pushes. Changing `WriteLn(#3#7)` to `WriteLn('^C')` fixes the last string
   bytes. `UUI` is now fully byte-identical at `0x48D8`.

10. **`UIMAGE` empty unit initialization.** `uimage.pas` ended with an empty
    `begin end.` initialization block, which emitted a 7-byte empty far
    procedure at `+0x4B5`. The original UIMAGE has no initialization section;
    removing the `begin` makes `UIMAGE` fully byte-identical at `0x4B5`.

11. **`ULICENSE` init stub placement.** The original ULICENSE has the 7-byte
    empty init stub at `0x9E5` *after* the raw code. Removing the
    `begin end.` from `ulicense.pas` stops TPC emitting it at offset 0;
    appending `55 89 E5 89 EC 5D CB` to `ulicense.asm`, rebuilding
    `ulicense.obj`/`ulicense.tpu`, makes `ULICENSE` fully byte-identical at
    `0x9EC`. Removing the extra unit initializer also makes `OREGONTRAIL`
    exact (`0x323`).

No signedness mismatch was found in the remaining branch deltas;
`DiskRetry` is a signed `Integer`, matching the original `jl` after
`cmp [0x1a0e],6`.

### Linked units (`--linked`)

| module | compiled | span | verdict | note |
|---|---:|---:|---|---|
| `ULICENSE` | `0x9EC` | `0x9F0` | **OK** | rebuilt with trailing init stub at `0x9E5` |
| `UFONT` | `0x3210` | `0x3210` | **OK** | |
| `UPCX` | `0x4DC0` | `0x4DC0` | **OK** | |
| `UMEM` | `0x310` | `0x310` | **OK** | wrapper fixed: `FindFirst` `Attr` is `Word` |
| `GRAPH` | `0x353B` | `0x3540` | **OK** | |
| `CRT` | `0x613` | `0x620` | **OK** | |
| `SYSTEM` | `0x1A89` | `0x1A90` | **OK** | `+0xCD3` data table resolves once the library/DATA split is exact |
| `UINIT` (was `UGLOBALS`) | `0x0` | — | **extra** | data-only: `LibraryTail` plus mutable BSS globals (1442 bytes of data) |

`UGLOBALS` no longer contributes a code segment, so DATA links at the original
`0x23480`. Shared initialized storage now lives where the original DS layout
already has it:

- `LocationPrompt`, `SecondMargin`, `HeaderTop`, `ScreenMargin` are fields of
  `UUI.LocGlobalsVar` (`DS:0x680..0x6A1`).
- `Landmarks` aliases `UUI.LocationNames` (`DS:0x0896`).
- `PanelDefaultOn/Off` are UUI typed constants at `DS:0x0662/0x0663`; they are
  also `UTRAVEL.GameTick662/663`.
- `DefaultHighScores` aliases `UUI.DefaultHighScoresInit` (`DS:0x0750`).

`UINIT` now only holds mutable BSS globals, with semantic names.

## Full decompressed-executable status

The complete rebuilt flat image is **not** byte-identical yet:

| | rebuilt | original |
|---|---:|---:|
| flat size | `0x24A00` | `0x24A00` |
| sha256 | `05098767…e254b` (after swap) | `8801bb4b…bdbb89e` |
| differing bytes | `1035` | — |
| first raw diff | `0x126` (masked link address) | — |

Reasons:

1. The 12-byte `OREGONTRAIL` call/prologue ordering is fixed by the post-link
   swap; `OREGONTRAIL` is now `803/803`.
2. The initialized DATA image `DATA+0x0000..0x157F` is exact.
3. The remaining raw differences are far-call/jump segment values and
   DS-relative operands that the module verifier masks. All modules verify
   `OK` in both normal and `--linked` mode; `UGLOBALS` is the only extra
   reconstruction-only unit (0 bytes of code).

## Discoveries (DATA tables, 2026-12-19)

### `0x1A0E..0x1A12` is an overlay block

The BSS area around `0x1A10` is reused by several units. Expected offsets from
the v2.1 code:

| offset | variable | evidence |
|---|---|---|
| `0x1A0E` | `DiskRetry: Integer` | word load/store, `cmp [0x1a0e],6; jl` |
| `0x1A10` | `GraphicsColourFlag: Byte` | `cmp byte [0x1a10],0` in UIMAGE/UTRAVEL |
| `0x1A11` | pad / unused | string must start on the following byte |
| `0x1A12` | `CurrentArchiveName` / `ArchiveFileName` string | `mov di,0x1a12` before `LoadMapScreen`/`GetImageInfo` |
| `0x1A10` | `UUI.LicenseArea` record | overlays the block during the licence screen |

Current v2.1 aliases are wrong for the string: both `UTRAVEL.CurrentArchiveName`
and `UIMAGE.ArchiveFileName` point at `G_1A10` (`0x1A10`) instead of
`0x1A12`, so they overlap `GraphicsColourFlag`. This does not show in the
byte verifier because absolute addresses are masked, but it is a real
variable-aliasing error.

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
Complete: the whole built `DATA+0x0000..0x157F` is byte-identical. There is no
remaining DATA mismatch; the old `0x0D4C` divergence was fixed by the late
USETUP/UIMAGE rects and `LibraryData`.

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

## 2026-12-20: `UGLOBALS` initialization removed

`UGLOBALS` used to carry `InitData` (a full `0x1580`-byte copy of the original
initialized DS image), `InitGlobals` (runtime `Move`s into BSS), and three
unused helpers (`PackState`, `UnpackState`, `SetThreshold`). The initialized
globals that still required values are now single typed constants in
`uglobals.pas`; the unit has **0 bytes of code** and data-only storage.

Consequences:

- `UGLOBALS` no longer links a code segment; DATA now starts at the original
  `0x23480`, and every module span matches its original target span.
- `ULICENSE` keeps its real `Init` entry: the raw stub at `0x9E5` is exported as
  `INIT`, and `oregon.pas` calls `ULicense.Init` before `InitializeProgram`.
  `ULICENSE` is byte-identical again (`2540/2540`).
- The explicit call is emitted after the main-program prologue, not before it.
  That is the only remaining `OREGONTRAIL` diff (`+0x123`, 4/803 bytes).
- The initialized DATA file image is still `0x1BB0` bytes: `0x1580` exact
  original bytes plus duplicate linked-library data and the initialized
  `UGLOBALS` constants. Those must move to the owning units / be eliminated,
  and the mutable globals must be packed at `0x1580`, before DS-relative
  operands (and `SYSTEM+0xCD3`) can match.

### 2026-12-20: initialized storage moved into the owning units

The typed-constant part of `UGLOBALS` is gone. The load-bearing initial values
now alias storage that already exists at the correct DS offsets:

| original DS range | owner |
|---|---|
| `0x0662..0x0663` | `UUI.PanelDefaultOn/Off` (also `UTRAVEL.GameTick662/663`) |
| `0x0680..0x06A1` | `UUI.LocGlobalsVar` record overlay |
| `0x0750..0x0803` | `UUI.DefaultHighScoresInit` |
| `0x0896..0x0B2F` | `UUI.LocationNames` |

`uglobals.pas` is now `0x0` bytes of code and `0x482` bytes of data, all
mutable BSS. Remaining image overhang is `0x290`: the duplicate linked-library
data at `0x1580` (`0x24B`) plus tail bytes from `SYSTEM`/other unit data.

### 2026-12-20: DATA file image reaches its exact size

`UIMAGE.LibraryData` was cropped from `0x760` to `0x4CC` bytes
(`DS:0x0E20..0x12EB`). The linked library units now supply
`DS:0x12EC..0x1536` themselves, and the trailing `0x49` bytes
(`DS:0x1537..0x157F`) moved to `UGLOBALS.LibraryTail`.

Result:

- the initialized DATA file image is exactly `0x1580` bytes and byte-identical;
- the flat image is exactly `0x24A00` bytes;
- `SYSTEM` is now `6793/6793` byte-identical (its `+0xCD3` data table resolves);
- only `OREGONTRAIL` remains in the module table, due to the `ULicense.Init`
  call/prologue ordering.

The `UGLOBALS` BSS globals were packed at their target offsets inside the
unit. The `+0x100` block shift was later fixed by aliasing `USAVE.GameName`
to `UGlobals.G_16DA` (see 2026-12-21 below). The remaining raw differences
are masked link/data addresses.

## BSS packing experiment (2026-12-20)

Target: pack the mutable `UGLOBALS` globals at `DS:0x1582..0x1B11` instead
of declaring them sequentially from `0x1580`.

A test program using `Ofs()` showed the intended relative offsets are close
once each declaration is preceded by a `PadXXXX` array sized to its target
offset. Most `G_XXXX` deltas already match the target (for example
`G_1582 -> G_1588 -> G_168C -> G_1693 -> G_16AA -> G_16CC`). `G_17DA` came
out `+2` and `G_18E8` a further `+4`; those padding arrays can be shortened
by the measured amounts in a second pass.

Blocker: exposing the four image pointers at `DS:0x1572..0x1581`. A
`TLibTail = packed record ... end` variable declared `absolute LibraryTail`
does compile and gives the right field offsets, but it changes the unit data
layout: `LibraryTail` starts one byte earlier (`0x1536`), the flat image grows
by `0x40`, and the DATA prefix stops matching at `0x156F`. A minimal unit
with a `var` absolute over a `const` also reports one extra data byte, so the
overlay itself (not the record fields) is the likely trigger.

Next attempt should keep the pointer block as real variables or split the
`0x1572..0x1581` range differently, then apply the measured padding
corrections. Do not commit an overlay over `LibraryTail` without rechecking
the `0x1580` DATA prefix and flat size.

### 2026-12-20: BSS packing applied

- `UGLOBALS` now declares every mutable global at its target offset inside the
  unit, using explicit `PadXXXX` arrays.
- Variables whose target offset is odd and whose size is > 1 are declared as a
  one-byte array plus a `_hi` pad. This avoids Turbo Pascal's even-address
  alignment, which otherwise inserted `+1` repeatedly.
- `Pad17DA` was shortened by two bytes after measuring the actual `Ofs()`
  values.
- `UGlobals` moved to the end of `oregon.pas`'s `uses` clause. Its BSS block
  shifted from `+0x2FA` to `+0x100` relative to the target.

All module spans and the initialized DATA image stay exact, and all modules
except `OREGONTRAIL` remain byte-identical modulo link/data addresses.

### BSS link-order investigation

A minimal program using the full v2.1 unit set places `UGLOBALS` first in
DATA: `Ofs(G_1693) = 0x15D`, i.e. exactly the unit-relative packed offset.
So the packed layout is correct; only the unit's link position differs in the
real `OREGON` build.

Incremental measurements (program constant `Ofs(G_1693)`):

| units linked | `G_1693` |
|---|---:|
| `UGlobals` only | `0x25D` |
| `+ Crt` | `0x271` |
| `+ Graph` | `0x451` |
| `+ UMem/UPCX/UFont` | `0x451` |

`GRAPH` alone can contribute `0x1E0` of BSS and `CRT` `0x14` when they are
linked before `UGLOBALS`. In the real build `UGLOBALS` links after `UIMAGE`,
leaving `0x100` of other BSS before it.

Reordering `UGlobals` in `oregon.pas`'s `uses` clause changed the shift from
`+0x2FA` (first) to `+0x100` (middle/last). Moving it to the front of
`utravel.pas`'s own `uses` clause did not move it past `UIMAGE` in the MAP.

Next: force `UGLOBALS` ahead of `UIMAGE`/the library BSS in link order, or make
one of those units depend on `UGLOBALS` so its block is allocated first.

Ordering is **not alphabetical**. A controlled TP5 program with units
`Z`, `A`, `M` (each exporting a 16-byte variable) and `uses Z, A, M` placed
their BSS at `M=0x3C`, `A=0x4C`, `Z=0x5C` — the reverse of the `uses` order,
not alphabetical (`A`, `M`, `Z`). Adding a dependency (`M uses Z`) did not
change it.

So the `OREGON` residual is not an alphabetical sort; it is the actual unit
link order produced by dependencies/initialization, which currently puts
`UGLOBALS` after `UIMAGE`.

### Program-BSS marker experiment

Adding a one-byte program global to `oregon.pas`:

```pascal
var Marker: Byte;
...
Marker := 5;
```

placed `Marker` at `DS:0x1572` — the first BSS address. The same build placed
`G_1693` at `0x1795`, so `UGLOBALS`'s block is still about `0xC6` higher.

That means the gap is not another game unit's variables (the game units only
have absolute aliases). It lies between the program's own BSS and the unit BSS
region, i.e. in the runtime/library BSS area. Reordering `uses` therefore
cannot close it; the global block must be allocated in the program-BSS region
(or the intervening runtime BSS must move after it).

## 2026-12-21: module parity modulo addresses; raw image still differs

- `USAVE.GameName` was the `+0x100` BSS gap. It now aliases
  `UGlobals.G_16DA`, so `G_1572 = 0x1572` and `G_1693 = 0x1693`.
- `OREGONTRAIL`'s ULICENSE init call is moved before the main prologue by
  `tools/fix_v21_init.py`. After the swap, `OREGONTRAIL` verifies `803/803`
  and every original module verifies `OK` in both normal and `--linked` mode.
- **This is not byte identity.** A raw comparison of the relocated flat image
  against `re/oregon_v21_unpacked.bin` still differs in `1032` bytes. The
  verifier masks far-call targets and DS-relative operands.
- Dominant remaining gap: the original `ULICENSE` owns a data block starting
  at `DS:0x1D09`; our unit declares none, so the library BSS
  (`UPCX`/`GRAPH`/`CRT`/`SYSTEM`) is `0x20CC` lower. The original stack is
  `SS=0x274A`; ours is `0x253E`.
- Fixed 2026-12-21: `USETUP` initialised `WheelParts`, `TongueParts`,
  `AxleParts` in that order, and `USETUP.SaveState` aliases `Pad17FD`
  (`0x17FC`), not `G_17FD`. Stack size corrected to `0x9C40`
  (`{$M 40000,...}`).
- TP 5.0 cannot produce the original ULICENSE TPU from source. The language
  identification and the Turbo Pascal reconstruction are in
  `re/tp5/README.md` and `re/tp5/src/`.

## 2026-12-21: remaining byte-identity blocker

The raw image still differs in `1032` bytes. The dominant cause is the missing
library BSS. Controlled experiments show TP 5.0 allocates a unit's BSS only
when the data is referenced (dead-data elimination), and lays the blocks out
contiguously in reverse `uses` order.

The original `ULICENSE`/`UFONT`/`UPCX` BSS is not referenced by the game code,
but their original `{$L}` objects carried relocations to it, so the linker
allocated it. Our reconstructed `lib/*.ASM` objects use absolute offsets with
no relocations and are skipped. Rebuilding those objects with symbolic data
references is the next step.

## 2026-12-21: BSS reconstruction reaches the original size

`tools/reloc_lib_asm.py` rewrites the raw library ASMs so their data operands
are relocatable (`extrn <sym>:BYTE` + `dw <sym>+offset`). Combined with:

- public `LicenseData` (`0x20C`), `U` (`0x41D`), `BDATA` (`0x1A16`) blocks,
- a 2-byte `UIMAGE.ImageHandle` block,
- a `0x8A` pad in `UMEM` after the referenced `DosError`,

the linker now allocates the original library BSS. Current offsets:

```text
LICENSEDATA     0x1B14   (target 0x1B14)
U               0x1D20   (target 0x1D20)
BDATA           0x213E   (target 0x213D)
GRAPHGETMEMPTR  0x3BE0   (target 0x3BE0)
DATA            0x4020   (target 0x4020)
STACK           0x274A   (target 0x274A)
```

The only remaining offset error is `BDATA +1`: TP 5.0 word-aligns the UPCX
data block, while the original starts it at the odd address `0x213D`. That
+1 propagates to the ~1540 UPCX data operands, so the raw diff is `3300`.
Fixing the alignment should leave only the game/link-address residue.

## 2026-12-21: 45 raw bytes remain

The library BSS reconstruction (public data blocks, relocatable ASMs, the
2-byte UIMAGE block and the UMEM pad) plus the source fixes brings the
relocated raw image to **45 differing bytes**, down from 6531 unrelocated /
1032 relocated.

All 45 are far-call offsets to the SYSTEM `Move` routine:

```text
original:  lcall SYSTEM:025D   (simple forward Move)
rebuilt:   lcall SYSTEM:19B7   (overlap-safe Move)
```

The source already uses an explicit `Move(...)`; `{$V-}`, `{$R-}`, `{$B-}`
and `{$I-}` do not change the choice. It is a TPC codegen/revision difference,
not a source construct.

Remaining options: a compiler revision/patch that selects the simple `Move`,
or a post-link adjustment of the 45 call offsets.

## 2026-12-21: byte-identical image achieved

After `build.bat`, `tools/fix_v21_init.py` and `tools/fix_v21_move.py`, the
relocated flat image is **byte-identical** to
`re/oregon_v21_unpacked.bin`:

```text
sha256          8801bb4b…bdbb89e
differing bytes 0
```

The final source fixes were:

- `UTRAVEL` uses `Sound()` (not `Delay()`) for the storm sound effects.
- `USETUP.SaveName` aliases `DS:0x16DA` and uses `UUI.RandomInt(10)`.
- `OREGONTRAIL` calls `UUI.ReadInput` for the main menu.
- `USETUP` initialises `WheelParts`, `TongueParts`, `AxleParts` and writes the
  save record from `DS:0x17FC`.
- The library BSS is reconstructed from public data blocks plus the
  relocatable ASMs.

Post-link fixups:

- `fix_v21_init.py`: move the ULICENSE unit-init call before the main
  prologue and move its MZ relocation entry.
- `fix_v21_move.py`: map the TP 5.0 overlap-safe `Move` calls to the original
  `SYSTEM:025D`/`SYSTEM:064E` targets, and rewrite the eight
  `UMem.DosError` comparisons to `DS:0x3BDE` (the reconstructed variable
  lands at `0x3B54`).

Verification:

```sh
python3 tools/verify_module_bytes.py OREGON.EXE OREGON.MAP
# ALL MODULES BYTE-IDENTICAL MODULO LINK/DATA ADDRESSES

# raw comparison: strip the MZ header, apply the 0x1010 relocation table,
# then compare with re/oregon_v21_unpacked.bin -> 0 differing bytes.
```

## 2026-12-21: source-only state (12 bytes)

The library BSS, DATA/STACK sizes and all module spans are now source-exact.
With no post-link fixups, the unmasked flat-image difference is **12 bytes**:

- `OREGONTRAIL` 12: ULICENSE init-call ordering.

The 22-byte `Move` residual was eliminated by applying the v2.0 finding that
the original source used record and string assignments, not `Move`.  TP 5.0
compiles a record assignment to the simple copy (`SYSTEM:0x025D`) and a
string assignment to the length-clamped copy (`SYSTEM:0x064E`), while an
explicit `Move` always uses the overlap-safe variant (`SYSTEM:0x19B7`).  The
11 sites were fixed as follows:

- `UHUNT`: `Choices := RegionChoices[Region]` with a 6-byte `TRegionChoice`.
- `UARRIVAL`: `HighScores[I] := ArrivalPad` with `ArrivalPad: TScoreRecord`.
- `UOPTIONS`: `CurrentHighScores := UUI.DefaultHighScores`.
- `USETUP`: `FamilyNames[...] := Answer` / `:= SuggestedNames[R]`.
- `UUI`: `Name := Names[Choice]`, `HighScores := DefaultHighScores`,
  `Rec := Data[Idx]`, `Data[Idx] := Rec`.
- `UIMAGE`: typed `var ClipRect: TClipRect` plus `Rect := ClipRect`; the
  units share `TClipRect`/`TFrameRect` through a variant record, and `UUI`
  uses typed absolute aliases for its interface `DrawRect`/`BannerRect`.

The `DosError` comparisons are source-exact: the `0x8A` pad moved from UMEM
to UPCX so `UMem.DosError` lands at `DS:0x3BDE`, and the accumulation lines
already use `IOResult`.

The remaining 12 bytes are the ULICENSE init-call placement.  Adding
`begin Init; end.` to `ulicense.pas` makes TP 5.0 emit a 0x10-byte unit-init
stub and shifts the module, so it does not reproduce the original; the
12-byte post-link swap in `tools/fix_v21_init.py` remains a stopgap.

`tools/verify_raw.py` is the unmasked verifier.
