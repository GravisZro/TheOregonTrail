# Reverse-engineering artifacts

This directory holds the unpacked executables, disassemblies, function maps
and audits produced from the original DOS releases.

## Reference images

- `oregon_unpacked.bin` — v2.0 flat loaded image (`0x23830` bytes).
- `oregon_v21_unpacked.bin` — v2.1 flat loaded image (`0x24A00` bytes).

Both are produced from the LZEXE-compressed executables by
`../tools/unpack_lzexe.py` and `../tools/extract_lzexe.py`.

## Disassemblies and function maps

- `oregon.asm`, `oregon_annotated.asm` — v2.0 NASM disassembly and annotated
  listing.
- `oregon_v21.asm`, `oregon_v21_annotated.asm` — v2.1 equivalents.
- `functions.txt`, `oregon_v21_functions.txt` — function entry maps.
- `function_map.tsv` — the consolidated v2.0 function map.

## Audits and notes

- `AUDIT.md` — overall reverse-engineering audit.
- `FIDELITY.md` — parity coverage and remaining approximations.
- `CPP_PASCAL_FUNCTION_AUDIT.md` — function-level C++/Pascal comparison.
- `GHIDRA_AUDIT.md` — Ghidra-assisted audit notes.
- `GRAPHICS_AUDIT.md`, `RENDER_ORDER_AUDIT.md` — rendering and draw-order
  analysis.
- `MENUS.md` — menu and screen-flow notes.
- `NOTES.md` — general reverse-engineering notes.

## Data-layout studies

- `v20_data_layout_status.md`, `v20_unit_vars.tsv`,
  `v20_unit_blocks.tsv` — v2.0 shared-data layout and unit-block ordering.
- `v21_data_layout_status.md`, `v21_unit_vars.tsv`,
  `v21_global_map.tsv`, `v21_data_pending.tsv`,
  `v21_data_signatures.tsv` — v2.1 data-layout reconstruction.
- `tp5/README.md` — Turbo Pascal 5.0 linker/BSS layout investigation.
