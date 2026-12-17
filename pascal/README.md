# Reconstructed Turbo Pascal source

This directory contains the reconstructed **Turbo Pascal 5.0** source for the
original modules of *The Oregon Trail* (1990 DOS v2.0). The sources were
reconstructed only from `re/oregon_annotated.asm`, `re/oregon_unpacked.bin`, and
the original resource data, and are kept separate from the C++/SDL port in
`src/`.

## What you need

The matching Turbo Pascal 5.0 compiler files are already in the working tree:

```text
other/compiler/TPC.EXE      command-line compiler
other/compiler/TURBO.TPL    standard Turbo Pascal units
other/compiler/GRAPH.TPU    Graph unit used by the game
```

UFONT is linked from a Turbo C object. You also need Turbo C 2.01 and Turbo
Assembler 2.01 from the supplied disks:

```text
other/TC2.01/...            TCC.EXE (Turbo C 2.01 command-line compiler)
other/TA2.01/Disk1.img      TASM.ZIP -> TASM.EXE (Turbo Assembler 2.01)
```

Extract `TASM.EXE` from `TASM.ZIP` and put `TCC.EXE`/`TASM.EXE` in the build
directory (or on the DOS path).

You need MS-DOS, FreeDOS, or DOSBox to run `TPC.EXE`. For a headless DOSBox
build on Linux/macOS:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /tmp/tp-build" \
  -c "c:" \
  -c "TPC OREGON.PAS /GP" \
  -c "exit"
