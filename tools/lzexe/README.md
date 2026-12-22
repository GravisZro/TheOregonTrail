# LZEXE 0.91

`LZEXE.EXE` is the original DOS compressor. `../lzexe-linux` is a Linux
wrapper that runs it through headless DOSBox.

## Usage

```sh
# Write the compressed file somewhere else:
tools/lzexe-linux -o OREGON.CMP OREGON.EXE

# Compress in place, keeping OREGON.OLD:
tools/lzexe-linux OREGON.EXE
```

Options:

```text
-o, --output PATH   write compressed output here (default: in place)
--lzexe PATH        alternate LZEXE.EXE
--dosbox PATH       DOSBox executable (default: $DOSBOX or "dosbox")
--conf PATH         DOSBox config (default: /dev/null)
--keep              keep the temporary DOS working directory
```

The wrapper stages the input as `INPUT.EXE` in a temporary directory, runs
`LZEXE.EXE INPUT.EXE`, verifies the `LZ91`/`LZ90` signature, and copies the
result back. It refuses non-EXE and already-compressed inputs.

`LZEXE.DOC` is the original French documentation.
