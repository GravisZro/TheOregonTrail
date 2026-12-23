# TP 5.0 compiler/linker reverse-engineering

Goal: explain the v2.1 linker/BSS layout, specifically why the `UGLOBALS`
BSS block lands at `DS:0x1672` instead of `DS:0x1572` (`+0x100`).

Source binary:

```text
other/compiler/TPC.EXE
sha256 095e26ddb83386eb8d90509faf1e9a3d63a2f81fffb43fb2ff7968b228936c34
```

`TPC.EXE` is the integrated Turbo Pascal 5.0 compiler/linker. There is no
separate linker executable and no verbose link switch; `/L` only moves the
link buffer to disk.

> **2026-12-22 update:** the experimental `UD00..UD16` pad-delimited data-unit
> split described below was superseded by `uinit.pas`, a single typed shared
> data unit with semantic variable names.  The split experiments remain here
> as the link-order evidence that made the single-unit layout safe.

## MZ header

```text
load image: 0xDC5D bytes after the 0x200-byte header
e_cs = 0x0000
e_ip = 0x0000
e_ss = 0x1127
e_sp = 0x2000
e_minalloc = 0x0562 paragraphs
```


## MZ memory fields: where TPC writes them (2026-12-22)

The EXE header is written at load-image offset **0x7FA8**.  The signature
store is the easiest anchor:

```text
00007FD0  mov es,[0x490c]
00007FD4  mov word [es:0x0],0x5a4d      ; "MZ"
```

The memory fields are computed with these instructions:

```text
00008021  mov ax,[0x4910]        ; load image size, bytes
00008024  add ax,0x0f
00008027  shr ax,4               ; image_paras = ceil(image/16)
0000802B  add ax,[0x18fa]        ; + code base paragraphs
0000802F  mov bx,[0x1922]        ; e_sp = {$M} stack bytes
00008033  add bx,0x0f
00008036  shr bx,4               ; stack_paras
0000803A  add bx,[0x18fc]        ; e_ss
0000803E  add bx,[0x4914]        ; code segment paragraphs
00008042  sub bx,ax              ; delta
00008044  mov ax,[0x1924]        ; {$M} heap-min, already paragraphs
00008047  add ax,bx
0000804E  mov [es:0xa],ax        ; e_minalloc
00008052  mov ax,[0x1926]        ; {$M} heap-max, already paragraphs
00008055  add ax,bx
0000805C  mov [es:0xc],ax        ; e_maxalloc
```

For the single-segment programs checked here `[0x4914] == [0x18fa]`, so the
observable rule is:

```text
delta       = ceil(e_sp/16) + e_ss - ceil(load_image_size/16)
e_minalloc  = heap_min_paragraphs + delta
e_maxalloc  = heap_max_paragraphs + delta
```

`re/tp5/check_header.py` recomputes both fields from a built EXE.

Verification:

| EXE | e_ss | image paras | stack paras | heap min/max | header | formula |
|---|---:|---:|---:|---:|---|---|
| TP5 empty program | `0x0074` | 79 | 2500 | 0 / 45000 | `09E9/14E6` | `09E9/14E6` |
| rebuilt v2.0 | `0x25EB` | 9073 | 2500 | 0 / 45000 | `0C3E/173B` | `0C3E/173B` |
| rebuilt v2.1 | `0x274A` | 9376 | 2500 | 40000 / 45000 | `1632/176B` | `1632/176B` |
| original v2.0 unpacked | `0x25EB` | 9073 | 2500 | 0 / 45000 | `0000/173B` | `0C3E/173B` |

Consequences:

- `e_minalloc` is dominated by the stack plus the gap between the file image
  and `e_ss` (the BSS region).  For rebuilt v2.0 that is
  `0x27A + 0x9C4 = 0xC3E` paragraphs.
- TP5 rejects negative stack/heap values, and the `add` path clamps overflow
  to `0xFFFF`, not zero.  There is therefore no valid `{$M}` combination
  that makes this linker write `e_minalloc = 0` for the v2.0 layout.
- v2.1 matches the formula exactly with
  `{$M 40000,40000,45000}`.
- original v2.0 carries `e_minalloc = 0` while every other header field
  (including `e_maxalloc`) matches the formula.  That value did not come
  from this TPC header writer; it was changed after linking (header
  optimizer, or a different writer), not by a source directive.
