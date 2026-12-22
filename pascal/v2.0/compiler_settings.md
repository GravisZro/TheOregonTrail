# Turbo Pascal 5.0 compiler-settings record

This records the exact compiler/toolchain settings used for the instruction-level
parity rebuilds of the Pascal units and the statically linked C/assembly library
objects.

## Shared toolchain and host setup

- Compiler: bundled **Turbo Pascal 5.0**
  - Banner: `Turbo Pascal  Version 5.0  Copyright (c) 1983,88 Borland International`
  - `other/compiler/TPC.EXE` SHA-256: `095e26ddb83386eb8d90509faf1e9a3d63a2f81fffb43fb2ff7968b228936c34`
  - `other/compiler/TURBO.TPL` SHA-256: `b3b699c6736c00b4075f8fc39871a9eab5a8b933b1696dff3e1572cf7ca3b5ae`
  - `other/compiler/GRAPH.TPU` SHA-256: `f041515d1767eccf3f1e1b783771a8c5b7c2729fb7157f209496724cc50d4a3f`
- Emulator/host: DOSBox 0.74-3, headless via `SDL_VIDEODRIVER=dummy`, isolated
  temp build directories.
- **No module requires any TPC command-line switches.** All builds use the TPC
  defaults (`TPC unit.pas`, with `/GP` only for a wrapper/main compile when a
  `.MAP` is needed to extract code segments).
- The fresh full project build order is the one documented in
  `pascal/v2.0/README.md`, including `TPC uglobals.pas` before the game units and
  the isolated `stub/uimage.pas` two-pass UUI/UIMAGE bootstrap. Fresh headless DOSBox builds of all three modes succeed and produce
  `OREGON.EXE` and `OREGON.MAP`: default (prebuilt root `.TPU`/`.OBJ` from the
  byte-exact assembly), `build.bat /C` (C library implementations), and
  `build.bat /ASM` (byte-exact assembly libraries).
- Host CTest coverage includes the UFONT C callbacks/helpers and the standalone
  BGI C port (`ufont_unit_tests`, `bgi_unit_tests`) in addition to the C++
  parity/audit tests. The Pascal parity results below were checked by compiling
  with Turbo Pascal 5.0 and comparing the resulting unit code segments against
  the original disassembly, not by the CTest suite.

## Per-module settings

