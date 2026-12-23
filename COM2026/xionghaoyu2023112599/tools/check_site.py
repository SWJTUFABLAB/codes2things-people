#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""HTML Log 站点自检脚本（仅用 Python 标准库，无需联网、无需装包）。

检查内容：
  1. 文件完整性：页面、样式、脚本、素材是否齐全
  2. 链接与资源引用：是否存在死链、绝对路径、空文件
  3. HTML 结构：标签闭合、title / lang / viewport、当前页标记
  4. 离线可用性：是否引用了外部 http(s) 资源（断网或校园网限制时会失效）
  5. 实验内容四件套：电路图与接线图 / 程序代码 / 运行效果 / 运行说明 是否都在

用法：
    python tools/check_site.py            # 在仓库根目录或任意目录执行均可
    python tools/check_site.py -v         # 额外列出每个页面的统计信息

退出码：0 = 全部通过，1 = 发现问题。
"""

import os
import re
import sys
from html.parser import HTMLParser
from urllib.parse import unquote

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

PAGES = ["index.html", "lab1.html", "lab2.html", "lab3.html", "lab4.html", "lab5.html",
         "project-mid.html", "project-final.html"]
LAB_PAGES = ["lab1.html", "lab2.html", "lab3.html", "lab4.html", "lab5.html"]
PROJECT_PAGES = {
    "project-mid.html": {
        "name": "中期创客项目", "video": True,
        "sections": ["项目概览", "制作记录", "遇到的问题和解决过程", "当前进度"],
    },
    "project-final.html": {
        "name": "期末创新项目", "video": True,
        "sections": ["项目概览", "制作记录", "遇到的问题和解决过程", "结果与反思"],
    },
}
REQUIRED_ASSETS = [
    "assets/css/style.css",
    "assets/js/log.js",
    "assets/lab1/hello-world.gif",
    "assets/lab1/sketch.ino",
    "assets/lab2/circuit-diagram.png",
    "assets/lab2/wiring-1.jpg",
    "assets/lab2/wiring-2.jpg",
    "assets/lab2/blink.gif",
    "assets/lab2/sketch.ino",
    "assets/lab3/circuit-diagram.png",
    "assets/lab3/wiring-board.jpg",
    "assets/lab3/wiring-breadboard.jpg",
    "assets/lab3/button.gif",
    "assets/lab3/sketch.ino",
    "assets/lab4/circuit-diagram.png",
    "assets/lab4/wiring-1.jpg",
    "assets/lab4/wiring-2.jpg",
    "assets/lab4/fading.gif",
    "assets/lab4/sketch.ino",
    "assets/lab5/circuit-diagram.png",
    "assets/lab5/wiring-1.jpg",
    "assets/lab5/wiring-2.jpg",
    "assets/lab5/photoresistor.gif",
    "assets/lab5/sketch.ino",
    "assets/mid/01-goliath-reference.png",
    "assets/mid/02-prototype-model.png",
    "assets/mid/03-model-breakdown.png",
    "assets/mid/04-control-mechanism.png",
    "assets/mid/05-bearing-parts.jpg",
    "assets/mid/06-ga12-n20-motor.jpg",
    "assets/mid/07-assembly.jpg",
    "assets/mid/08-parts.jpg",
    "assets/mid/09-old-track-link.png",
    "assets/mid/10-old-track-joint.png",
    "assets/mid/11-redesign-sketch.jpg",
    "assets/mid/12-track-unit.jpg",
    "assets/mid/13-track-chain.jpg",
    "assets/mid/14-trimming.jpg",
    "assets/mid/15-joining.jpg",
    "assets/mid/16-track-assembled-1.jpg",
    "assets/mid/17-track-assembled-2.jpg",
    "assets/mid/18-track-on-body.jpg",
    "assets/mid/test-run.mp4",
    "assets/end/01-side-measurement.jpg",
    "assets/end/02-size-measurement.jpg",
    "assets/end/03-travel-measurement.jpg",
    "assets/end/04-principle-sketch.jpg",
    "assets/end/05-mg996r-spec.png",
    "assets/end/06-wire-stripping.jpg",
    "assets/end/07-wire-taped.jpg",
    "assets/end/08-gpt-mechanism.png",
    "assets/end/09-gpt-transmission-detail.png",
    "assets/end/10-eight-print-plates.png",
    "assets/end/11-printing-parts.jpg",
    "assets/end/12-printed-parts.jpg",
    "assets/end/Lift255.blend",
    "assets/end/13-sliding-structure.jpg",
    "assets/end/14-assembled-structure.jpg",
    "assets/end/15-software-ui.jpg",
    "assets/end/16-heartbreak.jpg",
    "assets/end/mech-test-1.mp4",
    "assets/end/mech-test-2.mp4",
    "assets/end/electric-success.mp4",
]

VOID = {
    "area", "base", "br", "col", "embed", "hr", "img", "input",
    "link", "meta", "param", "source", "track", "wbr",
}
OPTIONAL_END = {"p", "li", "td", "th", "tr", "tbody", "thead"}

# ANSI 颜色（Windows 终端支持时生效，不支持也只是多几个转义符）
if os.name == "nt" and not os.environ.get("WT_SESSION"):
    C_OK = C_BAD = C_DIM = C_END = ""
else:
    C_OK, C_BAD, C_DIM, C_END = "\033[32m", "\033[31m", "\033[2m", "\033[0m"


class PageParser(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack = []
        self.errors = []
        self.refs = []          # (tag, attr, value)
        self.title = ""
        self.in_title = False
        self.current = []
        self.has_lang = False
        self.has_viewport = False
        self.ids = []
        self.img_count = 0
        self.pre_count = 0
        self.headings = []

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag == "html" and a.get("lang"):
            self.has_lang = True
        if tag == "meta" and a.get("name") == "viewport":
            self.has_viewport = True
        if a.get("id"):
            self.ids.append(a["id"])
        if a.get("aria-current"):
            self.current.append(a["aria-current"])
        if tag == "img":
            self.img_count += 1
        if tag == "pre":
            self.pre_count += 1
        if tag in ("h1", "h2", "h3"):
            self._pending_heading = tag
        for attr in ("src", "href"):
            if a.get(attr):
                self.refs.append((tag, attr, a[attr]))
        if tag == "title":
            self.in_title = True
        if tag not in VOID:
            self.stack.append((tag, self.getpos()))

    def handle_endtag(self, tag):
        if tag == "title":
            self.in_title = False
        if tag in VOID:
            return
        if not self.stack:
            self.errors.append("多余的结束标签 </%s>（%s）" % (tag, self.getpos()))
            return
        names = [t for t, _ in self.stack]
        if tag in names:
            while self.stack and self.stack[-1][0] != tag:
                t, pos = self.stack[-1]
                if t not in OPTIONAL_END:
                    self.errors.append("<%s> 未闭合（开始于 %s），却遇到 </%s>（%s）"
                                       % (t, pos, tag, self.getpos()))
                self.stack.pop()
            self.stack.pop()
        else:
            self.errors.append("意外的结束标签 </%s>（%s）" % (tag, self.getpos()))

    def handle_data(self, data):
        if self.in_title:
            self.title += data.strip()


def rel(path):
    return os.path.relpath(path, ROOT).replace("\\", "/")


def read_page(page):
    with open(os.path.join(ROOT, page), encoding="utf-8") as f:
        return f.read()


def main():
    verbose = "-v" in sys.argv or "--verbose" in sys.argv
    problems = []
    notes = []

    def check(cond, msg):
        if not cond:
            problems.append(msg)

    print("=" * 66)
    print(" HTML Log 站点自检   %s" % ROOT)
    print("=" * 66)

    # ---------- 1. 文件完整性 ----------
    print("\n[1/5] 文件完整性")
    for page in PAGES:
        check(os.path.isfile(os.path.join(ROOT, page)), "缺少页面：" + page)
    for asset in REQUIRED_ASSETS:
        full = os.path.join(ROOT, asset)
        if not os.path.isfile(full):
            problems.append("缺少素材：" + asset)
        elif os.path.getsize(full) == 0:
            problems.append("空文件：" + asset)
    print("      页面 %d 个 / 必备素材 %d 个" % (len(PAGES), len(REQUIRED_ASSETS)))

    # ---------- 2/3/4. 逐页检查 ----------
    refs_by_page = {}
    used = set()
    total_images = 0

    for page in PAGES:
        path = os.path.join(ROOT, page)
        if not os.path.isfile(path):
            continue
        html = read_page(page)
        p = PageParser()
        p.feed(html)
        p.close()

        for err in p.errors:
            problems.append("%s：%s" % (page, err))
        for tag, pos in p.stack:
            problems.append("%s：<%s> 未闭合（开始于 %s）" % (page, tag, pos))
        if not p.title:
            problems.append("%s：缺少 <title>" % page)
        if not p.has_lang:
            problems.append("%s：<html> 缺少 lang 属性" % page)
        if not p.has_viewport:
            problems.append("%s：缺少 viewport meta（手机端会缩放异常）" % page)
        if len(p.current) != 1:
            problems.append("%s：aria-current 出现 %d 次（应恰好 1 次）" % (page, len(p.current)))
        if len(set(p.ids)) != len(p.ids):
            problems.append("%s：存在重复 id" % page)

        refs_by_page[page] = p.refs
        total_images += p.img_count

        for tag, attr, val in p.refs:
            v = val.strip()
            if not v or v.startswith("#") or v.startswith("mailto:"):
                continue
            if v.startswith("http://") or v.startswith("https://") or v.startswith("//"):
                problems.append("%s：引用了外部资源 %s（断网时不可用）" % (page, val))
                continue
            if v.startswith("/") or (len(v) > 1 and v[1] == ":"):
                problems.append("%s：<%s %s=\"%s\"> 是绝对路径，线上会 404" % (page, tag, attr, val))
                continue
            target = unquote(v).split("?")[0].split("#")[0]
            if not target:
                continue
            full = os.path.normpath(os.path.join(ROOT, target))
            used.add(full.lower())
            if not os.path.isfile(full):
                problems.append("%s：<%s %s=\"%s\"> 指向的文件不存在" % (page, tag, attr, val))
            elif os.path.getsize(full) == 0 and not target.endswith((".ino", ".nojekyll")):
                problems.append("%s：<%s %s=\"%s\"> 指向空文件" % (page, tag, attr, val))

        if verbose:
            print("      %-11s title=%r  图片 %d 张 / 代码块 %d 个"
                  % (page, p.title, p.img_count, p.pre_count))

    # ---------- 5. 实验页四件套 ----------
    print("\n[2/5] 链接与资源引用")
    print("      已检查 %d 个页面的 src/href，站内引用 %d 个文件" % (len(PAGES), len(used)))

    print("\n[3/5] HTML 结构")
    print("      标签闭合、title、lang、viewport、当前页标记")

    print("\n[4/5] 离线可用性")
    print("      不引用任何外部 http(s) 资源，断网也能完整浏览")

    print("\n[5/5] 实验页四件套")
    sections = ["电路图与接线图", "程序代码", "运行效果"]
    for page in LAB_PAGES:
        if not os.path.isfile(os.path.join(ROOT, page)):
            continue
        html = read_page(page)
        missing = [s for s in sections if "<h2>%s</h2>" % s not in html]
        if missing:
            problems.append("%s：缺少板块 %s" % (page, "、".join(missing)))
        if "<pre" not in html:
            problems.append("%s：缺少程序代码块 <pre>" % page)
        if "<img" not in html:
            problems.append("%s：没有运行效果图片/录屏" % page)
        if "运行说明" not in html:
            problems.append("%s：缺少「运行说明」" % page)
        if "sketch.ino" not in html:
            problems.append("%s：没有提供源码下载链接" % page)
        print("      %-11s %s" % (page, "四件套齐全" if not missing else "缺失 " + "、".join(missing)))

    # ---------- 项目页字段 ----------
    print("\n[项目页] 中期 / 期末创新项目")
    for page, meta in PROJECT_PAGES.items():
        if not os.path.isfile(os.path.join(ROOT, page)):
            problems.append("缺少项目页：" + page)
            continue
        html = read_page(page)
        need = meta["sections"]
        missing = [s for s in need if s not in html]
        if missing:
            problems.append("%s：缺少板块 %s" % (page, "、".join(missing)))
        if meta["video"] and ("<video" not in html or ".mp4" not in html):
            problems.append("%s：缺少演示视频 <video>" % page)
        if "物料" not in html:
            problems.append("%s：缺少物料/选型清单" % page)
        if "团队介绍" not in html:
            problems.append("%s：缺少「团队介绍」" % page)
        print("      %-20s %s" % (page, "字段齐全（%s：概览 / 制作记录 / 问题与解决 / 下一步）" % meta["name"]
                                    if not missing else "缺失 " + "、".join(missing)))

    # ---------- 未被引用的素材 ----------
    for asset in REQUIRED_ASSETS:
        full = os.path.normpath(os.path.join(ROOT, asset)).lower()
        if full not in used:
            notes.append("未被页面引用的素材：" + asset)

    # ---------- 待办 ----------
    index_html = read_page("index.html") if os.path.isfile(os.path.join(ROOT, "index.html")) else ""
    todo = index_html.count("待填写")

    mid_todo = 0
    for page in PROJECT_PAGES:
        if os.path.isfile(os.path.join(ROOT, page)):
            mid_todo += read_page(page).count("待补充")

    print("\n" + "-" * 66)
    if todo:
        print("待补充：首页有 %d 处「待填写」（姓名 / 学号）" % todo)
    if mid_todo:
        print("待补充：项目页有 %d 处「待补充」" % mid_todo)
    for n in notes:
        print("提示：" + n)
    print("统计：%d 个页面、%d 张图片/录屏" % (len(PAGES), total_images))

    if problems:
        print("\n%s发现 %d 个问题：%s" % (C_BAD, len(problems), C_END))
        for x in problems:
            print("  ✗ " + x)
        print("\n结果：未通过")
        return 1

    print("\n%s✓ 全部检查通过，可以放心提交或部署。%s" % (C_OK, C_END))
    return 0


if __name__ == "__main__":
    sys.exit(main())
