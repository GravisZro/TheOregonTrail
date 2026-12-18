# Turbo Pascal 5.0 compiler-settings record

This records the exact compiler/toolchain settings used for the instruction-level
parity rebuilds of the remaining non-identical Pascal units.

## Shared toolchain and host setup

- Compiler: bundled **Turbo Pascal 5.0**
  - Banner: `Turbo Pascal  Version 5.0  Copyright (c) 1983,88 Borland International`
  - `other/compiler/TPC.EXE` SHA-256: `095e26ddb83386eb8d90509faf1e9a3d63a2f81fffb43fb2ff7968b228936c34`
  - `other/compiler/TURBO.TPL` SHA-256: `b3b699c6736c00b4075f8fc39871a9eab5a8b933b1696dff3e1572cf7ca3b5ae`
  - `other/compiler/GRAPH.TPU` SHA-256: `f041515d1767eccf3f1e1b783771a8c5b7c2729fb7157f209496724cc50d4a3f`
- Emulator/host: DOSBox 0.74-3, headless via `SDL_VIDEODRIVER=dummy`, isolated
  temp build directories.
- **No module requires any TPC command-line switches.** All builds use the TPC
  defaults (`TPC UNIT.PAS`, with `/GP` only for a wrapper/main compile when a
  `.MAP` is needed to extract code segments).
- The fresh full project build order is the one documented in
  `pascal/README.md`, including `TPC UGLobals.PAS` before the game units and
  the two-pass UUI/UIMAGE bootstrap. A clean full compile/link of the final tree
  succeeds (`OREGON.EXE` generated).

## Per-module settings

| Unit | Command line | Source directives and exact placement | Result |
|---|---|---|---|
| `UARRIVAL.PAS` | `TPC UARRIVAL.PAS` (defaults, no flags) | No file-scope directives. Required local pairs in `TalkToPeople`: `{$I-}` at line 628 immediately after `Assign(DlgFile, S_DialogsRec);`; `{$I+}` at line 633 immediately after the `until (IOResultCode = 1) or (IOResultCode = 3);` loop. | **Exact parity**: `0x431a` bytes, 25/25 function offsets, 5272/5272 instructions; only allowed DS/link operands differ. |
| `UUI.PAS` | `TPC UUI.PAS` (defaults, no flags) | No file-scope directives. Local `{$I-}`/`{$I+}` pairs bracket every `Reset`/`Rewrite` call: lines 1155/1157 (`ReadGameRecords`), 1178/1180 (`WriteGameRecords`), 1264/1266 (`ReadHighScores`), 1287/1289 (`WriteHighScores`), 1315/1317 and 1344/1346 (`ReadWriteTombstone`), 1951/1953 (`ReadJoyCalFile`). Required; removing/relocating them breaks parity. | **Exact parity**: map CODE length `0x47c5` (18373 bytes), all 82/82 annotated starts plus interrupt wrapper, 83/83 functions, 6575/6575 instructions; zero data/string-gap differences. |
| `UFONT.C` -> `UFONTASM.ASM` + `UFONT.PAS` (C-to-ASM normalization pipeline + TP5 invocation stub) | `TCC -mm -p -r- -k -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -S UFONT.C`; host `python3 normalize_tc_asm.py UFONT.ASM -o UFONTASM.ASM --manifest UFONT.NORMALIZE.json --extern U:word --extern VERSIONCHARS:byte`; then `TASM /ml UFONTASM.ASM`; then `TPC UFONT.PAS` | `UFONT.C`: per-function `#ifdef UFONT_C` gate selecting high-level C bodies with `-DUFONT_C` or default normal C signatures with ordered wrapper bytes emitted via inline `asm db` around codegen-exact bodies; `UFONT.NORMALIZE.json`: raw callback/helper block and public-export markers; `normalize_tc_asm.py`: minimal cleanup that removes compiler-added SI/DI saves and raw-block compiler frames. `UFONT.PAS`: file-scope `{$F+}` before `interface`; implementation declares `VersionChars: array[0..4] of Char = ('1', '.', '0', '1', #0)`, private `U: array[0..$C6D] of Byte`, `{$L UFONTASM.OBJ}`, external declarations, and `begin InitLibrary; end.`. | **Instruction-identical modulo relocated operands**: generated normalized object code is byte-for-byte identical to the previous raw UFONT assembly object (`0x3213` bytes before the TP5 init stub; `0x321E` linked code span), all 23 public entries and internal offsets match original; only relocated U/VersionChars data offsets and code-segment words in far calls/callback tables differ from the original image. `U` data block `0xC6E`; typed-constant `VersionChars` adds 6 bytes of unit data (`0xC74` total). Full project produces `OREGON.EXE`. |
| `UGLOBALS.PAS` | `TPC UGLobals.PAS` (defaults, no flags) | No directives. Declares canonical shared variables (`G_XXXX`), the initialized DS snapshot `InitData`, save-state `PackState`/`UnpackState`, and `SetThreshold`; all game units alias their shared variables to this unit. | **Runtime data-layer fix**: preserves original cross-unit mutable state and intentional `0x1588`/`0x161A` overlays; no code parity baseline (new helper unit). |
| `UFONT.ASM` (readable macro-based Turbo Assembly) | `TASM /ml UFONT.ASM,UFONTASM.OBJ`; then `TPC UFONT.PAS` | `UFONT.ASM`: uniform `UFONT_PROLOGUE`/`UFONT_EPILOGUE` macros, `UFONT_FARCALL`, `UFONT_LONGJMP`; descriptive internal labels (`ResolveDriverRecord`, callbacks, helpers). | **Instruction-identical modulo relocated operands**: code segment `0x3213` bytes matches original layout; automates macro expansion without changing final linked `OREGON.EXE` (`BUILD_OK`, identical SHA-256). |
| `UPCXASM.ASM` + `UPCX.PAS` (complete raw assembly module + TP5 invocation stub) | `TASM UPCXASM.ASM`; then `TPC UPCX.PAS` | `UPCX.PAS`: file-scope `{$S-}` and `{$F+}` before `interface`; implementation declares `CDATA: array[0..$13FF] of Byte` (original initialized DS snapshot) and private `BDATA: array[0..$2BFF] of Byte`, links `UPCXASM.OBJ` with `{$L}`, declares the 49 original functions external, and initialization calls `InternalInit; InitPrinterDefaults`. `UPCXASM.ASM`: complete `0x000F..0x4B29` raw assembly reconstruction with symbolic `CDATA`/`BDATA` data references and `seg CODE` far-call/callback words. | **Instruction-identical modulo relocated operands**: linked UPCX code segment is exactly `0x4B2A` bytes (TP5 generates the exact 15-byte unit-init wrapper at `0x0000..0x000E`), all 49 public entries and internal offsets match; 948/19242 bytes differ only at relocated data-offset/data-segment/code-segment operand spans. Full project produces a runnable `OREGON.EXE`. |
| `UMEM.PAS` | `TPC UMEM.PAS` (defaults, no flags) | File-scope line 1: `{$S-}`. No local directives. | **Residual compiler-ABI limitation**: by-value `ResolveFilePath(FileName, SearchPath: string)` is retained so UUI's original literal-argument calls compile; current code `0xc6` vs original `0x94` (original compact prologue/epilogue and copy-free value-string parameter access are not reproducible by TP5 source constructs). A `var` parameter experiment reduces UMEM to `0x9a` but breaks UUI literal calls/parity and the full source link, so it is not used. |

