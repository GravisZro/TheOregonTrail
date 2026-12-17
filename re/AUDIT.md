# Complete assembly-to-C++ audit

> **Scope caveat:** this file audits assembly-function address coverage and
> source-symbol existence.  It is not a behavioral function-level equivalence
> proof; see `re/CPP_PASCAL_FUNCTION_AUDIT.md` for the C++ vs. Pascal audit,
> including unreachable/mis-mapped entries in `re/function_map.tsv`.

This audit covers **every function and instruction** in the recursive 16-bit
disassembly `re/oregon_annotated.asm`:

- **513 / 513 functions mapped** (512 `FUNC` entries: the original recursive
  disassembly plus 50 Ghidra-identified UFONT/UPCX table-driven/uncalled
  entry points, and the program entry `0x00000:0x010a`).
- **39,343 / 39,343 decoded instructions** fall inside a mapped function
  region.
- **0 unmapped functions, 0 orphan instructions.**

The machine-readable mapping is `re/function_map.tsv`:

```
module_base  function_ip  image_offset  file  symbol  status  notes
```

`status=reconstructed` means a game-level function with a direct C++ behavioral
implementation (129 functions); `status=equivalent` means an actively used
runtime/font/PCX/UI helper mapped to its C++ equivalent (193 functions);
`status=library-replacement` marks retained low-level reference helpers whose
full library surface is not ported (191 functions; see
`re/CPP_PASCAL_FUNCTION_AUDIT.md`).

The mapping is generated and validated by `tools/audit_functions.py`, and the
CTest target `assembly_audit` (`tests/audit_test.cpp`) verifies on every test
run that:

1. every function in `re/oregon_annotated.asm` has exactly one mapping row;
2. every mapping references an existing source file and symbol;
3. no instruction lies outside a mapped function region;
4. no mapping row refers to a function not present in the disassembly.

Run locally with:

```sh
python3 tools/audit_functions.py          # regenerate re/function_map.tsv
./build/ot_audit .                        # verify audit coverage
cd build && ctest --output-on-failure
```

## Coverage by module

| Image base | Functions | Directly reconstructed | C++ equivalent implementation |
|---|---:|---:|---|
| `0x00000` | 1 | 1 | `src/main.cpp` entry / `App::run` |
| `0x00320` | 46 | 46 | travel loop, landmark/branch/Dalles logic, daily events, travel status/menu, map, supplies, trade (`src/main.cpp`, `src/game.cpp`) |
| `0x04420` | 9 | 9 | river crossing modes, ferry, guide, camp/wait, river menu (`src/game.cpp::Game::crossRiver`, `waitAtRiver`, `App::handleRiver`) |
| `0x06060` | 22 | 22 | hunting module: animal bounds/hit/velocity/spawn/update/shoot/result (`src/hunting.cpp`, `ot_min`/`ot_max`/`ot_hunt_step`, `App::runHuntingGame`) |
| `0x07ce0` | 25 | 25 | arrival/scoring, top ten, tombstone, store, trade dialogue, pace, rations, rest, full raft engine (`src/raft.cpp`, `src/main.cpp`) |
| `0x0c000` | 2 | 2 | management options and points/help screen (`App::management`, `App::learnAboutTrail`) |
| `0x0c6b0` | 1 | 1 | learn-about-the-trail pages (`App::learnAboutTrail`) |
| `0x0cdb0` | 1 | 1 | save game / GAMES.REC flow (`App::saveGame`) |
| `0x0d080` | 17 | 17 | occupation, family names, month/advice, Matt's General Store purchase menus (`App::startNewTravel`, `App::openStore`, `App::inputText`) |
| `0x0f340` | 7 | 7 | management options, erase tombstones/games, JOYCAL.REC, joystick toggle/calibration (`App::management`) |
| `0x10490` | 82 | 0 | UI/text/file wrappers mapped to `Renderer`, `App`, `text_layout.cpp`, `asset_loader.cpp`, `re_runtime.cpp`, `raft.cpp` (raft loss/damage helpers, font load/unload, wrap, dialogs, top-ten/tombstone/supplies screens, save/load, disk errors) |
| `0x14c60` | 6 | 0 | image load/display and video-mode helpers -> `AssetStore::load`, `Renderer::drawImageRect`, `re_graphics::detectgraph`/`initgraph` |
| `0x150c0` | 39 | 0 | Genus font library -> `BitmapFont::decodeGft`, `charWidth`, `glyphRow`, `otStringWidthPx`, `Renderer::text` |
| `0x182e0` | 61 | 0 | PCX/image library -> `decodePcxAt`, `AssetStore`, `Renderer::drawImageRect`/`drawRaw` |
| `0x1ce10` | 3 | 0 | memory/indirect runtime helpers -> `re_runtime::mem_copy`/`mem_set`/`indirect_call` |
| `0x1ceb0` | 74 | 0 | BGI graphics driver -> `re_graphics::*` (`src/re_graphics.cpp`, 320x200 framebuffer primitives matching BGI calls) |
| `0x20420` | 19 | 0 | runtime formatting/indirect helpers -> `re_runtime::*` |
| `0x20a40` | 98 | 0 | Borland-style CRT startup/interrupt/string/math/alloc/file/format helpers -> `re_runtime::*` and `text_layout.cpp` |

