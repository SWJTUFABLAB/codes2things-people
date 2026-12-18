#!/usr/bin/env python3
"""把 tools/site_content*.py 的正文包进统一页头页脚，生成根目录静态网站。"""

from __future__ import annotations

from html import escape
from pathlib import Path

import site_content as c
import site_content_projects as p

ROOT = Path(__file__).resolve().parent.parent
REPO = "https://gitee.com/tooyach/from-code-to-reality"
AUTHOR = "潘星宇"
STUDENT_ID = "2023112425"
CLASS_NAME = "软件 3 班"


def nav_link(href: str, label: str, key: str, active: str) -> str:
    cls = ' class="is-current"' if active == key else ""
    aria = ' aria-current="page"' if active == key else ""
    return f'<a{cls} href="{href}"{aria}>{escape(label)}</a>'


def nav_html(active: str) -> str:
    links = [
        nav_link("index.html", "首页", "home", active),
        nav_link("course.html", "课程日志", "course", active),
        nav_link("midterm.html", "中期", "midterm", active),
        nav_link("final.html", "期末", "final", active),
        nav_link("summary.html", "总结", "summary", active),
    ]
    links.append(
        f'<a class="repo" href="{REPO}" target="_blank" rel="noopener">Gitee ↗</a>'
    )
    return "\n        ".join(links)


def shell(title: str, desc: str, body: str, active: str, page_class: str) -> str:
    safe_title = escape(title, quote=True)
    safe_desc = escape(desc, quote=True)
    return f"""<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>{safe_title}</title>
  <meta name="description" content="{safe_desc}">
  <meta name="theme-color" content="#f2ecdf">
  <meta property="og:title" content="{safe_title}">
  <meta property="og:description" content="{safe_desc}">
  <meta property="og:image" content="assets/img/final/hero.jpg">
  <link rel="icon" href="assets/img/favicon.svg" type="image/svg+xml">
  <script>document.documentElement.classList.add('js');</script>
  <link rel="stylesheet" href="assets/css/site.css">
</head>
<body id="top" class="{page_class}">
  <a class="skip" href="#main">跳到正文</a>
  <div class="scroll-progress" aria-hidden="true"></div>
  <header class="topbar">
    <a class="brand" href="index.html" aria-label="潘星宇的课程日志，回到首页">
      <span class="brand-mark">潘</span>
      <span class="brand-text"><strong>{AUTHOR}</strong><small>从代码到实物 / COM2026</small></span>
    </a>
    <button class="nav-toggle" type="button" aria-expanded="false" aria-controls="site-nav">菜单</button>
    <nav class="nav" id="site-nav" aria-label="主导航">
        {nav_html(active)}
    </nav>
  </header>
  <main id="main">
{body}
  </main>
  <footer class="site-footer">
    <div class="container">
      <div>
        <p class="section-label">From code to thing / COM2026</p>
        <h2 class="footer-title">先做能用的一版，<br>再把它讲清楚。</h2>
        <p class="footer-note">这是{AUTHOR}的课程记录。数字样机、合成测试和还没有完成的实物打印，都按原样写在里面。</p>
      </div>
      <div class="footer-links">
        <a href="final.html">期末项目：折页 ScanFold</a>
        <a href="course.html">十二次课程日志</a>
        <a href="midterm.html">中期项目：测谎仪</a>
        <a href="summary.html">总结与反思</a>
        <a href="{REPO}" target="_blank" rel="noopener">Gitee 仓库 ↗</a>
        <a href="#top">回到顶部 ↑</a>
      </div>
      <div class="footer-base">
        <span>© <span data-year>2026</span> {AUTHOR} · {STUDENT_ID} · {CLASS_NAME}</span>
        <span>记录于 2026 秋 · 数字样机 / 未实物打印</span>
      </div>
    </div>
  </footer>
  <script src="assets/js/site.js" defer></script>
</body>
</html>
"""


def log_cards() -> str:
    cards = []
    for week in c.WEEKS:
        cards.append(
            f"""<a class="log-card" href="{week['num']}.html" data-reveal>
      <span class="num">{week['num']}</span>
      <h3>{escape(week['title'])}</h3>
      <p>{escape(week['card'])}</p>
      <span class="more">读这一页</span>
    </a>"""
        )
    return "\n    ".join(cards)


