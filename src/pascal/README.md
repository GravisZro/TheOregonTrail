# Pascal-mirroring C++ units

This directory is the structural C++ translation of `pascal/v2.0/*.PAS`.
Each Pascal unit becomes one C++ namespace and one `.h`/`.cpp` pair; the
records, fields, variables, procedures and control flow keep their Pascal
names.  This is deliberately different from the older behavioural
`src/*.cpp` modules: those are being migrated to this tree.

## Foundation

| File | Purpose |
|---|---|
| `pascal.h` | Pascal scalar types (`Byte`, `Word`, `Integer`, `LongInt`, `Real`, ...), `String<N>` short strings, `Length`/`Copy`/`Pos`/`Val`/`Str` helpers |
| `ds.h`, `ds.cpp` | The shared data segment (`DS:0x0000..0x3B9F`), initialised from the original v2.0 DATA image |
| `upcx_globals.h` | Generated `G_XXXX` aliases for the `UPCX.PAS` initialised constant data |
| `bridge.h`, `bridge.cpp` | Pascal-named library backends (`graph`, `crt`, `umem`) over the SDL/asset runtime |
| `uimage.h`, `uimage.cpp` | Translated `UIMAGE` wrapper over the asset/render backend (library substitute) |
| `lib/` | Self-contained copies of the reused SDL/asset/save/sound/Real48 backend (asset loader, assets data, save formats, renderer, OPL sound, helpers, minimal `Game`/PRNG) |
| `main.cpp` | Entry point for the self-contained `oregontrail_pascal` executable |
| `TRANSLATION.md` | The rules used for every unit translation |

## Units

| Pascal unit | C++ namespace | Status |
|---|---|---|
| `UHUNT.PAS` | `uhunt` | translated |
| `UARRIVAL.PAS` | `uarrival` | translated |
| `UTRAVEL.PAS` | `utravel` | translated |
| `URIVER.PAS` | `uriver` | translated |
| `USETUP.PAS` | `usetup` | translated |
| `UOPTIONS.PAS` | `uoptions` | translated |
| `UMGMT.PAS` | `umgmt` | translated |
| `ULEARN.PAS` | `ulearn` | translated |
| `USAVE.PAS` | `usave` | translated |
| `UUI.PAS` | `uui` | translated |
| `UIMAGE.PAS` | `uimage` | translated |
| `OREGON.PAS` | `oregon` | translated |

This tree is self-contained: it includes only `src/pascal/` headers and the
local `src/pascal/lib/` copies; it does not reference any `src/*.cpp` or
`src/*.h` file.  `main.cpp` calls `pascal::ds::init()` and then
`oregon::main()`.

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
thin SDL/asset/render shims that expose the same Pascal procedure names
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
