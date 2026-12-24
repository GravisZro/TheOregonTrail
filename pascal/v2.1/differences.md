# v2.0 → v2.1 differences

Reference images:

- v2.0: `re/oregon_unpacked.bin` (`0x23830`, DS image base `0x22310`)
- v2.1: `re/oregon_v21_unpacked.bin` (`0x24A00`, DS image base `0x23480`)

Both are LZEXE v0.91 compressed in the shipped releases
(`original/v2.0/OREGON.EXE`, `original/v2.1/…720K….ima`).

> **Current verification status (2026-12-20).** The v2.1 initialized DATA
> segment (`0x0000..0x157F`) is byte-identical. Module code is byte-identical
> modulo link/data addresses for every game module; only the linked
> `SYSTEM`/`UGLOBALS` items remain. See
> [`re/v21_data_layout_status.md`](../../re/v21_data_layout_status.md) for the
> per-module table and first differences. The full decompressed image is not
> byte-identical yet. Use `tools/verify_module_bytes.py` to reproduce the
> verdict. `UMEM.FindFirst` now declares its attribute parameter as `Word`
> (matching `mov cx,[bp+0x0A]`); `TSearchRec.Attr` remains `Byte`.

## Module map

| Module | v2.0 base | v2.1 base | v2.0 size | v2.1 size |
|---|---:|---:|---:|---:|
| `OREGON` | `0x00000` | `0x00000` | `0x0320` | `0x0330` |
| `UTRAVEL` | `0x00320` | `0x00330` | `0x4100` | `0x3FA0` |
| `URIVER` | `0x04420` | `0x042D0` | `0x1C40` | `0x1C00` |
| `UHUNT` | `0x06060` | `0x05ED0` | `0x1C80` | `0x1C90` |
| `UARRIVAL` | `0x07CE0` | `0x07B60` | `0x4320` | `0x4340` |
| `UMGMT` | `0x0C000` | `0x0BEA0` | `0x06B0` | `0x06A0` |
| `ULEARN` | `0x0C6B0` | `0x0C540` | `0x0700` | `0x0700` |
| `USAVE` | `0x0CDB0` | `0x0CC40` | `0x02D0` | `0x0360` |
| `USETUP` | `0x0D080` | `0x0CFA0` | `0x22C0` | `0x2360` |
| `UOPTIONS` | `0x0F340` | `0x0F300` | `0x1150` | `0x1120` |
| `UUI` | `0x10490` | `0x10420` | `0x47D0` | `0x48E0` |
| `UIMAGE` | `0x14C60` | `0x14D00` | `0x0460` | `0x04C0` |
| *new unit* | — | `0x151C0` | — | `0x09F0` |
| `UFONT` | `0x150C0` | `0x15BB0` | `0x3220` | `0x3210` |
| `UPCX` | `0x182E0` | `0x18DC0` | `0x4B30` | `0x4DC0` |
| `UMEM` | `0x1CE10` | `0x1DB80` | `0x00A0` | `0x0310` |
| `GRAPH` | `0x1CEB0` | `0x1DE90` | `0x3570` | `0x3540` |
| `CRT` | `0x20420` | `0x213D0` | `0x0620` | `0x0620` |
| `SYSTEM` | `0x20A40` | `0x219F0` | — | — |

Note that **`UARRIVAL` and every module after it moved *down*** in v2.1 (the
module sizes shrank), while a **new ~`0x9F0`-byte unit appears at `0x151C0`**
between `UIMAGE` and `UFONT`.

## Verified changes

### `UHUNT` — hunting instruction screen

v2.0 strings (module `0x06060`, at `0x636F`):

```text
'Hunting Instructions'
'Enter Key\\\\\\\\\\\\\\\\\\\\\\\\\\Space Bar'
'To start or stop walking\\\To point the rifle\(novice hunters)'
'\\To point the rifle\(expert hunters)\\To fire the rifle'
```

v2.1 strings (module `0x05ED0`, at `0x61BF`):

```text
'Hunting Instructions'
'Enter Key\\Space Bar\\\\\\\\\\\\Escape Key'
'To start or stop walking\\To fire the rifle\\To point the rifle\(novice hunters)'
'\\To point the rifle\(expert hunters)\\To stop hunting'
```