| Unit | Command line | Source directives and exact placement | Result |
|---|---|---|---|
| `uarrival.pas` | `TPC uarrival.pas` (defaults, no flags) | No file-scope directives. Required local pairs in `TalkToPeople`: `{$I-}` at line 628 immediately after `Assign(DlgFile, S_DialogsRec);`; `{$I+}` at line 633 immediately after the `until (IOResultCode = 1) or (IOResultCode = 3);` loop. | **Exact parity**: `0x431a` bytes, 25/25 function offsets, 5272/5272 instructions; only allowed DS/link operands differ. |
| `uui.pas` | `TPC uui.pas` (defaults, no flags) | No file-scope directives. Local `{$I-}`/`{$I+}` pairs bracket every `Reset`/`Rewrite` call: lines 1155/1157 (`ReadGameRecords`), 1178/1180 (`WriteGameRecords`), 1264/1266 (`ReadHighScores`), 1287/1289 (`WriteHighScores`), 1315/1317 and 1344/1346 (`ReadWriteTombstone`), 1951/1953 (`ReadJoyCalFile`). Required; removing/relocating them breaks parity. | **Exact parity**: map CODE length `0x47c5` (18373 bytes), all 82/82 annotated starts plus interrupt wrapper, 83/83 functions, 6575/6575 instructions; zero data/string-gap differences. |
| `pcx_text/ufont.c` (`/C` build path) | `TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c ufont.c`; `TASM ufontnil.asm,ufontasm.obj` | Plain C implementation with no preprocessor implementation gate, including the register-alias `geninterrupt` wrapper for INT 10h/21h/67h. Video-card-specific helpers are in `pcx_text/video/`: `vcommon.c`, `cga.c`, `ega.c`, `vga.c`, `hercules.c`, `trident.c`, `gcreg9.c`, and `tseng.c`, included by `ufont.c`. | Compiles and links into `OREGON.EXE` with Turbo C 2.01 and TASM 2.01. |
| `pcx_text/ufont.pas` (TP5 interface wrapper) | `TPC ufont.pas` (links `ufont.obj` and `ufontasm.obj`) | File-scope `{$F+}` before `interface`; implementation declares `VersionChars: array[0..4] of Char = ('1', '.', '0', '1', #0)`, private `U: array[0..$C6D] of Byte`, `{$L ufont.obj}`, `{$L ufontasm.obj}`, external declarations, and `begin InitLibrary; end.`. | Links ufont.c or ufont.asm depending on `build.bat` argument, with UFONTNIL filling the unused object slot. |
| `uinit.pas` | `TPC uinit.pas` (defaults, no flags) | File-scope `{$A-}` before `interface`; `uses UTypes`; declares the shared data block in the original `0x1400..0x189E` order with semantic names (`SoundFlag`, `HighScores`, `SaveName`, `Pad_1414`, ...). | **Runtime data-layer fix**: the single typed block preserves the original layout, including the `0x1588`/`0x161A` overlays; 0 bytes of code; linked executable remains byte-identical. |
| `utypes.pas` | `TPC utypes.pas` (defaults, no flags) | Defines `TScoreRecord`, `TScoreTable`, and `TTombstone` used by `uinit.pas`; 0 bytes of code and 0 bytes of data. | Compiles before `UINIT`; required by the typed shared-data declarations. |
| `pcx_text/ufont.asm` + `ufontnil.asm` (default prebuilt and `/ASM` path) | `TASM ufontnil.asm,ufont.obj`; `TASM /ml ufont.asm,ufontasm.obj`; then `TPC ufont.pas` | `pcx_text/ufont.asm`: uniform `UFONT_PROLOGUE`/`UFONT_EPILOGUE` macros, `UFONT_FARCALL`, `UFONT_LONGJMP`; descriptive internal labels (`ResolveDriverRecord`, callbacks, helpers). `ufontnil.asm`: empty placeholder object for the unused C object slot. | **Instruction-identical modulo relocated operands**: code segment `0x3213` bytes matches original layout; automates macro expansion without changing final linked `OREGON.EXE` (`BUILD_OK`, identical SHA-256). |
| `pcx_tool/upcx.pas` + `pcx_tool/upcxasm.c` (`/C` build path) | `TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c upcxasm.c`; then `TPC upcx.pas` | `pcx_tool/upcx.pas`: file-scope `{$S-}` and `{$F+}` before `interface`; implementation declares `CDATA: array[0..$13FF] of Byte` (original initialized DS snapshot) and private `BDATA: array[0..$2BFF] of Byte`, links `upcxasm.obj` with `{$L}`, declares the 49 original functions external, and initialization calls `InternalInit; InitPrinterDefaults`. `upcxasm.c` is a plain Turbo C 2.01 Pascal-ABI port using the Pascal-owned `CDATA`/`BDATA` storage. | Compiles and links into `OREGON.EXE` with Turbo C 2.01; behavior-level C port with all 49 public entry points. The `/ASM` path below is the byte-exact reconstruction used for the prebuilt default TPU. |
| `pcx_tool/upcxasm.asm` + `pcx_tool/upcx.pas` (default prebuilt and `/ASM` path) | `TASM upcxasm.asm`; then `TPC upcx.pas` | `upcxasm.asm`: complete `0x000F..0x4B29` raw assembly reconstruction with symbolic `CDATA`/`BDATA` data references and `seg CODE` far-call/callback words. | **Instruction-identical modulo relocated operands**: linked UPCX code segment is exactly `0x4B2A` bytes (TP5 generates the exact 15-byte unit-init wrapper at `0x0000..0x000E`), all 49 public entries and internal offsets match; 948/19242 bytes differ only at relocated data-offset/data-segment/code-segment operand spans. Full project produces a runnable `OREGON.EXE`. |
| `umem/umem.pas` + `umem/umem.c` (`/C` build path) | `TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c umem.c`; `TPC umem.pas` | `umem/umem.pas` is a file-scope `{$S-}`/`{$F+}` interface wrapper with `{$L umem.obj}` and external declarations; `umem/umem.c` implements `GetInterruptVector`, `SetInterruptVector`, and `ResolveFilePath` using Turbo C register aliases and `geninterrupt(0x21)`. | Compiles and links into `OREGON.EXE` with Turbo C 2.01; `ResolveFilePath` matches the original raw-file, semicolon-separated prefix search and attribute-bit checks. |
| `umem/umem.pas` + `umem/umem.asm` (default prebuilt and `/ASM` path) | `TASM umem.asm`; `TPC umem.pas` | `umem/umem.pas` is a file-scope `{$S-}`/`{$F+}` interface wrapper with `{$L umem.obj}` and external declarations; `umem/umem.asm` supplies the three low-level routines with far Pascal returns. | **Exact code**: linked UMEM code is `0x94` bytes matching original `0x1ce10..0x1cea4`. |
| `bgi/bgi.c` (standalone C BGI/Graph port) | `TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c bgi.c` | Plain C implementation of the Graph/BGI API; Turbo C uses a far pointer to the `A000:0000` 320x200 8-bit framebuffer to stay below the 64 KiB near-data limit. | Standalone port (not compiled by `build.bat`); compiles cleanly with Turbo C 2.01 and hosted C, and `tests/bgi_test.c` covers initialization, pixels, fill, viewport, palette, text, images, and polygons. The DOS executable links the compiler-supplied TP 5.0 `GRAPH.TPU` implicitly by unit name (`uses Graph;`), with no library path specified. |

