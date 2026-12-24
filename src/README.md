# Pascal-mirroring C++ units

This directory is the structural C++ translation of `pascal/v2.0/*.pas`.
Each Pascal unit becomes one C++ namespace and one `.h`/`.cpp` pair; the
records, fields, variables, procedures and control flow keep their Pascal
names.  The earlier behavioural translation has been removed; this is now the
only C++ implementation.

## Foundation

| File | Purpose |
|---|---|
| `pascal.h` | Pascal scalar types (`Byte`, `Word`, `Integer`, `LongInt`, `Real`, ...), `String<N>` short strings, `Length`/`Copy`/`Pos`/`Val`/`Str` helpers |
| `ds.h`, `ds.cpp` | The shared data segment (`DS:0x0000..0x3B9F`), initialised from the original v2.0 DATA image |
| `upcx_globals.h` | Generated `G_XXXX` aliases for the `upcx.pas` initialised constant data |
| `bridge.h`, `bridge.cpp` | Pascal-named library backends (`graph`, `crt`, `umem`) over the neutral `lib/` and `platform/` APIs |
| `uimage.h`, `uimage.cpp` | Translated `UIMAGE` wrapper over the asset/render backend (library substitute) |
| `lib/` | Platform-neutral library code: asset loader/data, save formats, rendering API (`render.h`), sound API (`sound.h`), host API (`platform.h`), OPL emulator, helpers, Real48, minimal `Game`/PRNG |
| `platform/video/` | Renderers: GLFW/OpenGL (`opengl.cpp`), SDL2 (`sdl2.cpp`), Win32 GDI (`gdi.cpp`), X11 (`x11.cpp`), Core Graphics (`coregraphics.mm`) |
| `platform/input/` | Input backends: GLFW (`glfw.cpp`), SDL2 (`sdl2.cpp`), X11 (`x11.cpp`), Core Graphics/AppKit (`coregraphics.mm`) |
| `platform/audio/` | Extracted miniaudio backend files, the checked-in trimmed `miniaudio_core.h`, `opl_sound.cpp`, `miniaudio_impl.c`, and the SDL2 audio backend (`sdl2.cpp`) |
| `platform/gl/` | GLFW/OpenGL host: platform services and entry point |
| `platform/sdl2/` | SDL2 host: platform services and entry point |
| `platform/x11/` | X11 host: platform services and entry point |
| `platform/macos/` | macOS host: platform services and entry point |
| `platform/win32/` | Native Windows GDI host, user32 input and entry point |
| `TRANSLATION.md` | The rules used for every unit translation |

## Units

| Pascal unit | C++ namespace | Status |
|---|---|---|
| `uhunt.pas` | `uhunt` | translated |
| `uarrival.pas` | `uarrival` | translated |
| `utravel.pas` | `utravel` | translated |
| `uriver.pas` | `uriver` | translated |
| `usetup.pas` | `usetup` | translated |
| `uoptions.pas` | `uoptions` | translated |
| `umgmt.pas` | `umgmt` | translated |
| `ulearn.pas` | `ulearn` | translated |
| `usave.pas` | `usave` | translated |
| `uui.pas` | `uui` | translated |
| `uimage.pas` | `uimage` | translated |
| `oregon.pas` | `oregon` | translated |

This tree is self-contained: it includes only headers and code under `src/`
(`src/lib/` and `src/platform/`).  Game and library code depend only on the
platform-neutral `lib/platform.h`, `lib/render.h`, and `lib/sound.h` APIs.

Platform-specific code is confined to the matching directories:

- SDL2: `platform/sdl2/`, `platform/video/sdl2.cpp`,
  `platform/input/sdl2.cpp`, `platform/audio/sdl2.cpp`.
- GLFW/OpenGL: `platform/gl/`, `platform/video/opengl.cpp`,
  `platform/input/glfw.cpp`.
- X11: `platform/x11/`, `platform/video/x11.cpp`,
  `platform/input/x11.cpp`.
- macOS: `platform/macos/`, `platform/video/coregraphics.mm`,
  `platform/input/coregraphics.mm`.
- Win32: `platform/win32/`, `platform/video/gdi.cpp` (user32 input remains
  in the GDI renderer).