Changes: an `Escape Key` label was added, the key spacing changed, and the
action order is now *walk / fire / point / stop hunting* instead of
*walk / point / point / fire*.  Applied in `uhunt.pas`.

### `USAVE` — named save files

v2.0 saved into a free slot of `GAMES.REC`, erasing another game when full.
v2.1 saves to a user-named `.gam` file and offers to replace an existing one.

v2.1 strings (module `0x0CC40`):

```text
'Leaving the Oregon Trail'
'Do you want to save your game? '
'There is not enough space on the\disk to save your game.'
'Please enter a name for this\game: '
'0-9@-Za-z_{}~#$%^&()-'
'.gam'
'Replace existing game "'
'"? '
'Error writing file.'
'Your game has been saved.'
```

The v2.1 `SaveGame` function (`0x0CC40:0x00FD`) queries free disk space,
returns early with the "not enough space" panel when the drive is nearly
full, prompts for a name, appends `.gam`, checks for an existing file,
prompts to replace it, then writes the 0x90-byte save buffer and reports
success or `Error writing file.`.  `usave.pas` now follows that flow.

### New unit at `0x151C0` (licensing / copy protection)

Strings in this module (not present in v2.0):

```text
'Version '
'This product is licensed to:'
'-- Press any key --'
'This disk appears to be damaged or some'
'files are missing.'
'Please check your disk, use your backup'
'or contact MECC.'
'This is a MECC Membership product copy that'
'has not been properly duplicated and registered.'
'Please use the MECC duplication program'
'to make working copies.'
'This is a MECC Demo product whose time'
'has run out.'
'Please contact MECC to purchase'
'the full working version.'
'PROGRAM IS NOT AVAILABLE'
'This product is licensed for use by a single computer'
'at a time.  It is currently being used by someone else'
'on the network.'
'Please try again later.'
'The network version of this program may be licensed from MECC.  Please call MECC at '
```

This unit is not reconstructed yet; it is a candidate for a separate
`ULICENSE` (provisional name) module.

## Other observed differences

- Library stamp changed from `PCX Text 1.01` (v2.0) to `PCX Text 1.00`
  (v2.1); the PCX Toolkit remains `3.55`.
- `PRODUCT.PF` v2.1 says `Copyright 1988-1991, MECC`; v2.0 disk has no
  `PRODUCT.PF` (the v2.0 tree carries `CONFIG.CLS` and a `GAMES.REC` instead).
- v2.1 ships `README`, `PRODUCT.PF`, and a smaller `LOGO.004`/`LOGO.256`
  (1,562 / 2,117 bytes vs 4,729 / 7,286 in v2.0).
- v2.1 adds hunting/save error strings (`You cannot go hunting because\you
  have no bullets.`, `Error reading file.`, `One moment please...`).

## `{$S-}` across all units

The v2.1 image contains **no stack-check calls** (`lcall <runtime>,0x244`) in
any game module, while v2.0 has one per function (46 in `UTRAVEL`, 82 in
`UUI`, ...).  Every v2.1 unit is therefore compiled with stack checking off.
Adding file-scope `{$S-}` to all units reproduces the v2.0→v2.1 size shrink and
makes `ULEARN` and `UMGMT` instruction-exact.

## Per-function changes still to reconstruct

Function sizes were compared after removing the v2.0 stack checks; the values
below are the remaining size deltas (0 = unchanged).

| Module | Function (v2.0 offset) | Name | Delta |
|---|---|---:|---:|
| `UHUNT` | `0x03BF` | hunting instructions | `+2 insns` |
| `UHUNT` | `0x05AE` | start game | `+2 insns` |
| `UHUNT` | `0x0F61` | key handling | `+2 insns` |
| `UHUNT` | `0x1480` | hunting frame step | `+2 insns` |
| `UHUNT` | `0x1968` | hunt completion | `+11 insns` |
| `UARRIVAL` | `0x039A` | arrival in Oregon | `+225` |
| `USETUP` | `0x0E90` | Bill-so-far display | `+22` |
| `USETUP` | `0x0F5B` | buy oxen prompt | `+113` |
| `USETUP` | `0x1F7C` | new-game setup | `+23` |
| `USETUP` | `0x20EE` | continue saved game | `+109` |
| `UOPTIONS` | `0x0264` | erase tombstone messages | `+2 insns` |
| `UOPTIONS` | `0x04B3` | erase saved games | `+1 insn` |
| `UOPTIONS` | `0x06EC` | JOYCAL read/write | `+2 insns` |
| `UOPTIONS` | `0x0FAD` | main management menu | `-4 insns` |
| `UUI` | `0x12DA` | detect joystick | `+20` |
| `UUI` | `0x13BB` | fatal disk error | `+33` |
| `UUI` | (new) | added function | `~+900` |
| `UIMAGE` | `0x0000` | graphics detect | `+27` (32-byte data prefix) |
| `UIMAGE` | `0x007D` | initialise graphics | `+66` |
| `OREGON` | — | main init | `+18` |

