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
| `UFONT.PAS` (TP compatibility translation; original UFONT is C/asm, reconstructed in `UFONT.C`) | `TPC UFONT.PAS` (defaults, no flags) | File-scope, lines 11/12 immediately after header comment and before `interface`: `{$S-}` (no stack checks) and `{$F+}` (force far calls/init entry). No local overrides. | **Improved/structure exact compatibility build**: code `0x3316` (13088 bytes) vs original `0x321e`; 40 original entry order preserved; all 5151 decoded instructions match after documented TP5 prologue/epilogue/DS-relocation residuals. Original language is C/assembly, not Pascal. |
| `UPCX.PAS` | `TPC UPCX.PAS` (defaults, no flags) | File-scope, lines 8/9 before `interface`: `{$S-}` and `{$F+}`. No local directives. | **Improved**: original code span `0x4b2a` with `0x288` TP smart-link/init tail (compiled `0x4db2`); all 49/49 compiler-emitted MAP offsets exact and all 79 original entries present; 506/19242 prefix bytes differ (2.63%). |
| `UMEM.PAS` | `TPC UMEM.PAS` (defaults, no flags) | File-scope line 1: `{$S-}`. No local directives. | **Residual compiler-ABI limitation**: by-value `ResolveFilePath(FileName, SearchPath: string)` is retained so UUI's original literal-argument calls compile; current code `0xc6` vs original `0x94` (original compact prologue/epilogue and copy-free value-string parameter access are not reproducible by TP5 source constructs). A `var` parameter experiment reduces UMEM to `0x9a` but breaks UUI literal calls/parity and the full source link, so it is not used. |

## Original C/assembly UFONT module

UFONT (`0x150C0`) is not compiled by `TPC`: its original code uses Turbo C
2.01 code generation (`8B EC` frames, `83 EC imm` stack allocation, `mov cl,imm`
variable shifts) with Pascal callee-cleanup returns and is linked through a
Turbo Pascal unit stub using the Borland CPASDEMO `{$L}` interface
(small-model Pascal convention, `-p`, `-u-`, and TP-compatible segment names).
The relevant Turbo C comparison used disks under `other/TC1.0`,
`other/TC1.5`, `other/TC2.0`, and `other/TC2.01`; TC 1.0/1.5 are distinct,
while TC 2.0/2.01 code generation is identical for the reconstructed module.
The external source report resolves the choice in favor of **Turbo C 2.01**.
A local C/Pascal demo in `other/demo/` was built with TC 2.01 using the
`-zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB` linkage flags, with inline
assembly assembled by TASM 2.01 from `other/TA2.01/Disk1.img` (`TASM.ZIP`),
and linked with TP 5.0. See `pascal/README.md` for full details.

## Directive/flag experiments

All five units were tested with file-scope directive variants injected and
recompiled. Results:

- `{$R+}` / `{$B+}` / `{$F+}` / `{$N+}` / `{$S-}` generally worsen parity for
  UARRIVAL/UUI/UFONT depending on module (added range/stack checks, altered
  boolean branch shapes, floating-point codegen, or near/far call shape).
- `{$Q+}`/`{$Q-}` are rejected by TP 5.0 (`Error 17: Invalid compiler directive`).
- `{$I+}`/`{$I-}` at file scope do not improve parity; local `{$I-}`/`{$I+}`
  pairs around I/O calls are the original correct placement.
- `{$S-}` and `{$F+}` are required for UFONT/UPCX to match the original
  low-level routine conventions; UARRIVAL/UUI require TP defaults.
- For UMEM, every tested directive variant (`A`, `B`, `D`, `E`, `F`, `I`, `L`,
  `N`, `O`, `R`, `S`, `V`) left the `55 89 e5` / `89 ec` frame and value-string
  copy sequence unchanged (or made code larger with `$S+`); no flag removes the
  TP5 prologue/epilogue encoding difference.
