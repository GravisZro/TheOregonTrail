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
  `pascal/README.md`, including the two-pass UUI/UIMAGE bootstrap. A clean
  full compile/link of the final tree succeeds (`OREGON.EXE` generated).

## Per-module settings

| Unit | Command line | Source directives and exact placement | Result |
|---|---|---|---|
| `UARRIVAL.PAS` | `TPC UARRIVAL.PAS` (defaults, no flags) | No file-scope directives. Required local pairs in `TalkToPeople`: `{$I-}` at line 628 immediately after `Assign(DlgFile, S_DialogsRec);`; `{$I+}` at line 633 immediately after the `until (IOResultCode = 1) or (IOResultCode = 3);` loop. | **Exact parity**: `0x431a` bytes, 25/25 function offsets, 5272/5272 instructions; only allowed DS/link operands differ. |
| `UUI.PAS` | `TPC UUI.PAS` (defaults, no flags) | No file-scope directives. Local `{$I-}`/`{$I+}` pairs bracket every `Reset`/`Rewrite` call: lines 1155/1157 (`ReadGameRecords`), 1178/1180 (`WriteGameRecords`), 1264/1266 (`ReadHighScores`), 1287/1289 (`WriteHighScores`), 1315/1317 and 1344/1346 (`ReadWriteTombstone`), 1951/1953 (`ReadJoyCalFile`). Required; removing/relocating them breaks parity. | **Exact parity**: map CODE length `0x47c5` (18373 bytes), all 82/82 annotated starts plus interrupt wrapper, 83/83 functions, 6575/6575 instructions; zero data/string-gap differences. |
| `UFONT.C` + `UFONTASM.ASM` + `UFONT.PAS` (C implementation, raw assembly fragments, TP5 invocation stub) | `TASM UFONTASM.ASM`; `TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c UFONT.C`; then `TPC UFONT.PAS` | `UFONT.PAS`: file-scope `{$F+}` before `interface`; implementation declares private `U: array[0..$C6D] of Byte`, `{$L UFONT.OBJ}`, `{$L UFONTASM.OBJ}`, external declarations, and `begin InitLibrary; end.` `UFONT.C`: C storage is `extern UFontData U`; constants and 32-bit helpers are emitted as code; all non-public functions are `static`; wrapped routines emit `UFONT_ENTER()`/`UFONT_LEAVE()` inline assembly; stack-local pointer/out parameters are far pointers. `UFONTASM.ASM`: raw `0x0922..0x0975` and `0x191E..0x2FDA` fragments, callback frame adapter, MDA shim, real-mode INT wrapper (`NOSMART` preserves 5-byte far calls). | **Functional linkable reconstruction**: TC 2.01/TASM 2.01 objects link with TP5; full project produces `OREGON.EXE`; compiled UFONT unit code is `0x4C50` bytes/`0xC6E` data (latest build) vs original code span `0x321e`/data `0xC6E`. Not yet instruction-identical: raw assembly fragments are present, but C body/helper layout and the TP5/TC attachment shims differ from the original compiler output. |
| `UPCX.PAS` | `TPC UPCX.PAS` (defaults, no flags) | File-scope, lines 8/9 before `interface`: `{$S-}` and `{$F+}`. No local directives. | **Improved**: original code span `0x4b2a` with `0x288` TP smart-link/init tail (compiled `0x4db2`); all 49/49 compiler-emitted MAP offsets exact and all 79 original entries present; 506/19242 prefix bytes differ (2.63%). |
| `UMEM.PAS` | `TPC UMEM.PAS` (defaults, no flags) | File-scope line 1: `{$S-}`. No local directives. | **Residual compiler-ABI limitation**: by-value `ResolveFilePath(FileName, SearchPath: string)` is retained so UUI's original literal-argument calls compile; current code `0xc6` vs original `0x94` (original compact prologue/epilogue and copy-free value-string parameter access are not reproducible by TP5 source constructs). A `var` parameter experiment reduces UMEM to `0x9a` but breaks UUI literal calls/parity and the full source link, so it is not used. |

## Original C/assembly UFONT module

UFONT (`0x150C0`) is not compiled by `TPC`: its original code uses Turbo C
2.01 code generation (`8B EC` frames, `83 EC imm` stack allocation, `mov cl,imm`
variable shifts) with Pascal callee-cleanup returns and is linked through a
Turbo Pascal unit stub using the Borland CPASDEMO `{$L}` interface.
The reconstruction uses `-mm` (far functions, near data), `-p` Pascal
convention, `-u-` (no underscore), and the TP-compatible segment names above so
TPC5 accepts the object. `UFONT.PAS` supplies the TP unit initialization stub
and the `0xC6E`-byte `U` data block because TPC5 rejects Turbo C data segments
and group records; `UFONT.C` therefore declares `extern UFontData U` and avoids
Turbo C runtime-library helpers (`memset`, `outport`, `LX*@`, `SCOPY@`) by
using local C/inline-assembly equivalents. `UFONTASM.ASM` is assembled with
TASM 2.01 and linked as a second `{$L}` object; it holds the original raw
assembly fragments with symbolic relocations to `U`/`DRAWGLYPH` and keeps
`NOSMART` enabled so internal far calls stay `9A` instructions. The real-mode
INT wrapper lives in assembly because Turbo C's `_BP` pseudo-register
assignment clobbers the C frame pointer when saving/restoring `BP`.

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
- `{$S-}` and `{$F+}` are required for UPCX to match the original low-level
  routine conventions; `UFONT.PAS` requires `{$F+}` for its C `InitLibrary`
  call; UARRIVAL/UUI require TP defaults.
- For UMEM, every tested directive variant (`A`, `B`, `D`, `E`, `F`, `I`, `L`,
  `N`, `O`, `R`, `S`, `V`) left the `55 89 e5` / `89 ec` frame and value-string
  copy sequence unchanged (or made code larger with `$S+`); no flag removes the
  TP5 prologue/epilogue encoding difference.