```

Put `TPC.EXE`, `TURBO.TPL`, `GRAPH.TPU`, `TCC.EXE`, `TASM.EXE`, and the
`pascal/*.PAS`/`UFONT.C`/`UFONTASM.ASM` files in the mounted directory
(`/tmp/tp-build` above) before building. Assemble `UFONTASM.ASM` first
(`TASM UFONTASM.ASM`) so `UFONTASM.OBJ` exists when `TPC UFONT.PAS` links
both UFONT objects.

The original `0x150C0` UFONT module was a C/assembly hybrid, not a Turbo Pascal
unit. It is structured like a Turbo Pascal external unit: a TP-style unit-init
stub at `0x150C0:0x0000` calls the C `InitLibrary` entry at offset `0x0237`,
and the remaining functions use Turbo C prologues (`8B EC` = high-level
`mov bp,sp`) with Pascal callee-cleanup returns (`CA imm16`). The calling
sequence is the Borland `{$L}` C/Pascal interface described in the CPASDEMO
example (`CTOPAS` configuration): C compiled with the Pascal calling
convention, no identifier underscore prefix, far functions, and TP-compatible
segment names (the reconstruction uses `-mm -p -u-`), then linked from the
Pascal unit and initialized with `InitLibrary`. As CPASDEMO note 3 warns, Turbo C runtime library routines
cannot be linked into Turbo Pascal directly because their segment names do not
match; the original UFONT/UPCX code references only its own far code segment
and has no unresolved C-runtime helpers.

A small `other/demo/` Turbo C 2.01 + Turbo Pascal 5.0 program was also
compiled and linked headlessly, producing an executable that prints
`AddAndDouble(10, 5) = 30`. The working TC 2.01 command is
`TCC -ms -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c HELPER.C`;
a bare `TCC -c -ms` object uses `_TEXT`/`_DATA` segments and fails TP5 linking
with `Error 51: Invalid PUBLIC definition`. Turbo C 2.01 inline assembly uses
single-line `asm` statements and requires `TASM.EXE`; TASM 2.01 is provided in
`other/TA2.01/Disk1.img` (`TASM.ZIP`), and the inline-assembly demo was also
built and run successfully with that assembler.

`UFONT.C` is its C reconstruction and is compiled to `UFONT.OBJ` by Turbo C
2.01/TASM 2.01. `UFONTASM.ASM` contains the original raw assembly fragments
(`0x0922..0x0975` MDA/CRTC helper and `0x191E..0x2FDA` rasterizer callbacks
and bank helpers) as instruction-for-instruction assembly with only the
data/call operands relocated to TP5 symbols; it assembles to `UFONTASM.OBJ`
with TASM 2.01. `UFONT.PAS` is the reconstructed Turbo Pascal invocation
unit: it declares the public interface, allocates the `U` data block in the
shared TP data segment, links both objects with `{$L}`, and calls
`InitLibrary` from its unit initialization section. The current reconstruction
is functionally linkable and builds the full TP project, but it is not yet
instruction-identical to the original 0x321e-byte module. The fixed
register-save/DS-reload ABI wrapper (`push ds/es/si/di`, `DS = seg U`, restore
on exit) is emitted around every C routine with inline assembly, and
stack-local pointer arguments are passed as far `SS:offset` pointers; the
remaining differences are compiler-generated body/helper layout and the frame
adapter/shims used to attach the raw callbacks to the reconstructed C entry
points.

### Turbo C version used for UFONT

The Turbo C disk images in `other/TC1.0`, `other/TC1.5`, `other/TC2.0` and
`other/TC2.01` were compared by compiling `UFONT.C` and test cases headlessly
under DOSBox:

- Turbo C 1.0 and 1.5 emit two `dec sp` instructions for a 2-byte frame,
  different huge-function prologue ordering, and `mov cx,imm` before variable
  shifts. Original UFONT emits `83 EC 02` (`sub sp,2`), `8B EC` (`mov bp,sp`),
  `mov cl,imm` shifts, and TC2.x branch/loop shapes.
- Turbo C 2.0 and 2.01 generate identical normalized assembly for `UFONT.C`
  and the test corpus, and their `C0*.OBJ` startup/module objects are
  byte-identical. No compiler version string is embedded in the original
  unpacked game image.

Conclusion: **Turbo C 2.01** was used (per the external source report), not
1.0 or 1.5. Turbo C 2.0 produces code indistinguishable from 2.01 for the
reconstructed module, so the binary alone cannot separate those two minor
versions; the source report resolves the choice in favor of 2.01. The fixed
per-function prologue that also saves ES/SI/DI (`1E 06 56 57 B8 41 32 8E D8`)
was not reproduced by any tested stock TC2.x option or directive
(`#pragma saveregs`, `far`/`huge`, Pascal convention, register optimization,
or memory-model switch); it is an ABI wrapper/build convention around the
C-generated body, not a version fingerprint.

## Quick build recipe

1. Copy the compiler files, `pascal/*.PAS`, and `pascal/UFONT.C` into one build
   directory.
2. Compile `UFONT.C` to `UFONT.OBJ` with Turbo C 2.01 + TASM 2.01 (extract
   `TASM.EXE` from `other/TA2.01/Disk1.img` / `TASM.ZIP`):
   ```bat
   TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c UFONT.C
   ```
3. Compile the units in dependency order.
4. Handle the `UUI` / `UIMAGE` circular dependency with the two-pass bootstrap
   shown below.
5. Compile `OREGON.PAS` with `/GP` to produce `OREGON.EXE` and `OREGON.MAP`.

There are **no TPC command-line compiler switches** for the game units. Compile
them as plain `TPC UNIT.PAS`; only the main program gets `/GP` to emit a map.

### Dependency order

For a clean build, run commands in this order:

```bat
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c UFONT.C
TPC UGDATA.PAS
TPC UMEM.PAS
TPC UFONT.PAS   rem C invocation stub; links UFONT.OBJ
TPC UPCX.PAS
TPC USOUND.PAS

rem --- UUI/UIMAGE bootstrap ---
rem UUI and UIMAGE reference each other in their implementation sections:
rem 1. Compile a temporary interface-only UIMAGE.TPU (same interface as
rem    UIMAGE.PAS, empty procedure bodies).
rem 2. Compile UUI against that temporary UIMAGE.TPU.
rem 3. Replace it with the real UIMAGE.TPU and recompile UUI.
rem (If you already have a matching UIMAGE.TPU/UUI.TPU pair, this cycle is
rem  already satisfied.)

TPC UARRIVAL.PAS
TPC UHUNT.PAS
TPC URIVER.PAS
TPC USETUP.PAS
TPC USAVE.PAS
TPC ULEARN.PAS
TPC UMGMT.PAS
TPC UOPTIONS.PAS
TPC UTRAVEL.PAS
TPC OREGON.PAS /GP
```

`TPC` writes a `.TPU` for each unit and `OREGON.EXE` (+ `OREGON.MAP`) for the
main program. Keep the compiler's `GRAPH.TPU` in the build directory; do not
delete `*.TPU` indiscriminately, because that also removes `GRAPH.TPU`.

If you use a separate DOSBox batch file, the DOSBox command can simply be:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /tmp/tp-build" -c "c:" -c "BUILD.BAT" >/dev/null
```

### Exact two-pass `UUI`/`UIMAGE` bootstrap

1. Make a temporary `UIMAGE.PAS` with the real `UIMAGE.PAS` interface section
   and empty bodies for `InitialiseGraphics`, `LoadAndShowImage`, `LoadImage`,
   `DrawImage`, and `FreeImage`.
2. Compile it as `TPC UIMAGE.PAS` → temporary `UIMAGE.TPU`.
3. Compile `TPC UUI.PAS` against that temporary `UIMAGE.TPU` → `UUI.TPU`.
4. Restore the real `pascal/UIMAGE.PAS`, compile `TPC UIMAGE.PAS` → real
   `UIMAGE.TPU`.
5. Recompile `TPC UUI.PAS` against the real `UIMAGE.TPU` → final `UUI.TPU`.
6. Continue with `UARRIVAL`, `UHUNT`, `URIVER`, `USETUP`, `USAVE`, `ULEARN`,
   `UMGMT`, `UOPTIONS`, `UTRAVEL`, and finally `OREGON.PAS /GP`.

A clean full compile/link of the current source tree succeeds and produces
`OREGON.EXE`.

## Required compiler directives

All builds use Turbo Pascal 5.0 defaults and **no TPC command-line flags**.
The source files need the following directives; keep their placement exactly as
shown. Full rationale and flag experiments are in
[`COMPILER_SETTINGS.md`](COMPILER_SETTINGS.md).

| File | Directives needed |
|---|---|
| `UARRIVAL.PAS` | No file-scope directives. Local `{$I-}`/`{$I+}` at lines 628/633 around `Reset` in `TalkToPeople`. |
| `UHUNT.PAS` | Local `{$B+}` at line 274 and `{$B-}` at line 289 around `CheckCollision`. |
| `UOPTIONS.PAS` | Local `{$I-}`/`{$I+}` at lines 156/158 (`Rewrite` of `TOMB.REC`) and 237/239 (`Rewrite` of `JOYCAL.REC`). |
| `UTRAVEL.PAS` | Local `{$I-} Reset(SongFile); {$I+}` at line 325 in `ShowArrivalPicture`. |
| `UUI.PAS` | Local `{$I-}`/`{$I+}` pairs around every file `Reset`/`Rewrite`: 1155/1157, 1178/1180, 1264/1266, 1287/1289, 1315/1317, 1344/1346, 1951/1953. |
| `UIMAGE.PAS` | Local `{$F+}` at line 44 and `{$F-}` at line 55 around the nested `DetectGraphicsDriver` function. |
| `UFONT.PAS` | File-scope `{$F+}` before `interface`; implementation has `var U` data block, `{$L UFONT.OBJ}`, and external declarations; initialization calls `InitLibrary`. |
| `UPCX.PAS` | File-scope `{$S-}` and `{$F+}` at lines 8–9, before `interface`. |
| `UMEM.PAS` | File-scope `{$S-}` at line 1. |

Units not listed have no compiler directives. In particular:

- Do not add `{$R+}`, `{$B+}`, file-scope `{$I-}`, or `{$N+}`; they change
  parity. `{$Q+}`/`{$Q-}` are rejected by TP 5.0.
- `UPCX` requires `{$S-}` (no stack-check calls) and `{$F+}` (far-call
  conventions); the `UFONT.PAS` stub requires `{$F+}` for the far unit-init
  call to the C `InitLibrary` symbol.
- `UMEM.PAS` keeps its original by-value
  `ResolveFilePath(FileName: string; SearchPath: string): string` signature
  because `UUI.PAS` passes string literals at its original call sites. Changing
  it to `var` parameters makes `UUI.PAS` fail with `Error 20: Variable
  identifier expected`.

## Common build errors

- **`Error 15: File not found (UIMAGE.TPU)` / `(UUI.TPU)`** — perform the
  two-pass `UUI`/`UIMAGE` bootstrap above.
- **`Error 15: File not found (GRAPH.TPU)`** — copy
  `other/compiler/GRAPH.TPU` into the build directory (and don't delete it with
  a broad `*.TPU` cleanup).
- **`Error 20: Variable identifier expected` at `UMEM.ResolveFilePath`** — use
  the by-value `UMEM.PAS` interface; do not change it to `var` parameters while
  building with the current `UUI.PAS`.
- **Missing `.TPU` for a dependent unit** — compile in the dependency order
  above; `TPC` needs each unit's `.TPU` on disk before compiling a unit that
  `uses` it.

## Byte-identical status

The reconstructed source is built with the matching Turbo Pascal 5.0 toolchain.
Code sizes and instructions match the original binary for most units modulo
allowed DS/link-address operands; the following modules are not byte-identical
and retain documented compiler-emission residuals:

- `UFONT.C` / `UFONT.PAS` — **not a Pascal original**: the original `0x150C0`
  module is a Turbo C 2.01/assembly hybrid linked through a TP5 unit stub. The
  reconstructed `UFONT.C` compiles with TC 2.01 + TASM 2.01 to `UFONT.OBJ` and
  links into the full Pascal project through `UFONT.PAS` (TP unit code
  `0x4C50` / data `0xC6E`, vs original code span `0x321e` and `0xC6E` data).
  Entry names, public interface, data layout, ABI wrapper and behavior are
  reconstructed, and the original raw MDA/CRTC and video-rasterizer assembly
  fragments are now preserved as raw assembly in `UFONTASM.ASM`; the
  implementation is still not instruction-identical because the C function
  bodies/helper layout and the TP5/TC attachment shims differ from the original
  compiler output.
- `UPCX.PAS` — compiled code `0x4db2` bytes vs original code span `0x4b2a`;
  all 49/49 MAP offsets and 79/79 entries match, with the original span plus a
  `+0x288`-byte TP init/link tail; 506/19,242 prefix bytes (2.63%) differ from
  prologue/epilogue, scalar result-load order, and value-string copy residuals.
- `UMEM.PAS` — compiled code `0xc6` bytes vs original `0x94`; standard TP5
  prologue/epilogue and value-string parameter copies differ from the original
  compact frames. Changing `ResolveFilePath` to `var` parameters reduced it to
  `0x9a` bytes but broke `UUI.PAS` literal-argument calls and the full link, so
  the original by-value interface is kept.

All other units — `OREGON`, `UTRAVEL`, `URIVER`, `UHUNT`, `UARRIVAL`, `UMGMT`,
`ULEARN`, `USAVE`, `USETUP`, `UOPTIONS`, `UUI`, and `UIMAGE` — match the
original at instruction level modulo DS/link-address operands (see
[`RECONSTRUCTION.md`](RECONSTRUCTION.md) for exact sizes, offsets, and the
small documented exceptions).

## Files in this directory

| File | Original module | Contents |
|---|---|---|
| `OREGON.PAS` | `0x00000` | Main program (`program OregonTrail`), startup, main menu, sound toggle, dispatch, shutdown. |
| `UTRAVEL.PAS` | `0x00320` | Travel loop, status/menu screens, daily events, landmarks, map, trail branches. |
| `URIVER.PAS` | `0x04420` | River menu, ford/float/ferry/guide/wait flows and crossing animation. |
| `UHUNT.PAS` | `0x06060` | Hunting mini-game simulation and result screen. |
| `UARRIVAL.PAS` | `0x07ce0` | Arrival/Top Ten, death/tombstone flow, trade, dialogue, fort store, pace/rations/rest, Dalles raft game. |
| `UMGMT.PAS` | `0x0c000` | Oregon Top Ten display and points explanation pages. |
| `ULEARN.PAS` | `0x0c6b0` | “Learn about the trail” pages. |
| `USAVE.PAS` | `0x0cdb0` | Save-game flow and `GAMES.REC` writing. |
| `USETUP.PAS` | `0x0d080` | New-game setup, occupations, names, month, Matt’s General Store. |
| `UOPTIONS.PAS` | `0x0f340` | Management options, erase dialogs, joystick toggle/calibration. |
| `UUI.PAS` | `0x10490` | Shared UI, text/input, PRNG, daily update, resource loss, save/high-score/tombstone helpers. |
| `UIMAGE.PAS` | `0x14c60` | Graphics bootstrap and image loading/display wrappers. |
| `UFONT.C` | `0x150c0` | Turbo C 2.01/assembly reconstruction of the original font/GFT module; compiled to `UFONT.OBJ` with TC 2.01 + TASM 2.01. |
| `UFONT.PAS` | `0x150c0` | Turbo Pascal 5.0 C-invocation stub: public interface, `U` data block, `{$L UFONT.OBJ}`, and `InitLibrary` unit initialization. |
| `UPCX.PAS` | `0x182e0` | PCX/PCL archive, image decode/blit, palette and video helpers. |
| `USOUND.PAS` | external | Minimal interface stub for `SoundCommand`. |
| `UMEM.PAS` | `0x1ce10` | Interrupt-vector, file-path and low-level memory helpers. |
| `UGDATA.PAS` | shared `DS` | Data-only constants and tables. |

Further reading:

- [`COMPILER_SETTINGS.md`](COMPILER_SETTINGS.md) — exact compiler hashes,
  commands, flag experiments and parity results.
- [`RECONSTRUCTION.md`](RECONSTRUCTION.md) — module-by-module disassembly
  verification status and remaining residuals.