### Brute-force check of the conversion routine

`re/tp5/para_conv.asm` is a small DOS COM program containing the exact
`0x02AA` conversion routine.  It scans `0x00000..0xFFFFF` and prints every
input whose paragraph result is `0x63C0`:

```text
nasm -f bin -o paracnv.com re/tp5/para_conv.asm
paracnv.com
```

Output:

```text
bytes=0x63BF1 -> paragraphs=0x63C0
...
bytes=0x63C00 -> paragraphs=0x63C0
matches=0010
```

So the complete pre-image of `0x63C0` is `0x63BF1..0x63C00` (16 values).
Inputs above `0xFFFF0` fail the linker's high-word check.

### Exhaustive header-path search

`re/tp5/header_bruteforce.asm` emulates the complete `e_minalloc` path for
all 16-bit stack sizes and all 16-bit heap-minimum paragraph counts,
including values the directive parser would reject:

```text
for stack = 0x0000..0xFFFF:
    stack_paras = ((stack + 15) >> 4)      ; 16-bit truncating
    delta       = stack_paras + 0x25EB - 0x2371
    for heap = 0x0000..0xFFFF:
        ax = heap + delta
        if carry: ax = 0xFFFF
        if ax == 0: report match
```

Build/run:

```text
nasm -f bin -o hdrbrute.com re/tp5/header_bruteforce.asm
hdrbrute.com
```

Run under DOSBox with `core=dynamic` and `cycles=max`; exhaustive result:

```text
Scanning stack 0000..FFFF x heap-min 0000..FFFF
matches=0000
```

So no 16-bit stack/heap-min combination produces `e_minalloc = 0`, valid or
invalid.  This matches the backwards derivation: zero requires
`heap-min + delta = 0` with CF clear, while the only wrap to zero sets the
carry and is clamped to `0xFFFF`.

### Working backwards from a target of zero

The store is:

```text
8044  mov ax,[0x1924]     ; heap-min paragraphs
8047  add ax,bx
8049  jnc 0x804e
804b  mov ax,0xffff        ; carry path
804e  mov [es:0xa],ax      ; e_minalloc
```

For `e_minalloc = 0`, the store must receive `AX=0` with `CF=0`, which for
16-bit unsigned addition requires both operands to be zero:

```text
heap-min paragraphs = 0
bx = 0
```

With `[0x4914] == [0x18fa]` this means:

```text
0 = ceil(e_sp/16) + e_ss - ceil(image_size/16)
  = 0x09C4 + 0x25EB - image_paras
image_paras = 0x2FAF
```

The load image would have to be `0x2FAF` paragraphs (195,312 bytes) instead
of `0x2371` (145,168 bytes), i.e. include the BSS/stack hole in the file.
No `{$M}` directive changes that.

The mathematically required heap value is:

```text
heap-min = -0x0C3E = 0xF3C2 paragraphs = 62402 paragraphs = 998432 bytes
```

but `0xF3C2 + 0x0C3E = 0x10000` sets `CF`, and the linker replaces the
result with `0xFFFF`.  This was checked with TPC:

| `{$M ...}` heap min/max | result |
|---|---|
| `65535 / 65535` | `e_minalloc = 0x1C3E` |
| `65536 / 65536` | `e_minalloc = 0x1C3E` |
| `998432 / 998432` | rejected, `Error 17: Invalid compiler directive` |
| `1048560 / 1048560` | rejected |
| `1048575 / 1048575` | rejected |

So neither a valid value nor an accepted overflow value produces zero.


## Initial segment map (radare2)

```text
seg_000  0x0000..0xB7EF   main code
seg_001  0xB7F0..0xBE6F
seg_002  0xBE70..0xBEDF
seg_003  0xBEE0..0xC0BF
seg_004  0xC0C0..0xC1EF
seg_005  0xC1F0..0xC3AF
seg_006  0xC3B0..0xC44F
seg_007  0xC450..0xC4CF
seg_008  0xC4D0..0xC5EF
seg_009  0xC5F0..0xC7CF
seg_010  0xC7D0..0xDC5C  messages/map tables
```

Relevant strings in `seg_010`:

```text
0x08FA  "Data segment too large"
0x10BB  "DATA"
0x10C6  "HEAP"
0x10E8  "Publics by Value"
```

## Experiments already done

- Empty units, with or without an empty initialization block, do not change
  BSS offsets.
