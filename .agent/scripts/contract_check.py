#!/usr/bin/env python3
"""Mistake-proof contract check (impl.md §1a).

Usage:
    py -3 .agent/scripts/contract_check.py          report contract violations (exit 1 if any)

Checks:
  (a) Ban phrases without a reason: comments in include/ and modules/ containing a ban phrase
      must include 'CONTRACT: <why>' on the same line or the previous line.
  (b) Detail defined outside the library: code in lessons/, sample/, tests/ and main.cpp
      must not open namespace atugcc...::detail.

Why: a PassKey friend name can be forged by defining a class in a library detail namespace from
outside the library (spec 010-11 Assumption 6), and a ban comment without a reason ends review
at the lowest level (impl.md §1a).
"""
from __future__ import annotations

import argparse
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import naming_check  # noqa: E402

REPO_ROOT = Path(__file__).resolve().parents[2]
SCOPE_A = ("include", "modules")
SCOPE_B = ("lessons", "sample", "tests", "main.cpp")

BAN_EN = (
    r"must\s+not",
    r"must\s+never",
    r"do\s+not\s+call",
    r"don['\u2019]t\s+call",
    r"never\s+call",
    r"must\s+only",
    r"only\s+call",
)
BAN_KR = (
    r"하지\s*마",
    r"부르지\s*마",
    r"금지",
)
BAN_RE = re.compile(
    r"\b(?:" + "|".join(BAN_EN) + r")\b|" + "|".join(BAN_KR),
    re.IGNORECASE,
)
# `inline` may stand before any nested name (C++20 `namespace a::inline b`).
DETAIL_RE = re.compile(r"\bnamespace\s+atugcc(?:\s*::\s*(?:inline\s+)?\w+)*\s*::\s*(?:inline\s+)?detail\b")
USING_BEFORE_RE = re.compile(r"\busing\s*$")  # `using namespace atugcc::x::detail;` opens nothing
SUFFIXES = naming_check.SUFFIXES | {".cc", ".cxx", ".hh", ".hxx", ".inl", ".ipp"}

# naming_check.TOKEN_RE plus two C++ forms it does not know, so a comment or a literal is never misread:
# raw strings with an encoding prefix (u8R, LR, uR, UR) and numbers with digit separators (1'000,
# whose ' would otherwise open a char literal that swallows the rest of the line).
TOKEN_RE = re.compile(
    r'(?P<rawstr>(?:u8|[uUL])?R"(?P<delim>[^()\\ ]{0,16})\((?:.|\n)*?\)(?P=delim)")'
    r"|(?P<num>\.?[0-9](?:[eEpP][+-]|'[0-9A-Za-z_]|[0-9A-Za-z_.])*)"
    r'|(?P<str>"(?:\\.|[^"\\\n])*")'
    r"|(?P<chr>'(?:\\.|[^'\\\n])+')"
    r"|(?P<line>//[^\n]*)"
    r"|(?P<block>/\*(?:.|\n)*?\*/)"
    r"|(?P<ident>[A-Za-z_][A-Za-z0-9_]*)"
)


@dataclass(frozen=True)
class Finding:
    path: str      # repo-relative, forward slashes
    line: int      # 1-based
    message: str


def mask_comments_and_literals(text: str) -> str:
    out: list[str] = []
    pos = 0
    for m in TOKEN_RE.finditer(text):
        out.append(text[pos:m.start()])
        if (
            m.group("rawstr")
            or m.group("str")
            or m.group("chr")
            or m.group("line")
            or m.group("block")
        ):
            out.append("".join("\n" if c == "\n" else " " for c in m.group(0)))
        else:
            out.append(m.group(0))
        pos = m.end()
    out.append(text[pos:])
    return "".join(out)


def find_files(root: Path, entries: tuple[str, ...]) -> list[Path]:
    files: list[Path] = []
    for entry in entries:
        path = root / entry
        if path.is_file():
            if path.suffix in SUFFIXES:
                files.append(path)
        elif path.is_dir():
            files.extend(
                p for p in path.rglob("*")
                if p.is_file() and p.suffix in SUFFIXES
            )
    return sorted(files, key=lambda p: p.relative_to(root).as_posix())


def check(root: Path = REPO_ROOT) -> list[Finding]:
    root = root.resolve()
    findings: list[Finding] = []

    # Check (a) "ban phrase without a reason" in include/ and modules/
    for path in find_files(root, SCOPE_A):
        rel_path = path.relative_to(root).as_posix()
        text = path.read_text(encoding="utf-8-sig")
        line_comments: dict[int, list[str]] = defaultdict(list)
        has_contract: set[int] = set()

        for m in TOKEN_RE.finditer(text):
            if m.group("line"):
                line_no = text.count("\n", 0, m.start()) + 1
                content = m.group(0)
                line_comments[line_no].append(content)
                if "CONTRACT:" in content:
                    has_contract.add(line_no)
            elif m.group("block"):
                start_line = text.count("\n", 0, m.start()) + 1
                for idx, piece in enumerate(m.group(0).split("\n")):
                    line_no = start_line + idx
                    line_comments[line_no].append(piece)
                    if "CONTRACT:" in piece:
                        has_contract.add(line_no)

        for line_no in sorted(line_comments):
            if line_no in has_contract or (line_no - 1) in has_contract:
                continue
            for piece in line_comments[line_no]:
                m = BAN_RE.search(piece)
                if m:
                    phrase = m.group(0)
                    msg = (
                        f"ban phrase '{phrase}' in a comment without "
                        "'CONTRACT: <why>' on this or the previous line (impl.md §1a)"
                    )
                    findings.append(Finding(rel_path, line_no, msg))
                    break

    # Check (b) "detail defined outside the library" in lessons/, sample/, tests/, main.cpp
    for path in find_files(root, SCOPE_B):
        rel_path = path.relative_to(root).as_posix()
        text = path.read_text(encoding="utf-8-sig")
        masked = mask_comments_and_literals(text)
        seen_lines: set[int] = set()
        for m in DETAIL_RE.finditer(masked):
            if USING_BEFORE_RE.search(masked, 0, m.start()):
                continue
            line_no = masked.count("\n", 0, m.start()) + 1
            if line_no in seen_lines:
                continue
            seen_lines.add(line_no)
            msg = f"{m.group(0)} opened outside the library (impl.md §1a)"
            findings.append(Finding(rel_path, line_no, msg))

    findings.sort(key=lambda f: (f.path, f.line))
    return findings


def main(argv: list[str] | None = None) -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=REPO_ROOT, help=argparse.SUPPRESS)
    args = parser.parse_args(argv)
    root = args.root.resolve()

    findings = check(root)
    for f in findings:
        print(f"{f.path}:{f.line}: {f.message}")
    print(f"contract_check: {len(findings)} finding(s)")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
