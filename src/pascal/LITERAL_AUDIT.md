# Literal audit: Pascal vs C++

The C++ translation should carry the same numeric and string literals as the
Pascal source.  Three tools check this:

| Tool | Use |
|---|---|
| `tools/compare_constants.py` | Compare **named** string constants (`DallesText`, `BankerDescription`, ...). This is the precise check. |
| `tools/compare_literals.py` | Extract and compare literals per routine or per file (`--file`, `--dump`, `--pairs`). |
| `tools/audit_literals.py` | Filter the known harmless categories and print only unexplained differences. |

Run:

```sh
python3 tools/compare_constants.py
python3 tools/compare_literals.py --pairs --no-raw
python3 tools/audit_literals.py
```

## Confirmed copy errors fixed

All were missing/extra backslashes at a C++ string-split boundary, so the
rendered text had the wrong number of line breaks:

| Location | Constant | Difference |
|---|---|---|
| `src/pascal/uhunt.cpp` | `ShowHuntingInstructions` text | C++ had 4 backslashes after `walking`; Pascal has 3 |
| `src/pascal/utravel.h` | `DallesText` | C++ had 1 backslash after `Columbia River`; Pascal has 2 |
| `src/pascal/usetup.cpp` | `OccupationMenuText` | missing backslash after `Boston` |
| `src/pascal/usetup.cpp` | `BankerDescription` | missing backslash after `supplies` |
| `src/pascal/usetup.cpp` | `OccupationPointsText` | missing backslash after `the` |
| `src/pascal/usetup.cpp` | `MonthIntroText` | missing backslash after `which` |
| `src/pascal/usetup.cpp` | `MonthAdviceText` | missing backslashes after `too` and `time,` |
| `src/pascal/usetup.cpp` | `ClothingPromptText` | missing backslash after `of` |
| `src/pascal/usetup.cpp` | `FoodPromptText` | missing backslash after `have` |
| `src/pascal/uoptions.h` | `ComputerWill` | C++ had 1 backslash; Pascal has 2 |

After the fixes `tools/compare_constants.py` reports:

```text
Pascal constants: 423, C++ constants: 427
0 differing constant(s)
```

## Remaining differences and why they do not affect output

`tools/audit_literals.py` still reports differences.  They fall into these
categories:

1. **Char-code `case` labels.** Pascal writes `case Key of #200:`, C++ writes
   `case 200:`.  The values are identical; the audit sees a Pascal `str`
   token versus a C++ `int` token.
2. **Constant ordering.** The file string signature concatenates constants in
   extraction order.  The C++ header order differs (e.g. `MAP.PCX`), and the
   C++ helper layer adds strings such as `wb`, `.`, and
   `Fatal disk error %d\n`.  The named-constant check is clean.
3. **Library substitutes.** `graph::SetFillStyle(1, ...)`,
   `render::`/`ImageSize`/`GetImage`/`Upcx`/`UFont` helpers add literals
   (screen dimensions, error codes, buffer sizes) that have no Pascal
   counterpart.
4. **Embedded-resource filenames.** `UTRAVEL` no longer opens `songs.txt`
   from disk, so that filename literal is absent from the C++; the songs are
   read from the embedded asset store (`assets.songs()`).
5. **1-based vs 0-based indices.** Pascal `NextLandmark[2]` becomes C++
   `NextLandmark[1]` for the same element.  The audit flags the index value;
   the mapping is correct.
6. **Routine attribution.** Pascal nested procedures and C++ lambdas can move
   a literal from one routine bucket to another.  The file-level multiset
   (`--file`) is the reliable check.
7. **Type bounds.** Pascal `array[0..17]` vs C++ `[18]`; ignored by default
   (`--bounds` includes them).

At file level no Pascal numeric literal is missing for `OREGON`, `UTRAVEL`,
`URIVER`, `UHUNT`, `UARRIVAL`, `UMGMT`, `ULEARN`, `USAVE`, `USETUP` and
`UOPTIONS`; the C++ side only adds the helper/substitute values above.  `UUI`
and `UIMAGE` differ only by library-substitute and type-bound values.
