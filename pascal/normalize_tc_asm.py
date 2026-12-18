#!/usr/bin/env python3
"""Normalize Turbo C 2.01 16-bit assembler output to the original UFONT/UPCX ABI.

Turbo C 2.01 (medium model, -p) emits ordinary C frames for reconstructed C
sources.  The original Genus modules wrap their normal C functions in a
uniform far-call frame:

    push bp
    mov  bp,sp
    sub  sp,N
    push ds
    push es
    push si
    push di
    mov  ax,seg U
    mov  ds,ax
    ... body ...
    pop  di
    pop  si
    pop  es
    pop  ds
    mov  sp,bp
    pop  bp
    retf N

This script rewrites the compiler-generated prologue/epilogue around each
"proc far" in a TASM .ASM file.  It does not rewrite function bodies: those
must compile to the same instructions as the original module.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

PROC_RE = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+proc\s+(near|far)\s*$", re.I)
ENDP_RE = re.compile(r"^\s*([A-Za-z_@][A-Za-z0-9_@]*)\s+endp\s*$", re.I)
SUB_SP_RE = re.compile(r"^\s*sub\s+sp\s*,\s*(0x[0-9a-f]+|\d+)\s*$", re.I)
RET_RE = re.compile(r"^\s*(retf?)\s*(?:,\s*)?(0x[0-9a-f]+|\d+)?\s*$", re.I)
INSN_RE = re.compile(r"^\s*[A-Za-z_@][A-Za-z0-9_@.]*")


@dataclass
class Function:
    name: str
    model: str
    start_line: int
    end_line: int
    stack_bytes: int | None = None
    cleanup: int = 0
    removed_prologue: list[str] = field(default_factory=list)
    removed_epilogue: list[str] = field(default_factory=list)
    body: list[str] = field(default_factory=list)


@dataclass
class NormalizeResult:
    functions: list[Function]
    output_lines: list[str]


def is_code_line(line: str) -> bool:
    s = line.strip()
    if not s:
        return False
    if s.startswith(";"):
        return False
    return True


def is_debug_line(line: str) -> bool:
    return line.lstrip().startswith(";") and "?debug" in line


def parse_num(s: str | None) -> int | None:
    if s is None or s == "":
        return None
    return int(s, 0)


def parse_functions(lines: list[str]) -> list[tuple[int, int, str, str, list[str]]]:
    """Return (start, end, name, model, raw-lines) for each proc...endp."""
    funcs = []
    i = 0
    while i < len(lines):
        m = PROC_RE.match(lines[i])
        if not m:
            i += 1
            continue
        name, model = m.group(1), m.group(2).lower()
        start = i
        i += 1
        while i < len(lines):
            em = ENDP_RE.match(lines[i])
            if em:
                if em.group(1).lower() != name.lower():
                    raise ValueError(
                        f"line {i + 1}: endp {em.group(1)!r} does not match proc {name!r}"
                    )
                end = i
                funcs.append((start, end, name, model, lines[start : end + 1]))
                break
            i += 1
        else:
            raise ValueError(f"line {start + 1}: unterminated proc {name!r}")
        i += 1
    return funcs


def split_prologue_epilogue(
    name: str, model: str, start_line: int, raw: list[str], strict: bool = True
) -> Function:
    if model != "far":
        raise ValueError(f"line {start_line + 1}: {name}: expected far proc, got {model}")

    # Keep a copy of code lines with source line numbers for diagnostics.
    code = []
    for idx, line in enumerate(raw[1:-1], start=start_line + 2):
        if not is_code_line(line):
            continue
        code.append((idx, line.rstrip()))

    if not code:
        raise ValueError(f"line {start_line + 1}: {name}: empty function")

    pos = 0

    def take(expected_regex: re.Pattern[str]) -> re.Match[str] | None:
        nonlocal pos
        if pos >= len(code):
            return None
        m = expected_regex.match(code[pos][1])
        if not m:
            return None
        pos += 1
        return m

    def take_exact(text: str) -> str | None:
        nonlocal pos
        if pos >= len(code):
            return None
        normalized = re.sub(r"\s+", " ", code[pos][1].strip()).lower()
        if normalized != text:
            return None
        line = code[pos][1]
        pos += 1
        return line

    removed_pro: list[str] = []
    has_bp_frame = False

    m = take_exact("push bp")
    if m:
        has_bp_frame = True
        removed_pro.append(m)
        m2 = take_exact("mov bp,sp")
        if m2:
            removed_pro.append(m2)
        elif strict:
            raise ValueError(f"line {code[0][0]}: {name}: missing 'mov bp,sp'")

        stack: int | None = None
        mstack = take(SUB_SP_RE)
        if mstack:
            stack = parse_num(mstack.group(1))
            removed_pro.append(code[pos - 1][1])
    else:
        # TC avoids a BP frame for some leaf functions.  The original C
        # source/ABI still used the uniform wrapper; the body is wrapped the
        # same way, but no sub sp is invented if the C body has no locals.
        stack = None

    # Turbo C may save SI/DI in the prologue.  The original wrapper always
    # saves DS/ES/SI/DI, so these compiler-specific saves are dropped here.
    # Do not strip a standalone "push ds": stock TC -mm -p does not emit one,
    # so it may be the first real body instruction of an inline-asm function.
    while True:
        line = take_exact("push si") or take_exact("push di")
        if not line:
            break
        removed_pro.append(line)

    # If compiling with a Turbo C variant that emits a DS setup in the
    # prologue, remove it as well.  (Stock TC 2.01 -mm -p does not.)
    saved_pos = pos
    l1 = take_exact("push ax")
    l2 = take_exact("mov ax,dgroup")
    l3 = take_exact("mov ds,ax")
    l4 = take_exact("pop ax")
    if l1 and l2 and l3:
        removed_pro.extend(x for x in (l1, l2, l3, l4) if x)
    else:
        pos = saved_pos

    # Strip compiler epilogue from the end.  Walk backwards from the final
    # instruction, removing ret / pop bp / mov sp,bp / saved registers.
    end = len(code)
    cleanup = 0
    removed_epi_rev: list[str] = []

    if end == pos:
        raise ValueError(f"line {start_line + 1}: {name}: no instructions after prologue")

    mret = RET_RE.match(code[end - 1][1])
    if not mret:
        raise ValueError(
            f"line {code[end - 1][0]}: {name}: final instruction is not ret/retf: "
            f"{code[end - 1][1]!r}"
        )
    cleanup = parse_num(mret.group(2)) or 0
    removed_epi_rev.append(code[end - 1][1])
    end -= 1

    # Optional compiler epilogue instructions, in reverse order.
    epilogue_simple = ["pop bp", "mov sp,bp", "pop di", "pop si", "pop ds"]
    while end > pos:
        normalized = re.sub(r"\s+", " ", code[end - 1][1].strip()).lower()
        if normalized not in epilogue_simple:
            break
        removed_epi_rev.append(code[end - 1][1])
        end -= 1

    # A BP-framed function must restore BP in its epilogue.
    if strict and has_bp_frame:
        norms = [re.sub(r"\s+", " ", x.strip()).lower() for x in removed_epi_rev]
        if "pop bp" not in norms:
            raise ValueError(f"line {start_line + 1}: {name}: missing epilogue pop bp")

    body = [line for _, line in code[pos:end]]
    fn = Function(
        name=name,
        model=model,
        start_line=start_line + 1,
        end_line=start_line + len(raw),
        stack_bytes=stack,
        cleanup=cleanup,
        removed_prologue=removed_pro,
        removed_epilogue=list(reversed(removed_epi_rev)),
        body=body,
    )
    return fn


def normalize(
    lines: list[str],
    *,
    ds_symbol: str = "U",
    strip_debug: bool = True,
    strict: bool = True,
    manifest: dict | None = None,
    externs: list[str] | None = None,
) -> NormalizeResult:
    funcs = parse_functions(lines)
    meta_by_name = {}
    if manifest:
        meta_by_name = {str(k).lower(): v for k, v in manifest.items()}
    out: list[str] = []
    result_funcs: list[Function] = []
    cursor = 0

    for start, end, name, model, raw in funcs:
        # Copy inter-function material (directives, data, comments).
        out.extend(lines[cursor:start])

        fn = split_prologue_epilogue(name, model, start, raw, strict=strict)
        meta = meta_by_name.get(name.lower(), {})

        stack_override = meta.get("stack") if "stack" in meta else None
        cleanup_override = meta.get("cleanup") if "cleanup" in meta else None
        is_raw = bool(meta.get("raw", False))
        if isinstance(stack_override, str):
            stack_override = int(stack_override, 0)
        if isinstance(cleanup_override, str):
            cleanup_override = int(cleanup_override, 0)

        if stack_override is not None:
            fn.stack_bytes = stack_override
        if cleanup_override is not None:
            fn.cleanup = cleanup_override
        result_funcs.append(fn)

        # Function header.
        header = raw[0].rstrip()
        out.append(header)

        if not is_raw:
            # Standard original ABI prologue.
            out.append("\tpush\tbp")
            out.append("\tmov\tbp, sp")
            if fn.stack_bytes is not None:
                out.append(f"\tsub\tsp, {fn.stack_bytes}")
            out.append("\tpush\tds")
            out.append("\tpush\tes")
            out.append("\tpush\tsi")
            out.append("\tpush\tdi")
            out.append(f"\tmov\tax, seg {ds_symbol}")
            out.append("\tmov\tds, ax")

        # Body, rewriting Turbo C DGROUP references to the original DS symbol.
        for line in fn.body:
            if strip_debug and is_debug_line(line):
                continue
            # TC medium-model direct references are emitted as DGROUP:U+...
            # The original wrapper sets DS=seg U and uses DS-relative U+...
            line = re.sub(rf"\bDGROUP:{re.escape(ds_symbol)}\b", ds_symbol, line)
            out.append(line.rstrip())

        if not is_raw:
            # Original ABI epilogue.
            out.append("\tpop\tdi")
            out.append("\tpop\tsi")
            out.append("\tpop\tes")
            out.append("\tpop\tds")
            out.append("\tmov\tsp, bp")
            out.append("\tpop\tbp")
            if fn.cleanup:
                out.append(f"\tretf\t{fn.cleanup}")
            else:
                out.append("\tretf")

        out.append(raw[-1].rstrip())
        cursor = end + 1

    out.extend(lines[cursor:])

    # If the manifest explicitly marks exports, drop Turbo C's public
    # declarations for internal labels/helpers.  Turbo Pascal's linker
    # rejects hidden local names such as L_0EA4 as invalid PUBLIC definitions.
    public_names = {
        name for name, meta in meta_by_name.items() if isinstance(meta, dict) and meta.get("public")
    }
    if public_names:
        filtered = []
        for line in out:
            m = re.match(r"^\s*public\s+([A-Za-z_@][A-Za-z0-9_@]*)\s*$", line, re.I)
            if m and m.group(1).lower() not in public_names:
                continue
            filtered.append(line)
        out = filtered

    if strip_debug:
        out = [line for line in out if not is_debug_line(line)]

    if externs:
        prefix = [f"\textrn\t{x}" for x in externs]
        out = prefix + out

    # TASM source is normally consumed from DOS; emit CRLF for portability.
    return NormalizeResult(functions=result_funcs, output_lines=out)


def write_dos_asm(path: Path, lines: list[str]) -> None:
    data = "\r\n".join(line.rstrip("\r\n") for line in lines) + "\r\n"
    path.write_bytes(data.encode("ascii", errors="strict"))


def parse_args(argv: list[str]) -> argparse.Namespace:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("input", type=Path, help="Turbo C 2.01 -S output .ASM")
    p.add_argument("-o", "--output", type=Path, required=True, help="normalized .ASM")
    p.add_argument(
        "--ds-symbol",
        default="U",
        help="DS symbol used in the original wrapper (default: U)",
    )
    p.add_argument(
        "--keep-debug",
        action="store_true",
        help="keep Turbo C ; ?debug source markers",
    )
    p.add_argument(
        "--lenient",
        action="store_true",
        help="accept non-standard frames without failing",
    )
    p.add_argument(
        "--manifest",
        type=Path,
        help="JSON mapping function names to {raw:true} or {stack:N, cleanup:N}",
    )
    p.add_argument(
        "--extern",
        action="append",
        default=[],
        metavar="SYM:TYPE",
        help="inject an extrn declaration at the top of the output (repeatable)",
    )
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    text = args.input.read_text(encoding="latin1")
    lines = text.splitlines()
    manifest = None
    if args.manifest:
        manifest = json.loads(args.manifest.read_text())

    try:
        res = normalize(
            lines,
            ds_symbol=args.ds_symbol,
            strip_debug=not args.keep_debug,
            strict=not args.lenient,
            manifest=manifest,
            externs=args.extern,
        )
    except ValueError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    write_dos_asm(args.output, res.output_lines)
    print(
        f"normalized {len(res.functions)} far functions -> {args.output}",
        file=sys.stderr,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