- Unit data blocks are word-aligned (one pad byte after an odd-sized block),
  not 256-byte aligned.
- Moving `UGlobals` in `uses` does not move the v2.1 `+0x100` gap.
- TP 6.0 produces different module code and is ruled out.

## Next

Locate the linker code that reads a unit's data-size fields and assigns the
DATA/BSS base. Candidate areas are the code that emits `DATA`/`HEAP` map
lines and the "Data segment too large" check. Ghidra/radare2 can be used on
`other/compiler/TPC.EXE`; the generated disassembly is reproducible with
`analyze.py`.

## BSS block identification (v2.1)

Temporary public markers were inserted at the start of each game unit's BSS
and referenced from `oregon.pas`. In the resulting MAP:

```text
0x1572  MK_UTRAVEL
0x1574  MK_URIVER
0x1576  MK_UHUNT
0x1578  MK_UARRIVAL
0x157A  MK_UMGMT
0x157C  MK_ULEARN
0x157E  MK_USAVE
0x1680  MK_USETUP      <- 0x100 gap after USAVE
0x1682  MK_UOPTIONS
0x1684  MK_UUI
0x1686  MK_UIMAGE
0x1688  G_1572
```

Markers for `UPCX`, `UFONT`, `UMEM` and `ULICENSE` land at `0x1C12+`,
after `UGLOBALS`.

So the `0x100` block is **not** a game unit and **not** one of the reconstructed
libraries. It is exactly `0x100` bytes and sits between `USAVE` and `USETUP`.

It turned out to be `USAVE.GameName: string` — a 256-byte global declared in
USAVE. The original code references it at `DS:0x16DA`, inside the shared
global block. Declaring it in USAVE made it a separate 0x100-byte BSS block
before `UGLOBALS`.

Fix: alias `USAVE.GameName` to `UGlobals.G_16DA` and split the UGLOBALS pad
accordingly. This moves the entire BSS layout back to the original offsets:
`G_1572 = 0x1572`, `G_1693 = 0x1693`.

## Unit-init entry behavior (TP 5.0)

Controlled TPU experiments:

- `E0`: empty unit init.
- `E1`: one Pascal procedure + init.
- `E2`: two Pascal procedures + init.
- `T3`: external `{$L}` object + init.

In every linked program the linker emitted the unit-init call as:

```text
lcall UNIT_SEGMENT:0000
```

TPC always places the unit entry/trampoline at offset 0. External `{$L}`
object code is appended after the compiler-generated entry/stub, not before
it. `{$L}` placed before `unit` also does not change that order.

So TP 5.0 has no source-level way to produce a unit init entry at `0x9E5`.
The original `ULICENSE` entry at `0x9E5` is therefore a special build
artifact, not normal TPC unit emission.

A post-link fix was validated: swap the 12 bytes in `OREGONTRAIL` from

```text
0x123: prologue (7) + ULICENSE call (5)
```

to

```text
0x123: ULICENSE call (5) + prologue (7)
```

This makes `OREGONTRAIL` verify `803/803` while leaving `ULICENSE` exact.

## Implementation language (2026-12-21)

`TPC.EXE` 5.0 is written in **Turbo Pascal** and was compiled with **Turbo
Pascal 3.0**. It is not a TP 4/5 self-hosted build.

Evidence:

| Property | `TPC.EXE` 5.0 | TP 5.0 output | `TURBO.EXE` 5.0 (IDE) |
|---|---|---|---|
| procedure prologue | `55 8B EC` (TP3) | `55 89 E5` | `55 89 E5` |
| runtime startup | monolithic TP3 stub at `CS:0000` | unit-init calls | TP4/5 startup |
| `55 89 E5` count | 0 | 271 in OREGON.EXE | present |

The same split holds across versions:

| Version | `TPC.EXE` | `TURBO.EXE` |
|---|---|---|
| 5.0 | `8B EC`, TP3 stub | `89 E5`, self-hosted |
| 6.0 | `8B EC`, TP3 stub | `89 E5`, self-hosted |
| 7.0 | `8B EC`, TP3 stub | `89 E5`, self-hosted |

So the command-line compiler is bootstrapped with the TP3 code generator
across at least TP 5, 6 and 7, while the IDE is self-hosted. The source
dialect is TP3-compatible Turbo Pascal: no units, no long strings, no
`initialization`/`finalization` sections.