def timeline() -> str:
    items = []
    for week in c.WEEKS:
        items.append(
            f"""<a class="timeline-item" href="{week['num']}.html">
      <span class="num">{week['num']}</span>
      <div><h3>{escape(week['title'])}</h3><p>{escape(week['card'])}</p></div>
    </a>"""
        )
    return "\n    ".join(items)


def week_page(week: dict, index: int) -> str:
    num = week["num"]
    active = "midterm" if num == "07" else "final" if num == "11" else "course"
    if index == 0:
        prev_href, prev_label, prev_title = "index.html", "首页", "回到开头"
    else:
        prev = c.WEEKS[index - 1]
        prev_href, prev_label, prev_title = f"{prev['num']}.html", f"← 上一页 / {prev['num']}", prev["title"]
    if index == len(c.WEEKS) - 1:
        next_href, next_label, next_title = "final.html", "期末项目 →", "折页 ScanFold"
    else:
        nxt = c.WEEKS[index + 1]
        next_href, next_label, next_title = f"{nxt['num']}.html", f"下一页 / {nxt['num']} →", nxt["title"]

    body = f"""
<div class="page-head container">
  <div class="chapter-watermark">{num}</div>
  <p class="kicker">Course log / {num}</p>
  <div class="entry-meta"><span>{escape(week['meta'])}</span><span class="dot"></span><span>课程日志</span></div>
  <h1>{escape(week['title'])}</h1>
  <p class="lead">{escape(week['lead'])}</p>
</div>
<article class="narrow article-body">
{week['body']}
  <nav class="pager" aria-label="课程日志翻页">
    <a href="{prev_href}"><span>{escape(prev_label)}</span><strong>{escape(prev_title)}</strong></a>
    <a href="{next_href}"><span>{escape(next_label)}</span><strong>{escape(next_title)}</strong></a>
  </nav>
</article>
"""
    title = f"{num} · {week['title']} · 从代码到实物"
    desc = f"{week['title']}：{week['lead']}"
    return shell(title, desc, body, active, "page-week")


def main():
    index_body = c.INDEX.replace("{{LOG_CARDS}}", log_cards())
    pages = {
        "index.html": (
            "潘星宇 · 从代码到实物",
            "潘星宇的从代码到实物课程日志。期末项目折页 ScanFold：夹桌式手机俯拍支架与扫描脚本。",
            index_body,
            "home",
            "page-home",
        ),
        "course.html": (
            "课程日志 · 从代码到实物",
            "十二次课程日志：从创客、Git、3D 设计与打印，到期中测谎仪和期末折页 ScanFold。",
            c.COURSE.replace("{{TIMELINE}}", timeline()),
            "course",
            "page-course",
        ),
        "midterm.html": (
            "中期项目：一台闹着玩的测谎仪 · 从代码到实物",
            "中期项目记录：一台闹着玩的测谎仪。两个按钮、两个灯、一个面包板，以及从好玩到有用的反思。",
            p.MIDTERM,
            "midterm",
            "page-midterm",
        ),
        "final.html": (
            "折页 ScanFold · 期末项目 · 从代码到实物",
            "期末项目折页 ScanFold：夹桌式手机俯拍支架、14 个 3D 打印件、Python 扫描脚本和合成测试。",
            p.FINAL,
            "final",
            "page-final",
        ),
        "summary.html": (
            "总结与反思 · 从代码到实物",
            "课程总结：先写约束再动手，把过程也交付，先找一个人再找技术。",
            p.SUMMARY,
            "summary",
            "page-summary",
        ),
    }
    for name, (title, desc, body, active, page_class) in pages.items():
        (ROOT / name).write_text(shell(title, desc, body, active, page_class), encoding="utf-8")
        print("wrote", name)
    for i, week in enumerate(c.WEEKS):
        (ROOT / f"{week['num']}.html").write_text(week_page(week, i), encoding="utf-8")
        print("wrote", f"{week['num']}.html")


if __name__ == "__main__":
    main()