## Original C/assembly UFONT module

UFONT (`0x150C0`) is not compiled by `TPC`: its original code uses Turbo C
2.01 code generation (`8B EC` frames, `83 EC imm` stack allocation, `mov cl,imm`
variable shifts) with Pascal callee-cleanup returns and is linked through a
Turbo Pascal unit stub using the Borland CPASDEMO `{$L}` interface.
`build.bat /C` compiles the plain high-level C implementation
`pcx_text/ufont.c` with Turbo C 2.01; it contains the MDA/CRTC helper, all rasterizer
callbacks, bank-switch helpers, and the register-alias `geninterrupt` INT
wrapper. The default build uses the prebuilt TPU/OBJ from the byte-exact assembly;
`build.bat /ASM` rebuilds that reconstruction `ufont.asm`, assembled directly
with `TASM /ml ufont.asm,ufontasm.obj`, with `ufontnil.asm`
supplying the empty placeholder object for the unused slot.  `ufont.pas`
supplies the TP unit initialization stub, the `0xC6E`-byte `U` data block and
the 5-byte `VersionChars` typed constant.  The assembled `ufont.asm` object
code preserves all 5144 instructions in original order, offsets, and encodings,
with only relocated data/code-segment operands differing from the original
binary image.

The relevant Turbo C comparison used disks under `other/TC1.0`,
`other/TC1.5`, `other/TC2.0`, and `other/TC2.01`; TC 1.0/1.5 are distinct,
while TC 2.0/2.01 code generation is identical for the reconstructed module.
The external source report resolves the choice in favor of **Turbo C 2.01**.
A local C/Pascal demo in `other/demo/` was built with TC 2.01 using the same
flags, with inline assembly assembled by TASM 2.01 from
`other/TA2.01/Disk1.img` (`TASM.ZIP`), and linked with TP 5.0. See
`pascal/v2.0/README.md` for full details.

## Directive/flag experiments

The Pascal units were tested with file-scope directive variants injected and
recompiled. Results:

- `{$R+}` / `{$B+}` / `{$F+}` / `{$N+}` / `{$S-}` generally worsen parity for
  UARRIVAL/UUI/UFONT depending on module (added range/stack checks, altered
  boolean branch shapes, floating-point codegen, or near/far call shape).
- `{$Q+}`/`{$Q-}` are rejected by TP 5.0 (`Error 17: Invalid compiler directive`).
- `{$I+}`/`{$I-}` at file scope do not improve parity; local `{$I-}`/`{$I+}`
  pairs around I/O calls are the original correct placement.
- `{$S-}` and `{$F+}` are retained for `pcx_tool/upcx.pas` to preserve the original
  external interface conventions; `ufont.pas` requires `{$F+}` for its C
  `InitLibrary` call; UARRIVAL/UUI require TP defaults.
- For UMEM, every tested directive variant (`A`, `B`, `D`, `E`, `F`, `I`, `L`,
  `N`, `O`, `R`, `S`, `V`) left the `55 89 e5` / `89 ec` frame and value-string
  copy sequence unchanged (or made code larger with `$S+`); no flag removes the
  TP5 prologue/epilogue encoding difference.
