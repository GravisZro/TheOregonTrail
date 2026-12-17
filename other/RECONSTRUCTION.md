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

The Pascal source is being reconstructed under `other/src/` by original
module:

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
