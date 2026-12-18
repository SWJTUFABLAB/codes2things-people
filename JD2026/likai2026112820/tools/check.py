#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""检查生成的页面：标签闭合、本地链接是否存在、占位符是否残留。"""
from html.parser import HTMLParser
from pathlib import Path
import sys

try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
except Exception:
    pass

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "html"
VOID = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link",
        "meta", "param", "source", "track", "wbr"}


class Checker(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack = []
        self.errors = []
        self.links = []

    def handle_starttag(self, tag, attrs):
        for k, v in attrs:
            if k in ("href", "src") and v:
                self.links.append(v)
        if tag not in VOID:
            self.stack.append((tag, self.getpos()))

    def handle_endtag(self, tag):
        if tag in VOID:
            return
        if not self.stack:
            self.errors.append(f"多余的 </{tag}> @ {self.getpos()}")
            return
        if self.stack[-1][0] == tag:
            self.stack.pop()
        else:
            self.errors.append(f"</{tag}> 与未闭合的 <{self.stack[-1][0]}> 不匹配 @ {self.getpos()}")
            # 尝试恢复
            for i in range(len(self.stack) - 1, -1, -1):
                if self.stack[i][0] == tag:
                    del self.stack[i:]
                    break


def main():
    problems = 0
    files = sorted(OUT.glob("*.html")) + [ROOT / "index.html"]
    for f in files:
        text = f.read_text(encoding="utf-8")
        c = Checker()
        c.feed(text)
        c.close()
        errs = list(c.errors)
        for tag, pos in c.stack:
            errs.append(f"未闭合 <{tag}> @ {pos}")
        if "{{" in text:
            errs.append("残留占位符 {{...}}")
        for link in c.links:
            if link.startswith(("http", "#", "mailto:", "//", "data:")):
                continue
            target = (f.parent / link.split("#")[0]).resolve()
            if link.split("#")[0] and not target.exists():
                errs.append(f"链接目标不存在: {link}")
        if errs:
            problems += len(errs)
            print(f"\n✗ {f.relative_to(ROOT)}")
            for e in errs[:12]:
                print("   ", e)
        else:
            print(f"✓ {f.relative_to(ROOT)}")
    print(f"\n共 {len(files)} 个页面，{problems} 个问题")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
