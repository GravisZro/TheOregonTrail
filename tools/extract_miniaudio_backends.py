#!/usr/bin/env python3
"""Extract miniaudio backend implementations into per-backend source files.

The miniaudio implementation is a single amalgamated header.  This script
copies each `#ifdef MA_HAS_<BACKEND>` implementation block into
`src/platform/audio/<backend>.c` and writes a core header in which each block
is replaced by an include of that file.

Usage:
  extract_miniaudio_backends.py <miniaudio.h> <backend-dir> <core-out> [--extract]

Without --extract the backend files are assumed to exist and only the core
header is regenerated.  With --extract the backend files are rewritten from
the miniaudio header.
"""

from __future__ import annotations

import sys
from pathlib import Path

BACKENDS = [
    "wasapi",
    "dsound",
    "winmm",
    "coreaudio",
    "sndio",
    "audio4",
    "oss",
    "pulseaudio",
    "alsa",
    "jack",
    "aaudio",
    "opensl",
    "webaudio",
    "null",
]


def find_block(lines: list[str], name: str) -> tuple[int, int] | None:
    marker = f"#ifdef MA_HAS_{name.upper()}"
    start = None
    for i, line in enumerate(lines):
        if line.strip() == marker:
            start = i
            break
    if start is None:
        return None

    depth = 0
    for j in range(start, len(lines)):
        text = lines[j].strip()
        if text.startswith("#if"):
            depth += 1
        elif text.startswith("#endif"):
            depth -= 1
            if depth == 0:
                return start, j
    raise SystemExit(f"unterminated miniaudio block for {name}")


def main() -> int:
    if len(sys.argv) < 4:
        print(__doc__, file=sys.stderr)
        return 2

    header_path = Path(sys.argv[1])
    backend_dir = Path(sys.argv[2])
    core_out = Path(sys.argv[3])
    extract = "--extract" in sys.argv[4:]

    lines = header_path.read_text().splitlines(keepends=True)
    blocks: dict[str, tuple[int, int, str]] = {}

    for name in BACKENDS:
        found = find_block(lines, name)
        if not found:
            print(f"warning: no MA_HAS_{name.upper()} block in {header_path}", file=sys.stderr)
            continue
        start, end = found
        content = "".join(lines[start : end + 1])
        blocks[name] = (start, end, content)
        if extract:
            out = backend_dir / f"{name}.c"
            out.write_text(
                f"/* {name} backend implementation copied from miniaudio. */\n\n" + content
            )
            print(f"wrote {out}")

    # miniaudio's custom backend is supplied by the application through
    # context callbacks; there is no implementation block to copy.
    custom = backend_dir / "custom.c"
    if extract or not custom.exists():
        custom.write_text(
            "/* miniaudio's custom backend is implemented by the application "
            "through context callbacks. */\n"
        )
        print(f"wrote {custom}")

    for name in blocks:
        if not (backend_dir / f"{name}.c").exists():
            raise SystemExit(
                f"missing {backend_dir / f'{name}.c'}; run with --extract first"
            )

    out_lines = list(lines)
    for name, (start, end, _) in sorted(
        blocks.items(), key=lambda item: item[1][0], reverse=True
    ):
        include = (backend_dir.resolve() / f"{name}.c").as_posix()
        replacement = [f'#include "{include}"\n']
        out_lines[start : end + 1] = replacement

    core_out.write_text("".join(out_lines))
    print(f"wrote {core_out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
