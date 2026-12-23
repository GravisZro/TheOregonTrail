# Pascal-mirroring C++ units

This directory is the structural C++ translation of `pascal/v2.0/*.pas`.
Each Pascal unit becomes one C++ namespace and one `.h`/`.cpp` pair; the
records, fields, variables, procedures and control flow keep their Pascal
names.  This is deliberately different from the older behavioural
`src/*.cpp` modules: those are being migrated to this tree.

## Foundation

| File | Purpose |
|---|---|
| `pascal.h` | Pascal scalar types (`Byte`, `Word`, `Integer`, `LongInt`, `Real`, ...), `String<N>` short strings, `Length`/`Copy`/`Pos`/`Val`/`Str` helpers |
| `ds.h`, `ds.cpp` | The shared data segment (`DS:0x0000..0x3B9F`), initialised from the original v2.0 DATA image |
| `upcx_globals.h` | Generated `G_XXXX` aliases for the `upcx.pas` initialised constant data |
| `bridge.h`, `bridge.cpp` | Pascal-named library backends (`graph`, `crt`, `umem`) over the neutral `lib/` and `platform/` APIs |
| `uimage.h`, `uimage.cpp` | Translated `UIMAGE` wrapper over the asset/render backend (library substitute) |
| `lib/` | Platform-neutral library code: asset loader/data, save formats, rendering API (`render.h`), sound API (`sound.h`), host API (`platform.h`), OPL emulator, helpers, Real48, minimal `Game`/PRNG |
| `platform/sdl2/` | SDL2 implementation of the host/render/sound APIs: window, textures, input, joystick, audio, timers, entry point |
| `platform/gl/` | GLFW/OpenGL/miniaudio implementation of the same APIs |
| `platform/sdl2/main.cpp` | Entry point for the self-contained `oregontrail_pascal` executable |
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

This tree is self-contained: it includes only `src/pascal/` headers and the
local `src/pascal/lib/` and `src/pascal/platform/` code; it does not reference
any `src/*.cpp` or `src/*.h` file.  Game and library code depend only on the
platform-neutral `lib/platform.h`, `lib/render.h`, and `lib/sound.h` APIs;
SDL types and calls are confined to `platform/sdl2/`.

CMake enforces this boundary:

- `ot_pascal_core` — game + platform-neutral `lib/` code; no SDL include path
- `ot_pascal_sdl2` — SDL2 backend (`platform/sdl2/`), the only target with SDL
- `ot_pascal_gl` — GLFW/OpenGL/miniaudio backend (`platform/gl/`)
- `oregontrail_pascal` — links core + SDL2 backend
- `oregontrail_gl` — links core + GLFW/OpenGL backend

The old behavioural modules in `src/*.cpp` remain for the default SDL app and
the parity tests.  Build the Pascal-mirroring executable with:

```sh
cmake --build build --target oregontrail_pascal
./build/oregontrail_pascal
```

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