## Original C/assembly UFONT module

UFONT (`0x150C0`) is not compiled by `TPC`: its original code uses Turbo C
2.01 code generation (`8B EC` frames, `83 EC imm` stack allocation, `mov cl,imm`
variable shifts) with Pascal callee-cleanup returns and is linked through a
Turbo Pascal unit stub using the Borland CPASDEMO `{$L}` interface.
The current reconstruction builds `UFONT.C` with Turbo C 2.01 (`-mm -p -r- -k -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -S`), then performs minimal cleanup with `normalize_tc_asm.py`
and `UFONT.NORMALIZE.json`, and assembles the result with `TASM /ml` into
`UFONTASM.OBJ`.  `UFONT.PAS` supplies the TP unit
initialization stub, the `0xC6E`-byte `U` data block and the 5-byte
`VersionChars` typed constant.  The normalized object code is byte-identical
to the previous raw-assembly object (all 5144 instructions, original order,
offsets and encodings), with only relocated data/code-segment operands differing
from the original binary image.

The relevant Turbo C comparison used disks under `other/TC1.0`,
`other/TC1.5`, `other/TC2.0`, and `other/TC2.01`; TC 1.0/1.5 are distinct,
while TC 2.0/2.01 code generation is identical for the reconstructed module.
The external source report resolves the choice in favor of **Turbo C 2.01**.
A local C/Pascal demo in `other/demo/` was built with TC 2.01 using the same
flags, with inline assembly assembled by TASM 2.01 from
`other/TA2.01/Disk1.img` (`TASM.ZIP`), and linked with TP 5.0. See
`pascal/README.md` for full details.

## Directive/flag experiments

All five units were tested with file-scope directive variants injected and
recompiled. Results:

- `{$R+}` / `{$B+}` / `{$F+}` / `{$N+}` / `{$S-}` generally worsen parity for
  UARRIVAL/UUI/UFONT depending on module (added range/stack checks, altered
  boolean branch shapes, floating-point codegen, or near/far call shape).
- `{$Q+}`/`{$Q-}` are rejected by TP 5.0 (`Error 17: Invalid compiler directive`).
- `{$I+}`/`{$I-}` at file scope do not improve parity; local `{$I-}`/`{$I+}`
  pairs around I/O calls are the original correct placement.
- `{$S-}` and `{$F+}` are retained for `UPCX.PAS` to preserve the original
  external interface conventions; `UFONT.PAS` requires `{$F+}` for its C
  `InitLibrary` call; UARRIVAL/UUI require TP defaults.
- For UMEM, every tested directive variant (`A`, `B`, `D`, `E`, `F`, `I`, `L`,
  `N`, `O`, `R`, `S`, `V`) left the `55 89 e5` / `89 ec` frame and value-string
  copy sequence unchanged (or made code larger with `$S+`); no flag removes the
  TP5 prologue/epilogue encoding difference.
