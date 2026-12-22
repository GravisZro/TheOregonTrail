# Reconstructed Turbo Pascal source

This directory contains the reconstructed **Turbo Pascal 5.0** source for the
original DOS modules of *The Oregon Trail* (1990 DOS v2.0).  The sources were
reconstructed from the original disassembly, unpacked program image, and
resource data.  They are kept separate from the C++/SDL interpretation of the
game.

The executable is built from the game `.PAS` units plus isolated statically
linked libraries: Genus PCX Text (`UFONT`), Genus PCX Programmer's Toolkit
(`UPCX`), and the low-level `UMEM` helper, plus Borland's BGI/Graph runtime from
Turbo Pascal 5.0 (`bgi/BGI.C` is the standalone plain C port; the DOS executable
links the compiler-supplied TP 5.0 `GRAPH.TPU` by unit name via `uses Graph;`,
with no library path configured). `pascal/v2.0/BUILD.BAT` supports three modes:
- **Default:** uses the prebuilt root `UFONT.TPU`, `UPCX.TPU`, `UMEM.TPU` and
  matching root `.OBJ` link objects generated from the byte-exact assembly
  reconstructions.
- **`/C`:** rebuilds the library `.OBJ`/`.TPU` files from the C
  implementations (`pcx_text/UFONT.C`, `pcx_tool/UPCXASM.C`, `umem/UMEM.C`).
- **`/ASM`:** rebuilds the library `.OBJ`/`.TPU` files from the byte-exact
  assembly reconstructions (`pcx_text/UFONT.ASM`, `pcx_tool/UPCXASM.ASM`,
  `umem/UMEM.ASM`).

## What you need

To build the DOS executable you need the matching toolchain files to be
available in the build directory (or on the DOS path):

```text
TPC.EXE        Turbo Pascal 5.0 command-line compiler
TURBO.TPL      Turbo Pascal 5.0 standard units
GRAPH.TPU      Turbo Pascal 5.0 Graph unit used by the game
TCC.EXE        Turbo C 2.01 command-line compiler (for /C builds)
TASM.EXE       Turbo Assembler 2.01 (for /C and /ASM builds)
```

You also need MS-DOS, FreeDOS, or DOSBox to run `TPC.EXE`, `TCC.EXE`, and
`TASM.EXE`.
For a headless DOSBox build on Linux or macOS, use `SDL_VIDEODRIVER=dummy`
and run a batch file inside the mounted build directory:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /tmp/tp-build" \
  -c "c:" \
  -c "BUILD.BAT" \
  -c "exit"