The TP 5.0 install set only ships the TP3 *compatibility unit*
(`TURBO3.ARC` -> `TURBO3.TPU`, `GRAPH3.TPU`, `UPGRADE.EXE`), not the TP3
compiler itself, so the exact TP3 build used by Borland is not in the tree.

## TPU init record (2026-12-21)

The TPU trailer stores a variant record immediately before the code:

```text
no init section:  FF FF FF FF                      (no init record)
init section:     07 00 00 00  0E 00 00 00  <objsize>
```

`07` is the compiler entry/trampoline size; `0E` is a constant; `<objsize>`
is the size of the `{$L}` object code when one is present. The linker emits
a unit-init call only when the init record is present. The call target is the
object's public `INIT` symbol when the TPU symbol table has one, otherwise
offset 0 of the unit.

Controlled results:

| Case | Code | Init entry | Call |
|---|---|---|---|
| `E0` empty unit + `begin end.` | `0x007` | `0` | yes |
| `E1` one procedure + `begin end.` | `0x015` | `0` | yes |
| `E2` two procedures + `begin end.` | `0x023` | `0` | yes |
| `E4` one procedure + non-empty init | `0x019` | `0` | yes |
| `glob4` object + `begin end.` | `0x9EC` | `0` | yes |
| `f1` object with `INIT` + `begin end.` | `0x9F3` | `0x9EC` | yes |
| `f4` object with `INIT`, no `begin end.` | `0x9EC` | none | no |
| original ULICENSE | `0x9EC` | `0x9E5` | yes |

TP 5.0 cannot produce the original row from source. Adding `begin end.`
sets the init record but inserts the 7-byte compiler entry before the object
code, moving the target to `0x9EC` (case `f1`). Omitting it leaves the object
code at 0 but clears the init record, so no call is emitted (case `f4`).

A direct TPU patch was tested: replacing the `FF FF FF FF` marker with
`00 00 00 00` + `E5 09` makes the linker emit the call, but it targets
`0x00E6` instead of `0x9E5`. The marker is a variant-record tag, not an
offset, so this is not a valid fix.

## Source reconstruction

`re/tp5/src/` contains a Turbo Pascal reconstruction of the unit-init
decision (`tp5init.pas`). It models the code layout, the TPU init record and
the linker call, and its test harness reproduces every case above. It is a
functional reconstruction, not a byte-identical reimplementation of
`TPC.EXE`. See `re/tp5/src/README.md`.

The original `ULICENSE` layout therefore points at a patched compiler or a
TPU post-process. The validated fallback remains the deterministic 12-byte
`OREGONTRAIL` call/prologue swap.

## BSS allocation rule (2026-12-21)

Controlled TPU experiments show that TP 5.0 (and TP 6.0) allocate a unit's BSS
only when the data is actually referenced:

- a unit whose procedure is used but whose `var` is never referenced gets no
  BSS block (`p.pas` data stays at `0x484`);
- referencing the variable (directly, or via an `absolute` alias that is then
  used) allocates the whole block;
- the blocks are laid out contiguously in **reverse `uses` order**.

Example: units `A`/`B`/`C` with BSS `0x100`/`0x200`/`0x300` and `uses A, B, C`
place `C` at `0x3C`, `B` at `0x33C`, `A` at `0x53C`.

The original v2.1 library BSS (`UPCX` `0x213D..0x3B52`, `UFONT`
`0x1D20..0x213C`, `ULICENSE` `0x1B14..0x1D1F`) is not referenced by the game
code, yet it is present. The original `{$L}` objects carried relocations to
their data, which marked it used. Our reconstructed `lib/*.ASM` objects use
raw absolute offsets with no relocations, so the linker skips the BSS.

This is the remaining blocker for byte identity. The next step is to rebuild
the library ASM objects with symbolic data references (`EXTRN` + relocations)
so the linker allocates the original BSS blocks at the original offsets.

## Cross-unit `absolute` and data-block order (TP 5.0)

Two controlled experiments were run with the bundled TP 5.0 compiler.

### Cross-unit `absolute`

```pascal
unit A;
interface
var X: Byte;
implementation
begin X := 0; end;
end.

unit B;
interface
uses A;
var Y: Byte absolute A.X;
implementation
begin Y := 42; end;
end.

program Main;
uses A, B;
begin
  B.Y := 7;
  Writeln(A.X);
end.
```

