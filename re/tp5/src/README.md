# TP 5.0 source reconstruction

This directory reconstructs the parts of the Turbo Pascal 5.0 compiler/linker
that control unit initialisation.  It is written in **Turbo Pascal**, the
language of the original compiler.

## What language is TP 5.0 written in?

`TPC.EXE` 5.0 is a Turbo Pascal program.  It was built with **Turbo Pascal
3.0**, not with TP 4 or TP 5.  The evidence is in the binary:

| Property | `TPC.EXE` 5.0 | TP 5.0 output | `TURBO.EXE` 5.0 (IDE) |
|---|---|---|---|
| procedure prologue | `55 8B EC` (TP3) | `55 89 E5` | `55 89 E5` |
| runtime startup | monolithic TP3 stub at `CS:0000` | unit-init calls | TP4/5 startup |
| `55 89 E5` count | 0 | 271 in OREGON.EXE | present |

The same split holds for TP 6.0 and TP 7.0:

| Version | `TPC.EXE` prologue | `TPC.EXE` startup | `TURBO.EXE` prologue |
|---|---|---|---|
| 5.0 | `8B EC` | TP3 stub | `89 E5` |
| 6.0 | `8B EC` | TP3 stub | `89 E5` |
| 7.0 | `8B EC` | TP3 stub | `89 E5` |

So the command-line compiler is bootstrapped with the TP3 code generator
across at least TP 5, 6 and 7, while the IDE is self-hosted.  The source
dialect is therefore TP3-compatible Turbo Pascal: no units, no long strings,
no `initialization`/`finalization` sections.

## What this reconstruction covers

`tp5init.pas` models the unit-init decision:

1. **Unit code layout.**  A unit with a `begin..end.` section gets a
   compiler-generated entry trampoline.  For a unit whose implementation is
   entirely a `{$L}` object, TP 5.0 puts that 7-byte entry *before* the
   object code.
2. **TPU trailer init record.**  With an init section the trailer contains an
   init record (entry size `7`, the constant `$0000000E`, and the object code
   size).  Without one it contains the `$FFFFFFFF` "no init record" marker.
3. **Linker call.**  If the init record is present the linker emits a
   unit-init call.  It targets the object's public `INIT` symbol if the TPU
   symbol table has one, otherwise offset 0 of the unit.

The model reproduces the controlled experiments:

| Case | Code | Init entry | Call |
|---|---|---|---|
| `E0` empty unit + `begin end.` | `0x007` | `0` | yes |
| `E1` one procedure + `begin end.` | `0x015` | `0` | yes |
| `E2` two procedures + `begin end.` | `0x023` | `0` | yes |
| `E4` one procedure + non-empty init | `0x019` | `0` | yes |
| `glob4` `{$L}` object + `begin end.` | `0x9EC` | `0` | yes |
| `f1` `{$L}` object with `INIT` + `begin end.` | `0x9F3` | `0x9EC` | yes |
| `f4` `{$L}` object with `INIT`, no `begin end.` | `0x9EC` | none | no |
| original ULICENSE | `0x9EC` | `0x9E5` | yes |

## Why the original cannot be produced from TP 5.0 source

The original `ULICENSE` code segment is exactly the `{$L}` object code
(`CHECK` at 0, `INIT` at `0x9E5`), yet the linker emits a unit-init call to
`0x9E5`.  TP 5.0 cannot produce that combination:

* adding `begin end.` sets the init record but also inserts the 7-byte
  compiler entry, moving the object code and the call target to `0x9EC`;
* omitting `begin end.` keeps the object code at 0 but clears the init
  record, so no call is emitted.

The original build therefore used a patched compiler or a TPU post-process
that sets the init record while reusing the object `INIT` as the entry.  A
TPU byte patch was tried during the reconstruction: replacing the
`$FFFFFFFF` marker with `0x9E5` does make the linker emit the call, but it
targets `0x00E6` instead of `0x9E5`, because the marker is a variant-record
tag, not an offset.  The validated fallback is the deterministic 12-byte
post-link swap in `OREGONTRAIL` (see `re/tp5/README.md`).

## Build

```bat
BUILD.BAT
```

Put `TPC.EXE` and `TURBO.TPL` in this directory first.  The program prints
`PASS`/`FAIL` for each case.
