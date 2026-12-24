#!/usr/bin/env python3
"""Extract and trim the miniaudio implementation used by the game.

The miniaudio implementation is a single amalgamated header.  This script
copies each `#ifdef MA_HAS_<BACKEND>` implementation block into
`src/platform/audio/<backend>.c` and writes a core header in which each block
is replaced by an include of that file.  The core is then trimmed to the
low-level device I/O layer used by the game: decoders, encoders, the resource
manager, node graph, engine and waveform/noise generation are removed.

Usage:
  extract_miniaudio_backends.py <miniaudio.h> <backend-dir> <core-out> [--extract] [--no-trim]

Without --extract the backend files are assumed to exist and only the core
header is regenerated.  With --extract the backend files are rewritten from
the miniaudio header.
"""

from __future__ import annotations

import re
import sys
from dataclasses import dataclass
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

# Features that are not part of the low-level device I/O layer used by the
# game.  The trimmer removes their guarded blocks and defines the macros so
# the remaining code sees the same configuration.
TRIM = {
    "MA_NO_DECODING",
    "MA_NO_ENCODING",
    "MA_NO_RESOURCE_MANAGER",
    "MA_NO_NODE_GRAPH",
    "MA_NO_ENGINE",
    "MA_NO_GENERATION",
    "MA_NO_WAV",
    "MA_NO_FLAC",
    "MA_NO_MP3",
    "MA_NO_VORBIS",
}


class Unknown(Exception):
    """The condition depends on a macro we cannot evaluate at trim time."""


def tokenize(expr: str) -> list[str]:
    tokens: list[str] = []
    i = 0
    while i < len(expr):
        c = expr[i]
        if c.isspace():
            i += 1
            continue
        if expr.startswith("&&", i) or expr.startswith("||", i):
            tokens.append(expr[i : i + 2])
            i += 2
            continue
        if c in "!()":
            tokens.append(c)
            i += 1
            continue
        if c.isdigit():
            j = i + 1
            while j < len(expr) and (expr[j].isalnum() or expr[j] in "_xX"):
                j += 1
            tokens.append(expr[i:j])
            i = j
            continue
        if c.isalpha() or c == "_":
            j = i + 1
            while j < len(expr) and (expr[j].isalnum() or expr[j] == "_"):
                j += 1
            tokens.append(expr[i:j])
            i = j
            continue
        raise Unknown(expr[i:])
    return tokens


class Evaluator:
    def __init__(self, tokens: list[str]):
        self.tokens = tokens
        self.pos = 0

    def peek(self) -> str | None:
        return self.tokens[self.pos] if self.pos < len(self.tokens) else None

    def take(self) -> str:
        token = self.peek()
        if token is None:
            raise Unknown("unexpected end of expression")
        self.pos += 1
        return token

    def accept(self, token: str) -> bool:
        if self.peek() == token:
            self.pos += 1
            return True
        return False

    def parse(self) -> bool:
        value = self.parse_or()
        if self.peek() is not None:
            raise Unknown("trailing tokens")
        return value

    def parse_or(self) -> bool:
        value = self.parse_and()
        while self.accept("||"):
            value = self.parse_and() or value
        return value

    def parse_and(self) -> bool:
        value = self.parse_not()
        while self.accept("&&"):
            value = self.parse_not() and value
        return value

    def parse_not(self) -> bool:
        if self.accept("!"):
            return not self.parse_not()
        return self.parse_atom()

    def parse_atom(self) -> bool:
        token = self.take()
        if token == "(":
            value = self.parse_or()
            if not self.accept(")"):
                raise Unknown("missing )")
            return value
        if token == "defined":
            if self.accept("("):
                name = self.take()
                if not self.accept(")"):
                    raise Unknown("missing ) after defined")
            else:
                name = self.take()
            if name not in TRIM:
                raise Unknown(name)
            return True
        if token.isdigit():
            return int(token, 0) != 0
        if token in TRIM:
            return True
        raise Unknown(token)


def evaluate(expr: str) -> bool | None:
    try:
        return Evaluator(tokenize(expr)).parse()
    except Unknown:
        return None


@dataclass
class IfNode:
    # (original directive line, condition, body)
    branches: list[tuple[str, str, list[object]]]
    else_line: str | None
    else_nodes: list[object]
    endif_line: str


