# Translating a Pascal unit to C++

The C++ reconstruction mirrors `pascal/v2.0/*.PAS` one-for-one.  Read
`src/pascal/uhunt.h` / `src/pascal/uhunt.cpp` first; it is the reference
translation.

## Rules

- One namespace per Pascal unit, named after the unit (`namespace uarrival`,
  `namespace utravel`, ...).  Do **not** use class wrappers.
- Keep every Pascal type, record, field, variable, procedure and function
  name.  Pascal is case-insensitive; use the spelling from the `.PAS` file.
- Keep the Pascal control flow: `if`, `case`, `repeat..until`, `while`,
  `for`, `with` expanded to explicit member access, and `Exit` as `return`.
- Nested Pascal procedures become lambdas declared in the same order,
  capturing the enclosing locals by reference (`[&]`).  A nested procedure
  that assigns to its own result uses a local variable (see
  `CheckCollision` in `uhunt.cpp`), because a lambda cannot assign to itself.
- Use `pascal::` types: `Byte`, `ShortInt`, `Word`, `Integer` (16-bit),
  `LongInt`, `Boolean`, `Char`, `Real` (double), `Pointer` (void*).
- Use `pascal::String<N>` for `string[N]` and `pascal::string` for `string`.
  Indexing is 1-based; `S[0]` is the length byte.  Use `Length`, `Copy`,
  `Pos`, `Val`, `Str`, `Abs`, `Odd`, `Ord`, `Trunc` from `pascal.h`.
- `absolute` aliases become references into the shared DS block:
  - `UPCX.G_XXXX` → `upcx::G_XXXX`
  - `UGlobals.G_XXXX` → `uglobals::G_XXXX`
  Example:
  ```cpp
  inline Byte& SoundFlag = uglobals::G_1410[0];
  inline Integer& FoodTotal = reinterpret_cast<Integer&>(uglobals::G_15CA[0]);
  inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
  ```
  Use the exact offsets from the Pascal `absolute` clauses.
- Call the bridge namespaces for the library units:
  - `UUI.*` → `uui::*`
  - `UImage.*` → `uimage::*`
  - `Graph.*` → `graph::*` (or `using namespace graph;`)
  - `Crt.*` → `crt::*` (or `using namespace crt;`)
  - `UMem.*` → `umem::*`
  - `UPCX.*` → `upcx::*`
  - `Sound`/`NoSound`/`Delay` → `crt::Sound`/`crt::NoSound`/`crt::Delay`
- If a bridge function is missing, add a `static` helper in your own `.cpp`
  and implement it with the existing `render::`/`assets`/`sound` API.  Do
  **not** edit `src/pascal/bridge.h`, `bridge.cpp`, `pascal.h`, `ds.h`,
  `uglobals.h` or `upcx_globals.h`.
- Pascal `Write`/`WriteLn`/`ReadLn` in library code can use `std::printf` /
  `std::getline` only if the unit is not game-facing; otherwise use the UUI
  text functions.
- Keep the original comments and address comments (`{ 0x06060:0x... }`).
- The result must compile as C++17 with the project's include paths.

## Layout

Create `src/pascal/<unit>.h` (types, globals, public procedures) and
`src/pascal/<unit>.cpp` (implementation).  The `.h` includes
`pascal/bridge.h`.  Do not add the files to `CMakeLists.txt`; the integrator
does that.

## Known bridge surface

`bridge.h` currently provides:

- `uui`: RandomInt, CenteredText, PascalText, PascalTextXY, ClearRegion,
  WaitSpace, GetKey, WrapText, ReadChoice, InitializeProgram,
  ShutdownProgram, HideCursor, ShowLogo, DrawMainMenu, SetTextMode,
  ParseChoice, LossAnimation, PascalTextBlock, ReadHighScores,
  WriteHighScores.
- `uimage`: DrawImage, LoadImage, FreeImage, LoadAndShowImage,
  InitialiseGraphics.
- `graph`: ClearDevice, SetColor, SetFillStyle, Bar, PutPixel, Line,
  LineTo, MoveTo, Rectangle.
- `crt`: GotoXY, KeyPressed, ReadKey, Sound, NoSound, Delay, TextColor,
  ClrScr.
- `umem`: SetInterruptVector.