`TPC` accepts `Y: Byte absolute A.X`. `B` reports **0 bytes data**, and the
program prints `7`: `Y` aliases `A.X` and does not allocate a second store.
This means moving storage to an owning unit and keeping `absolute` aliases in
the other units is viable.

### Data-block order

Three units `A`, `B`, `C` each declare a 10-byte array.  With

```pascal
program Main;
uses A, B, C;
```

the map places the blocks in reverse uses order:

```text
CDATA 0x003C
BDATA 0x0046
ADATA 0x0050
```

With `uses C, B, A` the order becomes `ADATA`, `BDATA`, `CDATA`.  The unit data
blocks are therefore laid out in the reverse of the main program's `uses`
order (equivalently, in link order).  To reproduce a target DS block order,
list the units in reverse order in the main program's `uses` clause, or control
the link order directly.

These results remove the cross-unit `absolute` uncertainty; the remaining
layout problem is choosing the original unit block order and per-unit
declaration order.

### Moving storage: data order vs code order

A first real move was tested: `G_1400..G_140C` (the four UHUNT image
pointers) were declared as normal `UHUNT` interface variables and removed
from `UGLOBALS`, and `UHunt` was moved to the end of `oregon.pas`'s `uses`
list so its data block would be first.

Result:

- the data layout was preserved: `G_1410`, `G_1412`, `G_141A`, `G_1520`,
  `G_1588`, `G_179C`, `G_189C` all stayed at their original offsets;
- the code order changed: `UHUNT` moved from `0x06060` to `0x04420`, and
  `URIVER` moved from `0x04420` to `0x060A0`;
- the resulting `OREGON.EXE` was therefore not byte-identical.

So the data block can be placed correctly, but in this build the main
program's `uses` order controls both code and data order.  A byte-identical
move needs a way to decouple the two (for example a dedicated data-order
unit, or a linker-order mechanism) before storage can be moved out of
`UGLOBALS`.

## Data-layout routine (`TPC.EXE CS:0x772A`)

The linker's data-segment layout routine is at `CS:0x772A`:

- it walks a linked list of unit records starting at `DS:0x18D0`;
- each record's next pointer is at `+0x4`;
- the data-entry array is `+0xC..+0xE`, with 8-byte entries;
- for each entry it stores the running offset at `[entry]` and adds
  `[entry+2]` (the entry size) to the running offset;
- after the array it updates the unit's DATA/BSS sizes at `+0x26/+0x28` and
  follows `[es:0x4]` to the next unit.

The map emitter at `CS:0x998F` then prints:

```text
DATA  start DS:0x18FA  length DS:0x18BE
STACK start DS:0x18FC  length DS:0x1922
```

The linked-list order is built by the unit loader; the writes to `DS:0x18D0`
around `CS:0x0A66`, `0x0BBB`, `0x0F2B` and `0x1210` determine it.  The A/B/C
experiments show the resulting data-block order is the reverse of the main
program's `uses` order.

This identifies the exact place to look for a code/data decoupling: the list
order is shared by the code and data layout paths, so moving a unit's data
entries independently of its code entry requires either a separate list entry
or a post-link layout patch.

### Two unit lists: `DS:0x18D0` and `DS:0x18CE`

The loader maintains two linked lists:

- `DS:0x18D0` — walked by the data-layout routine at `CS:0x772A`;
- `DS:0x18CE` — a second list, updated alongside it around `CS:0x0B75`
  and `CS:0x0BBB`.

At `CS:0x0A66` a new unit record is **prepended** to `0x18D0`:

```asm
mov ax,[0x18d0]
mov [es:0x4],ax
mov [0x18d0],es
```

Because `CS:0x772A` walks the list from head to tail, the data blocks are
laid out in reverse insertion order.  The two lists can therefore carry
different orders: the v2.0 map already shows different code and data orders,
which is why `UHUNT` can have data at `0x1400` while its code stays at
`0x06060`.

The remaining RE target is the insertion logic at `CS:0x0B75`/`0x0BBB` and
the traversal that feeds the two lists.  If the code and data lists are
populated from different traversals, a data-only reorder is possible without
changing the code list.

### Data-order unit experiment

A second move was tried to decouple code and data without changing `UHUNT`'s
position in the main `uses` list:

