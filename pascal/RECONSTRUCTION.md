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

The original `0x150C0` UFONT module (and the other high-level `8B EC` modules
such as UPCX) is not a TP5 unit body: it is a **Turbo C 2.01** C/assembly
object linked into a TP-style unit stub using Borland's `{$L}` C/Pascal
interface (Pascal calling convention, TP-compatible segment names, no Turbo C
runtime library dependencies). `UFONT.PAS` implements that invocation
stub. The UFONT module is reconstructed as codegen-exact C in `UFONT.C`,
compiled with Turbo C 2.01, normalized to `UFONTASM.ASM` by
`UFONT.C` emits the ordered wrapper bytes itself and `normalize_tc_asm.py`
performs minimal cleanup (using `UFONT.NORMALIZE.json`), then assembled with TASM
2.01, preserving original instruction bytes and offsets modulo relocated
data/code-segment operands. The previous raw `UFONTASM.ASM` is no longer
checked in.
See `pascal/README.md` for the version evidence: Turbo C 1.0/1.5 are excluded
by frame/shift code generation, Turbo C 2.0 and 2.01 produce identical code
for the reconstructed UFONT module, and the external source report identifies
2.01 specifically.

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
| Font library | `0x150c0` | `UFONT.C` (compiled by Turbo C 2.01, normalized to `UFONTASM.ASM`, assembled by TASM) + `UFONT.PAS` (TP5 invocation stub) |
| PCX library | `0x182e0` | `UPCXASM.ASM` (complete raw assembly) + `UPCX.PAS` (TP5 invocation stub) |
| Memory/interrupt helpers | `0x1ce10` | `UMEM.PAS` |
| Game data tables | shared DS | `UGDATA.PAS` |
| Shared mutable globals | shared DS | `UGLOBALS.PAS` |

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
| OREGON | `0x00000` | `0x319 / 0x31e` | entry `0x10a` matches | Match modulo DS addresses plus new `UGlobals` use/init hook (+5 bytes) |
| UTRAVEL | `0x00320` | `0x40f7 / 0x40f7` | `46/46` functions | Match modulo DS addresses except one semantically equivalent jump-threading target at `0x272d` (`jne 0x2736` vs direct `jne 0x2753`) |
| URIVER | `0x04420` | `0x1c3b / 0x1c3b` | `9/9` | Match modulo DS table/string addresses |
| UHUNT | `0x06060` | `0x1c7e / 0x1c7e` | `22/22` | Match modulo DS table/string addresses |
| UARRIVAL | `0x07ce0` | `0x431a / 0x431a` | `25/25` | **Match** modulo allowed DS/link addresses; 5272/5272 instructions, 0 disallowed differences |
| UMGMT | `0x0c000` | `0x6a6 / 0x6a6` | `2/2` | Match modulo DS addresses |
| ULEARN | `0x0c6b0` | `0x6fe / 0x6fe` | `1/1` | Exact instruction match (0 differences) |
| USAVE | `0x0cdb0` | `0x2c5 / 0x2ca` | `1/1` | Match modulo DS addresses after correcting local declaration order/reserved frame slot; +5 bytes for `PackState`/state-buffer save call |
| USETUP | `0x0d080` | `0x22bb / 0x22cf` | `17/17` | Match modulo DS addresses after moving `OrnamentFrame` before the loop and `SpaceFlag := False` inside the loop; +0x14 bytes for `UnpackState`/`SetThreshold` shared-overlay calls |
| UOPTIONS | `0x0f340` | `0x114d / 0x114d` | `7/7` | Match modulo DS addresses |
| UUI | `0x10490` | `0x47c5 / 0x47c5` | `82/82` starts + interrupt wrapper | **Match** modulo allowed DS/link addresses; 83/83 functions, 6575/6575 instructions, zero data/string-gap differences; PlayNote uses the original Real48 division target (`Round(Freq / 2.0)` at `0x10490:0445`) |
| UIMAGE | `0x14c60` | `0x45e / 0x45e` | `6/6` | Match modulo DS/code-segment addresses after fixing `TPCXHeader` to 128 bytes, parameter order and reserved local frame layout |
| UFONT (`UFONT.C` -> `UFONTASM.ASM` + TP `UFONT.PAS` stub) | `0x150c0` | original `0x321e` / U data `0xc6e`; reconstruction code `0x321e` / U data `0xc6e` (+6 bytes VersionChars unit data) | all 23 public entries and internal offsets match; TP-init stub exact | **Instruction-identical modulo relocated operands**: Turbo C 2.01 compiles `UFONT.C` to assembly with the wrapper emitted via inline bytes, `normalize_tc_asm.py` performs minimal frame cleanup, and TASM assembles the normalized `UFONTASM.ASM` (5144 instructions, original order/encodings). Normalized object code is byte-identical to the prior raw-assembly object; differences from the original binary are limited to relocated U/VersionChars offsets and code-segment operands in far calls/callback tables. Full project builds `OREGON.EXE` |
| UPCX (`UPCXASM.ASM` + TP `UPCX.PAS` stub) | `0x182e0` | original `0x4b2a`; reconstruction code `0x4b2a` | 49/49 public entries and internal offsets match; TP-init wrapper exact | **Instruction-identical modulo relocated operands**: complete original module code span reconstructed as raw assembly in `UPCXASM.ASM`; linked code segment is exactly `0x4b2a` bytes, all 7566 original instructions/offsets preserved, and the 948 differing bytes are only relocated `CDATA`/`BDATA` data offsets and data/code-segment words in `mov ax, seg`/`lcall`/callback immediates. Full project produces a runnable `OREGON.EXE` |
| UMEM | `0x1ce10` | `0x94 / 0xc6` | first offset `0` matches | **Residual compiler-ABI limitation**: original compact prologue/epilogue (`8bec`/no `mov sp,bp`) and copy-free value-string access cannot be emitted by TP5 source constructs while retaining the UUI literal-call interface; `var` experiment reached `0x9a` but broke UUI/full build |
| UGDATA | shared DS | data-only | n/a | No code segment generated; constants are reconstructed DS tables |

The fixes in `UIMAGE.PAS`, `USAVE.PAS`, `USETUP.PAS`, `UARRIVAL.PAS` and
`UUI.PAS` bring those modules to instruction-level parity modulo allowed
absolute/link addresses. `UFONT` and `UPCX` are linked as complete raw assembly
reconstructions (`UFONT.C` -> normalized `UFONTASM.ASM`, and `UPCXASM.ASM`) through their `UFONT.PAS`
and `UPCX.PAS` invocation stubs, with exact original code spans, instruction
encodings and offsets modulo relocated data/code-segment operands. `UMEM.PAS`
retains a TP5 prologue/value-string ABI limitation. Runtime fixes include the
main program `{$M 65520,0,163840}` directive (64K stack plus enough DOS memory
for UFONT allocations), canonical shared data storage in `UGLOBALS.PAS`
(including full 4-byte pointers and explicit save-state/event-threshold overlay
helpers), sharing `UUI.GraphicsColourFlag` with `UIMAGE` so CGA fallback uses
`LOGO.004`/`OTCGA.PCL`, preserving both ornament/banner crop rectangles in
`UUI`, and replacing hardcoded Graph far-call inline bytes in `UUI`/`UARRIVAL`
with relocatable `FillPoly` calls (the inline polygon points had been
misidentified as fill-pattern data), and restoring the hunting timer
interrupt installation through `UMem.SetInterruptVector` (previously routed to
the no-op `USound.SoundCommand` stub).
Exact compiler flags, directives, hashes and build commands are recorded in
`pascal/COMPILER_SETTINGS.md`.