CMake pairs each video backend with its input backend:

```text
GL             -> GLFW
Core Graphics  -> Core Graphics/AppKit
X11            -> X11
SDL2           -> SDL2
```

Core Graphics forces Core Audio.

## CMake targets

Object libraries:

- `ot_core` — game + platform-neutral `lib/` code; no windowing or audio
  include paths.
- `ot_gl` — GLFW/OpenGL video and GLFW input.
- `ot_sdl2` — SDL2 video, input and audio.
- `ot_x11` — X11 video and input.
- `ot_coregraphics` — macOS Core Graphics video/input.
- `ot_win32` — native Windows GDI video, user32 input and selected audio.

Executables:

- `oregontrail` — default executable.  GLFW/OpenGL on Linux, macOS and BSD;
  native Win32 on Windows.
- `oregontrail_gl` — Windows GLFW/OpenGL executable (alias target on other
  platforms).
- `oregontrail_sdl2` — SDL2 executable on any platform with SDL2.
- `oregontrail_x11` — native X11 executable.
- `oregontrail_macos` — macOS Core Graphics + Core Audio.
- `oregontrail_freebsd` — FreeBSD X11 + OSS.
- `oregontrail_openbsd` — OpenBSD X11 + sndio (audio(4) fallback).
- `oregontrail_netbsd` — NetBSD X11 + audio(4).

`ot_core`, the backend object libraries and executables use interprocedural
optimization (LTO) when supported; disable it with `-DOT_ENABLE_LTO=OFF`.
Executables are packed with UPX after linking (`-DOT_ENABLE_UPX=OFF`
disables packing).

Build:

```sh
cmake --build build --target oregontrail
./build/oregontrail

# optional backends
cmake --build build --target oregontrail_sdl2
cmake --build build --target oregontrail_x11
cmake --build build --target all_backends
```

CMake reserves the lowercase `all` target; `all_backends` is the explicit
aggregate over every backend enabled at configure time.

See `PORT_AUDIT.md` for the non-library port coverage audit and
`LITERAL_AUDIT.md` for the constant/literal checks.

## Library substitutes

The statically linked library units (`UPCX`, `UFONT`, `UMEM`, `GRAPH`, `CRT`,
`UIMAGE`) do not need to be literal translations.  Their C++ replacements are
thin host/asset/render shims that expose the same Pascal procedure names
(`Graph.Line`, `UImage.DrawImage`, `UMem.SetInterruptVector`, ...).  Only the
game units (`UUI`, `USETUP`, `UTRAVEL`, `URIVER`, `UARRIVAL`, `UHUNT`,
`UOPTIONS`, `UMGMT`, `ULEARN`, `USAVE`, `OREGON`) mirror the Pascal structure,
names and control flow.

## Asset interface

The original units had no typed accessor per resource.  Images, palettes and
logos go through the `UPCX`/`UFont` substitutes, which take the original file
names (`UPCX.GetImageInfo(ArchiveFileName, "MAP.PCX", ...)`,
`UPCX.LoadPalette(ImageHandle, "PAL.256", ...)`, `UFont.Initialize(...)`).

Record and text files keep Pascal file I/O.  `lib/pascal_file.h` supplies
`Assign`/`Reset`/`Read`/`ReadLn`/`Seek`/`Write`/`Rewrite`/`Close` over the
embedded originals, so `TalkToPeople` opens `DIALOGS.REC` and
`ShowArrivalPicture` reads `songs.txt` exactly as the Pascal source does.
`asset_file` in `lib/asset_loader.h` collects the original file names.

## Conventions

- `string[N]` is `pascal::String<N>`; `string` is `pascal::string`.
- Mutable game state is ordinary C++ variables in `namespace uui`; other units
  bind their Pascal names to those variables with references.  The only
  remaining DS-backed data is the read-only UPCX constant tables.
- Nested procedures are lambdas capturing `[&]`; a lambda that assigns to its
  own result uses a local result variable.
- `with` is expanded to explicit member access.
- `Exit` becomes `return`.
- `UUI.*`, `UImage.*`, `Graph.*`, `Crt.*`, `UMem.*` and `UPCX.*` become the
  corresponding namespaces.
