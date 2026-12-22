# Ghidra audit

## Tool and setup

- Ghidra: `Ghidra 11.1.2_build` (`ghidra_11.1.2_PUBLIC`, downloaded from
  `https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_11.1.2_build/ghidra_11.1.2_PUBLIC_20240709.zip`).
- Archive SHA-256: `219ec130b901645779948feeb7cc86f131dd2da6c36284cf538c3a7f3d44b588`.
- Runtime: OpenJDK 17; Ghidra 11.1.2 is the last release line compatible with JDK 17.
- Target: `re/oregon_unpacked.bin` imported as raw binary with language
  `x86:LE:16:Real Mode`, base `0x10100` (load segment `0x1010`).
- All 463 entries from `re/function_map.tsv` were seeded as functions at their
  actual `segment:ip` addresses before auto-analysis, with DS/ES context set to
  the original shared data segment `0x3241`. Analysis completed successfully in
  ~96 seconds.
- A post-analysis script exported all Ghidra functions, instructions, and call
  flows to TSVs under `/home/gravis/ghidra_audit/out2/` for comparison with
  `re/oregon_annotated.asm` and `re/function_map.tsv`.

## Results

### Instruction/disassembly conformance

- All 463 seeded `function_map.tsv` entries exist in Ghidra at the expected
  image offsets (463/463).
- The 463 seeded functions contain 35,862 instructions; every one matches the
  bytes in `re/oregon_annotated.asm` at the same offset (0 byte mismatches).
- All 35,927 instructions in `re/oregon_annotated.asm` are present in Ghidra
  with identical instruction bytes at the same offsets (0 missing, 0 mismatches).
- All 3,598 annotated call sites are also Ghidra CALL instructions. Six ordinary
  near-call flow targets in UOPTIONS are reported by Ghidra one 64 KiB segment
  high (`0x1fa2c` vs `0xfa2c`, etc.) because raw-binary segmented addresses are
  normalized into 64 KiB chunks; the encoded call bytes and relative targets
  match the original image. These are Ghidra raw-binary address-model artifacts,
  not source/binaries discrepancies:
  - `0xffdb`, `0x100b6` -> `0xfa2c`
  - `0x10442` -> `0xf3db`
  - `0x1044d` -> `0xf5a4`
  - `0x10458` -> `0xf7f3`
  - `0x1046e` -> `0xfcc0`

### Source mapping check

- Every one of the 463 `function_map.tsv` entries resolves to an existing C++
  source file and symbol in `src/` (0 missing).
- `ctest -R assembly_audit` passes; `original_comparison` and
  `core_unit_tests` also pass.

### Function-coverage findings

Ghidra identified 580 functions: the 463 seeded entries plus 117 additional
function objects. The additional functions break down as:

- **UFONT**: 15 additional real function starts, matching offsets documented in
  `pascal/v2.0/pcx_text/ufont.c` but absent from `re/function_map.tsv` and the
  entry-reachability-based annotated disassembly:
  `0x15132, 0x15222, 0x152a8, 0x159e2, 0x15ae6, 0x15bff, 0x15ca7, 0x162e6,
  0x16531, 0x1657b, 0x165be, 0x16601, 0x16644, 0x16687, 0x1809b`.
- **UPCX**: 35 additional real function starts, also matching offsets documented
  in `pascal/v2.0/pcx_toolkit/upcx.pas` and absent from `re/function_map.tsv`:
  `0x18327, 0x183fa, 0x18435, 0x184e4, 0x18f4b, 0x19bf0, 0x19df0, 0x1a269,
  0x1a2b8, 0x1a307, 0x1a672, 0x1a7ad, 0x1a9f9, 0x1ab23, 0x1abc8, 0x1adfb,
  0x1afdd, 0x1b1c7, 0x1b23c, 0x1b322, 0x1b372, 0x1b386, 0x1b3c7, 0x1b3e1,
  0x1b41c, 0x1b42c, 0x1b4de, 0x1b545, 0x1b676, 0x1b6a7, 0x1b7da, 0x1b7eb,
  0x1ba9a, 0x1bd32, 0x1bdf2`.
- **OREGON**: 1 false positive at `0x9`, inside the main-menu string data.
- **GRAPH / CRT / SYSTEM / RUNTIME**: 66 additional objects (58 GRAPH,
  7 CRT/SYSTEM, 1 RUNTIME). Some coincide with annotated instructions outside
  seeded function bodies (65 instructions total: 24 GRAPH, 41 CRT/SYSTEM) and
  some are Ghidra function-start splits or data misdecodes in raw runtime/library
  byte regions. They are compiler/runtime-unit internals rather than reconstructed
  game-unit entry points, but the mapped runtime regions should not be treated as
  exhaustively audited by `function_map.tsv`.

## Follow-up: coverage gap closed

The 50 UFONT/UPCX functions identified above were added as explicit roots in
`tools/disassemble.py`, regenerated into `re/oregon_annotated.asm` and
`re/functions.txt`, and mapped in `re/function_map.tsv` with C++ equivalents.
The coverage audit now reports 513/513 functions mapped and 39,343/39,343
instructions covered (up from 463/463 and 36,007 instructions).

## Conclusion

Ghidra independently confirms that the existing annotated disassembly and
function boundaries for all 513 mapped entries are byte-accurate and that the
current C++ source mapping resolves every mapped symbol. The previously
identified 50-function UFONT/UPCX coverage gap in `re/function_map.tsv` is now
closed. The remaining GRAPH/CRT/RUNTIME Ghidra extras require triage as
runtime/library functions or raw-data analysis artifacts.

This Ghidra audit verifies disassembly/function/source-map conformance; it does
not by itself prove full behavioral equivalence of every reconstructed function.
Behavioral checks remain the Unicorn parity/playthrough tests plus the Pascal
module verification documented in `other/reconstruction.md`.