def parse_conditionals(lines: list[str], i: int = 0) -> tuple[list[object], int, str | None]:
    nodes: list[object] = []
    while i < len(lines):
        line = lines[i]
        match = re.match(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$", line)
        if not match:
            nodes.append(line)
            i += 1
            continue
        kind = match.group(1)
        rest = match.group(2).strip()
        if kind in ("if", "ifdef", "ifndef"):
            condition = rest if kind == "if" else (
                f"defined({rest})" if kind == "ifdef" else f"!defined({rest})"
            )
            branches: list[tuple[str, str, list[object]]] = []
            body, i, term = parse_conditionals(lines, i + 1)
            branches.append((line, condition, body))
            while term == "elif":
                elif_line = lines[i]
                elif_condition = re.match(
                    r"^\s*#\s*elif\b(.*)$", elif_line
                ).group(1).strip()
                body, i, term = parse_conditionals(lines, i + 1)
                branches.append((elif_line, elif_condition, body))
            else_line = None
            else_nodes: list[object] = []
            if term == "else":
                else_line = lines[i]
                else_nodes, i, term = parse_conditionals(lines, i + 1)
            if term != "endif":
                raise SystemExit("unterminated conditional in miniaudio header")
            endif_line = lines[i]
            nodes.append(IfNode(branches, else_line, else_nodes, endif_line))
            i += 1
        elif kind in ("elif", "else", "endif"):
            return nodes, i, kind
        else:
            nodes.append(line)
            i += 1
    return nodes, i, None


def render_conditionals(nodes: list[object]) -> list[str]:
    out: list[str] = []
    for node in nodes:
        if isinstance(node, str):
            out.append(node)
            continue
        assert isinstance(node, IfNode)
        values = [evaluate(condition) for _, condition, _ in node.branches]
        if any(value is None for value in values):
            # At least one branch depends on a compile-time macro we do not
            # know here (platform/backend selection), so preserve the
            # conditional and only trim inside its bodies.
            for original, _, body in node.branches:
                out.append(original)
                out.extend(render_conditionals(body))
            if node.else_line is not None:
                out.append(node.else_line)
                out.extend(render_conditionals(node.else_nodes))
            out.append(node.endif_line)
            continue
        for (_, _, body), value in zip(node.branches, values):
            if value:
                out.extend(render_conditionals(body))
                break
        else:
            out.extend(render_conditionals(node.else_nodes))
    return out


def trim_core(lines: list[str]) -> list[str]:
    try:
        start = next(
            i for i, line in enumerate(lines) if line.strip() == "#ifndef miniaudio_h"
        )
    except StopIteration:
        raise SystemExit("miniaudio header guard not found")

    tree, _, _ = parse_conditionals(lines[start:])
    version = next(
        (line.strip() for line in lines if line.startswith("miniaudio - v")), None
    )
    out = ["/* Generated by tools/extract_miniaudio_backends.py; do not edit. */\n"]
    if version is not None:
        out.append(f"/* {version} */\n")
    out.append("/* Trimmed to the low-level device I/O used by the game. */\n")
    out.extend(f"#define {name}\n" for name in sorted(TRIM))
    out.extend(render_conditionals(tree))
    return out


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
    trim = "--no-trim" not in sys.argv[4:]

    lines = header_path.read_text().splitlines(keepends=True)
    blocks: dict[str, tuple[int, int, str]] = {}

    for name in BACKENDS:
        found = find_block(lines, name)
        if not found:
            print(
                f"warning: no MA_HAS_{name.upper()} block in {header_path}",
                file=sys.stderr,
            )
            continue
        start, end = found
        content = "".join(lines[start : end + 1])
        blocks[name] = (start, end, content)
        if extract:
            out = backend_dir / f"{name}.c"
            out.write_text(
                f"/* {name} backend implementation copied from miniaudio. */\n\n"
                + content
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
        # The core header lives beside the backend files, so use a
        # relocatable include rather than an absolute build-machine path.
        replacement = [f'#include "{name}.c"\n']
        out_lines[start : end + 1] = replacement

    if trim:
        out_lines = trim_core(out_lines)

    # Keep generated output free of trailing whitespace so it passes
    # whitespace checks without changing miniaudio's code.
    out_lines = [line.rstrip() + "\n" for line in "".join(out_lines).splitlines()]

    core_out.write_text("".join(out_lines))
    print(f"wrote {core_out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
