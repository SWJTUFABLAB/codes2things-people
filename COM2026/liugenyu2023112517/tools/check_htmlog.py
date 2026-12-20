#!/usr/bin/env python3
"""Local link / structure checker for the COM2026 HTMLLog static site.

Usage (from the repository root):
    python tools/check_htmlog.py
    python tools/check_htmlog.py --allow-todo
"""

from __future__ import annotations

import argparse
import html
import re
import sys
import urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / "COM2026" / "liugenyu2023112517"
REQUIRED = [
    "index.html",
    "0.html",
    "1.html",
    "2.html",
    "3.html",
    "4.html",
    "5.html",
    "6.html",
    "7.html",
    "8.html",
    "9.html",
    "10.html",
    "11.html",
    "final.html",
    "midterm.html",
    "course.html",
    "summary.html",
    "assets/css/style.css",
    "assets/img/common/avatar.svg",
    "assets/img/common/site-home.png",
    "assets/img/final/hero.png",
    "assets/img/final/dimensions.png",
    "assets/img/final/exploded.png",
    "assets/img/final/assembly_steps.png",
    "assets/img/final/top.png",
    "assets/img/midterm/team-photo-placeholder.svg",
    "assets/img/midterm/hero.png",
    "assets/img/midterm/exploded.png",
    "assets/img/midterm/circuit.png",
    "assets/img/midterm/circuit.svg",
]


def collect_ids(text: str) -> set[str]:
    return set(re.findall(r'\sid="([^"]+)"', text))


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--allow-todo", action="store_true", help="do not fail when TODO markers remain")
    args = parser.parse_args()

    problems: list[str] = []
    for rel in REQUIRED:
        if not (SITE / rel).is_file():
            problems.append(f"missing required file: {rel}")

    pages = sorted(SITE.glob("*.html"))
    id_cache = {p.resolve(): collect_ids(p.read_text(encoding="utf-8")) for p in pages}
    todo_by_page: dict[str, int] = {}
    local_links = 0

    for page in pages:
        text = page.read_text(encoding="utf-8")
        todo_by_page[page.name] = text.count("待填") + text.count("待补")
        for _attr, raw_target in re.findall(r'(href|src)="([^"]+)"', text):
            target = html.unescape(raw_target).strip()
            if target.startswith(("http://", "https://", "mailto:", "tel:", "data:", "javascript:")):
                continue
            path_part, _, fragment = target.partition("#")
            if not path_part:
                if fragment and fragment not in id_cache[page.resolve()]:
                    problems.append(f"{page.name}: missing same-page anchor #{fragment}")
                continue
            resolved = (page.parent / urllib.parse.unquote(path_part)).resolve()
            local_links += 1
            if not resolved.exists():
                problems.append(f"{page.name}: missing local target {target}")
            elif fragment and resolved.suffix == ".html":
                if resolved not in id_cache:
                    id_cache[resolved] = collect_ids(resolved.read_text(encoding="utf-8"))
                if fragment not in id_cache[resolved]:
                    problems.append(f"{page.name}: missing anchor {target}")

    root_index = ROOT / "index.html"
    if not root_index.is_file():
        problems.append("missing repository root index.html redirect")
    else:
        redirect = root_index.read_text(encoding="utf-8")
        if "COM2026/liugenyu2023112517/index.html" not in redirect:
            problems.append("root index.html does not redirect to COM2026/liugenyu2023112517/index.html")

    total_todo = sum(todo_by_page.values())
    print(f"site pages: {len(pages)}")
    print(f"local links checked: {local_links}")
    print(f"TODO markers (待填/待补): {total_todo}")
    for name, count in sorted(todo_by_page.items(), key=lambda item: (-item[1], item[0])):
        if count:
            print(f"  {name:14s} {count}")

    if problems:
        print("\nPROBLEMS:")
        for problem in problems:
            print(" -", problem)
    else:
        print("\nlinks/structure: OK")

    if problems:
        return 1
    if total_todo and not args.allow_todo:
        print("\nTODO markers remain. Fill them before submitting, or rerun with --allow-todo for link checks only.")
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