```

The build directory `/tmp/tp-build` must contain the toolchain files listed
above plus the staged game and library files described in Step 1: `BUILD.BAT`,
`UFONTNIL.ASM`, the prebuilt root `.TPU`/`.OBJ` library artifacts, the staged
library wrappers/sources, all game `.PAS` files, and the
`STUB\UIMAGE.PAS` bootstrap stub. The library wrapper Pascal units and prebuilt `.TPU`/`.OBJ`
artifacts are placed in the build-directory root together with the game `.PAS`
files so `TPC` resolves units by name with no path directive. Run `BUILD.BAT`
for the default prebuilt-TPU build, `BUILD.BAT /C` to rebuild with the C
libraries, or `BUILD.BAT /ASM` to rebuild with the byte-exact assembly
libraries.

## Source layout

### Pascal units and program

The game logic is in the `.PAS` files:

| File | Original module | Contents |
|---|---|---|
| `OREGON.PAS` | `0x00000` | Main program, startup, main menu, sound toggle, dispatch, shutdown. Uses `{$M 65520,0,163840}` for a 64K stack and enough DOS memory for UFONT allocations. |
| `UTRAVEL.PAS` | `0x00320` | Travel loop, status/menu screens, daily events, landmarks, map, trail branches. |
| `URIVER.PAS` | `0x04420` | River menu, ford/float/ferry/guide/wait flows and crossing animation. |
| `UHUNT.PAS` | `0x06060` | Hunting mini-game simulation and result screen. |
| `UTYPES.PAS` | — | Shared record types (`TScoreRecord`, `TScoreTable`, `TTombstone`) used by the data units. |
| `UD00.PAS`..`UD16.PAS` | — | Typed data-only units for the shared data segment. Each covers one pad-delimited block of the original `DS:0x1400..0x189E` layout and carries 0 bytes of code. |
| `UARRIVAL.PAS` | `0x07ce0` | Arrival/Top Ten, death/tombstone flow, trade, dialogue, fort store, pace/rations/rest, Dalles raft game. |
| `UMGMT.PAS` | `0x0c000` | Oregon Top Ten display and points explanation pages. |
| `ULEARN.PAS` | `0x0c6b0` | “Learn about the trail” pages. |
| `USAVE.PAS` | `0x0cdb0` | Save-game flow and `GAMES.REC` writing. |
| `USETUP.PAS` | `0x0d080` | New-game setup, occupations, names, month, Matt’s General Store. |
| `UOPTIONS.PAS` | `0x0f340` | Management options, erase dialogs, joystick toggle/calibration. |
| `UUI.PAS` | `0x10490` | Shared UI, text/input, PRNG, daily update, resource loss, save, high-score, and tombstone helpers. |
| `UIMAGE.PAS` | `0x14c60` | Graphics bootstrap and image loading/display wrappers. Shares `UUI.GraphicsColourFlag` so CGA fallback uses `LOGO.004`/`OTCGA.PCL` consistently. |
| `BUILD.BAT` | build script | Builds `OREGON.EXE`; default uses prebuilt library `.TPU`/`.OBJ` artifacts, `/C` rebuilds with C libraries, `/ASM` rebuilds with byte-exact assembly libraries. |
| `STUB/UIMAGE.PAS` | build helper | Interface-only `UIMAGE` stub used for the two-pass `UUI`/`UIMAGE` bootstrap. It lives in a separate `STUB` directory so it cannot be confused with the real `UIMAGE.PAS`; its interface must mirror the real unit exactly. |
| `UFONT.TPU`, `UPCX.TPU`, `UMEM.TPU` | compiled library units | Prebuilt Turbo Pascal unit artifacts in the `pascal/v2.0/` root generated from the byte-exact assembly objects; used by the default build. |
| `UFONT.OBJ`, `UFONTASM.OBJ`, `UPCXASM.OBJ`, `UMEM.OBJ` | compiled library objects | Root link objects referenced by the prebuilt `.TPU` files; `UFONT.OBJ` is the empty `UFONTNIL.ASM` placeholder for the byte-exact UFONT slot. |
| `pcx_text/UFONT.C` | `0x150c0` | Plain high-level C implementation of the Genus PCX Text 1.01 / UFONT module, including core font/rasterizer logic and the INT wrapper. |
| `pcx_text/video/` | `0x150c0` | Video-card-specific C backends belonging to UFONT: `vcommon.c` (shared raster helpers), `cga.c`, `ega.c`, `vga.c`, `hercules.c` (also MDA/CRTC), `trident.c` (3CDh banked), `gcreg9.c` (GC reg-9 banked), and `tseng.c` (Tseng banked). |
| `UFONTNIL.ASM` | build helper | Tiny empty placeholder object filling the unused UFONT object slot in either build mode. |
| `pcx_text/UFONT.ASM` | `0x150c0` | Clean readable Turbo Assembler source for the UFONT module using macros for the wrapper, far calls, long jumps, and display-mode record initialization (`UFONT_MODE_RECORD`). Can be assembled directly with `TASM /ml UFONT.ASM,UFONTASM.OBJ`; selected by `BUILD.BAT /ASM` (and used for the prebuilt default TPU). |
| `pcx_text/UFONT.PAS` | `0x150c0` | Turbo Pascal interface wrapper linking `UFONT.OBJ` and `UFONTASM.OBJ`: interfaces, `VersionChars`/`U` data, external declarations, and `InitLibrary` initialization. |
| `pcx_tool/UPCX.PAS` | `0x182e0` | Turbo Pascal interface wrapper for `UPCXASM.OBJ`: interfaces, `CDATA`/`BDATA` shared-data blocks, external declarations, and `InternalInit; InitPrinterDefaults` initialization. |
| `pcx_tool/UPCXASM.C` | `0x182e0` | Plain C port of the Genus PCX Programmer's Toolkit 3.55 image/PCX library used by the default build. |
| `pcx_tool/UPCXASM.ASM` | `0x182e0` | Complete raw assembly reconstruction of the Genus PCX Programmer's Toolkit 3.55 image/PCX library selected by `BUILD.BAT /ASM` (and used for the prebuilt default TPU). |
| `bgi/BGI.C` | `0x1ceb0` | Plain C port of the Borland BGI / Turbo Pascal 5.0 `Graph` API (standalone C library and reference; not compiled by `BUILD.BAT`). |
| `bgi/BGI.ASM` | `0x1ceb0` | Annotated disassembly of Borland's statically linked BGI/Turbo Pascal `Graph` unit code; the build links the matching compiler `GRAPH.TPU`; external drivers are `original/v2.0/CGA.BGI` and `original/v2.0/VGA256.BGI`. |
| `USOUND.PAS` | external | Minimal interface stub for `SoundCommand`. |
| `umem/UMEM.PAS` | `0x1ce10` | Turbo Pascal interface wrapper linking `UMEM.OBJ`. |
| `umem/UMEM.C` | `0x1ce10` | Plain C implementation of the low-level DOS interrupt-vector and file/path helpers used by the default build. |
| `umem/UMEM.ASM` | `0x1ce10` | Byte-exact low-level DOS interrupt-vector and file/path helper assembly object (`0x94` bytes), selected by `BUILD.BAT /ASM` (and used for the prebuilt default TPU). |
| `UGLOBALS.PAS` | shared `DS` | Empty compatibility unit. The shared data now lives in the typed `UD00..UD16` data units, preserving the original `0x1400..0x189E` layout. |

### Library C implementations and assembly

The UFONT and UPCX modules were originally produced from C/assembly tooling;
UMEM is a small DOS helper object, and Borland's BGI/Graph runtime was linked
from the compiler-supplied `GRAPH.TPU`.  The plain C implementations and the
byte-exact/reference assembly paths are kept in the library subdirectories:

UFONT is provided in two forms:

- `pcx_text/UFONT.C` is the plain high-level C implementation used by the default
  build. Turbo C 2.01 compiles it to `UFONT.OBJ`; its `ufont_x86_int` wrapper
  uses Turbo C register aliases and constant-vector `geninterrupt()` calls so
  the compiler emits the `INT` instructions directly in the C object. The
  MDA/CRTC helper, all rasterizer callbacks, and bank-switch helpers are C
  functions using far pointers and port I/O, split by display standard under
  `pcx_text/video/`.
- `pcx_text/UFONT.ASM` is the readable macro-based Turbo Assembler reconstruction used
  by `BUILD.BAT /ASM` (and embedded in the prebuilt default TPU). It contains the exact original `0x000B..0x321D` code
  span via the `UFONT_PROLOGUE`/`UFONT_EPILOGUE`, `UFONT_FARCALL`,
  `UFONT_LONGJMP`, and `UFONT_MODE_RECORD` macros, with descriptive function
  and branch labels. `UFONTNIL.ASM` supplies an unused placeholder
  `UFONT.OBJ` for that path.
- `pcx_tool/UPCXASM.C` is the `/C` plain C port of UPCX (using the
  Pascal-owned `CDATA`/`BDATA` storage and all 49 public entry points).
  `pcx_tool/UPCXASM.ASM` remains the complete raw byte-exact assembly
  reconstruction used by `BUILD.BAT /ASM` (and used for the prebuilt default TPU); the 15-byte TP5 unit-init wrapper is
  generated by `TPC` from `UPCX.PAS`'s initialization block.
- `umem/UMEM.C` is the `/C` plain C implementation of the DOS interrupt and
  file-path helper; `umem/UMEM.ASM` is the exact `0x94`-byte reconstruction used
  by `BUILD.BAT /ASM` and the prebuilt default TPU.
- `bgi/BGI.C` is a standalone plain C port of the Borland BGI/Graph API for
  C/host use. The executable links the matching compiler-supplied TP 5.0
  `GRAPH.TPU` implicitly by unit name, with its runtime disassembled in
  `bgi/BGI.ASM`.

The shared data segment is split into typed data-only units `UD00..UD16`,
each covering one pad-delimited block of the original `0x1400..0x189E`
range.  The game units alias their variables directly to those data units;
`UGLOBALS.PAS` is now an empty compatibility unit.  The data units carry
0 bytes of code, so the main `uses` list can place them after the libraries
and before the game code units without shifting the code segments.  The
original `0x1588` save-state overlay and `0x161A` threshold overlay are
preserved by the data-unit declarations.

## Building `OREGON.EXE`

The output of the complete build is `OREGON.EXE` plus `OREGON.MAP`.  Copy or
rename `OREGON.EXE` to the executable name expected by your DOS launch script
(for example `OREGON2.EXE`) when testing it as a replacement build.

### Step 1: Prepare the build directory

Create a clean build directory and copy into it:

1. `TPC.EXE`, `TURBO.TPL`, `GRAPH.TPU`, and optionally `TCC.EXE`/`TASM.EXE`
   for `/C` and `/ASM` library rebuilds
2. All game `.PAS` files from `pascal/v2.0/`, plus `BUILD.BAT`, `UFONTNIL.ASM`, and
   the root prebuilt `UFONT.TPU`, `UPCX.TPU`, `UMEM.TPU`, `UFONT.OBJ`,
   `UFONTASM.OBJ`, `UPCXASM.OBJ`, `UMEM.OBJ`. Copy the library sources needed
   by `/C` or `/ASM` builds into the build-directory root:
   - all game `.PAS` files remain in the build-directory root
   - `pcx_text/UFONT.PAS`, `pcx_text/UFONT.C`, `pcx_text/UFONT.ASM`
   - `pcx_text/video/` as the `video/` directory
   - `pcx_tool/UPCX.PAS`, `pcx_tool/UPCXASM.C`, `pcx_tool/UPCXASM.ASM`
   - `umem/UMEM.PAS`, `umem/UMEM.C`, `umem/UMEM.ASM`
   - the library `.PAS` wrappers (`UFONT.PAS`, `UPCX.PAS`, `UMEM.PAS`) and
     prebuilt `.TPU`/`.OBJ` files are placed in the build-directory root with
     the game `.PAS` files; this keeps `TPC` unit lookup by unit name with no
     path directive
3. `STUB\UIMAGE.PAS` from this directory (the interface-only stub below).
   Keep it in a separate `STUB` directory; its interface must match the real
   `UIMAGE.PAS` exactly.

Turbo C 2.01 requires CRLF line endings in the C source. When staging from a
Unix checkout, convert the text sources before launching DOSBox:

```sh
unix2dos /tmp/tp-build/*.PAS /tmp/tp-build/*.ASM /tmp/tp-build/*.C \
  /tmp/tp-build/BUILD.BAT /tmp/tp-build/STUB/UIMAGE.PAS /tmp/tp-build/video/*.c
```

`STUB/UIMAGE.PAS`:

```pascal
unit UIMAGE;

interface

type
  TClipRect = record
    case Integer of
      0: (A, B, C, D: Integer);
      1: (X, Y, W, H: Integer);
  end;

procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);

implementation

procedure InitialiseGraphics; begin end;
procedure LoadAndShowImage(FileName: string; X, Y: Integer); begin end;
procedure LoadImage(FileName: string; var ImageData: Pointer); begin end;
procedure DrawImage(ImageData: Pointer; var ClipRect: TClipRect; X, Y: Integer); begin end;
procedure FreeImage(ImageData: Pointer); begin end;

end.
```

Do not delete `GRAPH.TPU` during cleanups: it is a compiler unit, not one of the
game's generated `.TPU` files.

### Step 2: Library objects and TPUs

The default `BUILD.BAT` mode uses the prebuilt root `UFONT.TPU`, `UPCX.TPU`,
and `UMEM.TPU` plus their root `.OBJ` link objects; it does not rebuild the
library wrappers or objects.

`BUILD.BAT /C` rebuilds the library `.OBJ` files with Turbo C and recompiles
the Pascal wrappers into `.TPU` files:

```bat
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -DUFONT_REAL_DOS -c UFONT.C > TCC_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UFONTNIL.ASM,UFONTASM.OBJ > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c UMEM.C > TCC_UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TCC -mm -p -k- -r- -u- -zCCODE -zP -zA -zRCONST -zS -zT -zDDATA -zG -zB -c UPCXASM.C > TCC_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
```

`BUILD.BAT /ASM` assembles the byte-exact UFONT, UPCX, and UMEM assembly
implementations and recompiles the wrappers into `.TPU` files:

```bat
TASM UFONTNIL.ASM,UFONT.OBJ > TASM_NIL.LOG
IF ERRORLEVEL 1 GOTO fail
TASM /ml UFONT.ASM,UFONTASM.OBJ > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UMEM.ASM > UMEM_TASM.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UPCXASM.ASM > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
```

All three modes require `UFONT.OBJ`, `UFONTASM.OBJ`, `UPCXASM.OBJ`,
`UMEM.OBJ`, `UFONT.TPU`, `UPCX.TPU`, and `UMEM.TPU` in the build root before
compiling the game units. The DOS executable links the matching TP 5.0
`GRAPH.TPU` implicitly through `uses Graph;` with no explicit library path.
The standalone `bgi/BGI.C` port is not part of `BUILD.BAT`.

### Step 3: Compile the base units

After Step 2 has produced the library `.TPU` files, compile the non-library
base units in this order:

```bat
TPC UTYPES.PAS
TPC UD00.PAS
...
TPC UD16.PAS
TPC UGlobals.PAS
TPC USOUND.PAS
```

### Step 4: Resolve the `UUI` / `UIMAGE` circular dependency

`UUI.PAS` and `UIMAGE.PAS` reference each other in their implementation
sections.  Use the isolated interface stub and the `/B` (build all),
`/E` (output directory) and `/U` (unit directory) switches:

```bat
if not exist OUT mkdir OUT
TPC /B /EOUT STUB\UIMAGE.PAS
TPC /B /EOUT /UOUT UUI.PAS
TPC /B /EOUT /UOUT UIMAGE.PAS
TPC /B /EOUT /UOUT UUI.PAS
copy OUT\UIMAGE.TPU UIMAGE.TPU > NUL
copy OUT\UUI.TPU UUI.TPU > NUL
```

The stub is compiled from `STUB\UIMAGE.PAS` into `OUT\UIMAGE.TPU`, so the real
`UIMAGE.PAS` is never overwritten or renamed.  `UUI.PAS` is compiled against
that stub, the real `UIMAGE.PAS` then overwrites `OUT\UIMAGE.TPU`, and `UUI.PAS`
is recompiled against the real unit.  The final `UIMAGE.TPU` is always the real
one.

### Step 5: Compile the remaining units and link the program

```bat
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

`TPC` writes a `.TPU` for each unit and produces `OREGON.EXE` and `OREGON.MAP`
when compiling `OREGON.PAS`.  There are **no TPC command-line switches** for the
units; only the main program uses `/GP` to emit the map.

The shared data segment is split into typed data units `UD00..UD16`
(0 bytes of code each), with `UTYPES.PAS` supplying the record types.  They
are compiled before `UGlobals`; `UGlobals` is now an empty compatibility unit.
The main `uses` list places the data units after the libraries and before the
game code units, in reverse target order, so their pad-delimited blocks land
at `DS:0x1400..0x189E` without shifting the code segments.  The resulting
executable is byte-identical to the pre-split build.

### Complete `BUILD.BAT`

The repository includes `pascal/v2.0/BUILD.BAT` for the complete clean build. Its
library-selection header is:

```bat
@echo off
if "%1"=="/C" goto build_c
if "%1"=="/c" goto build_c
if "%1"=="/ASM" goto build_asm
if "%1"=="/asm" goto build_asm

rem --- Default build: use prebuilt byte-exact TPU/OBJ library artifacts ---
IF NOT EXIST UFONT.TPU GOTO fail
IF NOT EXIST UFONT.OBJ GOTO fail
IF NOT EXIST UFONTASM.OBJ GOTO fail
IF NOT EXIST UPCX.TPU GOTO fail
IF NOT EXIST UPCXASM.OBJ GOTO fail
IF NOT EXIST UMEM.TPU GOTO fail
IF NOT EXIST UMEM.OBJ GOTO fail
GOTO build_units

:build_c
...C object compile + TPC wrapper compile...
GOTO build_units

:build_asm
...TASM object assemble + TPC wrapper compile...

:build_units
rem Graph links to GRAPH.TPU by unit name; no library path is specified.
IF NOT EXIST GRAPH.TPU GOTO fail
```

After library handling, it compiles `UGlobals.PAS`, `USOUND.PAS`, performs the
`UUI`/`UIMAGE` two-pass bootstrap, compiles the remaining units in dependency
order, and finishes with `TPC OREGON.PAS /GP`.

Run it with:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /tmp/tp-build" \
  -c "c:" \
  -c "BUILD.BAT" \
  -c "exit"
```

For a C-library rebuild, run `-c "BUILD.BAT /C"`; for a byte-exact assembly
library rebuild, run `-c "BUILD.BAT /ASM"`. Run `-c "BUILD.BAT /?"` for the
built-in help message.

The resulting `OREGON.EXE` must be run from a directory containing the game's
original resource/data files and the BGI driver files used by the Pascal Graph
unit.

## Required compiler directives

All builds use Turbo Pascal 5.0 defaults and no TPC command-line flags.  Keep
the directives already present in the source files:

| File | Directives and placement |
|---|---|
| `UARRIVAL.PAS` | Local `{$I-}`/`{$I+}` pairs bracket file `Reset`/`Rewrite` calls, including `TalkToPeople`, `HandleDalles`, and save/load paths. |
| `UHUNT.PAS` | Local `{$B+}`/`{$B-}` around `CheckCollision`. |
| `UOPTIONS.PAS` | Local `{$I-}`/`{$I+}` pairs around `Rewrite` of `TOMB.REC` and `JOYCAL.REC`. |
| `UTRAVEL.PAS` | Local `{$I-}`/`{$I+}` around `Reset(SongFile)` in `ShowArrivalPicture`. |
| `UUI.PAS` | Local `{$I-}`/`{$I+}` pairs around file `Reset`/`Rewrite` calls in the record, tombstone, high-score, and joycal routines. |
| `UIMAGE.PAS` | Local `{$F+}`/`{$F-}` around the nested `DetectGraphicsDriver` function. |
| `pcx_text/UFONT.PAS` | File-scope `{$F+}` before `interface`; implementation contains `VersionChars`, `U`, `{$L UFONT.OBJ}`, `{$L UFONTASM.OBJ}`, external declarations, and `begin InitLibrary; end.`. |
| `pcx_tool/UPCX.PAS` | File-scope `{$S-}` and `{$F+}` before `interface`; implementation links `UPCXASM.OBJ` and ends with `begin InternalInit; InitPrinterDefaults; end.`. |
| `umem/UMEM.PAS` | File-scope `{$S-}`. |

Units not listed have no required compiler directives.  In particular:

- Do not add `{$R+}`, `{$B+}`, file-scope `{$I-}`, or `{$N+}`; they alter
  generated code or runtime behavior.  `{$Q+}`/`{$Q-}` are rejected by TP 5.0.
- Keep the `UPCX.PAS` and `UFONT.PAS` external-link setup intact; their
  interfaces and unit initialization must match the linked assembly objects.
- Keep `UMEM.PAS`'s by-value `ResolveFilePath(FileName: string;
  SearchPath: string): string` signature; changing it to `var` parameters breaks
  existing string-literal call sites in `UUI.PAS`.

## Common build errors

- **`Error 15: File not found (UIMAGE.TPU)` / `(UUI.TPU)`** — perform the
  two-pass `UUI`/`UIMAGE` bootstrap above.
- **`Error 15: File not found (GRAPH.TPU)`** — copy `GRAPH.TPU` into the build
  directory; do not delete it with a broad `*.TPU` cleanup.
- **`Error 15: File not found (UFONTASM.OBJ)`, `(UFONT.OBJ)`, `(UPCXASM.OBJ)`, `(UMEM.OBJ)`, `(UFONT.TPU)`, `(UPCX.TPU)`, or `(UMEM.TPU)`** — stage the prebuilt root library artifacts or run `BUILD.BAT /C` or `BUILD.BAT /ASM` first.
  If TASM reports `Symbol already different kind`, you omitted `/ml`.
- **`Error 15: File not found (UGLOBALS.TPU)`** — compile `UGLOBALS.PAS`
  before the game units.
- **Missing `.TPU` for a dependent unit** — compile in the order shown above;
  `TPC` needs each dependency's `.TPU` on disk before compiling its users.

## Byte-identical status

The reconstructed source builds with the matching Turbo Pascal 5.0 toolchain
to a **byte-identical load image**:

```text
flat image size 0x23710
unmasked differing bytes: 0
load-image sha256 fa5b0814ac7a593d08b04bece1e19b69aea6188642770ee436d88d509d474cde
```

The reference `re/oregon_unpacked.bin` is `0x23830`; its first `0x23710`
bytes are exactly the rebuilt load image, and the trailing `0x120` bytes are
the relocated LZEXE stub.  Both the default prebuilt-TPU build and
`BUILD.BAT /ASM` reach 0 bytes.  No masking and no post-link transform is
used.

All game and library modules match their original code spans and instruction
layout, including `OREGON` (`0x319`), `USAVE` (`0x2C5`), `USETUP` (`0x22BB`),
`UTRAVEL` (`0x40F7`), `URIVER` (`0x1C3B`), `UHUNT` (`0x1C7E`), `UARRIVAL`
(`0x431A`), `UMGMT` (`0x06A6`), `ULEARN` (`0x06FE`), `UOPTIONS` (`0x114D`),
`UIMAGE` (`0x045E`), `UUI` (`0x47C5`), `UFONT.ASM` (`0x321E` including the
TP5 stub), and `UPCXASM.ASM` (`0x4B2A`).  `UGLOBALS` is now an empty
compatibility unit; the shared storage lives in the typed `UD00..UD16` data
units, which reproduce the original data-segment addresses.

- **UMEM helper object:** the default prebuilt TPU and `/ASM` rebuilt TPU
  use the byte-exact `umem/UMEM.ASM` object matching the original `0x94` bytes;
  `/C` builds and links `umem/UMEM.C` instead.

`UFONT.ASM` preserves the exact original code span (`0x321E` bytes including
the TP5 stub), instruction offsets, and linked executable output; `UFONT.C` is
the C implementation used by `/C`. UPCX raw assembly likewise preserves its
exact original code span and offsets; `UPCXASM.C` is the `/C` plain C port.
Differences from the original bytes are limited to relocated data offsets and
code-segment operands in far calls and callback pointers. `bgi/BGI.C` is a
standalone plain C BGI/Graph port; the executable continues to link the
matching sealed compiler `GRAPH.TPU` unit. The `/C` C library objects are
behavior-level reconstructions, not byte-identical replacements for the
original/assembly library code.

Shared mutable globals now use `UGlobals` storage aliases while preserving the
original initialized DS image and the original save-state and event-threshold
overlays.  Runtime corrections include sharing the banner/ornament crop
rectangles in `UUI`, using relocatable `FillPoly` calls for the tombstone
shadow and raft bank polygons, and installing the hunting timer interrupt via
`UMem.SetInterruptVector`.

## Further reading in this directory

- [`COMPILER_SETTINGS.md`](COMPILER_SETTINGS.md) — compiler/toolchain details,
  directives, and parity experiments.
- [`RECONSTRUCTION.md`](RECONSTRUCTION.md) — module-by-module reconstruction
  verification status and documented exceptions/deltas.
