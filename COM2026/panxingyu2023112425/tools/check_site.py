#!/usr/bin/env python3
"""检查站点内部的相对链接和图片文件是否存在。"""

from __future__ import annotations

import re
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parent.parent
ATTR = re.compile(r'(?:href|src)="([^"]+)"')
SKIP_PREFIX = ("http://", "https://", "mailto:", "tel:", "javascript:", "data:")


def main():
    missing = []
    checked = 0
    for page in sorted(ROOT.glob("*.html")):
        text = page.read_text(encoding="utf-8")
        for raw in ATTR.findall(text):
            href = raw.strip()
            if not href or href.startswith("#") or href.startswith(SKIP_PREFIX):
                continue
            path = unquote(urlsplit(href).path)
            if not path:
                continue
            target = (ROOT / path).resolve()
            checked += 1
            if not target.exists():
                missing.append((page.name, href, str(target)))
    print(f"checked {checked} internal links")
    if missing:
        for page, href, target in missing:
            print(f"MISSING {page}: {href} -> {target}")
        raise SystemExit(1)
    print("all linked files exist")


if __name__ == "__main__":
    main()