## New equivalent source added by the audit

- `src/re_runtime.{h,cpp}` — C++ runtime equivalents for CRT/string/math,
  allocation, file, formatting, memory, interrupt and indirect-call helpers.
- `src/re_graphics.{h,cpp}` — C++/framebuffer equivalents for the BGI graphics
  driver API (init/close, palette/color, line/rect/bar/poly/ellipse, viewport,
  pixel, image get/put, text metrics, driver selection).
- `src/hunting.{h,cpp}` — explicit C++ hunting-module equivalents (animal
  bounds, hit tests, velocity table, spawning, movement, shooting, meat
  message), complementing the parity-tested helpers and SDL hunting loop.

## Gameplay mappings (selected details)

- Travel/daily: `0x320:0x11d` -> `App::travelLoop`; `0x320:0x27f3` ->
  `Game::travelOneDay`; `0x320:0x2786` -> `Game::consumeFood`;
  `0x320:0xbd4` -> `App::drawStatus`; `0x320:0x3cb3` -> `App::drawTravelScreen`.
- Events: snow bound (`0xe77`), snakebite (`0xf05`), gravesite (`0xfca`),
  Indians food (`0x1096`), trail hazards (`0x10f6`, `0x1168`), fire (`0x11da`),
  ox events (`0x13e0`, `0x140b`, `0x14cd`), wagon repair (`0x1711`), injury
  (`0x1b71`), fog/hail (`0x1cdf`), severe weather (`0x1df8`), wild fruit
  (`0x2046`), abandoned wagon (`0x21a7`), thief (`0x23fb`), dispatcher
  (`0x267d`) -> `Game::maybeEvent`.
- Branch/map: `0x320:0x2ab6`, `0x2ca2`, `0x2d16` -> `App::showMap`;
  `0x320:0x2dbe` -> `App::handleArrival` branch menu; `0x320:0x2ff5`,
  `0x31df` -> `App::handleDalles` / raft mini-game.
- Rivers: `0x4420:0x02be` ford, `0x0695` caulk/float, `0x09ef` ferry,
  `0x0e2c` guide -> `Game::crossRiver`; `0x1090` -> `Game::waitAtRiver`;
  `0x18bb` -> `App::riverMenu`.
- Hunting: `0x6060:0x07e8` -> `ot_min`, `0x0815` -> `ot_max`,
  `0x0eec` -> `ot_hunt_step`, all animal/aiming/result functions ->
  `hunting::*` and `App::runHuntingGame`/`App::handleHunt`.
- Scoring/store/Top Ten: `0x7ce0:0x0009`, `0x38e6`, `0x3d89`, `0x3e78` ->
  `Game::computeScore`; `0x7ce0:0x039a`, `0x3b21` -> `App::handleVictory`;
  `0x7ce0:0x19cf`, `0x1d3c` -> `App::openStore`; `0x7ce0:0x11c3` ->
  `App::showTopTen`; `0x7ce0:0x24bf` -> `App::changePace`; `0x27cf` ->
  `App::changeRations`; `0x2950` -> `App::restPrompt`.
- Setup/store module `0xd080`: all 17 functions map to `App::startNewTravel`,
  `App::openStore`, `App::inputText`.
- Font/UI/PCX/runtime modules map to the corresponding C++ implementations
  listed above; the parity tests additionally exercise the original font
  loader, pixel-width, and word-wrap routines against C++.
