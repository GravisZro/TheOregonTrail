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

The Pascal source lives in `pascal/` by original module (see
`pascal/README.md` for a file-by-file guide):

| Module | Original base | Source |
|---|---:|---|
| Main / menu | `0x00000` | `OREGON.PAS` |
| Travel / events | `0x00320` | `UTRAVEL.PAS` (in progress) |
| River crossings | `0x04420` | `URIVER.PAS` (fully reconstructed; instruction sequence verified) |
| Hunting | `0x06060` | `UHUNT.PAS` (in progress) |
| Arrival / Top Ten / store | `0x07ce0` | `UARRIVAL.PAS` (in progress) |
| Management / help data | `0x0c000`, `0x0c6b0` | `UMGMT.PAS` (reconstructed), `ULEARN.PAS` (reconstructed) |
| Save game | `0x0cdb0` | `USAVE.PAS` |
| New game / Matt's store | `0x0d080` | `USETUP.PAS` |
| Joystick / options | `0x0f340` | `UOPTIONS.PAS` (reconstructed) |
| UI/text wrappers | `0x10490` | `UUI.PAS` |
| Image loader | `0x14c60` | `UIMAGE.PAS` (in progress) |
| Font library | `0x150c0` | `UFONT.PAS` |
| PCX library | `0x182e0` | `UPCX.PAS` |
| Memory/interrupt helpers | `0x1ce10` | `UMEM.PAS` |
| Game data tables | shared DS | `UGDATA.PAS` |

`UGDATA.PAS`, `UMEM.PAS`, `USAVE.PAS`, `OREGON.PAS`, `UIMAGE.PAS`, `ULEARN.PAS`, `UMGMT.PAS`, `UOPTIONS.PAS` and `URIVER.PAS` are the initial
source files.

`URIVER.PAS` has been reconstructed through all nine original procedures
(1,954 instructions) and verified by standalone Turbo Pascal 5.0 compilation:
the code segment is `0x1c3b` bytes, all function offsets match the original
module (`0x0000`, `0x02be`, `0x0695`, `0x09ef`, `0x0e2c`, `0x1090`, `0x126f`,
`0x1321`, `0x18bb`), and the normalized instruction sequence matches exactly.
The only remaining operand differences are linked external call targets and
shared data-segment addresses outside this unit. Further units are being translated from
`re/oregon_annotated.asm` and the disassembled machine code in `re/oregon_annotated.asm` only.

## Verification build (Turbo Pascal 5.0, fresh rebuild)

Each current `pascal/*.PAS` was compiled freshly with the bundled TP 5.0
toolchain and linked with interface-only stubs where needed (the historical
cross-unit identifiers are not always named consistently across independently
reconstructed units).  The resulting unit code segments were compared against
`re/oregon_unpacked.bin` / `re/oregon_annotated.asm` instruction by instruction:
mnemonics, operand shapes, registers, stack-frame displacements, branch
targets, literals and function offsets were compared; only absolute DS/code
segment addresses and external far-call link targets were allowed to differ.

| Module | Original base | Code bytes orig/compiled | Function offsets | Result |
|---|---:|---:|---:|---|
| OREGON | `0x00000` | `0x319 / 0x319` | entry `0x10a` matches | Match modulo DS string addresses |
| UTRAVEL | `0x00320` | `0x40f7 / 0x40f7` | `46/46` functions | Match modulo DS addresses except one semantically equivalent jump-threading target at `0x272d` (`jne 0x2736` vs direct `jne 0x2753`) |
| URIVER | `0x04420` | `0x1c3b / 0x1c3b` | `9/9` | Match modulo DS table/string addresses |
| UHUNT | `0x06060` | `0x1c7e / 0x1c7e` | `22/22` | Match modulo DS table/string addresses |
| UARRIVAL | `0x07ce0` | `0x431a / 0x431a` | `25/25` | **Not identical**: stack/local layout differences in several functions, plus literal/branch differences (e.g. `DrawScene` `cx=0x80` vs `0x82` and jump target) |
| UMGMT | `0x0c000` | `0x6a6 / 0x6a6` | `2/2` | Match modulo DS addresses |
| ULEARN | `0x0c6b0` | `0x6fe / 0x6fe` | `1/1` | Exact instruction match (0 differences) |
| USAVE | `0x0cdb0` | `0x2c5 / 0x2c5` | `1/1` | Match modulo DS addresses after correcting local declaration order/reserved frame slot |
| USETUP | `0x0d080` | `0x22bb / 0x22bb` | `17/17` | Match modulo DS addresses after moving `OrnamentFrame` before the loop and `SpaceFlag := False` inside the loop |
| UOPTIONS | `0x0f340` | `0x114d / 0x114d` | `7/7` | Match modulo DS addresses |
| UUI | `0x10490` | `0x47c5 / 0x47c2` | `82/82` starts | **Not identical**: local/stack-frame layout and string-temp differences in many functions; structural differences in `ReadHighScores`, `DrawTombstone`, `InitializeProgram`; code 3 bytes shorter |
| UIMAGE | `0x14c60` | `0x45e / 0x45e` | `6/6` | Match modulo DS/code-segment addresses after fixing `TPCXHeader` to 128 bytes, parameter order and reserved local frame layout |
| UFONT | `0x150c0` | `0x321e / 0x393b` | only `1/24` same offsets | **Not identical** (broader high-level reconstruction, +0x71d bytes) |
| UPCX | `0x182e0` | `0x423d / 0x5d6c` | only `1/26` same offsets | **Not identical** (inline/Pascal wrapper differences, +0x1b2f bytes) |
| UMEM | `0x1ce10` | `0x94 / 0xc6` | only first offset `0` matches | **Not identical**: original uses compact prologue/epilogue (`8bec`/no `mov sp,bp`) and direct inline parameter access; current TP source emits standard frames and string-parameter copies |
| UGDATA | shared DS | data-only | n/a | No code segment generated; constants are reconstructed DS tables |

The fixes in `UIMAGE.PAS`, `USAVE.PAS` and `USETUP.PAS` bring those modules to
instruction-level parity modulo allowed absolute/link addresses.  The remaining
non-identical modules are recorded here rather than claimed as byte-identical.
