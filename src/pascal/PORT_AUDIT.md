# Non-library port audit

Scope: every non-library Pascal module in `pascal/v2.0/` and its C++
translation in `src/pascal/`.

Tools:

| Tool | Purpose |
|---|---|
| `tools/audit_port.py` | Routine coverage, empty/stub bodies, local static shadows, header declarations without definitions |
| `tools/compare_constants.py` | Named string constants |
| `tools/compare_literals.py` | Numeric/string/char literals per routine or file |
| `tools/audit_literals.py` | Literal audit with the known harmless categories filtered |

Run:

```sh
python3 tools/audit_port.py
python3 tools/compare_constants.py
python3 tools/audit_literals.py
```

## Routine coverage

`tools/audit_port.py` reports **0 issues**:

| Pascal unit | Pascal routines | C++ names |
|---|---:|---:|
| `OREGON` | program body | `oregon::main` + local `ReadInput`/`ParseChoice` |
| `UTRAVEL` | 46 | 63 |
| `URIVER` | 9 | 11 |
| `UHUNT` | 22 | 25 |
| `UARRIVAL` | 25 | 35 |
| `UMGMT` | 2 | 2 |
| `ULEARN` | 1 | 1 |
| `USAVE` | 1 | 1 |
| `USETUP` | 17 | 22 |
| `UOPTIONS` | 7 | 11 |
| `UUI` | 83 | 101 |
| `UIMAGE` | 6 | 25 |
| `USOUND` | 1 | bridge (`usound` in `bridge.cpp`) |

The C++ counts include library substitutes and type helpers; every Pascal
routine name is present.

## Findings

- **No missing routines.** Every Pascal procedure/function has a C++ function
  or lambda.
- **No empty game routines.** The only empty bodies are library substitutes
  (`GraphResult`, `Initialize`, `OpenArchive`, `Upcx*`, `UFont*`, etc.).
- **No local static shadows of game routines.** This check found the
  `UTRAVEL` placeholders for `ChangePace`, `ChangeFoodRations`, `RestPrompt`,
  `TradeWithEmigrant`, `TalkToPeople`, `FortStore`, `HandleDeath`,
  `ArrivalInOregon`, `RiverCrossing` and `HandleDalles`; they were replaced
  with the real `uarrival::`/`uriver::` calls. Travel menu options 4–9 and the
  river/arrival flows now reach their implementations.
- **Named string constants: 423/423 match.** `tools/compare_constants.py`
  reports 0 differences after fixing the line-break copy errors in
  `UHUNT`, `UTRAVEL`, `USETUP` and `UOPTIONS`.
- **No Pascal numeric literal is missing at file level** for `OREGON`,
  `UTRAVEL`, `URIVER`, `UHUNT`, `UARRIVAL`, `UMGMT`, `ULEARN`, `USAVE`,
  `USETUP` and `UOPTIONS`. The remaining literal-audit differences are
  documented harmless categories: char-code `case` labels, constant ordering,
  library-substitute values, 1-based vs 0-based indices, routine attribution,
  and type bounds.

## Runtime fixes found during the audit

- `UHUNT.CheckCollision` used uninitialised screen-edge values; `PlaceEntity`
  could loop forever. Initialised from the entity under test.
- The timer counter is written by the SDL timer thread; it is `volatile` so
  the release-build hunting busy-wait sees it.
- `UTRAVEL` read `songs.txt` from disk; the file is embedded, so it is now
  opened with Pascal `Assign`/`Reset`/`ReadLn` over the embedded copy.
- Text input preserves case and accepts keypad digits (including the
  NumLock-on duplicate-event guard).
- The startup logo is revealed scanline-by-scanline and the main menu uses the
  recorded-draw reveal; the window has a title and closes the program.
- Text is drawn at the requested pixel position (the extra +6 baseline offset
  was removed).

## Limitations

This is a coverage/literal audit, not a behavioural proof.  The library
substitutes (`UPCX`, `UFONT`, `UMEM`, `GRAPH`, `CRT`, `UIMAGE`) are pragmatic
shims, and the game still needs full play-testing across every flow
(setup, travel, river, hunting, arrival, raft, top ten, save/load).
