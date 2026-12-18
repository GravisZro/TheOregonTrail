# Reconstructed Turbo Pascal source

This directory contains the reconstructed **Turbo Pascal 5.0** source for the
original DOS modules of *The Oregon Trail* (1990 DOS v2.0).  The sources were
reconstructed from the original disassembly, unpacked program image, and
resource data.  They are kept separate from the C++/SDL interpretation of the
game.

The executable is built from the `.PAS` units, the readable byte-exact
assembly `UFONT.ASM`, and the raw-assembly `UPCXASM.ASM` module.  `UFONT.C`
contains the plain high-level C implementation of UFONT for reference and C
work; it is not the byte-exact build path.

## What you need

To build the DOS executable you need the matching toolchain files to be
available in the build directory (or on the DOS path):

```text
TPC.EXE        Turbo Pascal 5.0 command-line compiler
TURBO.TPL      Turbo Pascal 5.0 standard units
GRAPH.TPU      Turbo Pascal 5.0 Graph unit used by the game
TCC.EXE        Turbo C 2.01 command-line compiler (optional, for UFONT.C)
TASM.EXE       Turbo Assembler 2.01 (for UFONT.ASM and UPCXASM.ASM)
```

You also need MS-DOS, FreeDOS, or DOSBox to run `TPC.EXE` and `TASM.EXE`
(plus `TCC.EXE` if compiling the plain C UFONT.C implementation).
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
above, every `.PAS` file, `UFONT.ASM`, `UPCXASM.ASM`, and the temporary
`UIMSTUB.PAS` file described below.

## Source layout

### Pascal units and program

The game logic is in the `.PAS` files:

| File | Original module | Contents |
|---|---|---|
| `OREGON.PAS` | `0x00000` | Main program, startup, main menu, sound toggle, dispatch, shutdown. Uses `{$M 65520,0,163840}` for a 64K stack and enough DOS memory for UFONT allocations. |
| `UTRAVEL.PAS` | `0x00320` | Travel loop, status/menu screens, daily events, landmarks, map, trail branches. |
| `URIVER.PAS` | `0x04420` | River menu, ford/float/ferry/guide/wait flows and crossing animation. |
| `UHUNT.PAS` | `0x06060` | Hunting mini-game simulation and result screen. |
| `UARRIVAL.PAS` | `0x07ce0` | Arrival/Top Ten, death/tombstone flow, trade, dialogue, fort store, pace/rations/rest, Dalles raft game. |
| `UMGMT.PAS` | `0x0c000` | Oregon Top Ten display and points explanation pages. |
| `ULEARN.PAS` | `0x0c6b0` | “Learn about the trail” pages. |
| `USAVE.PAS` | `0x0cdb0` | Save-game flow and `GAMES.REC` writing. |
| `USETUP.PAS` | `0x0d080` | New-game setup, occupations, names, month, Matt’s General Store. |
| `UOPTIONS.PAS` | `0x0f340` | Management options, erase dialogs, joystick toggle/calibration. |
| `UUI.PAS` | `0x10490` | Shared UI, text/input, PRNG, daily update, resource loss, save, high-score, and tombstone helpers. |
| `UIMAGE.PAS` | `0x14c60` | Graphics bootstrap and image loading/display wrappers. Shares `UUI.GraphicsColourFlag` so CGA fallback uses `LOGO.004`/`OTCGA.PCL` consistently. |
| `UFONT.C` | `0x150c0` | Plain high-level C implementation of the UFONT module; no preprocessor implementation gate. |
| `UFONT.ASM` | `0x150c0` | Clean readable Turbo Assembler source for the UFONT module using macros for the wrapper, far calls, long jumps, and display-mode record initialization (`UFONT_MODE_RECORD`). Can be assembled directly with `TASM /ml UFONT.ASM,UFONTASM.OBJ`. |
| `UFONT.PAS` | `0x150c0` | Turbo Pascal invocation stub for `UFONTASM.OBJ`: interfaces, `VersionChars`/`U` data, external declarations, and `InitLibrary` initialization. |
| `UPCX.PAS` | `0x182e0` | Turbo Pascal invocation stub for `UPCXASM.OBJ`: interfaces, `CDATA`/`BDATA` shared-data blocks, external declarations, and `InternalInit; InitPrinterDefaults` initialization. |
| `USOUND.PAS` | external | Minimal interface stub for `SoundCommand`. |
| `UMEM.PAS` | `0x1ce10` | Interrupt-vector, file-path and low-level memory helpers. |
| `UGDATA.PAS` | shared `DS` | Data-only constants and tables. |
| `UGLOBALS.PAS` | shared `DS` | Canonical storage for all mutable shared globals, initialized from the original initialized DS image; provides save-state pack/unpack and event-threshold helpers. |

### UFONT C implementation and assembly

The UFONT and UPCX modules were originally produced from C/assembly tooling.
UFONT is provided in two forms:

- `UFONT.C` is the plain high-level C implementation. It can be compiled with
  Turbo C 2.01 for C development and comparison work.
- `UFONT.ASM` is the readable macro-based Turbo Assembler reconstruction used
  by the build. It contains the exact original `0x000B..0x321D` code span via
  the `UFONT_PROLOGUE`/`UFONT_EPILOGUE`, `UFONT_FARCALL`, `UFONT_LONGJMP`, and
  `UFONT_MODE_RECORD` macros, with descriptive function and branch labels.
- `UPCXASM.ASM` remains the complete raw assembly reconstruction of the UPCX
  module; the 15-byte TP5 unit-init wrapper is generated by `TPC` from
  `UPCX.PAS`'s initialization block.

`UGLOBALS.PAS` provides one canonical storage location for mutable data-segment
variables shared by multiple original modules.  Each unit declares its original
DS variables as `absolute` aliases to `UGlobals.G_XXXX`; the original initialized
DS image (`0x0000..0x13FF`) seeds that storage at unit initialization.
`UGlobals.PackState` / `UnpackState` preserve the original `0x1588` 143-byte
save-state overlay, and `SetThreshold` preserves the `EventThreshold` overlay.

## Building `OREGON.EXE`

The output of the complete build is `OREGON.EXE` plus `OREGON.MAP`.  Copy or
rename `OREGON.EXE` to the executable name expected by your DOS launch script
(for example `OREGON2.EXE`) when testing it as a replacement build.

### Step 1: Prepare the build directory

Create a clean build directory and copy into it:

1. `TPC.EXE`, `TURBO.TPL`, `GRAPH.TPU`, and `TASM.EXE`
2. All `.PAS` files, `UFONT.ASM`, and `UPCXASM.ASM`
3. A temporary `UIMSTUB.PAS` containing the interface-only stub below
   (or create it during the bootstrap step manually)

`UIMSTUB.PAS`:

```pascal
unit UIMAGE;

interface

procedure InitialiseGraphics;
procedure LoadAndShowImage(FileName: string; X, Y: Integer);
procedure LoadImage(FileName: string; var ImageData: Pointer);
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer);
procedure FreeImage(ImageData: Pointer);

implementation

procedure InitialiseGraphics; begin end;
procedure LoadAndShowImage(FileName: string; X, Y: Integer); begin end;
procedure LoadImage(FileName: string; var ImageData: Pointer); begin end;
procedure DrawImage(ImageData: Pointer; var ClipRect; X, Y: Integer); begin end;
procedure FreeImage(ImageData: Pointer); begin end;

end.
```

Do not delete `GRAPH.TPU` during cleanups: it is a compiler unit, not one of the
game's generated `.TPU` files.

### Step 2: Assemble the UFONT and UPCX modules

```bat
TASM /ml UFONT.ASM,UFONTASM.OBJ > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UPCXASM.ASM > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
```

Both commands must succeed and produce `UFONTASM.OBJ` and `UPCXASM.OBJ`
before compiling `UFONT.PAS` and `UPCX.PAS`.

### Step 3: Compile the base units

Compile in this order:

```bat
TPC UGlobals.PAS
TPC UGDATA.PAS
TPC UMEM.PAS
TPC UFONT.PAS
TPC UPCX.PAS
TPC USOUND.PAS
```

### Step 4: Resolve the `UUI` / `UIMAGE` circular dependency

`UUI.PAS` and `UIMAGE.PAS` reference each other in their implementation
sections.  Use this two-pass bootstrap:

```bat
rem Save the real unit, then compile the interface-only stub
ren UIMAGE.PAS UIMAGE.REAL
copy UIMSTUB.PAS UIMAGE.PAS > NUL
TPC UIMAGE.PAS
rem Compile UUI against the stub interface
TPC UUI.PAS
rem Restore the real UIMAGE and compile it, then recompile UUI
del UIMAGE.PAS
ren UIMAGE.REAL UIMAGE.PAS
TPC UIMAGE.PAS
TPC UUI.PAS
```

If `UIMSTUB.PAS` was created manually as `UIMAGE.PAS`, simply compile the stub,
compile `UUI.PAS` once, restore the real `UIMAGE.PAS`, compile `UIMAGE.PAS`,
and recompile `UUI.PAS`.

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

### Complete `BUILD.BAT` example

A complete batch file for a clean build is:

