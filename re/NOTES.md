# Reverse-engineering notes — The Oregon Trail v2.0 (1990, DOS)

## 1. Executable container and unpacking

`original/v2.0/OREGON.EXE` is a 16-bit MZ executable compressed with **LZEXE v0.91**
(`LZ91` signature at file offset `0x1c`).  The MZ header has:

- `e_cparhdr = 2` (32-byte header)
- `e_ip = 0x000e`, `e_cs = 0x126d` (entry into the LZEXE unpacker stub)
- `e_ss = 0x2472`, `e_sp = 0x0080`

The LZEXE stub is copied upward, decompresses the program, applies the packed
relocation table and jumps to the original entry `CS:IP = 0x1010:0x010a` when
loaded at segment `0x1010`.  `tools/unpack_lzexe.py` runs that original stub in
Unicorn (16-bit CPU, 1 MiB DOS-like flat memory) and dumps the loaded image.

- Relocated image load segment assumed by tests/tools: **0x1010** (linear 0x10100).
- Initialised image size: **0x23830** bytes (`re/oregon_unpacked.bin`).
- The unpacker's relocated stub occupies image offset `0x23830..0x24719`; this
  region is BSS in the game and is overwritten after startup (e.g. the main
  routine writes byte `[0x1520]`).
- Full NASM (ndisasm) disassembly: `re/oregon.asm`.
- Recursive disassembly of all code reachable from entry: `re/oregon_annotated.asm`
  and function/string map `re/functions.txt`.

## 2. Memory map and compiler conventions

The game is compiled with a 16-bit large-model C/C++ compiler.  Every module is
a separate code segment containing its own Pascal-style string literals
(1-byte length followed by bytes; pointer arguments point at the length byte).
Near calls inside a module are `E8`; cross-module calls are far `9A seg:off`.

Global data lives in one shared data segment.  The runtime startup at image
offset `0x20a40` executes `mov dx, 0x3241; mov ds, dx`; with load segment 0x1010
this maps to image offset **0x22310** (`DS:0`).  Annotated disassembly maps
`[addr]` globals to `DS + addr`.

Module bases (image offset of segment start; code address = base + IP):

| Image base | Role / notable strings |
|---|---|
| `0x00000` | Entry + main menu; string table at 0x0..0x31f |
| `0x00320` | Travel module: status screen, events, landmarks, villages, map, river/supply menus, Dalles branch |
| `0x04420` | River crossing logic (ford, caulk/float, ferry, guide, Barlow) |
| `0x06060` | Hunting module (targeting, animals, meat) |
| `0x07ce0` | Arrival/scoring, Top Ten, store, trade, pace, rations, rest, tombstones |
| `0x0c000` | Management / help / sound / main menu text |
| `0x0c6b0` | "Learn about the trail" pages |
| `0x0cdb0` | Misc UI/resource helpers |
| `0x0d080` | Family selection, Matt's General Store |
| `0x0f340` | Joystick calibration/input |
| `0x10490` | Text/graphics wrappers and BGI glue |
| `0x14c60` | Image load/display, video-mode probe and cropped blit helpers |
| `0x150c0` | Genus font + PCX library glue (font loader/provider) |
| `0x182e0` | PCX library glue (`pcxLib` from Genus Microprogramming) |
| `0x1ce10`, `0x1ceb0` | Runtime helpers |
| `0x20420` | Runtime / indirect call helpers |
| `0x20a40` | Borland-style C runtime startup (`DS` setup, interrupt vectors, helper calls) |

Common runtime helpers used by the code (segment relocated as `0x30b4`, base
image `0x20a40`):

- `0x30b4:0x0244` — stack allocation / stack check
- `0x30b4:0x064e`, `0x064e` region — string copy/sprintf-like formatting helpers
- `0x30b4:0x0b14`, `0x0b06`, `0x0b10`, `0x0b18` — 32-bit multiply/divide helpers