- the four image pointers were moved to `UHUNT`'s **interface**;
- a new `UDataOrd` unit used `UHunt` and referenced all four pointers;
- `UDataOrd` was placed last in `oregon.pas`'s `uses` list, while `UHUNT`
  stayed in its original third position.

Result:

- data layout preserved: `HUNTERIMAGE`/`TERRAINIMAGE`/`ANIMALSIMAGE`/
  `SUPPLIESIMAGE` at `0x1400..0x140C`, and `G_1410..G_189C` unchanged;
- `UHUNT`'s code stayed after `URIVER` (relative order preserved);
- but `UDataOrd` itself emitted a `0x5D`-byte code segment at `0x00320`,
  shifting every later code segment, so the executable was still not
  byte-identical.

This confirms the data-order mechanism works, but the trigger unit must have
**zero code size** or be inserted only into the data list.  The remaining
options are a zero-code data reference (e.g. a typed constant/pointer) or a
linker-list patch.

### Split-unit decoupling (confirmed)

A controlled experiment shows code and data order can be controlled
independently by splitting a module into a **code unit** and a **data unit**:

```pascal
unit AData;  interface var AI: Byte; implementation end.
unit ACode;  interface uses AData; procedure TouchA;
             implementation procedure TouchA; begin AI := 1; end; end.
unit BData;  interface var BI: Byte; implementation end.
unit BCode;  interface uses BData; procedure TouchB;
             implementation procedure TouchB; begin BI := 2; end; end.
program Main; uses ACode, BCode, AData, BData;
```

Result:

| Unit | Code | Data |
|---|---:|---:|
| `ACode` / `BCode` | 32 bytes each | 0 |
| `AData` / `BData` | 0 | 2 bytes each |

- code order: `MAIN`, `BCODE`, `ACODE` (the data units have 0 code, so they
  do not shift the code segments);
- data order: `BI` at `0x3C`, `AI` at `0x3E` (reverse order of the data
  units in `uses`).

So the main program's `uses` list can be arranged as:

```text
<code units in reverse desired code order>,
<data units in reverse desired data order>
```

The code units carry no data and the data units carry no code, so each list
controls only its own layout.  This is the mechanism that can remove
`UGLOBALS` while preserving both code and data order.

### Successful UHUNT split (byte-identical)

The split-unit mechanism was applied to the real v2.0 build:

- `uhuntd.pas` is a data-only unit containing the four image pointers
  (0 code, 16 bytes data);
- `uhunt.pas` is the code unit, `uses UHUNTD`, and no longer declares the
  pointers;
- the four `G_1400..G_140C` stores are removed from `uglobals.pas`;
- `oregon.pas` uses the original code-unit order and then
  `..., UGlobals, UHUNTD`.

Result:

```text
code:  OREGONTRAIL 0x00000, UTRAVEL 0x00320, URIVER 0x04420,
       UHUNT 0x06060, UHUNTD 0x07CE0 (0 bytes), UARRIVAL 0x07CE0, ...
data:  HUNTERIMAGE 0x1400, TERRAINIMAGE 0x1404,
       ANIMALSIMAGE 0x1408, SUPPLIESIMAGE 0x140C,
       G_1410..G_189C unchanged
```

`OREGON.EXE` is **byte-identical** to the reference (same SHA-256, `cmp`
reports no differences).  The zero-code data unit did not shift the code
segments, and the data units controlled the data order independently.

This split is now applied in the repository: `pascal/v2.0/uhuntd.pas` is the
data unit, `pascal/v2.0/uhunt.pas` uses it, and `pascal/v2.0/build.bat`
compiles `uhuntd.pas` before `uhunt.pas`.  A fresh build of the modified
sources is byte-identical to the pre-split build.

This is the recipe for removing `UGLOBALS`:

1. split each module into a code unit and a `<UNIT>D` data unit;
2. keep the code units in the original main `uses` order;
3. put the data units after the code units, in reverse target data order;
4. compile the data units before the code units that use them;
5. verify `OREGON.EXE` against the reference after each split.

### Full data-unit experiment and the TP5 alias limit

A full split was attempted: 22 data units (`UD01..UD22`) for the remaining
blocks, `UGLOBALS` reduced to an empty compatibility unit, and every code
unit's aliases changed to point directly at the data units.

The build reached `uimage.pas` and failed with:

```text
uimage.pas(67): Error 136: Invalid indirect reference.
    GraphicsColourFlag := 0;
```