`UUI` gained exactly one function in v2.1 (83 vs 82); it sits between the
v2.0 functions at `0x1F84` and `0x202A` and accounts for most of the `+0x399`
module growth.

## Current state (2026-12-22)

All module spans are exact and `ULICENSE` is byte-identical. `OREGONTRAIL`
still differs only in the placement of the explicit `ULicense.Init` call
(after the main-program prologue instead of before it; 12 bytes). `UINIT`
(formerly `UGLOBALS`) is data-only (no code segment), so DATA links at
`0x23480`, and its mutable globals use semantic names while preserving the
original `0x1572..0x1B13` layout. The linked `SYSTEM` data table is resolved.

## `UOPTIONS` main menu detail (v2.1 `0x0F8C`)

v2.1 rewrote the menu header.  v2.0 draws:

```pascal
ClearDevice;
UUI.CenteredText(OregonTrailTitle, $A0, 0);
UUI.CenteredText(VersionText, $A0, $0A);
SetColor(1);
Line(0, $16, $13F, $16);
UUI.CenteredText(ManagementTitle, $A0, $1B);
UUI.PascalText(ScreenMargin - 10, $35, ManagementMenu);
```

v2.1 instead calls the Graph unit directly:

```asm
lcall <GRAPH>,0x0B40        ; ClearDevice
CenteredText('The Oregon Trail', 0xA0, 0)
push 1 ; lcall <GRAPH>,0x17AA
push 0,0xC,0x13F,0xC ; lcall <GRAPH>,0x1670   ; Bar(...) fills the rule
CenteredText('Management Options', 0xA0, 0x1A)
PascalText(0x35, ScreenMargin-0x0A, 'You may:...')
```

So the separate `VersionText` line and `Line` are replaced by a filled bar
(Graph `Bar` at `0x1670`, `SetFillStyle`/`SetColor` at `0x17AA`), the title Y
moves from `0x1B` to `0x1A`, and the menu text's X/Y arguments are swapped
(`PascalText(0x35, ScreenMargin-0x0A, …)`).

The other `UOPTIONS` differences are small: `EraseTombstoneMessages` gains a
leading write/erase call, `EraseSavedGames` and `SaveJoystickCalibration` gain
one initialising statement each.

## Save-game subsystem change (the big one)

v2.1 replaced the `GAMES.REC` slot model with **named `*.gam` save files**.
This is a cross-module change and explains most of the remaining size deltas:

| Module | v2.0 | v2.1 |
|---|---|---|
| `USAVE` | free-slot search in `GAMES.REC`, "erase another game" prompt | prompt for a game name, append `.gam`, replace-existing prompt, `Error writing file.` |
| `USETUP` (`0x20EE`) | "Would you like to continue a saved game?" over `GAMES.REC` | same prompt but over the `*.gam` directory |
| `UOPTIONS` (`0x04B3`) | erase a slot / erase all slots in `GAMES.REC` | `*.gam` file list, `There are no saved games.`, `Can't erase file.` |

v2.1 `UOPTIONS` strings for that function:

```text
'Erase saved games'
'*.gam'
'There are no saved games.'
'You may:\\  1. Erase a single game\  2. Erase all saved games\\'
'1-2'
'One moment please...'
"Can't erase file."
'Are you sure you want to erase\ALL saved games? '
'Removing saved games...'
```

So `USAVE`, `USETUP:0x20EE` and `UOPTIONS:0x04B3` should be reconstructed
together as one file-based save subsystem rather than independently.

### `UOPTIONS` header (already applied)