Strings embedded in executable modules are length-prefixed; control bytes such
as `0x02`, `0x03`, `0x08`, `0x14`, `0x18` select colours/fonts in the text
renderer, and `0x5c` (`\`) is a line break.

## 3. Global data segment (`DS`, image offset 0x22310)

Notable tables extracted:

### Landmark table — `DS:0x896`, 18 records of 0x25 (37) bytes

Record layout:
- `+0x00` `char name[28]`: Pascal string (length byte then ASCII, zero padded).
- `+0x1c` (absolute `0x8b2 + i*0x25`) fields accessed by code:
  - `+0x1c` `uint8 field0` — 20 (0x14) for records 0–4, 12 (0x0c) afterwards
  - `+0x1d` `uint8 next` — primary next landmark index (99 end sentinel)
  - `+0x1e` `uint8 alt_next` — alternate branch index, nonzero at South Pass (8)
    and Blue Mountains (16)
  - `+0x1f` `uint8 distance` — miles to next landmark
  - `+0x20` `uint8 alt_distance` — miles for alternate branch (125 at both forks)
  - `+0x21` `uint16 map_x` (accessed as word at `0x8b7`)
  - `+0x23` `uint16 map_y` (accessed as word at `0x8b9`)

Extracted values (`src/game_data.h`):

| # | Name | next | alt | dist | alt dist | map x,y |
|---|---|---|---|---|---|---|
| 0 | Independence | 1 | 0 | 102 | 0 | 579,149 |
| 1 | the Kansas River crossing | 2 | 0 | 83 | 0 | 551,145 |
| 2 | the Big Blue River crossing | 3 | 0 | 119 | 0 | 535,136 |
| 3 | Fort Kearney | 4 | 0 | 250 | 0 | 503,134 |
| 4 | Chimney Rock | 5 | 0 | 86 | 0 | 461,130 |
| 5 | Fort Laramie | 6 | 0 | 190 | 0 | 414,123 |
| 6 | Independence Rock | 7 | 0 | 102 | 0 | 371,111 |
| 7 | South Pass | 9 | 8 | 57 | 125 | 338,117 |
| 8 | Fort Bridger | 10 | 0 | 162 | 0 | 305,136 |
| 9 | Green River crossing | 10 | 0 | 144 | 0 | 306,121 |
| 10 | Soda Springs | 11 | 0 | 57 | 0 | 292,116 |
| 11 | Fort Hall | 12 | 0 | 182 | 0 | 257,107 |
| 12 | the Snake River crossing | 13 | 0 | 114 | 0 | 212,100 |
| 13 | Fort Boise | 14 | 0 | 160 | 0 | 194,85 |
| 14 | the Blue Mountains | 15 | 16 | 55 | 125 | 165,71 |
| 15 | Fort Walla Walla | 16 | 0 | 120 | 0 | 160,57 |
| 16 | The Dalles | 17 | 0 | 100 | 0 | 139,62 |
| 17 | the Willamette Valley | 99 | 0 | 0 | 0 | 109,62 |

### Other data tables

- `DS:0x6cc`: 12 month names, fixed 11-byte Pascal slots (January..December).
- `DS:0xc89..`: weather, health, pace, ration and illness name strings.
- `DS:0x354`: 4 signed word pairs used as hunting target velocity/direction
  values: `(0,4) (4,2) (4,0) (4,-2)`.
- `DS:0x6cd` etc.: default party names (Zeke, Anna, Mary, Joey, Beth, ...),
  original Top Ten names and landmark name strings used by the map.

## 4. Resource files

All resources in `original/v2.0/` are embedded byte-for-byte as C arrays in
`src/assets_data.cpp` (`tools/generate_assets.py`):

- `OTMCGA.PCL` (321139 bytes): Genus `pcxLib` archive, 28 PCX images.
- `OTCGA.PCL` (189831 bytes): CGA version, 27 PCX images (embedded, decoder
  supports 2bpp; the SDL build uses the MCGA set for 320x200x256).
- `LOGO.256`, `LOGO.004`: PCX logos (256-colour and 4-colour).
- `PAL.256`: 256-colour palette; last 768 bytes after `0x0c` marker.
- `BIT8X8.GFT`: Genus 8x8 font file.  Header is 0x54 bytes (`BIT8X8`
  signature, first/last char at +0x24/+0x26, offset table file offset at
  +0x48, compressed-stream offset at +0x4c, glyph count at +0x50, row count at
  +0x52).  The table of 257 word bit-offsets describes per-glyph widths (7 or
  8 bits); glyph data is bit-packed, 8 row passes of 256 bytes.  The loader at
  image `0x150c0:0x0f32` writes a runtime font object (width table at +0x54,
  bitmap far pointer at +0x4c) and is emulated in the parity test so the C++
  decoder is compared against all 256 decoded glyphs.
- `DIALOGS.REC` (14586 bytes): 51 dialogue entries padded to multiples of
  143-byte blocks.  Entry: `speaker[30]` (Pascal string + zero pad), then
  `uint8 msg_len` + message text.
- `HISCORES.REC` (180 bytes): 10 records of 18 bytes: length-prefixed name
  padded to 16 bytes, then `uint16 score` (LE).
- `TOMB.REC` (110 bytes): 2 records of 55 bytes; name at +4, epitaph at +14
  (Pascal strings), date/score bytes elsewhere.
- `GAMES.REC`, `JOYCAL.REC`, `SONGS.TXT`, `HMS306.ITM`, `CONFIG.CLS`,
  `CGA.BGI`, `VGA256.BGI`.

### PCL/PCX structure

`OTMCGA.PCL` starts with a `pcxLib` header/copyright then a sequence of
standard PCX images.  Each image is followed by metadata containing the
resource name (e.g. `ANIMALS .PCC`, `HUNTER  .PCC`, `SUPPLIES.PCC`,
`P0`..`P17` .PCC, `MAP .PCX`) and a new PCX header follows.  `AssetStore`
scans for PCX headers, decodes RLE planes according to `bpp/planes/bpl`, and
associates the preceding metadata name.  The PCX palette is not stored per
image; the game uses the global `PAL.256` palette for 8-bit MCGA images.

## 5. Reconstructed routines and Unicorn tests

Tested against the original machine code in `tests/parity_test.cpp` (C++ with libunicorn):

| Reconstructed function | Original location | Calling convention notes |
|---|---|---|
| `ot_min(a,b)` | image `0x6060:0x07e8` | `ret 6`; args at `[bp+6]`, `[bp+8]` (compiler pushes `bp` as hidden word) |
| `ot_max(a,b)` | image `0x6060:0x0815` | same |
| `ot_rects_intersect(a,b)` | image `0x7ce0:0x2a16` | far pointers at `[bp+6]` / `[bp+0xa]`; compares raw words `[0],[2],[4],[6]` |
| `ot_hunt_step(animalX,target,g342,g343,...)` | image `0x6060:0x0eec` | struct pointer `[bp+4]`; reads signed byte at `ptr-0x20`, writes facing byte `ptr-0x37` and offset word `ptr-0x36` |
| `kLandmarks[18]` | image `0x22310+0x896` / fields at `+0x8b2+i*0x25` | compared field-by-field against emulated memory |
| `BitmapFont::decodeGft` | image `0x150c0:0x0f32` | original loader executed with int 21h hooks; compares widths and all 256x8 glyph rows |
| `otStringWidthPx` | image `0x10490:0x0e17` | Pascal string length * 8 px |
| `otWrapText` | image `0x10490:0x1938` | original word-wrap routine compared for real menu strings, widths and random word streams |

Unicorn harness setup: load `re/oregon_unpacked.bin` at linear `0x10100`
(segment 0x1010), set `DS = ES = 0x3241`, stack in a scratch segment, write a
return sentinel at `0xFFF0`, and stop when the sentinel is reached.  The
original runtime stack-check helper `lcall 0x30b4:0x244` executes normally
inside the emulator.

## 6. Gameplay details observed in the original

- Main menu: Travel the trail / Learn about the trail / See the Oregon Top Ten
  / Turn sound on-off / Choose Management Options / End.
- Occupations: banker from Boston ($1600), carpenter from Ohio ($800), farmer
  from Illinois ($400); score multiplier 1×/2×/3×.
- Store prices (strings in `0x0d080`): oxen $40 per yoke (2 oxen, max 20
  oxen), food 20¢/lb (max 2000 lb), clothing $10/set, ammunition $2/box of 20,
  spare parts (wheel/axle/tongue) $10 each, max 3 spare parts of each type.
- Pace choices: steady, strenuous, grueling.  Rations: filling, meager,
  bare bones.  Weather strings: very cold, cold, cool, warm, very hot, rainy,
  snowy, very rainy, very snowy.
- River crossings at Kansas River, Big Blue River, Green River, Snake River,
  with options to ford, caulk and float, take a ferry, hire a Shoshoni guide
  for sets of clothing, wait, or get information.
- The trail divides at South Pass and the Blue Mountains (fields `alt_next`);
  at The Dalles choose between floating the Columbia River or paying $9 for
  the Barlow Toll Road.
- Arrival scoring: per living party member in good/fair/poor/very poor health
  500/400/300/200 points; wagon 50; each ox 4; each spare part 2; each set of
  clothing 2; each 50 bullets 1; each 25 lb food 1; each $5 cash 1; multiplied
  by occupation factor.

## 7. Exact UI layouts transcribed from assembly

### Main menu (module `0x00000`, `0x10490:0x2be1`, `0x10490:0x1855`)

- `0x10490:0x2be1` calls image blit `0x14c60:0x3ea` for `BANNER.PCC`:
  crop rect `DS:0xc80 = (0,0,306,29)` at `(8,0)`, and `1df2(165,30)` draws
  crop rect `DS:0xc68 = (0,36,306,19)` at `(8,30)` and `(8,165)`.
- `0x10490:0x1855(X,Y,str)` is the 9-px-pitch, backslash-newline Pascal string
  printer; it stores the final cursor at `DS:0x157a` (X) and `DS:0x157c` (Y).
  Each `'\'` advances Y by 9 (consecutive breaks produce blank lines); after
  the final segment it stores `Y+9`.
- Main menu text: `0x1855(36, 63, "You may:\\  1. ... 4. Turn sound ")`
  gives lines at Y=63,81,90,99,108 and final stored Y=117, end-of-line cursor
  (164,108). The sound state string `"off"`/`"on"` (CS:0x68/0x6c) is drawn at
  `(164,108)` via `0x10490:0x1521`. Then `0x1855(36,117, suffix + prompt)`
  draws `5.` at 117, `6.` at 126, blank 135, prompt `"What is your choice? "`
  at 144; the input cursor sits at `(204,144)`.

### Travel status/menu screen (`0x320:0x3cb3`)

- Clear screen; text attributes white-on-black (`0x10490:0xe9b(3,0)`).
- If `DS:0x1729` (people/talk flag) is set, display the current landmark name
  via `0x10490:0x1f1b` (strips a leading `"the "`) centered at X=160, Y=0
  using `0x10490:0x1b3c`.
- Date string from `0x10490:0x2c1e` (`"<Month> <day>, <year>"`, the `0x30b4:0x1000`
  integer formatter uses width 0 so no leading zero) centered at X=160, Y=9.
- `setfillstyle(pattern=1, color=3)` (`0x1ceb0:0xcda`) + `bar(2,28,310,72)`
  (`0x1ceb0:0x16e9`) fills a white status box.
- Black-on-white (`0xe9b(0,3)`) status text printed by `0x1855(14, 32, ...)`:
  `Weather: <table 0xc88>\Health: <0xcf6>\Pace: <0xd22>\Rations: <0xd44>`.
  Tables are 11-byte Pascal slots: weather 10 entries (very cold..very snowy),
  health 4 entries (good, fair, poor, very poor), pace 3, rations 3.
- White-on-black (`0xe9b(3,0)`): `0x1855(2,78,"You may:\")` yields stored
  Y=96; menu items `0x1855(32,[157c], "1. ...\...7. Attempt to trade")` land
  at Y=96,105,...,150 (`final Y=159`). With flag `0x1729` set:
  `8. Talk to people` at 159 and, if `0x320:5` is true, `9. Buy supplies` at
  168; otherwise `8. Hunt for food` at 159. Prompt `"What is your choice? "`
  is printed at `(2,192)`, exactly filling rows 192..199.

### Management Options screen (`0xf340:0xfad`)

- `cleardevice`; centered title `"The Oregon Trail"` at X=160,Y=0 and
  `"Version 2.0"` at X=160,Y=10 (`0x10490:0x1b3c`).
- `0x1ceb0:0x17db(1)` + `0x1ceb0:0x16a1(0,22,319,22)` draws the horizontal
  separator line at Y=22; centered heading `"Management Options"` at Y=27.
- Menu block `0x1855(26,53, ...)` (X = `DS:0x6a0 - 0x0a` = 26): lines at
  Y=53 ("You may:"), 71..116 (items 1..6), with joystick state string
  `"on"`/`"off"` (CS:0xf40/0xf43 selected by flag `DS:0x1411`) appended at the
  saved end-of-line cursor `(178,116)`. Second `0x1855(26,125, suffix+prompt)`
  draws item 7 at 125, item 8 at 134, blank 143, prompt `"What is your choice? "`
  at 152; input cursor `(194,152)`. Accepts keys 1-8, loop redraws after each
  operation (clear screen before action at `0xf340:0x109f`).