`GraphicsColourFlag` is an interface variable in `UUI` that is now an
`absolute` alias to a data-unit byte array.  TP5 allows reading such an
imported alias but rejects writing through it.  The same pattern would affect
other shared interface variables.

This is the current blocker for removing `UGLOBALS` completely.  The
workarounds are:

1. data units declare the **typed** variables (needs a shared type unit so
   both the data unit and its users see the type), or
2. keep the interface-shared variables in `UGLOBALS` and split only the
   implementation-local/shared data, or
3. expose the data through accessor procedures instead of absolute aliases.

The UHUNT split remains valid and byte-identical; it uses only implementation
data and does not hit this limit.

### Typed data units: the link-order blocker

Typed data units (`UD01..UD22` with real `Byte`/`Word`/`Integer`/`Real`/
`string`/`Pointer`/`TScoreTable`/`TTombstone` declarations, plus a shared
`UTypes` unit) fixed the TP5 error 136, provided the importing unit also
`uses` the data unit directly:

- `UIMAGE` needed `UD21` in its uses to write `GraphicsColourFlag`;
- `UMGMT` needed `UD16` in its uses to read `UUI.HighScores`.

The full build then linked, but the data layout was wrong:

```text
D_G_1554 0x1400   (target G_1554 0x1554)
D_G_1740 0x1414   (target G_1740 0x1740)
D_G_1742 0x1416   (target G_1742 0x1742)
...
```

The data units are now used by many code units, and their link order is
determined by those code-unit `uses` clauses rather than solely by the main
program's data-unit order.  The UHUNT split works because `UHUNTD` is used by
only one code unit and the main program; the general case does not.

The remaining options are:

1. isolate data units from code-unit `uses` (e.g. accessor procedures in a
   single data-order unit), or
2. patch the linker's data list to place the data units in the target order,
   or
3. keep `UGLOBALS` for the shared storage and split only units whose data is
   used by a single code unit.

### Modifying code-unit `uses` clauses

The code-unit `uses` clauses do control the data units' relative order.  By
listing all data units in `UUI`'s interface `uses` clause in reverse target
order, the data units came out in the correct **relative** order:

```text
D_G_1410 0x34C6
D_G_151A 0x35D0
D_G_151C 0x35D2
...
```

but they started at `0x34C6` instead of `0x1400`, after the code units'
own local data blocks (`UUI` 110 bytes, `UTRAVEL` 6 bytes, etc.).

So the remaining requirement is to move the code units' **local** data into
data units as well, leaving the code units with 0 bytes of data.  Then the
data units are the only data blocks and the main `uses` order can place them
at `0x1400`.  The relative order is already controllable through the code
units' `uses` clauses.

### The library BSS boundary

The data units still start at `0x34C6` after the `uses` reorder.  That is not
just the game units' private data: the data segment before `0x34C6` includes
the linked libraries' BSS (`UPCX`, `UFONT`, `UMEM`, `GRAPH`).  The data units
are inserted after the library BSS in the data list, so they land at the end
of the data segment.

The `uses`-clause mechanism can order the data units relative to each other,
but it cannot move them ahead of the already-linked library BSS.  Reaching
`0x1400` now requires one of:

- inserting the data units into the `DS:0x18D0` list before the library BSS,
- changing the library link order / BSS placement, or
- keeping `UGLOBALS` for the shared storage.

This is the current stopping point for the full `UGLOBALS` removal.

### Final result: pad-delimited typed data units

The alignment problem was the block segmentation, not the linker.  Splitting
the data units at the original `Pad_XXXX` boundaries, using typed variables
and `{$A-}` in every data unit, and placing the data units after the
libraries but before the game code units gives the target layout exactly:

```text
D_G_1400 0x1400
D_G_1410 0x1410
D_G_1412 0x1412
D_G_141A 0x141A
...
D_G_189C 0x189C
```

There are 17 pad-delimited data units (`UD00..UD16`), each with 0 bytes of
code, plus `utypes.pas` for the shared record types.  The resulting
`OREGON.EXE` has the same SHA-256 as the pre-split build:

```text
7f40be44edcf6706923bd3cdddd5c96cb2e50b7183f3bc68e1d6635edc877fb2
```

`uglobals.pas` is now an empty compatibility unit; all shared storage lives
in the typed data units.