Verified from the v2.1 disassembly and now implemented: the `Version 2.0`
centred line is gone, the rule moved to `Line(0, $0C, $13F, $0C)`, the title Y
is `$1A`, and the menu text uses `PascalText($35, ScreenMargin - $0A, …)`.
`EraseTombstoneMessages` and `SaveJoystickCalibration` gained the v2.1
`Err := 0` initialiser before their file-retry loops.

## The new `UUI` function is the `.gam` saved-game selector

The single function `UUI` gained in v2.1 (v2.1 offset `0x1EB9`, ~0x38B bytes,
between the v2.0 functions at `0x1F84` and `0x202A`) is a rewrite of
`SelectSavedGame` for the file-based save model.  Structure read from the
disassembly:

1. Copy the caller's prefix into a local title and clear the result.
2. `ClearDevice`; build the title `'<prefix>Saved Games'`; `CenteredText`,
   `SetColor(1)`, `Line(0,$11,$13F,$11)`, `SetTextAttr(0,$0F)`.
3. `[0x17EE] := 8` (list origin), `FindFirst('*.gam', $3F, Buf)`.
4. Collect up to 0x24 names into an array of `string[12]` (stride 0x0D) with
   `FindNext`; stop when `DosError <> 0`.
5. On the no-file path set flag `[bp-0x333] := 1` (prints
   `'There are no saved games.'`), otherwise `[bp-0x332] := 1`.
6. Loop over the collected names: every 12th entry starts a new column
   (`[0x17F0] := $18`, `[0x17EE] := (i div 12) * $70`), number each entry
   (`Str(i,2) + '. '` style via `0x31AF:0x115A`), print it, and let the player
   choose; returns the chosen index or 0.

This is the piece `USAVE`, `USETUP:0x20EE` and `UOPTIONS:0x04B3` all build on,
so it should be reconstructed first when the `.gam` subsystem is implemented.

## The v2.1 data segment is re-laid-out (blocker for byte parity)

The shared data segment moved from image `0x22310` (`DS=0x3241`) to
`0x23480` (`DS=0x3358`) **and the variable layout changed**.  The shift is not
constant: `tools/derive_globals.py` pairs the 158 instruction-identical
functions and votes on the k-th data-segment operand of each pair, giving 126
unambiguous v2.0→v2.1 global mappings.  They fall into blocks with different
deltas, e.g.:

| v2.0 | v2.1 | delta | example |
|---:|---:|---:|---|
| `0x1400` | `0x1572` | `+0x172` | unit-var block |
| `0x1520` | `0x1693` | `+0x173` | `QuitRequested` |
| `0x1536` | `0x16AA` | `+0x174` | cursor/answer block |
| `0x157A` | `0x17EE` | `+0x274` | `CursorX` |
| `0x157C` | `0x17F0` | `+0x274` | `CursorY` |
| `0x15EA` | `0x185F` | `+0x275` | `CurrentLandmark` |
| `0x1729` | `0x199D` | `+0x274` | `AtLandmarkFlag` |

Full table: `re/v21_global_map.tsv`.

Because every absolute data operand is part of the instruction bytes,
**byte-identical v2.1 code cannot be produced until `uglobals.pas` is rebuilt
from this mapping** (and the v2.1 initialised-data image at `0x23480`).
This is the prerequisite for finishing `UUI`, `USAVE`, `USETUP`, `UOPTIONS`
and the `.gam` selector: they reference many of these globals.

Order of work now:

1. Rebuild `pascal/v2.1/uglobals.pas` from `re/v21_global_map.tsv` + the v2.1
   initialised data image.
2. Re-point the unit `absolute` aliases at the new offsets.
3. Reconstruct the `.gam` save subsystem (new `UUI` selector first).
4. Finish `UHUNT`, `UIMAGE`, `OREGON` and re-verify each module with
   `tools/func_diff.py`.

### Progress on the data segment

`tools/generate_v21_globals.py` is now legacy: it still emits the old
`InitData`/`InitGlobals` form and must not be run against the migrated unit.
The current `uglobals.pas` is hand-migrated (typed constants + BSS, no code).
The tool originally derived the unit from `re/v21_global_map.tsv`, but the map
only covered the **unit-variable area (`>= 0x1400`)**.
The block below `0x1400` is the initialised typed-constant area (the landmark
table, month/weather names, scene rectangles, …); v2.1 also changed its layout,
so those offsets must be derived before the unit can be regenerated.

