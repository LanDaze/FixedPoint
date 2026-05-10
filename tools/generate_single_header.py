#!/usr/bin/env python3
from __future__ import annotations

import argparse
import pathlib
import re
import sys


LOCAL_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"\s*$')
PRAGMA_ONCE_RE = re.compile(r'^\s*#\s*pragma\s+once\s*$')


def normalize_newlines(text: str) -> str:
    return text.replace("\r\n", "\n").replace("\r", "\n")


def resolve_local_include(include_root: pathlib.Path, current_file: pathlib.Path, include_name: str) -> pathlib.Path | None:
    candidates = [
        current_file.parent / include_name,
        include_root / include_name,
        include_root / "FixedPoint" / include_name,
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate.resolve()
    return None


def expand_header(include_root: pathlib.Path, header: pathlib.Path, seen: set[pathlib.Path]) -> str:
    header = header.resolve()
    if header in seen:
        return ""
    seen.add(header)

    out: list[str] = [f"// BEGIN {header.relative_to(include_root).as_posix()}\n"]
    for line in normalize_newlines(header.read_text(encoding="utf-8")).splitlines(keepends=True):
        if PRAGMA_ONCE_RE.match(line):
            continue

        include_match = LOCAL_INCLUDE_RE.match(line)
        if include_match:
            included = resolve_local_include(include_root, header, include_match.group(1))
            if included is not None:
                expanded = expand_header(include_root, included, seen)
                if expanded:
                    out.append(expanded)
                continue

        out.append(line)

    if out[-1] and not out[-1].endswith("\n"):
        out.append("\n")
    out.append(f"// END {header.relative_to(include_root).as_posix()}\n")
    return "".join(out)


def generate(include_root: pathlib.Path, entry: pathlib.Path) -> str:
	body = expand_header(include_root.resolve(), entry.resolve(), set())
	return (
		"#pragma once\n\n"
		"// FixedPoint single-header distribution.\n"
		"// Configure FIXEDPOINT_NAMESPACE below if this copied header should live in a project namespace.\n\n"
		f"{body}"
	)


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate the FixedPoint single-header distribution.")
    parser.add_argument("--include-root", type=pathlib.Path, default=pathlib.Path("include"))
    parser.add_argument("--entry", type=pathlib.Path, default=pathlib.Path("include/FixedPoint/FixedPoint.h"))
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--write", type=pathlib.Path)
    mode.add_argument("--check", type=pathlib.Path)
    args = parser.parse_args()

    generated = generate(args.include_root, args.entry)

    if args.write is not None:
        args.write.parent.mkdir(parents=True, exist_ok=True)
        args.write.write_text(generated, encoding="utf-8", newline="\n")
        return 0

    expected = normalize_newlines(args.check.read_text(encoding="utf-8")) if args.check.is_file() else ""
    if expected != normalize_newlines(generated):
        print(f"{args.check} is out of date. Regenerate it with --write.", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