```bat
@echo off
TASM /ml UFONT.ASM,UFONTASM.OBJ > TASM_UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TASM UPCXASM.ASM > TASM_UPCX.LOG
IF ERRORLEVEL 1 GOTO fail

TPC UGlobals.PAS > UGLobals.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UGDATA.PAS > UGDATA.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMEM.PAS > UMEM.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UFONT.PAS > UFONT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UPCX.PAS > UPCX.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USOUND.PAS > USOUND.LOG
IF ERRORLEVEL 1 GOTO fail

rem --- UUI/UIMAGE two-pass bootstrap ---
ren UIMAGE.PAS UIMAGE.REAL
copy UIMSTUB.PAS UIMAGE.PAS > NUL
TPC UIMAGE.PAS > UIMAGE_STUB.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UUI.PAS > UUI_BOOT.LOG
IF ERRORLEVEL 1 GOTO fail
del UIMAGE.PAS
ren UIMAGE.REAL UIMAGE.PAS
TPC UIMAGE.PAS > UIMAGE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UUI.PAS > UUI.LOG
IF ERRORLEVEL 1 GOTO fail

TPC UARRIVAL.PAS > UARRIVAL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UHUNT.PAS > UHUNT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC URIVER.PAS > URIVER.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USETUP.PAS > USETUP.LOG
IF ERRORLEVEL 1 GOTO fail
TPC USAVE.PAS > USAVE.LOG
IF ERRORLEVEL 1 GOTO fail
TPC ULEARN.PAS > ULEARN.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UMGMT.PAS > UMGMT.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UOPTIONS.PAS > UOPTIONS.LOG
IF ERRORLEVEL 1 GOTO fail
TPC UTRAVEL.PAS > UTRAVEL.LOG
IF ERRORLEVEL 1 GOTO fail
TPC OREGON.PAS /GP > OREGON.LOG
IF ERRORLEVEL 1 GOTO fail

echo BUILD_OK
GOTO done
:fail
echo BUILD_FAIL
:done
exit
```

Run it with:

```sh
SDL_VIDEODRIVER=dummy dosbox -conf /dev/null \
  -c "mount c /tmp/tp-build" \
  -c "c:" \
  -c "BUILD.BAT" \
  -c "exit"
```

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
| `UFONT.PAS` | File-scope `{$F+}` before `interface`; implementation contains `VersionChars`, `U`, `{$L UFONTASM.OBJ}`, external declarations, and `begin InitLibrary; end.`. |
| `UPCX.PAS` | File-scope `{$S-}` and `{$F+}` before `interface`; implementation links `UPCXASM.OBJ` and ends with `begin InternalInit; InitPrinterDefaults; end.`. |
| `UMEM.PAS` | File-scope `{$S-}`. |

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
- **`Error 15: File not found (UFONTASM.OBJ)` or `(UPCXASM.OBJ)`** — run
  `TASM /ml UFONT.ASM,UFONTASM.OBJ` and `TASM UPCXASM.ASM` first.  If TASM
  reports `Symbol already different kind`, you omitted `/ml`.
- **`Error 15: File not found (UGLOBALS.TPU)`** — compile `UGLOBALS.PAS`
  before the game units.
- **`Error 20: Variable identifier expected` at `UMEM.ResolveFilePath`** — keep
  the by-value `UMEM.PAS` interface; do not change it to `var` parameters.
- **Missing `.TPU` for a dependent unit** — compile in the order shown above;
  `TPC` needs each dependency's `.TPU` on disk before compiling its users.

## Byte-identical status

The reconstructed source is built with the matching Turbo Pascal 5.0 toolchain.
Code sizes and instructions match the original binary for most units modulo
allowed DS/link-address operands:

- **Exact original code spans and instruction layout modulo relocated
  operands:** `UTRAVEL` (`0x40F7`), `URIVER` (`0x1C3B`), `UHUNT` (`0x1C7E`),
  `UARRIVAL` (`0x431A`), `UMGMT` (`0x06A6`), `ULEARN` (`0x06FE`),
  `UOPTIONS` (`0x114D`), `UIMAGE` (`0x045E`), `UUI` (`0x47C5`), `UFONT`
  (`0x321E`), and `UPCX` (`0x4B2A`).
- **Intentional shared-state integration deltas:** `OREGON` (`0x319` original
  vs `0x31E` compiled, `+5` bytes for `UGlobals` initialization), `USAVE`
  (`0x2C5` vs `0x2CA`, `+5` bytes for the state-buffer save helper), and
  `USETUP` (`0x22BB` vs `0x22CF`, `+0x14` bytes for `UnpackState` and
  `SetThreshold` calls).  Their instructions otherwise match the original
  modulo relocated DS operands.
- **Known compiler-ABI residual:** `UMEM.PAS` compiles to `0xC6` bytes versus
  the original `0x94` because TP5 emits its standard prologue/epilogue and
  value-string parameter copies instead of the original compact frames.

`UFONT.ASM` preserves the exact original code span (`0x321E` bytes including
the TP5 stub), instruction offsets, and linked executable output; `UFONT.C` is
the plain C implementation. UPCX raw assembly likewise preserves its exact
original code span and offsets;
differences from the original bytes are limited to relocated data offsets and
code-segment operands in far calls and callback pointers.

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
  verification status and remaining residuals.
