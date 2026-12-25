# Reverse-engineering and generation tools

These scripts reproduce the reverse-engineering, asset generation and
verification steps used by the reconstruction.  Most read the unpacked images
under `re/` or the original files under `original/`.

## Unpacking and disassembly

- `unpack_lzexe.py` runs the original LZEXE v0.91 decompressor stub in
  Unicorn and writes `re/oregon_unpacked.bin` (flat loaded image,
  0x23830 bytes).
- `disassemble.py` produces `re/oregon.asm` with NASM's `ndisasm` plus
  `re/oregon_annotated.asm` and `re/functions.txt` for v2.0, and
  `re/oregon_v21*.asm` / `re/oregon_v21_functions.txt` for v2.1
  (`python3 tools/disassemble.py v21`).
- `extract_lzexe.py` drives the verified `UNLZEXE.EXE` (DOSBox) and writes
  the flat relocated load image for any LZEXE v0.91 executable
  (`re/oregon_v21_unpacked.bin` for v2.1).

## Comparison and audits

- `compare_literals.py` extracts numeric/string literals from a Pascal unit
  and its C++ translation (or every v2.0 pair with `--pairs`), normalising
  `$A0`/`0xA0`, `#13`/`'\r'`, and C++ string escapes so mis-copied values show
  up as differences.
- `compare_constants.py` compares named Pascal/C++ string constants
  (`DallesText`, `BankerDescription`, ...) directly; `audit_literals.py`
  filters the harmless literal differences and reports only unexplained ones.
  See `../src/LITERAL_AUDIT.md`.
- `audit_port.py` checks that every non-library Pascal routine has a C++
  counterpart, flags empty/stub bodies, local static shadows and missing
  definitions.  See `../src/PORT_AUDIT.md`.
- `verify_module_bytes.py` compares each rebuilt v2.1 module against the image
  and reports byte-identity modulo link/data addresses; `true_code_diff.py`
  gives the per-instruction detail and `instruction_set_diff.py` compares
  instruction sets.
- `compare_versions.py`, `func_diff.py`, `audit_functions.py`,
  `find_link_order.py`, `data_order_fix.py`, `data_placement.py`,
  `derive_globals.py`, `generate_v21_globals.py`, `repoint_v21_aliases.py`,
  `fix_v21_init.py` and `fix_v21_move.py` are the supporting analysis and
  layout-repair helpers.
- `reconstruct_v20_layout.py` (historical) built the v2.0 shared-data layout
  table (`re/v20_unit_vars.tsv`) from the old `UGLOBALS` order/sizes, the v2.0
  aliases, the v2.1 owner/type table and the v2.0↔v2.1 offset map; the current
  source uses `pascal/v2.0/uinit.pas`.  `verify_v20_layout.py` checks the table
  against a TP5 `OREGON.MAP`, and `segment_v20_blocks.py` infers a candidate
  unit-block order.  See `../re/v20_data_layout_status.md`.

## Asset and data generation

- `generate_assets.py` converts every resource file in `original/v2.0/` to C
  arrays (`src/lib/assets_data.cpp`).
- `generate_game_data.py` extracts the original landmark, month and hunting
  tables from the unpacked image.
- The renderers load the decoded original `BIT8X8.GFT` font directly; no
  generated/substitute artwork is used.

## Audio and packaging

- `extract_miniaudio_backends.py` copies the miniaudio backend implementations
  from the repository-root `miniaudio/` clone into `src/platform/audio/*.c` and
  regenerates the checked-in, trimmed
  `src/platform/audio/miniaudio_core.h`.
- `package-deb.sh` builds one Debian package and derives its shared-library
  dependencies with `dpkg-shlibdeps`.

## LZEXE tools

`lzexe/` contains the third-party LZEXE v0.91 binaries and documentation.
`unlzexe.c`, `unlzexe.exe` and `lzexe-linux` are the helper binaries used by
`extract_lzexe.py`; see `lzexe/README.md` for the original tool notes.