Deriving them: the typed-constant tables are referenced by name in the units
(`UUI.LocationNames` landmarks, `UUI.LocGlobalsVar.ScreenMargin`, `UUI.LocGlobalsVar.HeaderTop`, …), and their v2.1 positions can be
found by searching the v2.1 image for the table contents (the landmark records
and name tables are distinctive byte sequences).  That is the next concrete
task; after it the generator will emit both the declarations and the matching
`InitData` snapshot, and the unit `absolute` aliases can be re-pointed.

## Correction applied: `UHUNT` no-bullets guard

v2.1 added an early-out at the start of `HuntForFood` (v2.0 `0x1968`):

```pascal
if Ammo = 0 then
begin
  UUI.DrawResultPanel($20, $50, $11A, $76);
  UUI.PascalText($5A, $2A, NoBulletsText);
  UUI.ClearRegion(1, $BE, $13E, $C7);
  UUI.WaitSpace;
  UUI.RestorePalette;
  Exit;
end;
```

with `NoBulletsText = 'You cannot go hunting because\you have no bullets.'`.
Applied and verified: `UHUNT` instruction-set coverage rose from 97.5% to
99.4% (61 → 15 missing instructions).

## Correction applied: `UARRIVAL` re-reads the high scores

v2.1 inserts `UUI.ReadHighScores` after `Rank := 0` in `ArrivalInOregon`
(v2.1 `0x0AE5`).  Applied.

A second v2.1 addition in the same function (`0x0D09`, ~79 instructions) saves
the player's score record, resets `Rank`, calls `ReadHighScores` again and
re-inserts the record before the final write.  Reconstructed:

```pascal
until Answer = S_N;
SavedScore := HighScores[Rank];
Rank := 0;
UUI.ReadHighScores;
for I := 1 to 10 do
  if Rank = 0 then
    if HighScores[I].Score < TotalScore then
    begin
      for J := 10 downto I + 1 do
        HighScores[J] := HighScores[J - 1];
      HighScores[I] := SavedScore;
      Rank := I;
    end;
if Rank > 0 then
  UUI.WriteHighScores;
```

`UARRIVAL` is now byte-identical modulo link/data addresses
(6546/6546 annotated instructions; size `0x433F`).

## Correction applied: `UIMAGE` command-line graphics override

v2.1 added an explicit VGA override (see its README: `OREGON CGA` / `OREGON VGA`):

```pascal
if ParamCount > 0 then
begin
  if (ParamStr(1) = 'cga') or (ParamStr(1) = 'CGA') then
    GraphicsColourFlag := 0
  else if (ParamStr(1) = 'vga') or (ParamStr(1) = 'VGA') then
    GraphicsColourFlag := 1;
end;
```

Applied. `UIMAGE` instruction-set coverage rose from 86.1% to 91.7%
(67 → 40 missing instructions).  The remaining difference is the reshaped
nested `DetectGraphicsDriver` (it now receives the parent frame through the
static link and calls into `UPCX`).

## Correction applied: `USETUP` 20-oxen limit

v2.1 wrapped the oxen prompt in a validation loop mirroring the food prompt:

```pascal
UImage.DrawImage(SuppliesImage, ImageRects[1], $A3, $83);
repeat
  UUI.PascalText(StoreX + $0A, $3B, OxenPromptText);
  SavedY := CursorY;
  UUI.ReadChoice(1, 2, DigitChoices, Answer);
  if QuitRequested <> 0 then Exit;
  Count := UUI.ParseChoice(Answer) * 2;
  if Count > 20 then
  begin
    UUI.ClearRegion(StoreX + $0A, $26, $13F, SavedY);
    UUI.PascalText(StoreX + $0A, $3B, OxenLimitText);
    UUI.WaitSpace;
    UUI.ClearRegion(StoreX + $0A, $23, $13F, SavedY);
    if QuitRequested <> 0 then Exit;
    ShowBill;
  end;
until Count <= 20;
```

with `OxenLimitText = 'You may only take 20 oxen.'`.  `USETUP` coverage rose
from 97.1% to 98.4%.
