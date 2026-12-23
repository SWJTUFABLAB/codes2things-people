#!/usr/bin/env python3
"""从 site-data.json 生成朱宏骏的课程个人日志静态站点。

用法：python3 build.py
仅依赖 Python 3 标准库。生成结果为纯静态 HTML / CSS / JS，可直接双击 index.html 阅读。
"""

from __future__ import annotations

import html
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parent
DATA = json.loads((ROOT / "site-data.json").read_text(encoding="utf-8"))

AUTHOR = DATA["author"]
SEMESTER = DATA["semester"]
DATE_RANGE = DATA["dateRange"]
PROJECT = DATA["project"]
COURSES = DATA["courses"]
N_COURSES = len(COURSES)
MILESTONES = sum(1 for c in COURSES if c.get("milestone"))
C_WORKSHOP_URL = (
    "https://gitee.com/fablabswjtu/fablab-activities/blob/master/"
    "maker/2026-10-c-language-workshop/docs/2026-10-c-language-workshop-steps.md"
)
PCB_LESSON_URL = "https://my.feishu.cn/docx/OaAZdQqa7odm1rxmH3XczLlmnTc"

MOON = (
    '<svg class="i-moon" viewBox="0 0 24 24" fill="none" stroke="currentColor" '
    'stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'
    '<path d="M20 14.5A8.5 8.5 0 1 1 9.5 4a7 7 0 0 0 10.5 10.5Z"/></svg>'
)
SUN = (
    '<svg class="i-sun" viewBox="0 0 24 24" fill="none" stroke="currentColor" '
    'stroke-width="1.7" stroke-linecap="round" aria-hidden="true">'
    '<circle cx="12" cy="12" r="4"/>'
    '<path d="M12 2v2M12 20v2M2 12h2M20 12h2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4'
    'M19.1 4.9l-1.4 1.4M6.3 17.7l-1.4 1.4"/></svg>'
)
ARROW = (
    '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" '
    'stroke-linecap="round" aria-hidden="true"><path d="M5 12h14M13 5l7 7-7 7"/></svg>'
)
UP = (
    '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" '
    'stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'
    '<path d="M12 19V5M5 12l7-7 7 7"/></svg>'
)

SECTIONS = [
    {
        "num": "00", "code": "ABOUT", "file": "about.html", "title": "个人简介",
        "desc": "作者是谁，以及这本日志怎么读", "foot": AUTHOR, "nav": "sections",
    },
    {
        "num": "01", "code": "MIDTERM", "file": "project.html", "title": "中期创客项目",
        "desc": "EDA-RobotPro AI 智能机器狗：开源工程复刻与实物记录",
        "foot": "复刻档案", "nav": "project",
    },
    {
        "num": "02", "code": "HARDWARE", "file": "hardware.html", "title": "硬件制作",
        "desc": "EDA-RobotPro 的硬件组成，以及课程中的硬件线索", "foot": "模块清单", "nav": "sections",
    },
    {
        "num": "03", "code": "SOFTWARE", "file": "software.html", "title": "软件与智能",
        "desc": "小智 AI、MCP 与嵌入式学习中的软件线索", "foot": "固件能力", "nav": "sections",
    },
    {
        "num": "04", "code": "DEBUG", "file": "problems.html", "title": "问题与复盘",
        "desc": "已提及的问题线索，以及后续的现象、原因与处理", "foot": "查看线索", "nav": "sections",
    },
    {
        "num": "05", "code": "RESOURCES", "file": "resources.html", "title": "工具与资源",
        "desc": "EDA-RobotPro 开源工程与课程工具索引", "foot": "开源工程", "nav": "sections",
    },
    {
        "num": "06", "code": "FINAL", "file": "final.html", "title": "期末创新项目",
        "desc": "芯智臂：两天结构返工、供电排查与联调，最终成品已留档", "foot": "最终成品", "nav": "sections",
    },
    {
        "num": "07", "code": "GALLERY", "file": "gallery.html", "title": "影像记录",
        "desc": "中期项目与期末芯智臂的实物、现场照片，以及后续课程影像", "foot": "项目影像", "nav": "sections",
    },
]


def esc(value: object) -> str:
    return html.escape(str(value), quote=True)


def h2(anchor: str, number: str, title: str) -> str:
    return f'<h2 id="{anchor}"><span class="sn">{number}</span>{esc(title)}</h2>'


def empty_block(tag: str, intro: str, hints: list[str] | None = None, warm: bool = False) -> str:
    cls = "empty__tag empty__tag--warm" if warm else "empty__tag"
    out = [f'<div class="empty"><span class="{cls}">{esc(tag)}</span><p>{esc(intro)}</p>']
    if hints:
        out.append("<ul>" + "".join(f"<li>{esc(item)}</li>" for item in hints) + "</ul>")
    out.append("</div>")
    return "".join(out)


def make_table(headers: list[str], rows: list[list[str]], plain: bool = False) -> str:
    cls = "tablewrap tablewrap--plain" if plain else "tablewrap"
    thead = "".join(f"<th>{esc(h)}</th>" for h in headers)
    body = []
    for row in rows:
        body.append("<tr>" + "".join(f"<td>{cell}</td>" for cell in row) + "</tr>")
    return f'<div class="{cls}"><table><thead><tr>{thead}</tr></thead><tbody>{"".join(body)}</tbody></table></div>'


def code_block(lang: str, text: str, label: str = "指南命令") -> str:
    """带标题栏的代码 / 终端块，内容全部做 HTML 转义。"""
    return (
        '<div class="code-block"><div class="code-block__bar">'
        f'<span>{esc(lang)}</span><span>{esc(label)}</span></div>'
        f'<pre><code>{esc(text)}</code></pre></div>'
    )


def c_workshop_guide() -> str:
    """FABLAB SWJTU 的 C 语言工作坊公开指南入口。"""
    return (
        '<div class="guide-link"><div class="guide-link__copy">'
        '<p class="guide-link__k">OPEN GUIDE / 课程参考</p>'
        '<h3>非遗 C 语言工作坊 · 详细学习指南</h3>'
        '<p>FABLAB SWJTU 发布在 Gitee 的零基础学习指南，覆盖 WSL2、Debian、工具链安装、第一个 C 程序、VS Code 与常见问题。本文档中的命令已在 Windows 10/11 + WSL2 + Debian 环境实测通过。</p>'
        '</div>'
        f'<a class="btn btn--source" href="{esc(C_WORKSHOP_URL)}" target="_blank" rel="noopener noreferrer">阅读原始指南 <span aria-hidden="true">↗</span></a>'
        '</div>'
    )


def pcb_guide_card() -> str:
    """第 08 课飞书上课操作单入口。"""
    return (
        '<div class="guide-link"><div class="guide-link__copy">'
        '<p class="guide-link__k">CLASS HANDOUT / 上课操作单</p>'
        '<h3>个人头像电子徽章 PCB 设计 · 上课操作单</h3>'
        '<p>2026-11-25 · 90 分钟 · 嘉立创EDA标准版 · 自带电脑。文档记录了三样交付物、两条红线、五步操作流程与常见问题；飞书原文档打开时可能需要登录。</p>'
        '</div>'
        f'<a class="btn btn--source" href="{esc(PCB_LESSON_URL)}" target="_blank" rel="noopener noreferrer">查看飞书操作单 <span aria-hidden="true">↗</span></a>'
        '</div>'
    )


def page(
    title: str,
    description: str,
    prefix: str,
    active: str,
    body: str,
    *,
    progress: bool = False,
) -> str:
    bar = '<div class="progress" aria-hidden="true"></div>\n' if progress else ""
    return (
        '<!DOCTYPE html>\n'
        '<html lang="zh-CN">\n'
        '<head>\n'
        '  <meta charset="utf-8">\n'
        '  <meta name="viewport" content="width=device-width, initial-scale=1">\n'
        f'  <title>{esc(title)}</title>\n'
        f'  <meta name="description" content="{esc(description)}">\n'
        '  <meta name="theme-color" content="#f7f5fc">\n'
        f'  <link rel="icon" href="{prefix}assets/img/favicon.svg" type="image/svg+xml">\n'
        f'  <link rel="stylesheet" href="{prefix}assets/css/style.css">\n'
        '  <script>(function(){var d=document.documentElement;d.classList.add("js");'
        'try{var t=localStorage.getItem("c2t-theme");if(t==="dark"){d.dataset.theme="dark";}'
        '}catch(e){}})();</script>\n'
        '</head>\n'
        '<body>\n'
        f'{bar}'
        '<a class="skip" href="#main">跳到正文</a>\n'
        f'{topbar(prefix, active)}\n'
        f'{body}\n'
        f'{footer(prefix)}\n'
        f'<button class="totop" type="button" aria-label="回到顶部" title="回到顶部" aria-hidden="true" tabindex="-1">{UP}</button>\n'
        f'<script src="{prefix}assets/js/main.js"></script>\n'
        '</body>\n'
        '</html>\n'
    )


def topbar(prefix: str, active: str) -> str:
    items = [
        ("home", f"{prefix}index.html", "首页"),
        ("course", f"{prefix}course/index.html", "课程日志"),
        ("sections", f"{prefix}sections/index.html", "专题板块"),
        ("project", f"{prefix}sections/project.html", "中期项目"),
    ]
    links = []
    for key, href, label in items:
        current = ' aria-current="page"' if key == active else ""
        links.append(f'<a href="{href}"{current}>{label}</a>')
    return (
        '<header class="topbar"><div class="topbar__in">'
        f'<a class="brand" href="{prefix}index.html"><span class="brand__mark" aria-hidden="true">C2T</span>'
        f'<span class="brand__text">从代码到实物<small>HTMLLOG · {esc(SEMESTER)}</small></span></a>'
        f'<nav class="nav" aria-label="主导航">{"".join(links)}'
        '<button class="theme-btn" type="button" data-theme-toggle aria-label="切换为深色" title="切换为深色" aria-pressed="false">'
        f'{MOON}{SUN}</button></nav></div></header>'
    )


def footer(prefix: str) -> str:
    links = [
        (f"{prefix}index.html", "首页"),
        (f"{prefix}course/index.html", "课程日志"),
        (f"{prefix}sections/index.html", "专题板块"),
        (f"{prefix}sections/project.html", "中期项目"),
        (f"{prefix}sections/resources.html", "资源"),
    ]
    anchors = "".join(f'<a href="{href}">{label}</a>' for href, label in links)
    return (
        '<footer class="foot"><div class="foot__in"><div>'
        f'<p class="foot__mark">从代码到实物：造你所想 · {esc(SEMESTER)}</p>'
        f'<p>{esc(AUTHOR)} 的课程日志。记录按“课程日志 / 专题板块”两部分组织，内容持续补充中。</p></div>'
        f'<div><div class="foot__links">{anchors}</div>'
        '<p class="foot__mark" style="margin-top:10px">HTML LOG · 本地静态页面 · 无外部依赖</p>'
        '</div></div></footer>'
    )


def section_head(kicker: str, title: str, note: str) -> str:
    return (
        '<div class="section__head"><div>'
        f'<p class="kicker">{kicker}</p><h2>{esc(title)}</h2></div>'
        f'<p class="section__note">{note}</p></div>'
    )


def build_gallery(prefix: str = "../") -> str:
    """朱宏骏复刻 EDA-RobotPro 的两张实物照片。"""
    shots = [
        (
            "robotpro-build-01.jpg",
            "PHOTO 01",
            "整机斜俯视：透明结构件内的电路板、双节 14500 电池与舵机",
            "复刻实物 · 整机斜俯视",
        ),
        (
            "robotpro-build-02.jpg",
            "PHOTO 02",
            "两节黄色 14500 电池并排固定在透明结构件中，周围可见电路板、排线、扬声器和接线端子",
            "复刻实物 · 电池仓与板件近景",
        ),
    ]
    figures = []
    for filename, index, alt, caption in shots:
        figures.append(
            '<figure class="build-shot">'
            f'<div class="build-shot__frame"><img src="{prefix}assets/img/project/{filename}" alt="{esc(alt)}" loading="lazy"></div>'
            f'<figcaption><span class="build-shot__k">{index}</span><span>{esc(caption)}</span></figcaption>'
            '</figure>'
        )
    return '<div class="build-gallery">' + "".join(figures) + "</div>"


def final_photo_gallery(prefix: str = "../", include_day2: bool = False) -> str:
    """期末项目“芯智臂”的现场照片。默认展示第一天的三张调试照片。"""
    photos = []
    if include_day2:
        photos.extend([
            (
                "xinzhibi-print.jpg", "12.20 / 打印", "experiment",
                "3D 打印现场：打印机喷头正在打印白色结构件",
                "3D 打印现场：白色结构件成形（2026-12-20）",
            ),
            (
                "xinzhibi-final.jpg", "12.20 / FINAL", "final",
                "芯智臂最终成品：白色底座、中臂、夹爪、3 路蓝色舵机、手机端界面与连接线束",
                "最终成品：整机与手机端界面（2026-12-20 14:18）",
            ),
        ])
    photos.extend([
        (
            "xinzhibi-bench.jpg", "PHOTO 01", "experiment",
            "实验台上的白色结构件、舵机、驱动板、杜邦线与面包板",
            "实验台：结构件、驱动板、舵机与接线",
        ),
        (
            "xinzhibi-wiring.jpg", "PHOTO 02", "wiring",
            "现场联调：机械臂结构局部、舵机、驱动板与正在接线的双手，照片自带时间 2026.12.19 21:00",
            "现场联调：接线、驱动板与机械臂局部（照片时间 21:00）",
        ),
        (
            "xinzhibi-debug-setup.jpg", "PHOTO 03", "setup",
            "调试现场：笔记本电脑屏幕显示代码编辑器，桌面有电源、万用表、面包板和接线，照片自带时间 2026.12.19 21:19",
            "调试台：笔记本、电源与测试设备（照片时间 21:19）",
        ),
    ])
    figures = []
    for filename, key, kind, alt, caption in photos:
        figures.append(
            f'<figure class="photo-card photo-card--{kind}">'
            f'<a href="{prefix}assets/img/final/{filename}" target="_blank" rel="noopener noreferrer" title="查看原图">'
            f'<div class="photo-card__frame"><img src="{prefix}assets/img/final/{filename}" alt="{esc(alt)}" loading="lazy"></div></a>'
            f'<figcaption><span class="photo-card__k">{key}</span><span>{esc(caption)}</span></figcaption>'
            '</figure>'
        )
    return '<div class="photo-grid">' + "".join(figures) + "</div>"


def source_card(prefix: str = "../") -> str:
    """开源工程入口与封面，透明明示图片来源。"""
    url = esc(PROJECT["sourceUrl"])
    return (
        '<div class="source-card">'
        f'<a class="source-card__media" href="{url}" target="_blank" rel="noopener noreferrer" aria-label="打开 EDA-RobotPro 开源工程页面">'
        f'<img src="{prefix}assets/img/project/eda-robotpro-cover.jpg" alt="EDA-RobotPro AI 智能机器狗开源工程封面，来源：立创开源硬件平台" loading="lazy">'
        '<span class="source-card__badge">OPEN SOURCE</span></a>'
        '<div class="source-card__body">'
        '<p class="source-card__eyebrow">REFERENCE PROJECT / 复刻依据</p>'
        '<h3>EDA-RobotPro AI 智能机器狗</h3>'
        '<p>立创开源硬件平台公开的课程示例工程，是 EDA-Robot 的升级版：搭载 ESP32-S3，通过小智 AI 与 MCP 协议实现语音对话和机器狗动作控制。</p>'
        '<ul class="source-card__meta"><li>GPL 3.0</li><li>复刻成本约 ¥85</li><li>主控 ESP32-S3</li></ul>'
        '<p class="source-card__note">封面图来自开源工程页面，仅作来源标注。</p>'
        f'<a class="btn btn--source" href="{url}" target="_blank" rel="noopener noreferrer">查看开源工程 <span aria-hidden="true">↗</span></a>'
        '</div></div>'
    )


def course_cards(prefix: str) -> str:
    items = []
    for course in COURSES:
        cid = course["id"]
        milestone_cls = " is-milestone" if course.get("milestone") else ""
        milestone_tag = '<span class="tag tag--milestone">里程碑</span>' if course.get("milestone") else ""
        tags = "".join(f'<span class="tag">{esc(tag)}</span>' for tag in course["tags"])
        items.append(
            f'<div class="course-item{milestone_cls}">'
            f'<span class="course-item__num" aria-hidden="true">{cid}</span>'
            f'<a class="course-card" href="{prefix}course/{cid}.html">'
            '<div class="course-card__top">'
            f'<span class="course-card__meta">CLASS {cid} · {esc(course["date"])}</span>'
            f'{milestone_tag}'
            f'<span class="course-card__status">{esc(course["status"])}</span>'
            '</div>'
            f'<h3>{esc(course["fullTitle"])}</h3>'
            f'<p>{esc(course["summary"])}</p>'
            '<div class="course-card__foot">'
            f'<div class="course-card__tags">{tags}</div>'
            '<span class="course-card__more">查看记录 <span class="course-card__arrow" aria-hidden="true">→</span></span>'
            '</div></a></div>'
        )
    return '<div class="course-grid">' + "".join(items) + "</div>"


def section_cards(prefix: str) -> str:
    cards = []
    for sec in SECTIONS:
        cards.append(
            f'<a class="card" href="{prefix}sections/{sec["file"]}">'
            f'<span class="card__k">{sec["code"]} / {sec["num"]}</span>'
            f'<h3>{esc(sec["title"])}</h3>'
            f'<p>{esc(sec["desc"])}</p>'
            f'<span class="card__foot"><span>{esc(sec["foot"])}</span>'
            '<span class="card__arrow" aria-hidden="true">→</span></span></a>'
        )
    return '<div class="grid">' + "".join(cards) + "</div>"


def make_hero() -> str:
    stats = [
        (f"{N_COURSES:02d}", "课程日"),
        ("08", "专题板块"),
        (f"{MILESTONES:02d}", "里程碑"),
        ("¥85", "复刻成本"),
    ]
    stat_html = "".join(f'<div class="stat"><b>{value}</b><span>{label}</span></div>' for value, label in stats)
    return (
        '<section class="hero"><div class="wrap"><div class="hero__grid"><div>'
        f'<p class="kicker">HTMLLOG · {esc(SEMESTER)} · 从代码到实物</p>'
        '<h1 class="display">从代码<br>到<em>实物</em></h1>'
        f'<p class="hero__lede">这是朱宏骏在《从代码到实物》课程中的学习记录。<br>{N_COURSES} 次课，两个部分：按上课顺序展开的课程日志，和按主题归档的专题板块。</p>'
        f'<div class="hero__actions"><a class="btn btn--primary" href="#course">开始读课程日志{ARROW}</a>'
        '<a class="btn btn--ghost" href="sections/project.html">中期项目档案</a>'
        '<a class="btn btn--ghost" href="course/10.html">期末项目</a></div></div>'
        '<aside class="spec" aria-label="日志信息">'
        '<figure class="spec__photo">'
        '<img src="assets/img/project/robotpro-build-01.jpg" alt="朱宏骏复刻的 EDA-RobotPro 实物：透明结构件内的电路板、双节 14500 电池、舵机与排线" fetchpriority="high">'
        '<figcaption><span>REPLICA / 复刻实物</span><span>PHOTO 01</span></figcaption></figure>'
        '<div class="spec__body"><p class="spec__label"><span>LAB NOTE</span><span>NO. 001</span></p><dl>'
        f'<dt>作者</dt><dd>{esc(AUTHOR)}</dd>'
        f'<dt>课程</dt><dd>从代码到实物<small>{esc(SEMESTER)}</small></dd>'
        f'<dt>中期项目</dt><dd>{esc(PROJECT["shortName"])}<small>AI 智能机器狗 · 开源工程复刻</small></dd>'
        f'<dt>复刻依据</dt><dd>{esc(PROJECT["source"])}<small>{esc(PROJECT["license"])} · {esc(PROJECT["cost"])}</small></dd>'
        f'<dt>记录</dt><dd>{N_COURSES} 课 + 8 板块</dd>'
        '</dl></div></aside></div>'
        f'<div class="stats">{stat_html}</div></div></section>'
    )


def make_feature(prefix: str) -> str:
    shots = [
        ("robotpro-build-01.jpg", "BUILD / 01", "整机斜俯视", "复刻实物整机斜俯视：电路板、双节 14500 电池、舵机与透明结构件"),
        ("robotpro-build-02.jpg", "BUILD / 02", "电池仓与板件近景", "复刻实物近景：两节黄色 14500 电池、排线、扬声器与电路板"),
    ]
    figures = "".join(
        '<figure class="feature__shot">'
        f'<img src="{prefix}assets/img/project/{filename}" alt="{esc(alt)}" loading="lazy">'
        f'<figcaption><span>{index}</span><span>{esc(caption)}</span></figcaption>'
        '</figure>'
        for filename, index, caption, alt in shots
    )
    return (
        '<div class="feature"><div class="feature__copy">'
        '<p class="kicker">MIDTERM · 中期创客项目</p>'
        f'<h3>{esc(PROJECT["name"])}</h3>'
        f'<p>{esc(PROJECT["summary"])}</p>'
        '<ul class="feature__meta"><li>ESP32-S3</li><li>INMP441</li><li>MAX98357</li><li>OLED</li><li>小智 AI</li><li>MCP</li></ul>'
        '<div class="feature__metrics">'
        f'<div><span>复刻成本</span><b>{esc(PROJECT["cost"])}</b></div>'
        f'<div><span>开源协议</span><b>{esc(PROJECT["license"])}</b></div>'
        '<div><span>实物记录</span><b>02 张</b></div>'
        '</div>'
        f'<a class="btn btn--light" href="{prefix}sections/project.html">查看复刻档案{ARROW}</a></div>'
        f'<div class="feature__media">{figures}</div></div>'
    )


def home_page() -> str:
    body = f'''<main id="main">
{make_hero()}
<section class="section" id="course"><div class="wrap">
{section_head("Part 01", "课程日志", f"按上课顺序排列的 {N_COURSES} 次课。点开每一课，查看课堂记录、实作与问题。")}
{course_cards("")}
{make_feature("")}
</div></section>
<section class="section" id="sections"><div class="wrap">
{section_head("Part 02", "专题板块", "按主题归档：个人简介、项目、硬件、软件、问题、资源与影像。内容会随着整理继续补进来。")}
{section_cards("")}
</div></section>
</main>'''
    desc = (
        f"朱宏骏 2026 秋季学期的“从代码到实物”课程 HTMLLog：{N_COURSES} 次课程日志与 8 个专题板块，"
        "记录创客、3D 设计、电子焊接、嵌入式计算、PCB、EDA-RobotPro 智能机器狗复刻与期末项目“芯智臂”机械臂。"
    )
    return page("从代码到实物 · 课程日志", desc, "", "home", body)


def course_index_page() -> str:
    body = f'''<main id="main"><div class="wrap"><section class="section page-index">
<div class="article__head"><div class="ghost" aria-hidden="true">{N_COURSES:02d}</div>
<p class="kicker">PART 01 · COURSE LOG</p>
<h1>课程日志</h1>
<p class="lede">按上课顺序排列的 {N_COURSES} 次记录。从创客与 Git 项目管理出发，经过 3D 设计、打印、焊接、嵌入式计算与 PCB，走向 EDA-RobotPro AI 智能机器狗的开源工程复刻，并以“期末项目”记录“芯智臂”的结构打印、夹爪装配与步进电机联调。每次课的结构一致：本节速览、课堂记录、实作与产出、问题与思考；尚未整理的部分标为“待补充”。</p>
</div>
{course_cards("../")}
</section></div></main>'''
    desc = f"朱宏骏的 {N_COURSES} 次课程日志：创客与 Git、3D 设计、3D 打印、C 语言、电子焊接、嵌入式、PCB 与 EDA-RobotPro 开源工程复刻。"
    return page("课程日志 · 从代码到实物", desc, "../", "course", body)


def course_side(current_id: str) -> str:
    items = []
    for c in COURSES:
        current = ' aria-current="page"' if c["id"] == current_id else ""
        items.append(f'<li><a href="{c["id"]}.html"{current}><span>{c["id"]}</span>{esc(c["shortTitle"])}</a></li>')
    return (
        f'<aside class="side" aria-label="课程日志目录"><p class="side__label">课程日志 · {N_COURSES} 课</p>'
        f'<ol>{"".join(items)}</ol>'
        '<div class="side__foot"><a href="index.html">全部课程 →</a><a href="../sections/project.html">中期项目档案 →</a></div></aside>'
    )


def lesson01_sections() -> tuple[str, str, str]:
    """第 1 课完整正文：创客与 Git / Gitee，仓库信息来自朱宏骏提供的截图。"""
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第一课先回答“创客在做什么”，再把这种工作方式放进一个可以长期维护的仓库里。创客从一个真实的需求或想法出发，用合适的工具做出原型，在测试和反馈中反复修改；课程后续的 3D 设计、3D 打印、电子焊接、嵌入式计算、PCB 与中期项目，都沿着这条路径展开。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">MAKER / 创客思维</span><h3>先做出可验证的原型</h3><p>从问题出发，明确需求、比较方案，用能拿到手的材料和工具做出最小可用的东西，再根据测试结果继续修改。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">COURSE MAP / 课程路径</span><h3>一条从想到造的路线</h3><p>从 3D 设计与打印，到电子焊接、嵌入式与 PCB，再到 EDA-RobotPro 开源工程复刻；每一门课都是“从想到造”链条上的一段。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">VERSION CONTROL / 版本管理</span><h3>让每次修改有迹可循</h3><p>Git 记录每一次有意义的修改，Gitee 托管远程仓库。提交历史让课程资料、作业和日志可以被追溯、比较和回退。</p></article>'
        + '</div>'
        + '<p>把一个想法推进到实物，可以沿着下面这条线走：</p>'
        + '<ul class="chain"><li>发现问题</li><li>明确需求</li><li>设计方案</li><li>制作原型</li><li>测试迭代</li><li>归档与分享</li></ul>'
        + '<p>还需要记住一个分工：<strong>Git 是版本控制工具</strong>，负责记录本地仓库的变化；<strong>Gitee 是代码托管平台</strong>，用来保存和展示远程仓库。提交信息写得越具体，之后回看历史时越容易判断每次改动的目的。</p>'
    )

    facts = (
        '<div class="fact-row repo-facts">'
        '<div class="fact"><span>仓库</span><b>2025114719-zhuhongjun</b></div>'
        '<div class="fact"><span>分支</span><b>master</b></div>'
        '<div class="fact"><span>提交</span><b>13 次</b></div>'
        '<div class="fact"><span>最新提交</span><b>840ca52 · 期中项目</b></div>'
        '</div>'
    )
    snapshot = make_table(
        ["根目录条目", "类型", "最近提交信息", "截图所示时间"],
        [
            ["3d打印日志", "目录", "第二次打印", "1 个月前"],
            ["嵌入式ESP32", "目录", "第一次3d打印", "1 个月前"],
            ["期中项目", "目录", "期中项目", "5 天前"],
            ["LICENSE", "文件", "Initial commit", "3 个月前"],
            ["demo.html", "文件", "ESP点灯", "1 个月前"],
            ["index.html", "文件", "第一次交作业", "3 个月前"],
        ],
    )
    work = (
        h2("work", "03", "实作与产出")
        + '<p>第一课的可核验产出，是一个已经建立并持续提交内容的个人 Gitee 仓库。截图显示仓库位于 <strong>朱宏骏 / 2025114719-zhuhongjun</strong> 的 master 分支，共 13 次提交；最新一次提交是 <code>840ca52</code>，提交信息为“期中项目”。</p>'
        + facts
        + '<figure class="repo-shot">'
        + '<a href="../assets/img/course/lesson01-gitee-repo.png" target="_blank" rel="noopener noreferrer" title="点击查看仓库截图原图">'
        + '<img src="../assets/img/course/lesson01-gitee-repo.png" alt="朱宏骏的个人 Gitee 仓库 2025114719-zhuhongjun 截图：master 分支，13 次提交，根目录包含 3d打印日志、嵌入式ESP32、期中项目、LICENSE、demo.html 与 index.html。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">SHOT / GITEE</span><span>朱宏骏的个人 Gitee 仓库截图（由朱宏骏提供）</span></figcaption>'
        + '</figure>'
        + '<p>把截图里的根目录条目按“最近提交”整理出来，可以看到仓库当前包含 3 个主题目录和 3 个根目录文件：</p>'
        + snapshot
        + '<p class="muted">表中的日期为截图页面显示的相对时间；截图只展示了根目录的最近提交，其余提交记录可在仓库的提交历史中继续查看。</p>'
    )

    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>把截图和课堂内容放在一起看，第一课留下的不是一个孤立作业，而是一条可以回看的记录链。</p>'
        + '<ul>'
        + '<li><strong>Git 与 Gitee 是两件事。</strong>Git 管的是版本历史，Gitee 提供的是远程托管与展示；先理解每次 commit 记录了什么，才能用好后面的分支、合并与协作。</li>'
        + '<li><strong>仓库从单文件走向主题目录。</strong>截图中较早的记录是 LICENSE 与 index.html，之后加入 demo.html，再出现 3d打印日志、嵌入式ESP32 和 期中项目三个目录；13 次提交记录下了课程从第一次作业走向中期项目的过程。</li>'
        + '<li><strong>提交信息是未来的索引。</strong>“第一次交作业”“ESP点灯”“第一次3d打印”“第二次打印”“期中项目”已经能串起一条时间线；以后可以再写清改动的对象、方法和结果，让历史更容易检索。</li>'
        + '<li><strong>还缺一份仓库说明。</strong>根目录截图中没有看到 README.md，后续可以补上目录用途、运行方法和更新约定，让别人更快读懂这个仓库。</li>'
        + '</ul>'
        + '<p>本课还可以继续补记操作层面的内容：Git 安装与身份配置、仓库初始化、add / commit / push、分支创建与切换，以及截图未展示的其余提交记录。</p>'
    )
    return notes, work, reflection


def lesson02_sections() -> tuple[str, str, str]:
    """第 2 课完整正文：Fusion 360 建模与个人戒指，数据来自提供的 3MF 文件。"""
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第二课把建模从“认识命令”推进到“完成一件个人作品”。Fusion 360 的建模通常从二维草图开始：先确定基准面与闭合轮廓，再用尺寸和几何约束把形状固定下来，接着通过特征命令获得三维实体。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">SKETCH / 草图</span><h3>先把轮廓画准</h3><p>选择一个基准面画出闭合轮廓，再添加尺寸标注与几何约束，让草图从“看起来像”变成“尺寸确定”。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">FEATURE / 特征</span><h3>让草图变成实体</h3><p>拉伸让轮廓获得厚度；旋转让截面绕轴成体；扫掠和放样连接不同截面，生成更复杂的三维形状。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">BOOLEAN / 布尔运算</span><h3>组合与修正</h3><p>用合并、切除、求交等布尔运算处理多个实体，把主体、凸起或文字整合成一件完整的作品。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">OUTPUT / 输出</span><h3>从设计到制造</h3><p>完成外观与尺寸检查后保存设计，再导出 3MF 等制造格式，交给切片软件为打印做准备。</p></article>'
        + '</div>'
        + '<p>把这一课的命令串起来，建模流程可以记成下面的顺序：</p>'
        + '<ul class="chain"><li>绘制草图</li><li>建立主体特征</li><li>添加细节</li><li>检查实体</li><li>导出 3MF</li><li>切片打印</li></ul>'
        + '<p>练习的命令看起来彼此独立，但真正做作品时要围绕同一个目标组织它们：先确定戒圈的整体比例，再处理边缘细节与戒面印记，最后检查整个实体是否封闭、尺寸是否符合预期。</p>'
    )

    ring_gallery = (
        '<div class="ring-gallery">'
        '<figure class="ring-shot">'
        '<a href="../assets/img/course/lesson02-ring-fusion.png" target="_blank" rel="noopener noreferrer" title="查看 Fusion 360 设计截图原图">'
        '<div class="ring-shot__frame"><img src="../assets/img/course/lesson02-ring-fusion.png" alt="朱宏骏在 Fusion 360 中设计的个人戒指：金色宽边戒圈，外圈有三枚中文印记，端部带收口轮廓。" loading="lazy"><span class="ring-shot__zoom">原图 ↗</span></div></a>'
        '<figcaption><span class="ring-shot__k">FUSION 360</span><span>设计视图 · 金色宽边戒圈与戒面中文印记</span></figcaption>'
        '</figure>'
        '<figure class="ring-shot">'
        '<a href="../assets/img/course/lesson02-ring-3mf.png" target="_blank" rel="noopener noreferrer" title="查看 3MF 内置预览原图">'
        '<div class="ring-shot__frame"><img src="../assets/img/course/lesson02-ring-3mf.png" alt="3MF 文件内置的戒指预览图：从另一侧看到的金色戒圈、内圈台阶与戒面中文字形。" loading="lazy"><span class="ring-shot__zoom">原图 ↗</span></div></a>'
        '<figcaption><span class="ring-shot__k">3MF / 内置预览</span><span>模型文件自带的缩略图 · 另一侧视角</span></figcaption>'
        '</figure>'
        '</div>'
    )
    facts = (
        '<div class="fact-row">'
        '<div class="fact"><span>设计工具</span><b>Fusion 360</b></div>'
        '<div class="fact"><span>文件格式</span><b>3MF</b></div>'
        '<div class="fact"><span>长度单位</span><b>毫米</b></div>'
        '<div class="fact"><span>文件大小</span><b>566 KB</b></div>'
        '</div>'
    )
    model_table = make_table(
        ["项目", "3MF 中的信息 / 计算结果"],
        [
            ["原文件名", "无标题.3mf（站点副本命名为 lesson02-ring.3mf）"],
            ["模型标题 / 实体", "Title：无标题；实体名称：实体1"],
            ["长度单位", "millimeter（毫米）"],
            ["包围盒尺寸", "15.00 × 23.99 × 24.01 mm（X × Y × Z）"],
            ["戒圈宽度", "约 15 mm（X 方向）"],
            ["最大外径", "约 24 mm（Y / Z 平面）"],
            ["网格规模", "7,289 个顶点 · 14,578 个三角面"],
            ["体积（网格估算）", "约 2.88 cm³（2,883.9 mm³）"],
            ["表面积（网格估算）", "约 24.16 cm²（2,415.72 mm²）"],
            ["网格检查", "封闭流形：每条边恰好被 2 个三角面共享；退化三角面 0 个"],
        ],
    )
    work = (
        h2("work", "03", "实作与产出")
        + '<p>本课实作是一枚在 <strong>Fusion 360</strong> 里完成的个人戒指：金色宽边戒圈，外圈排布三枚中文印记，端部做了收口与倒角处理。下面一张是设计界面截图，另一张是 3MF 模型文件自带的内置预览，两张图分别展示了戒指的不同视角。</p>'
        + ring_gallery
        + facts
        + '<p>这份模型以 <strong>无标题.3mf</strong> 导出，站点内保留了原始文件供下载。读取文件后得到的几何与网格信息如下：</p>'
        + model_table
        + '<div class="download-row"><a class="btn btn--source" href="../assets/models/lesson02-ring.3mf" download="朱宏骏-个人戒指.3mf">下载 3MF 原文件 <span aria-hidden="true">↓</span></a><span class="download-note">566 KB · 毫米单位 · 可用于切片或继续检查网格</span></div>'
        + '<p class="muted">表中的包围盒、体积、表面积和拓扑指标由构建脚本直接读取 3MF 网格计算；体积按有向四面体求和，属于网格估算值。3MF 是面向制造与交换的网格格式，不保留 Fusion 360 的特征树，继续做参数化编辑应使用原始设计文件。</p>'
    )

    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>这枚戒指把第二课的建模命令串成了一条完整的交付链：<strong>Fusion 360 设计 → 3MF 导出 → 切片打印</strong>。回头看，有四点值得记下来：</p>'
        + '<ul>'
        + '<li><strong>草图约束决定后面的顺利程度。</strong>轮廓没有闭合、尺寸没有被约束时，拉伸或旋转等特征容易报错，也可能得到意外的形状；先把草图做稳，比反复修改特征更省时间。</li>'
        + '<li><strong>“会命令”不等于“会设计”。</strong>戒指由戒圈主体、边缘细节和中文印记共同构成，比例、厚度与字形位置要一起考虑，而不是把每个命令单独练一遍。</li>'
        + '<li><strong>3MF 是交付格式，不是参数化源文件。</strong>这份 3MF 保存了最终网格、颜色、标题和内置缩略图，但不包含草图与特征树，无法借此还原拉伸、旋转、扫掠、放样等建模历史；继续修改应保留 Fusion 360 源文件。</li>'
        + '<li><strong>导出之后还要核对制造条件。</strong>模型使用毫米单位，网格封闭且没有退化三角面；但实际佩戴尺寸、材料收缩、打印公差与后处理仍需要在打印前确认。</li>'
        + '</ul>'
        + '<p>本次资料没有给出 Fusion 360 的草图尺寸、特征树和切片打印参数，因此这里只记录能从截图与 3MF 中直接核对的信息，不对具体建模步骤和打印结果作推断。</p>'
    )
    return notes, work, reflection


def lesson04_sections() -> tuple[str, str, str]:
    """第 4 课完整正文：C 语言工作坊。步骤、命令与预期输出依据 FABLAB SWJTU 公开指南。"""
    tool_table = make_table(
        ["工具 / 包", "用途"],
        [
            ["build-essential", "GCC 编译器 + 标准库头文件（最核心）"],
            ["gdb", "程序调试器"],
            ["make", "自动化构建工具"],
            ["manpages-dev", "C 库函数手册文件"],
            ["man-db", "man 命令本身"],
            ["valgrind", "内存错误检测工具"],
            ["git", "版本控制工具"],
        ],
    )
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第四课的主角不是复杂语法，而是让 C 语言真正跑起来的开发环境。工作坊选择 <strong>Windows 10/11 + WSL2 + Debian</strong>：Windows 负责桌面与终端，Debian 提供 Linux 工具链，VS Code 作为可选的图形编辑器。指南强调：前六步只是在搭平台、跑通第一个程序，真正的 C 语言学习从第 7 步跟着《The C Programming Language》逐章练习开始。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">WSL2 / 运行环境</span><h3>在 Windows 里运行 Linux</h3><p>WSL2 让 Debian 与 Windows 共用一台电脑。指南用 <code>wsl --install -d Debian --web-download</code> 同时启用 WSL2 并安装 Debian。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">DEBIAN / 命令行</span><h3>进入 Linux 终端</h3><p>从开始菜单打开 Debian，首次启动时设置全小写英文用户名和密码。输入密码时终端不显示任何字符，这是正常现象。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">TOOLCHAIN / 工具链</span><h3>编译、调试与查手册</h3><p>build-essential 提供 GCC 与标准库；gdb 调试，make 构建，manpages-dev + man-db 查手册，valgrind 检查内存，git 管理版本。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">EDITOR / 编辑器</span><h3>nano 起步，VS Code 进阶</h3><p>先用 nano 修改 hello.c；写更大程序时安装 VS Code 及 WSL、C/C++ 扩展，在 Debian 里执行 code . 打开当前项目。</p></article>'
        + '</div>'
        + '<p>指南把整条路线拆成七步，其中前六步是环境与最小练习，第七步才是长期学习：</p>'
        + '<ul class="chain"><li>管理员 PowerShell</li><li>安装 Debian / WSL2</li><li>换镜像源并装工具链</li><li>编译运行 hello.c</li><li>个性化问候</li><li>VS Code</li><li>K&amp;R 逐章学习</li></ul>'
        + '<p>工具链里的每个包各有分工，不要只装编译器：</p>'
        + tool_table
        + '<p>装完后用 <code>gcc --version</code> 验证编译器，用 <code>man strcpy</code> 验证手册能否打开；在 man 页面按 <code>q</code> 退出。指南特别提醒：<code>manpages-dev</code> 提供手册内容，<code>man-db</code> 提供查询命令，两者缺一不可。</p>'
    )

    hello_c = r'''#include <stdio.h>

int main(void)
{
    printf("Hello, C!\n");
    return 0;
}'''
    greeting_c = r'''#include <stdio.h>

int main(void)
{
    char name[50];

    printf("请输入你的名字：");
    scanf("%s", name);
    printf("你好，%s！欢迎来到 C 语言的世界！\n", name);

    return 0;
}'''
    steps_html = (
        '<ol class="lab-steps">'
        '<li><h3>用管理员 PowerShell 安装 Debian 与 WSL2</h3>'
        '<p>在 Windows 开始菜单搜索 PowerShell，右键选择“以管理员身份运行”。先执行安装命令：</p>'
        + code_block("PowerShell · 管理员", "wsl --install -d Debian --web-download")
        + '<p>如果提示需要重启，保存其他工作后重启，再次打开管理员 PowerShell 执行同一条命令。若出现 <code>0x80072ee2</code> 超时，通常是拉取发行版列表时网络不稳定，可以直接重试。安装完成后从开始菜单打开 Debian，按提示设置 Linux 用户名和密码。</p></li>'
        '<li><h3>换国内镜像源并安装 C 语言工具链</h3>'
        '<p>以下命令都在 Debian 终端执行。指南把 Debian 官方源切换到中国科学技术大学（USTC）镜像，然后更新软件包列表并安装完整工具链：</p>'
        + code_block("bash · Debian", "sudo sed -i 's/deb.debian.org/mirrors.ustc.edu.cn/g' /etc/apt/sources.list.d/0000debian.sources\nsudo apt update\nsudo apt install -y build-essential gdb make manpages-dev man-db valgrind git")
        + '<p>执行 sudo 时会要求输入密码，输入时同样不显示字符。看到 <code>Reading package lists...</code> 表示更新列表成功；安装完成后验证编译器与手册：</p>'
        + code_block("bash · Debian", "gcc --version\nman strcpy", "验证安装")
        + '<p>如果 <code>gcc --version</code> 能看到 Debian 版本信息，<code>man strcpy</code> 能打开 <code>strcpy(3)</code> 手册，就说明工具链已经就绪。</p></li>'
        '<li><h3>创建目录，写 hello.c 并运行</h3>'
        '<p>在 Debian 家目录下建立第一章的练习目录，并用 nano 创建源文件：</p>'
        + code_block("bash · Debian", "mkdir -p ~/cpl/ch01\ncd ~/cpl/ch01\nnano hello.c")
        + '<p>在 nano 中输入第一段 C 程序：</p>'
        + code_block("c · hello.c", hello_c, "源代码")
        + '<p>保存时按 <code>Ctrl+O</code>，再按回车确认文件名；退出按 <code>Ctrl+X</code>。随后用 C17 标准并开启警告编译：</p>'
        + code_block("bash · Debian", "gcc -std=c17 -Wall -Wextra hello.c -o hello\n./hello", "编译并运行")
        + '<p>编译没有输出就是成功（Unix 哲学：没有消息就是好消息）。运行后终端应显示：</p>'
        + code_block("text · 预期输出", "Hello, C!", "运行结果")
        + '</li>'
        '<li><h3>修改程序：输入姓名并返回个性化问候</h3>'
        '<p>再次执行 <code>nano hello.c</code>，把源代码改成读取姓名并输出问候：</p>'
        + code_block("c · hello.c", greeting_c, "源代码")
        + '<p>用同一条 GCC 命令重新编译并运行。输入 <code>XiaoMing</code> 时，预期输出为：</p>'
        + code_block("text · 预期输出", "请输入你的名字：XiaoMing\n你好，XiaoMing！欢迎来到 C 语言的世界！", "运行结果")
        + '</li>'
        '<li><h3>可选：安装 VS Code，进入更大的项目</h3>'
        '<p>访问 VS Code 官网下载并安装，在扩展面板搜索安装 <strong>WSL</strong> 与 <strong>C/C++</strong> 两个 Microsoft 扩展。之后在 Debian 终端进入项目目录：</p>'
        + code_block("bash · Debian", "cd ~/cpl/ch01\ncode .", "打开 WSL 项目")
        + '<p>这会在 Windows 侧启动 VS Code 并连接到 WSL 中的当前目录；按 <code>Ctrl+`</code> 可在 VS Code 中打开 WSL 终端。指南建议始终在 <code>~/cpl/</code> 这类 Linux 家目录下写代码和编译，不要把 C 源文件放到 <code>/mnt/c/</code> 的 Windows 目录中。</p></li>'
        '</ol>'
    )
    quick_table = make_table(
        ["常用命令", "作用"],
        [
            ["gcc -std=c17 -Wall -Wextra a.c -o a", "按 C17 标准编译，开启警告，指定可执行文件名"],
            ["./hello", "运行当前目录下的 hello 程序"],
            ["ls / pwd / cd ~/cpl/ch01", "查看文件 / 显示当前位置 / 进入章节目录"],
            ["nano hello.c / cat hello.c", "编辑源文件 / 查看源文件内容"],
            ["man printf / clear", "查看函数手册 / 清屏"],
        ],
    )
    work = (
        h2("work", "03", "实作与产出")
        + c_workshop_guide()
        + '<p>下面的实作步骤与指南的流程一一对应，命令、源代码和预期输出都来自这份公开指南。由于本次没有提供个人终端截图，这里把它们整理成可复现的操作记录，不把指南中的实测结果当作个人运行截图。</p>'
        + steps_html
        + '<h3>常用命令速查</h3>'
        + quick_table
    )

    faq_items = [
        (
            "wsl --install 提示操作超时 / 错误代码 0x80072ee2，怎么办？",
            "这条命令需要从 GitHub 拉取发行版列表，网络不稳定时就可能超时。指南建议直接重试同一条命令，通常一两次即可成功；也可切换网络环境，或按指南询问助教获取离线安装包。",
        ),
        (
            "输入 gcc 提示 command not found，怎么办？",
            "说明 build-essential 没有安装成功。回到 Debian 终端重新执行 <code>sudo apt install -y build-essential</code>，再用 <code>gcc --version</code> 验证。",
        ),
        (
            "编译成功但运行时报 permission denied，怎么办？",
            "常见原因是源文件或可执行文件位于 <code>/mnt/c/</code> 的 Windows 目录下。把代码移到 <code>~/cpl/</code> 这类 Linux 家目录中，再编译与运行。",
        ),
        (
            "nano 按 Ctrl+S 没反应，或 man 命令查不到内容？",
            "nano 的保存快捷键是 <code>Ctrl+O</code> 而不是 <code>Ctrl+S</code>；如果 man 提示找不到命令或手册，确认 <code>manpages-dev</code> 与 <code>man-db</code> 都已安装，再用 <code>man strcpy</code> 验证。",
        ),
    ]
    faq_html = "".join(
        f'<details class="fold"><summary>{esc(question)}</summary><div class="fold__body"><p>{answer}</p></div></details>'
        for question, answer in faq_items
    )
    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>这一课看起来是在“装软件”，但每一步都在建立一个以后写程序时会反复用到的工作习惯。</p>'
        + '<ul>'
        + '<li><strong>先有可重复的环境，再谈语法。</strong>WSL2、Debian、GCC 与编辑器各自负责一层；把环境搭稳，后面才能把注意力放在程序本身，而不是反复处理“为什么跑不起来”。</li>'
        + '<li><strong>“没有输出”不一定是失败。</strong>GCC 编译成功时没有消息，符合 Unix 哲学；要分清编译输出和程序运行输出，用 <code>./hello</code> 单独运行，并用预期的 <code>Hello, C!</code> 验证结果。</li>'
        + '<li><strong>报错先读提示，再查手册。</strong>超时 0x80072ee2、gcc: command not found、permission denied 都有各自的原因；指南给出的处理顺序是：先确认命令与路径，再重试或补装，最后用 <code>man</code> 和标准资料查证。</li>'
        + '<li><strong>路径与保存习惯很重要。</strong>nano 保存是 <code>Ctrl+O</code> 而不是 <code>Ctrl+S</code>；代码应放在 <code>~/cpl/chXX/</code>，而不是 <code>/mnt/c/</code> 下。按章节分目录，方便回看和继续做习题。</li>'
        + '<li><strong>工作坊只是起点。</strong>指南把 K&amp;R《The C Programming Language, Second Edition》作为主线：读正文、亲手敲示例、完成每章习题，再查 <code>man</code> 与 C 标准资料。</li>'
        + '</ul>'
        + '<h3>指南中的常见问题</h3>'
        + faq_html
        + '<p>本课正文依据 FABLAB SWJTU 公开的《非遗 C 语言工作坊 · 详细学习指南》整理；如果你自己的实际环境、终端截图或练习代码与指南不同，请以个人记录为准，并继续补充到本页。</p>'
    )
    return notes, work, reflection


def lesson08_sections() -> tuple[str, str, str]:
    """第 8 课完整正文：个人头像电子徽章 PCB。依据飞书上课操作单与朱宏骏提供的 3D 预览。"""
    circuit = (
        "电池正极(CR2032) → 三脚拨动开关(只用 COM + 一个侧脚)\n"
        "    ├─ LED1(0805 红) + R1(100Ω) → 电池负极\n"
        "    └─ LED2(0805 红) + R2(100Ω) → 电池负极"
    )
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第八课是一堂 <strong>90 分钟的个人头像电子徽章 PCB 实操课</strong>：使用嘉立创EDA标准版、自带电脑、中间不休息。老师不先集中讲理论，而是发上课操作单、自检题和共性提示；遇到问题时，先带着“做了什么 / 想要什么 / 实际出现什么 / 试过什么”去问 AI，再问邻座，或在共享排错区写下“卡住了，卡在___”。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">TASK / 课堂任务</span><h3>个人头像电子徽章</h3><p>把个人头像轮廓做成 45×45 mm 的板框，让白色头像丝印与红色 LED 一起成为一枚可打样的 2 层 PCB。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">TOOL / 设计工具</span><h3>嘉立创EDA标准版</h3><p>登录 lceda.pro 新建工程，在同一工程里完成原理图、PCB 布局布线、DRC 检查与 3D 预览。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">DELIVERY / 下课交件</span><h3>三张能看出“做对了”的截图</h3><p>原理图截图、PCB 截图、3D 预览截图，分别上传到飞书表格的对应附件字段，不能只贴本地路径。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">DEBUG / 排错顺序</span><h3>先自查，再求助</h3><p>复制报错原文，说清操作背景与尝试结果；一个人卡住时，先问 AI、再问邻座、再写到共享排错区，不要跳步。</p></article>'
        + '</div>'
        + '<div class="rule-grid">'
        + '<article class="rule-card"><span class="rule-card__k">红线 01 / 尺寸</span><h3>头像板框必须是 45 × 45 mm</h3><p>导入头像 DXF 时看清单位与缩放提示，导入后用测量工具确认宽、高都是 45.00 mm。</p></article>'
        + '<article class="rule-card"><span class="rule-card__k">红线 02 / 限流</span><h3>每颗 LED 单独串一颗 100Ω 电阻</h3><p>两条 LED 支路各自使用 R1、R2，两颗灯不能共用一颗电阻。</p></article>'
        + '</div>'
        + '<p>样例电路由 CR2032 电池座、三脚拨动开关和两条并联的 LED 支路组成。开关只用 COM 公共脚与一个侧脚，第三个脚悬空并放置非连接标志：</p>'
        + code_block("text · 电路结构", circuit, "样例电路")
        + '<p>贴片 LED 和电阻使用 <strong>0805</strong> 封装。0805、0603、0201 是贴片封装的尺寸代号，数字越大通常封装越大；如果选直插器件，LED、电阻和对应封装需要一起改成直插。</p>'
        + make_table(
            ["概念", "含义", "对本课电路的影响"],
            [
                ["网络（Net）", "原理图中一组在电气上应当连通的引脚、导线和同名网络标签的集合，不是 Wi-Fi。", "开关输出脚与两颗 LED 上端同属 VCC；每颗 LED 下端与各自电阻相连的网络分别记为 N1、N2；两颗电阻下端与电池负极同属 GND。"],
                ["非连接标志（No-ERC）", "告诉 EDA：这个引脚按设计故意悬空，不要按“引脚未连接”报警；它不是导线，也不是报错本身。", "三脚开关的第三个空闲脚要放绿色叉形非连接标志；若该脚实际要接入电路，应删除绿叉并把导线连到引脚端点。"],
                ["DRC", "Design Rule Check，即设计规则检查，用来自动筛查不符合规则的问题。", "PCB 阶段会检查线宽、不同网络间距、未连接网络、板边距离等。DRC 无红色错误仍要人工核对两条红线、极性与 3D 预览。"],
            ],
        )
    )

    deliverables_table = make_table(
        ["交付截图", "必须能看清的内容"],
        [
            ["姓名_原理图.png", "包含 BT1 电池座、SW1 开关、2 颗 LED、2 颗 100Ω 电阻及完整连线；位号、参数或封装可辨；开关空闲脚已放非连接标志，建议截取整张原理图。"],
            ["姓名_PCB.png", "45×45 mm 头像板框、元件布局与已布走线；飞线全部消失，设计管理器中没有未处理的 DRC 红色错误。"],
            ["姓名_3D.png", "斜 45° 视角能看到头像轮廓、两颗 LED、电阻、开关和电池座；元件不互相重叠，也不伸出板框。"],
        ],
    )
    steps_html = (
        '<ol class="lab-steps">'
        '<li><h3>打开环境 <span class="step-time">5–15 min</span></h3>'
        '<p>登录嘉立创EDA标准版 lceda.pro，新建工程并进入原理图画布。新建后先用 <code>Ctrl+S</code> 命名保存，避免做了一半找不到工程。</p></li>'
        '<li><h3>画原理图 <span class="step-time">15–25 min</span></h3>'
        '<p>放置电池座 ×1（BT1，CR2032）、三脚拨动开关 ×1（SW1）、LED ×2（LED1、LED2，0805 红）与电阻 ×2（R1、R2，100Ω 0805）；放置时就选对封装。</p>'
        '<p>按“电池正极 → 开关 COM → 开关实际使用的侧脚 → 两条 LED 与电阻串联支路并联 → 电池负极”连线。T 接或十字连接处必须放节点；开关未使用的第三脚放非连接标志。打开设计管理器核对元件数、网络与 DRC，确认没有标红、单引脚网络或孤立引脚。</p></li>'
        '<li><h3>转 PCB、布局与布线 <span class="step-time">30–50 min</span></h3>'
        '<p>先保存并确认联网，选择“设计 → 原理图转 PCB”：层数选 <strong>2 层板</strong>，板框尺寸 <strong>45×45 mm</strong>。进入 PCB 后核对元件数量、位号、封装与 BOM 是否和原理图一致。</p>'
        '<p>导入头像 DXF，切换/指定到<strong>边框层</strong>（不是顶层走线或丝印层），再用测量工具确认外框 45.00×45.00 mm。先摆电池座、开关等需要装取或操作的器件，再摆 LED 和电阻；元件本体离板框建议 ≥0.5 mm，走线离板框 ≥2 mm。</p>'
        '<p>走线使用 <strong>0.5 mm（约 20 mil）</strong>线宽、<strong>45° 折线</strong>，优先走顶层，走不通时用过孔切到底层。丝印文字与轮廓放顶/底层丝印层，不要画在走线层或板框层。每完成一根连线就确认对应飞线消失，最后飞线数必须为 0，再运行 DRC 处理红色错误。</p></li>'
        '<li><h3>生成首版 3D 预览 <span class="step-time">50–60 min</span></h3>'
        '<p>此时就打开 3D 预览：从斜 45° 视角检查元件是否叠压、是否伸出板框、LED 与开关/电池座的位置是否合理；检查头像外轮廓和丝印是否清楚。3D 是最直观的一次“制造前检查”。</p></li>'
        '<li><h3>优化、互查并提交 <span class="step-time">60–85 min</span></h3>'
        '<p>和同学互相检查头像轮廓与丝印文字，回到 PCB 调整后重新生成 3D 预览。把三张截图按“原理图 / PCB / 3D”上传到飞书表格“PCB电子徽章课堂提交”视图的一人一行，分别填进对应附件字段。</p></li>'
        '</ol>'
    )
    work = (
        h2("work", "03", "实作与产出")
        + pcb_guide_card()
        + '<p>下图是朱宏骏的个人头像电子徽章 <strong>3D 预览</strong>：深蓝色方形板面上有白色人物头像丝印，两颗红色 LED 位于角色眼部位置，板边与上方可见金色通孔焊盘和排针。下面的操作步骤与检查表按飞书操作单整理。</p>'
        + '<figure class="repo-shot">'
        + '<a href="../assets/img/course/lesson08-badge-3d.png" target="_blank" rel="noopener noreferrer" title="查看个人头像电子徽章 3D 预览原图">'
        + '<img src="../assets/img/course/lesson08-badge-3d.png" alt="朱宏骏的个人头像电子徽章 PCB 3D 预览：深蓝色板面上有白色人物头像丝印，角色眼部位置为两颗红色 LED，板边可见金色通孔焊盘与排针。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">3D PREVIEW</span><span>个人头像电子徽章 · PCB 3D 预览（由朱宏骏提供）</span></figcaption>'
        + '</figure>'
        + '<div class="fact-row">'
        + '<div class="fact"><span>板层</span><b>2 层板</b></div>'
        + '<div class="fact"><span>板框</span><b>45 × 45 mm</b></div>'
        + '<div class="fact"><span>走线规范</span><b>0.5 mm · 45°</b></div>'
        + '<div class="fact"><span>下课交件</span><b>3 张截图</b></div>'
        + '</div>'
        + steps_html
        + '<h3>三样交件与检查标准</h3>'
        + deliverables_table
        + '<p><strong>最低合格线：</strong>板框 45×45 mm；每颗 LED 单独串联一颗 100Ω 电阻，不共用电阻；飞线全部消失；DRC 无红色错误；3D 预览中元件不重叠、不伸出板框。</p>'
        + '<h3>课后：导出制造文件与免费打板</h3>'
        + '<p>操作单给出的课后流程是：在嘉立创EDA中依次选择“文件 → 导出 → Gerber”，同时导出钻孔文件，自动打包的 zip 不要拆开；把 zip 拖入嘉立创下单助手，工艺保持默认（FR-4 / 1oz 铜 / 绿油白字），领取学生免费打样券后 0 元提交。工厂 1–2 天生产、快递 3–5 天，收到后自己焊元件并拨动开关，头像就会亮起来。</p>'
    )

    faq_items = [
        (
            "转 PCB 后缺元件，或提示封装问题，怎么办？",
            "先保存原理图，检查每个元件是否已经绑定正确的 PCB 封装；修复后重新执行“原理图转 PCB / 更新原理图到 PCB”。",
        ),
        (
            "飞线一直不消失，怎么办？",
            "确认导线真正连到引脚或焊盘的端点，而不是只靠近；检查网络标签拼写；必要时删除该段导线后重连。",
        ),
        (
            "出现绿色叉叉或悬空引脚提示，怎么办？",
            "确认不用的引脚已经放过非连接标志；实际要使用的引脚则删除绿叉并完成电气连接。",
        ),
        (
            "DXF 导入后尺寸不对，怎么办？",
            "撤销导入，重新选择正确单位或比例；导入后必须用测量工具确认外框为 45×45 mm。",
        ),
        (
            "3D 预览中元件重叠或伸出板框，怎么办？",
            "回到 PCB 重新布局：先固定板框和接插件位置，再调整 LED、电阻与丝印，然后重新生成 3D 预览。",
        ),
        (
            "DRC 出现间距或未连接错误，怎么办？",
            "点击 DRC 错误定位到具体位置，优先处理未连接网络、不同网络间距不足、走线或元件离板框太近的问题。",
        ),
    ]
    faq_html = "".join(
        f'<details class="fold"><summary>{esc(question)}</summary><div class="fold__body"><p>{answer}</p></div></details>'
        for question, answer in faq_items
    )
    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>这堂课的任务看起来是“把头像放到 PCB 上”，真正训练的却是把电气正确、制造约束和外观表达同时照顾好。</p>'
        + '<ul>'
        + '<li><strong>先守住两条红线，再追求好看。</strong>板框 45×45 mm、每颗 LED 各自串 100Ω 是最低合格线；丝印再漂亮，只要尺寸错了或两颗灯共用一个电阻，这块板就不算做对。</li>'
        + '<li><strong>为什么每颗 LED 要单独限流？</strong>LED 需要限流电阻来控制电流；两条支路分别串联，才能让每颗灯的工作状态由自己的电阻独立决定，避免共用一个电阻时亮度分配不均或过流。100Ω 是课堂样例值，实际设计还要结合电池电压、LED 正向压降与器件手册核算。</li>'
        + '<li><strong>网络不是 Wi-Fi，绿叉也不是报错。</strong>网络描述的是“哪些引脚电气上应当连通”，EDA 据此生成飞线；非连接标志则是在告诉 EDA“这个脚我确定不用”。把这两个概念分清，才看得懂设计管理器和 DRC 在说什么。</li>'
        + '<li><strong>DRC 清零不等于人工检查结束。</strong>DRC 能查线宽、间距、未连接等规则问题，却不会替你确认板框真的是 45×45 mm、LED 极性正确、封装与 BOM 一致、3D 里没有重叠；这些必须逐一人工核对。</li>'
        + '<li><strong>45° 与 0.5 mm 是课堂统一的布线规范。</strong>就这块低速 LED 徽章来说，90° 拐角通常不一定立刻失效；但 45° 折线过渡更平顺，可减少尖角处的蚀刻积液与过蚀刻风险，也更方便检查和保持版图整洁。</li>'
        + '<li><strong>从设计文件走到实物还有几步。</strong>3D 预览是在打样前发现结构问题，之后还要导出 Gerber 与钻孔文件、下单、焊接和通电检查；操作单把“免费打板”放在课后，是因为制造和手工焊接同样属于电子徽章的一部分。</li>'
        + '</ul>'
        + '<h3>常见卡住现象速查</h3>'
        + faq_html
        + '<p>本课正文依据你提供的《个人头像电子徽章 PCB 设计 · 上课操作单》与个人 3D 预览图整理；由于只提供了 3D 预览，原理图截图、PCB 截图和个人实操中遇到的具体报错没有写入，以上操作步骤与自检标准来自课堂操作单，不冒充个人实测记录。</p>'
    )
    return notes, work, reflection


def lesson10_sections() -> tuple[str, str, str]:
    """第 10 课“期末项目”：把“芯智臂”两天的工作日志收进课程日志。"""
    outputs_table = make_table(
        ["类别", "产出与记录", "状态"],
        [
            ["结构模型", "夹爪、齿轮与连杆的 3D 模型。", "已完成"],
            ["结构实物", "首件 3D 打印、夹爪装配；第二天结构返工后整机成型。", "已完成并留档"],
            ["电控", "3 路舵机确认；步进电机更换；完成 12V 供电排查与步进/舵机调试。", "已完成调试"],
            ["问题定位", "文件修改权限；原步进电机本体异常；12V 供电线被扯断；齿轮、中臂、夹爪与螺丝滑丝。", "已定位并处理"],
            ["最终成品", "整机与手机端界面；2026-12-20 14:18 成品照片。", "已留档"],
        ],
    )
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>“期末项目”把前九课学到的工具放进了同一个作品——<strong>芯智臂</strong>机械臂。两天的日志记录了它从首件打印走到最终成品的过程：12 月 19 日完成夹爪首件打印与装配，排查文件权限与步进电机；12 月 20 日继续结构返工和供电排查，完成步进电机与舵机调试，在 14:18 留下整机与手机端界面的成品照片。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">FINAL / 最终成品</span><h3>12 月 20 日 14:18 留档</h3><p>完成步进电机和舵机调试后整机成型，最终成品照片同时拍入手机端界面，作为项目最终版记录。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">REWORK / 结构返工</span><h3>齿轮、中臂与夹爪的问题</h3><p>齿轮先后约两版变形，中臂与爪子也在装配中暴露问题；继续返工调整后用于整机。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">POWER / 供电排查</span><h3>0V，不是电机烧坏</h3><p>原本能转的电机突然停转，电压读数一直为 0；检查线路后发现 12V 供电线被扯断。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">ASSEMBLY / 装配插曲</span><h3>一颗十字螺丝耗时半小时</h3><p>螺丝被拧成圆形、失去着力点，拆卸前后约半小时；工具匹配、预紧力和备用螺丝需要规范。</p></article>'
        + '</div>'
        + '<p>两天各有一个容易误判的瞬间：第一天打印失败，被怀疑是格式、机型或耗材，最后发现是<strong>源文件缺少修改权限</strong>；第二天电机停转，被怀疑是烧坏，最后发现是<strong>12V 供电线被扯断</strong>。这些经历提醒我们：先看源头和测量值，再换器件。</p>'
    )

    steps_html = (
        '<ol class="lab-steps">'
        '<li><h3>第一天 12-19 · 首件打印与夹爪装配</h3>'
        '<p>核对夹爪、齿轮与连杆模型并切片送打。打印失败后，在两间教室的两种打印机上交叉测试，尝试 3MF → STL，并核对打印机型与耗材；最终发现<strong>源文件缺少修改权限</strong>。修复权限后首件打印成功，清理打印件并完成夹爪装配，同时确认 3 路舵机可正常动作。</p></li>'
        '<li><h3>第一天 12-19 · 步进电机排查</h3>'
        '<p>5V 供电时实测电机端只有 0.xV；核对步进电机型号 <strong>NEMA17HS4023S（42BYGH23-A-21DH）</strong>，其供电为 12V DC、额定电流 1.0A。改用 12V、更换驱动、请老师协助更换两根线并修改控制代码后仍不转；上电只短时动作又停止，驱动板芯片发烫、电机不烫。更换同型号步进电机后正常转动，确认主要原因是原步进电机本体异常。</p></li>'
        '<li><h3>第二天 12-20 · 结构返工与装配插曲</h3>'
        '<p>打印齿轮等结构件时，齿轮先后约两版出现变形；装配过程中又发现中臂和爪子有问题。继续返工调整后整机逐步成型。期间一颗十字螺丝被拧成圆形，拆卸耗时约半小时，也拖慢了装配进度。</p></li>'
        '<li><h3>第二天 12-20 · 电机停转与 12V 供电线排查</h3>'
        '<p>原本能转的步进电机在通电测试中突然停转，随后测不到电压，读数一直为 0，现场一度怀疑电机损坏。检查供电线路后发现<strong>12V 供电线被扯断</strong>，排除了电机本体损坏。最终成品组装后仍需固定 12V 线与舵机线束并做应力释放，避免再次扯断。</p></li>'
        '<li><h3>第二天 12-20 · 最终调试与成品留档</h3>'
        '<p>完成步进电机和舵机调试后形成最终成品，14:18 拍摄整机与手机端界面照片并留档。后续还要固定线缆、更换滑丝螺丝、复查中臂/夹爪/齿轮啮合、记录齿轮打印参数、完成一次完整动作演示并录像，再把最终成品图、日志、代码与参数归档。</p></li>'
        '</ol>'
    )

    work = (
        h2("work", "03", "实作与产出")
        + '<p>下面这张照片是《芯智臂工作日志_2026-12-20》记录的最终成品：拍摄于 2026 年 12 月 20 日 14:18，画面中可见白色底座、中臂、夹爪、3 路蓝色舵机、手机端界面和沿臂体引出的舵机线束。</p>'
        + '<figure class="repo-shot">'
        + '<a href="../assets/img/final/xinzhibi-final.jpg" target="_blank" rel="noopener noreferrer" title="查看芯智臂最终成品原图">'
        + '<img src="../assets/img/final/xinzhibi-final.jpg" alt="芯智臂最终成品（2026-12-20 14:18）：白色底座、中臂、夹爪、3 路蓝色舵机、手机端界面与连接线束。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">FINAL · 12.20</span><span>芯智臂最终成品（2026-12-20 14:18）</span></figcaption>'
        + '</figure>'
        + '<div class="fact-row">'
        + '<div class="fact"><span>最新留档</span><b>2026.12.20 14:18</b></div>'
        + '<div class="fact"><span>最终成品</span><b>整机 + 手机端界面</b></div>'
        + '<div class="fact"><span>当天调试</span><b>步进电机 · 舵机</b></div>'
        + '<div class="fact"><span>项目状态</span><b>最终成品已留档</b></div>'
        + '</div>'
        + '<p>从第一天到第二天，工作路线可以概括为下面五步：</p>'
        + steps_html
        + '<h3>3D 打印现场</h3>'
        + '<figure class="repo-shot repo-shot--narrow">'
        + '<a href="../assets/img/final/xinzhibi-print.jpg" target="_blank" rel="noopener noreferrer" title="查看 3D 打印现场原图">'
        + '<img src="../assets/img/final/xinzhibi-print.jpg" alt="芯智臂 3D 打印现场：白色打印机喷头正在打印平台上的白色结构件。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">PRINT · 12.20</span><span>3D 打印现场：结构件正在成形（2026-12-20）</span></figcaption>'
        + '</figure>'
        + '<h3>两天产出汇总</h3>'
        + outputs_table
        + '<p><a href="../sections/final.html">查看完整期末项目档案：两天的 15 段时间线、四组问题记录、参数表、照片与收尾计划 →</a></p>'
    )

    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>从第一天首件打印到第二天最终成品留档，项目的推进不是一条直线，而是在打印、装配和电控之间来回修正。两天的日志留下几条互相呼应的经验。</p>'
        + '<ul>'
        + '<li><strong>0V 不是电机损坏的直接证据。</strong>电机原本能转，测试中停转且电压读数一直为 0，最终确认是 12V 线被扯断；先查供电电压、线缆与接头，再决定是否更换电机或驱动。</li>'
        + '<li><strong>重复出现的打印缺陷要从源头排查。</strong>齿轮约两版都变形，只靠重打难以收敛；应补做尺寸测量、参数记录与切片/材料核对。原始记录没有留下这些参数，收尾时需要补齐。</li>'
        + '<li><strong>小零件也会拖慢总装。</strong>十字螺丝拧成圆形后，单颗螺丝的拆卸耗时约半小时；工具规格、扭矩和备用螺丝要提前准备，结构问题也应尽量在小总成阶段先试装、先排查。</li>'
        + '<li><strong>线缆管理是整机可靠性的一部分。</strong>12V 线被扯断说明测试过程中的走线需要固定和应力释放，尤其是需要反复搬动、插拔的样机；最终成品完成后仍要补齐这些收尾工作。</li>'
        + '<li><strong>多设备复现不能替代源头检查。</strong>第一天两种打印机、两间教室都失败后，回看文件权限才找到原因；第二天电机停转时，先量到 0V 才把范围缩小到供电线路。</li>'
        + '<li><strong>把“最终成品”与“收尾完成”分开写。</strong>12 月 20 日 14:18 的成品照片已经留档，但线缆固定、滑丝螺丝更换、齿轮参数记录和完整动作演示录像仍在下一步计划中，不能因为照片拍完就当作所有验证已经结束。</li>'
        + '</ul>'
        + '<p>项目走到最终成品，靠的不是一次做对，而是每次失败后留下可复用的判断顺序：先看源头、先量电压、保留原始参数，再把下一步写清楚。</p>'
    )
    return notes, work, reflection


def embedded_qr_figure() -> str:
    """课堂二维码索引图，E0–E8 与“找不到串口?”。"""
    return (
        '<figure class="repo-shot">'
        '<a href="../assets/img/course/lesson06-embedded-qr.jpg" target="_blank" rel="noopener noreferrer" title="查看嵌入式设计二维码索引原图">'
        '<img src="../assets/img/course/lesson06-embedded-qr.jpg" alt="嵌入式设计课堂二维码索引：E0 Arduino+ESP32-IDF 安装配置、E1 Hellworld、E2 数字输出闪灯、E3 数字输入按键、E4 模拟输出呼吸灯、E5 模拟输入光敏电阻感受光、E6 WIFI、E7 控制舵机、E8 WIFI 舵机，以及找不到串口排错入口。" loading="lazy">'
        '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        '<figcaption><span class="repo-shot__k">QR INDEX</span><span>嵌入式设计课堂二维码索引 · E0–E8 与“找不到串口?”（由朱宏骏提供）</span></figcaption>'
        '</figure>'
    )


def lesson06_sections() -> tuple[str, str, str]:
    """第 6 课完整正文：嵌入式设计上篇，对应二维码索引 E0–E5。"""
    experiment_table = make_table(
        ["编号", "实验", "核心概念", "实验目标"],
        [
            ["E0", "Arduino + ESP32-IDF 安装配置", "开发环境、串口驱动、开发板与端口选择", "能编译、下载程序，IDE 能识别并连接开发板"],
            ["E1", "Hello world", "串口初始化与输出", "在串口监视器看到程序打印的第一行文字"],
            ["E2", "数字输出，闪灯", "GPIO 输出 HIGH / LOW、延时", "LED 按设定周期循环亮灭"],
            ["E3", "数字输入，按键", "GPIO 输入、上拉 / 下拉、按键消抖", "读取按键状态并让程序作出响应"],
            ["E4", "模拟输出，呼吸灯", "PWM 与占空比", "LED 亮度平滑地由暗到亮、再由亮到暗"],
            ["E5", "模拟输入，光敏电阻感受光", "ADC 采样、分压电路", "串口读数随光照强弱发生变化"],
        ],
    )
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第六课是嵌入式设计的上篇，对应二维码索引的 <strong>E0–E5</strong>：先让电脑认识开发板、能把程序下载进去，再从数字输出、数字输入、模拟输出和模拟输入，认识微控制器与外部世界打交道的基本接口。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">E0 / 开发环境</span><h3>先让电脑认识开发板</h3><p>安装 Arduino IDE 与 ESP32-IDF 工具链，连接开发板并选择正确端口。只有能稳定编译、下载，后面的实验才有落脚点。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">E1 / HELLO WORLD</span><h3>用串口发出第一句话</h3><p>串口把板子里的输出送到电脑。看到第一行文字，说明工具链、USB 连接、端口和串口监视器整条链路已经打通。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">E2–E3 / 数字输入输出</span><h3>只有 HIGH 与 LOW 的世界</h3><p>数字输出点亮或熄灭 LED；数字输入读取按键电平。按键输入要配合上拉或下拉电阻，避免引脚悬空时读到随机值。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">E4–E5 / 模拟与 PWM</span><h3>亮度与光照变成数值</h3><p>PWM 用占空比让 LED 看起来渐亮渐暗；ADC 把光敏分压电路的电压转换成数值，反映光照强弱。</p></article>'
        + '</div>'
        + '<p>六个实验的递进关系可以记成下面这条线：</p>'
        + '<ul class="chain"><li>E0 配置环境</li><li>E1 串口输出</li><li>E2 数字输出</li><li>E3 数字输入</li><li>E4 PWM 输出</li><li>E5 ADC 输入</li></ul>'
        + experiment_table
        + '<p>三个容易混淆的点：第一，<strong>PWM 不是真正的模拟电压</strong>，它通过快速开关改变平均功率，让人眼把 LED 看成不同亮度；第二，<strong>ADC 输出的是离散数值</strong>，不同开发板的位数和量程不同，Arduino 常见为 10 位（0–1023），ESP32 常见为 12 位（0–4095），应以实际板卡为准；第三，<strong>按键不是理想的开关</strong>，机械触点会抖动，需要硬件上拉/下拉并在软件里消抖。</p>'
    )

    hello_code = r'''void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.println("Hello, world!");
  delay(1000);
}'''
    blink_code = r'''void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}'''
    button_code = r'''const int BUTTON_PIN = 4;  // 示例引脚，以实际接线为准

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
  int pressed = (digitalRead(BUTTON_PIN) == LOW);
  Serial.println(pressed ? "pressed" : "released");
  delay(50);  // 简单放慢采样，正式使用还需消抖
}'''
    breath_code = r'''const int LED_PIN = 9;  // 示例引脚，需选择支持 PWM 的引脚

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  for (int duty = 0; duty <= 255; duty++) {
    analogWrite(LED_PIN, duty);
    delay(8);
  }
  for (int duty = 255; duty >= 0; duty--) {
    analogWrite(LED_PIN, duty);
    delay(8);
  }
}'''
    light_code = r'''const int LIGHT_PIN = A0;  // Arduino 风格示例；ESP32 请选实际 ADC 引脚

void setup() {
  Serial.begin(115200);
}

void loop() {
  int raw = analogRead(LIGHT_PIN);
  Serial.println(raw);
  delay(200);
}'''
    steps_html = (
        '<ol class="lab-steps">'
        '<li><h3>E0 · 安装配置 Arduino 与 ESP32-IDF <span class="step-time">先跑通工具链</span></h3>'
        '<p>按二维码索引中的 E0 资料安装 Arduino IDE 与 ESP32-IDF 工具链。用 USB 线把开发板接到电脑，安装/确认串口驱动，在 IDE 里选对开发板型号和端口，先编译并下载一个最小程序。</p>'
        '<p>Arduino 适合快速完成基础 I/O 实验，ESP-IDF 是 ESP32 的官方开发框架；两套环境的安装包、版本与具体操作步骤以扫码打开的课堂资料为准。如果 IDE 里找不到端口，先不要反复重装，按“找不到串口?”入口逐项排查。</p></li>'
        '<li><h3>E1 · Hello world <span class="step-time">串口输出</span></h3>'
        + code_block("c++ · Arduino 风格示意", hello_code, "串口打印")
        + '<p>下载程序后打开串口监视器，把波特率设为与 <code>Serial.begin</code> 一致（示例为 115200）。预期每秒输出一次 <code>Hello, world!</code>；若没有输出或出现乱码，优先检查端口、波特率和是否打开了对应的串口。</p></li>'
        '<li><h3>E2 · 数字输出：闪灯 <span class="step-time">GPIO 输出</span></h3>'
        + code_block("c++ · Arduino 风格示意", blink_code, "LED 闪烁")
        + '<p><code>pinMode</code> 把引脚设为输出，<code>digitalWrite</code> 让引脚在高、低电平之间切换。示例每 500 ms 翻转一次，LED 每秒闪烁一次；<code>LED_BUILTIN</code> 对应的板载 LED 因开发板而异，外接 LED 时还需要串联限流电阻并确认极性。</p></li>'
        '<li><h3>E3 · 数字输入：按键 <span class="step-time">GPIO 输入</span></h3>'
        + code_block("c++ · Arduino 风格示意", button_code, "读取按键")
        + '<p>示例把按键引脚设为 <code>INPUT_PULLUP</code>，按键另一端接 GND：松开时读到 HIGH，按下时读到 LOW。实际按键会有机械抖动，教学示例里的短延时只是放慢采样；正式使用时可以等待稳定 20–50 ms 再确认状态。</p></li>'
        '<li><h3>E4 · 模拟输出：呼吸灯 <span class="step-time">PWM 调光</span></h3>'
        + code_block("c++ · Arduino 风格示意", breath_code, "PWM 呼吸灯")
        + '<p><code>analogWrite</code> 以占空比控制 LED 的平均亮度；示例让占空比在 0–255 之间循环，并尽量让渐亮、渐暗的步进速度一致。不同 Arduino 核心与 ESP32 的 PWM 范围、通道配置可能不同，需按实际板卡和库说明调整。</p></li>'
        '<li><h3>E5 · 模拟输入：光敏电阻感受光 <span class="step-time">ADC 采样</span></h3>'
        + code_block("c++ · Arduino 风格示意", light_code, "读取光敏电阻")
        + '<p>光敏电阻的阻值随光照变化。与固定电阻组成分压电路后，光照改变会使分压点电压变化，ADC 把它转换成整数。用手遮挡与用灯照射时，串口读数应出现明显方向性变化；如果读数不动，先查分压接线、是否接到 ADC 引脚以及传感器供电与共地。</p></li>'
        '</ol>'
    )
    check_table = make_table(
        ["实验", "预期现象", "没有出现时先查"],
        [
            ["E0 环境", "程序能编译并下载，串口监视器可打开", "USB 是否支持数据、串口驱动、开发板与端口、是否被其他软件占用"],
            ["E1 Hello world", "串口监视器持续输出 Hello, world!", "波特率是否一致、打开的端口是否正确、程序是否已下载"],
            ["E2 闪灯", "LED 按约 1 秒周期亮灭", "引脚是否接对、LED 极性与限流电阻、板载 LED 引脚定义"],
            ["E3 按键", "串口读数随按下/松开变化", "上拉/下拉设置、按键接线是否到 GND、是否抖动"],
            ["E4 呼吸灯", "亮度循环渐亮与渐暗", "引脚是否支持 PWM、占空比范围、共地"],
            ["E5 光敏电阻", "遮光与照射时读数明显变化", "分压电路、ADC 引脚选择、供电与共地"],
        ],
    )
    work = (
        h2("work", "03", "实作与产出")
        + '<p>这一课的资料入口是一张嵌入式设计二维码索引：左列 E0–E2 是开发环境、Hello world 和数字输出，中列 E3–E5 是按键、呼吸灯与光敏电阻，右列 E6–E8 留给第 7 课的 WiFi 与舵机。右下角另有一个“找不到串口?”排错入口。</p>'
        + embedded_qr_figure()
        + '<div class="fact-row">'
        + '<div class="fact"><span>本课实验</span><b>E0–E5</b></div>'
        + '<div class="fact"><span>开发工具</span><b>Arduino / ESP-IDF</b></div>'
        + '<div class="fact"><span>核心接口</span><b>GPIO · PWM · ADC</b></div>'
        + '<div class="fact"><span>排错入口</span><b>找不到串口?</b></div>'
        + '</div>'
        + steps_html
        + '<h3>实验现象与自检</h3>'
        + check_table
        + '<p class="muted">上面的 Arduino 代码是帮助理解接口的示意，不是课堂原代码；引脚、库、开发板型号与最终接线以扫码资料和实际器材为准。本次没有提供个人串口截图或实验视频，因此表中写的是实验的预期现象与排查思路。</p>'
    )

    faq_items = [
        (
            "电脑找不到串口，怎么办？",
            "先确认 USB 线支持数据传输、开发板已上电；检查并安装对应串口驱动；重新插拔后在 IDE 中重选开发板和端口；关闭可能占用该端口的其他串口监视器或软件。仍无法识别时，扫描索引中的“找不到串口?”二维码。",
        ),
        (
            "程序下载成功，但串口没有输出或显示乱码，怎么办？",
            "让串口监视器的波特率与程序中的 <code>Serial.begin</code> 一致（示例为 115200）；确认打开的是程序实际使用的串口；必要时复位开发板或重新下载后再打开监视器。",
        ),
        (
            "按键读数偶尔连续跳变，怎么办？",
            "先确认输入脚没有悬空：按键接 GND 时使用上拉输入；再在软件中等待 20–50 ms 消抖，或检测稳定电平后才改变状态。",
        ),
        (
            "呼吸灯不亮、亮度不变或无法调光，怎么办？",
            "确认所用引脚支持 PWM，并检查 <code>analogWrite</code> 的取值范围和对应开发板核心的 PWM 配置；检查 LED 极性、限流电阻和共地。",
        ),
        (
            "光敏电阻的读数几乎不变，怎么办？",
            "确认光敏电阻与固定电阻组成分压电路、AO 输出接到正确的 ADC 引脚，模块与开发板共地；分别遮挡和照射，观察原始 ADC 数值而不是只看阈值开关量。",
        ),
    ]
    faq_html = "".join(
        f'<details class="fold"><summary>{esc(question)}</summary><div class="fold__body"><p>{answer}</p></div></details>'
        for question, answer in faq_items
    )
    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>这一课把“写程序”连接到了真实世界的电平、亮度和光照。六个实验不难，真正的门槛是工具链、接线和现象之间能不能对应起来。</p>'
        + '<ul>'
        + '<li><strong>先跑通工具链，再改代码。</strong>E0、E1 看似只是准备和 Hello world，但它们一次性验证了开发板、USB、驱动、端口、编译器和串口监视器；任何一环没通，后面的闪灯和按键都会被误判成代码错误。</li>'
        + '<li><strong>数字与模拟是两种观察方式。</strong>数字输入输出只回答“高还是低”，适合 LED 与按键；PWM 用时间比例近似连续亮度；ADC 把连续电压切成数值，适合光敏电阻这样的传感器。</li>'
        + '<li><strong>信号必须稳定，读数才可信。</strong>按键悬空会乱跳，机械触点会抖动；光敏分压如果没有共地，读数也不会变化。接线上的一根线，往往比代码里的一行更容易出错。</li>'
        + '<li><strong>“例程能跑”不等于“已经理解”。</strong>把延时常数、PWM 占空比、ADC 读数和实际现象逐一对应起来，才算真正完成实验；不同开发板的引脚、ADC 位数和 PWM 能力不同，换板后要重新核对。</li>'
        + '<li><strong>串口是嵌入式最基础的调试工具。</strong>先让程序“说出”状态（是否连上、读到了什么、卡在哪里），再排查硬件与网络，比盲猜更快。</li>'
        + '</ul>'
        + '<h3>实验常见问题</h3>'
        + faq_html
        + '<p>本课内容按你提供的嵌入式设计二维码索引 E0–E5 展开；二维码里的具体资料与个人实测记录尚未在本次文字中提供，所以示例代码只作思路示意，实际引脚、开发板型号、工具链版本与实验参数请以扫码资料和手中器材为准。</p>'
    )
    return notes, work, reflection


def lesson07_sections() -> tuple[str, str, str]:
    """第 7 课完整正文：嵌入式设计下篇，对应二维码索引 E6–E8。"""
    modules_table = make_table(
        ["编号", "实验", "关键知识点", "完成标志"],
        [
            ["E6", "WiFi", "STA 模式连接路由器、获取 IP、串口查看连接状态", "串口打印 IP，串口显示 WiFi 已连接"],
            ["E7", "控制舵机", "舵机三线接法、50Hz PWM 与脉宽—角度关系、独立供电与共地", "舵机稳定转到指定角度（示例 0° / 90° / 180°）"],
            ["E8", "WiFi 舵机", "网络请求、参数解析、角度限幅、PWM 输出与状态反馈", "从网页或网络工具发送角度，舵机转到对应位置"],
        ],
    )
    notes = (
        h2("notes", "02", "课堂记录")
        + '<p>第七课是嵌入式设计的下篇，对应二维码索引的 <strong>E6–E8</strong>：从“板子自己运行”走到“联网并驱动执行器”。E6 先让 ESP32 连上 WiFi，E7 单独练习用 PWM 控制舵机，E8 再把两件事拼起来，做成可以通过网络输入角度的 WiFi 舵机。</p>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">E6 / WiFi</span><h3>先让板子加入网络</h3><p>ESP32 作为站点（STA）连接路由器，成功后获取 IP。串口监视器里先确认连接状态和 IP，再考虑后面用什么协议收发指令。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">E7 / 控制舵机</span><h3>用脉冲宽度表达角度</h3><p>舵机有电源、地、信号三根线。典型 180° 舵机以 50Hz 周期、约 0.5–2.5 ms 高电平脉宽对应 0–180°；具体范围以手头舵机手册为准。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">E8 / WiFi 舵机</span><h3>把一条指令变成动作</h3><p>网络端发来角度 → 程序解析 → 限制在 0–180° → 调用舵机输出 → 返回当前状态。每一步都要有成功与失败的反馈。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">POWER / 供电与共地</span><h3>舵机不能只靠一根信号线</h3><p>舵机启动电流较大，通常需要独立 5V 供电，并把电源地与开发板 GND 共地；否则容易出现抖动、不转或开发板复位。</p></article>'
        + '</div>'
        + '<p>三个模块由浅入深，联调时也按这个顺序逐块验证：</p>'
        + '<ul class="chain"><li>E6 连接 WiFi</li><li>获取 IP</li><li>E7 单独测试舵机</li><li>E8 接收网络指令</li><li>限幅后驱动舵机</li><li>返回状态</li></ul>'
        + modules_table
        + '<p>两个关键提醒：多数 ESP32 只支持 <strong>2.4GHz WiFi</strong>，连接前确认路由器频段；代码中不要把真实 WiFi 名称和密码提交到公开仓库，示例统一用 <code>YOUR_WIFI_SSID</code> / <code>YOUR_WIFI_PASSWORD</code> 占位。</p>'
    )

    wifi_code = r'''#include <WiFi.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nIP: ");
  Serial.println(WiFi.localIP());
}

void loop() {}'''
    servo_code = r'''#include <ESP32Servo.h>

Servo servo;
const int SERVO_PIN = 13;  // 示例引脚，按实际接线修改

void setup() {
  servo.attach(SERVO_PIN);
}

void loop() {
  for (int angle = 0; angle <= 180; angle += 15) {
    servo.write(angle);
    delay(300);
  }
  for (int angle = 180; angle >= 0; angle -= 15) {
    servo.write(angle);
    delay(300);
  }
}'''
    web_servo_code = r'''#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

WebServer server(80);
Servo servo;

void handleServo() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "missing angle");
    return;
  }
  int angle = constrain(server.arg("angle").toInt(), 0, 180);
  servo.write(angle);
  server.send(200, "text/plain", "angle=" + String(angle));
}

void setup() {
  Serial.begin(115200);
  servo.attach(13);  // 示例引脚
  WiFi.begin("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD");
  while (WiFi.status() != WL_CONNECTED) { delay(500); }
  Serial.println(WiFi.localIP());

  server.on("/servo", handleServo);
  server.begin();
}

void loop() {
  server.handleClient();
}'''
    steps_html = (
        '<ol class="lab-steps">'
        '<li><h3>E6 · 连接 WiFi，拿到 IP <span class="step-time">无线通信</span></h3>'
        + code_block("c++ · ESP32 Arduino 风格示意", wifi_code, "STA 模式连接 WiFi")
        + '<p>这段 Arduino 风格示例把 ESP32 设为 STA 模式并连接指定路由器，成功后通过串口打印获得的 IP。等待连接时用 <code>while</code> 循环周期性检查状态；实际课堂使用 ESP-IDF 或其他库时，函数名会不同，但“连接网络 → 获取地址 → 确认状态”的流程一致。</p>'
        '<p>串口一直没有 IP 时，先核对 SSID、密码和 2.4GHz 频段，再看信号与路由器 DHCP；不要在没有提示的情况下无限等待。</p></li>'
        '<li><h3>E7 · 用 PWM 控制舵机 <span class="step-time">执行器</span></h3>'
        + code_block("c++ · ESP32 Arduino 风格示意", servo_code, "舵机角度扫描")
        + '<p>按舵机线序接好电源、地与信号：舵机 VCC 接独立 5V，GND 与 ESP32 的 GND 共地，信号线接示例 GPIO。程序让舵机以 15° 为步进在 0–180° 之间往返。不同舵机、不同安装方向的实际角度可能需要标定，并且不要强行驱动超出机械行程的位置。</p></li>'
        '<li><h3>E8 · 组合成 WiFi 舵机 <span class="step-time">综合联调</span></h3>'
        + code_block("c++ · ESP32 Arduino 风格示意", web_servo_code, "HTTP 控制示例")
        + '<p>示例把 WiFi、WebServer 与舵机组合成一个最小的网络控制闭环：电脑与 ESP32 在同一网络时，浏览器访问 <code>http://&lt;ESP32_IP&gt;/servo?angle=90</code>，程序先检查 <code>angle</code> 参数是否存在，再把数值限制到 0–180°，调用 <code>servo.write</code>，并返回 <code>angle=90</code> 作为反馈。</p>'
        '<p>课堂的 WiFi 舵机也可能使用 TCP、UDP、WebSocket 或其他协议；这里的 HTTP 示例只用于说明“接收指令 → 校验与限幅 → 执行 → 返回状态”的通用结构。若采用其他协议，替换通信部分，保留参数校验与动作输出这一层。</p></li>'
        '</ol>'
    )
    check_table = make_table(
        ["检查项", "通过标准"],
        [
            ["WiFi 连接", "串口打印出 IP 地址；电脑与 ESP32 在同一局域网，可访问该地址"],
            ["舵机供电与共地", "舵机由独立 5V 供电，并与开发板共地；转动时开发板不复位、不反复重启"],
            ["E7 单模块", "不同角度指令下，舵机平稳转到对应位置；无异常抖动或卡死"],
            ["E8 网络控制", "发送 angle=90 后舵机转到约 90°，返回当前角度；缺少参数时收到错误提示"],
            ["越界与保护", "angle 超出 0–180 被限制在范围内或拒绝执行；网络未连接时不盲动舵机"],
        ],
    )
    work = (
        h2("work", "03", "实作与产出")
        + '<p>还是同一张二维码索引：本课使用右列的 <strong>E6 WiFi、E7 控制舵机、E8 WiFi 舵机</strong>，以及右下角的“找不到串口?”。下面给出三段 Arduino 风格的 ESP32 示例，用来说明每一步的输入、处理和输出；具体库、引脚与接口以扫码资料和实际开发板为准。</p>'
        + embedded_qr_figure()
        + '<div class="fact-row">'
        + '<div class="fact"><span>本课实验</span><b>E6–E8</b></div>'
        + '<div class="fact"><span>无线方式</span><b>WiFi · 2.4GHz</b></div>'
        + '<div class="fact"><span>执行器</span><b>舵机 · PWM</b></div>'
        + '<div class="fact"><span>综合任务</span><b>WiFi 舵机</b></div>'
        + '</div>'
        + steps_html
        + '<h3>联调检查表</h3>'
        + check_table
        + '<p class="muted">上述代码是帮助理解 WiFi 连接、舵机控制与网络指令闭环的示意，不是课堂原代码，也不保证覆盖你的开发板与舵机型号；引脚 13、80 端口、HTTP 路径和库名都需要按实际实验修改。WiFi 账号密码请使用本地配置或占位符，不要写进要公开的代码仓库。</p>'
    )

    faq_items = [
        (
            "电脑找不到串口，怎么办？",
            "先检查 USB 数据线、开发板供电和串口驱动，重新插拔后在 IDE 中重选端口；关闭可能占用串口的监视器或烧录工具。仍不行时，扫描索引中的“找不到串口?”入口。",
        ),
        (
            "ESP32 一直连不上 WiFi，怎么办？",
            "核对 SSID 与密码（区分大小写），确认路由器提供 2.4GHz 频段且设备在信号范围内；用串口打印 WiFi 状态码，检查是否连接超时或 DHCP 未分配地址。",
        ),
        (
            "舵机抖动、不转，或者一转身开发板就重启，怎么办？",
            "优先检查供电：舵机用独立 5V 电源，GND 与开发板共地；确认信号线接到正确 GPIO；排查电源电流不足、杜邦线接触不良或舵机被机械结构卡住。",
        ),
        (
            "WiFi 连上了，但网页打不开或舵机不动，怎么办？",
            "确认电脑与 ESP32 在同一局域网、访问的是串口打印的 IP；检查端口与 URL 路径是否与代码一致；确认 <code>loop()</code> 中持续调用 <code>server.handleClient()</code>，没有被长延时阻塞。",
        ),
        (
            "输入角度后舵机卡住或转到极限位置，怎么办？",
            "在程序里把角度限制到 0–180°，再根据舵机实际机械行程做标定；先发送 90° 中间位置确认方向，再逐步测试 0° 与 180°，避免长时间堵转。",
        ),
        (
            "如何避免 WiFi 名称和密码泄露？",
            "不要提交真实凭据：示例中使用占位符；本地开发时可把配置放在单独的、不纳入版本控制的头文件里，并对公开仓库做一次敏感信息检查。",
        ),
    ]
    faq_html = "".join(
        f'<details class="fold"><summary>{esc(question)}</summary><div class="fold__body"><p>{answer}</p></div></details>'
        for question, answer in faq_items
    )
    reflection = (
        h2("reflection", "04", "问题与思考")
        + '<p>这一课把前几课分开练习的“通信”和“执行”接成了一条闭环：网络把人的意图送进板子，程序把意图翻译成时间精确的 PWM 脉冲，舵机再把脉冲变成角度。</p>'
        + '<ul>'
        + '<li><strong>先分别跑通 E6 与 E7，再做 E8。</strong>如果 WiFi 和舵机同时不工作，很难判断问题出在网络、供电还是程序。先拿到 IP，再让舵机独立转起来，最后才把通信接进来。</li>'
        + '<li><strong>供电是舵机项目的隐形主角。</strong>舵机启动时的电流冲击可能拉低电源，造成抖动或开发板复位。独立 5V 供电加上共地，比先改代码更值得检查；信号线只需要传递控制脉宽，不能代替电源。</li>'
        + '<li><strong>角度是标定出来的。</strong>50Hz、0.5–2.5 ms 对应 0–180° 只是常见近似，不同舵机、不同安装方向与机械限位都不同。程序要做 0–180° 限幅，实物还要确认不会撞到结构或长时间堵转。</li>'
        + '<li><strong>网络输入必须校验。</strong>从网页或串口收到的只是文本，不能直接相信。先判断参数是否存在、能否转成数字，再限幅到安全范围；缺参数或越界时返回错误，而不是让舵机乱转。</li>'
        + '<li><strong>别让等待阻塞整个系统。</strong>E6 示例里用 <code>while</code> 等待 WiFi、E7 示例里用长 <code>delay</code> 扫描角度，用在单模块实验没问题；到 E8 时，<code>loop()</code> 还要不断处理网络请求，需要改成有超时的等待或非阻塞状态机。</li>'
        + '<li><strong>WiFi 只支持 2.4GHz 是常见坑。</strong>如果手机热点或路由器默认 5GHz，ESP32 可能一直连不上；此外，把 SSID 和密码硬编码进公开仓库会泄露凭据，开发阶段就应使用占位符和本地配置。</li>'
        + '</ul>'
        + '<h3>联调常见问题</h3>'
        + faq_html
        + '<p>本课内容按你提供的嵌入式设计二维码索引 E6–E8 与通用的 ESP32 / Arduino 编程方法整理；二维码中的具体链接、课堂使用的板卡型号、舵机参数与个人实测现象未在本次资料中给出，示例代码只作思路示意，实际实现请以扫码资料和手中器材为准。</p>'
    )
    return notes, work, reflection


def course_page(index: int) -> str:
    course = COURSES[index]
    cid = course["id"]
    chips = [f'<li>{esc(course["date"])}</li>']
    if course.get("milestone"):
        chips.append('<li class="chip--milestone">里程碑</li>')
    chips.append(f'<li class="chip--done">{esc(course["status"])}</li>')
    chips.extend(f"<li>{esc(tag)}</li>" for tag in course["tags"])

    overview = (
        h2("overview", "01", "本节速览")
        + f'<p>{esc(course["summary"])}</p>'
    )
    if cid == "01":
        notes, work, reflection = lesson01_sections()
    elif cid == "02":
        notes, work, reflection = lesson02_sections()
    elif cid == "04":
        notes, work, reflection = lesson04_sections()
    elif cid == "06":
        notes, work, reflection = lesson06_sections()
    elif cid == "07":
        notes, work, reflection = lesson07_sections()
    elif cid == "08":
        notes, work, reflection = lesson08_sections()
    elif cid == "10":
        notes, work, reflection = lesson10_sections()
    else:
        notes = (
            h2("notes", "02", "课堂记录")
            + empty_block(
                "待补充",
                "这一部分先留白，等课程资料整理进来。",
                ["老师讲解的核心概念与现场演示", "用到的软件、材料与参数", "自己记下的关键步骤与易错点"],
            )
        )
        work = (
            h2("work", "03", "实作与产出")
            + empty_block("待补充", "这节课动手做了什么、做出了什么，照片和文件会记在这里。")
            + '<div class="shots">'
            '<figure class="shot"><div class="shot__box">图 01 · 待补充</div><figcaption>课堂现场 / 作品照片</figcaption></figure>'
            '<figure class="shot"><div class="shot__box">图 02 · 待补充</div><figcaption>过程记录 / 文件截图</figcaption></figure>'
            '</div>'
        )
        reflection = (
            h2("reflection", "04", "问题与思考")
            + empty_block("待补充", "遇到的问题、当时的判断，以及下次会怎么处理。")
        )

    prev_html = '<div class="pn__empty">上一课：没有了</div>'
    if index > 0:
        prev = COURSES[index - 1]
        prev_html = (
            f'<a href="{prev["id"]}.html"><span>← 上一课</span>'
            f'<b>{prev["id"]} · {esc(prev["shortTitle"])}</b></a>'
        )
    next_html = '<div class="pn__empty pn__next">下一课：没有了</div>'
    if index < N_COURSES - 1:
        nxt = COURSES[index + 1]
        next_html = (
            f'<a class="pn__next" href="{nxt["id"]}.html"><span>下一课 →</span>'
            f'<b>{nxt["id"]} · {esc(nxt["shortTitle"])}</b></a>'
        )

    body = f'''<main id="main"><div class="wrap"><div class="layout">
{course_side(cid)}
<article class="article">
<header class="article__head">
<div class="ghost" aria-hidden="true">{cid}</div>
<p class="kicker">COURSE DAY {cid} / {N_COURSES:02d}</p>
<h1>{esc(course["fullTitle"])}</h1>
<p class="lede">{esc(course["tagline"])}</p>
<ul class="chips" aria-label="课程信息">{"".join(chips)}</ul>
</header>
<div class="prose">{overview}{notes}{work}{reflection}</div>
<nav class="pn" aria-label="课程翻页">{prev_html}{next_html}</nav>
</article>
</div></div></main>'''
    desc = f"第 {int(cid)} 课 · {course['shortTitle']}：{course['tagline']}"
    return page(f"{cid} · {course['shortTitle']} · 课程日志", desc, "../", "course", body, progress=True)


def section_side(current_file: str) -> str:
    items = []
    for sec in SECTIONS:
        current = ' aria-current="page"' if sec["file"] == current_file else ""
        items.append(f'<li><a href="{sec["file"]}"{current}><span>{sec["num"]}</span>{esc(sec["title"])}</a></li>')
    return (
        '<aside class="side" aria-label="专题板块目录"><p class="side__label">专题板块 · 8 个</p>'
        f'<ol>{"".join(items)}</ol>'
        '<div class="side__foot"><a href="index.html">全部板块 →</a><a href="../course/index.html">课程日志 →</a></div></aside>'
    )


def section_chips(labels: list[str]) -> str:
    return '<ul class="chips" aria-label="专题信息">' + "".join(f"<li>{esc(label)}</li>" for label in labels) + "</ul>"


def section_page(sec: dict, lede: str, chips: list[str], prose: str) -> str:
    index = SECTIONS.index(sec)
    prev_html = '<div class="pn__empty">上一个板块：没有了</div>'
    if index > 0:
        prev = SECTIONS[index - 1]
        prev_html = (
            f'<a href="{prev["file"]}"><span>← 上一个板块</span>'
            f'<b>{prev["num"]} · {esc(prev["title"])}</b></a>'
        )
    next_html = '<div class="pn__empty pn__next">下一个板块：没有了</div>'
    if index < len(SECTIONS) - 1:
        nxt = SECTIONS[index + 1]
        next_html = (
            f'<a class="pn__next" href="{nxt["file"]}"><span>下一个板块 →</span>'
            f'<b>{nxt["num"]} · {esc(nxt["title"])}</b></a>'
        )
    body = f'''<main id="main"><div class="wrap"><div class="layout">
{section_side(sec["file"])}
<article class="article">
<header class="article__head">
<div class="ghost" aria-hidden="true">{sec["num"]}</div>
<p class="kicker">SECTION {sec["num"]} · {sec["code"]}</p>
<h1>{esc(sec["title"])}</h1>
<p class="lede">{esc(lede)}</p>
{section_chips(chips)}
</header>
<div class="prose">{prose}</div>
<nav class="pn" aria-label="专题翻页">{prev_html}{next_html}</nav>
</article>
</div></div></main>'''
    desc = f"{sec['title']}：{lede}"
    return page(f"{sec['title']} · 专题板块", desc, "../", sec["nav"], body, progress=True)


def sections_index_page() -> str:
    body = f'''<main id="main"><div class="wrap"><section class="section page-index">
<div class="article__head"><div class="ghost" aria-hidden="true">08</div>
<p class="kicker">PART 02 · SECTIONS</p>
<h1>专题板块</h1>
<p class="lede">把课程里沉淀下来的内容按主题归档：个人简介、中期项目、硬件、软件、问题、资源、期末项目与影像。课程日志按时间展开，专题板块按线索整理；还没整理的部分先保留位置。</p>
</div>
{section_cards("../")}
</section></div></main>'''
    return page(
        "专题板块 · 从代码到实物",
        "朱宏骏课程日志的 8 个专题板块：个人简介、中期创客项目、硬件制作、软件与智能、问题与复盘、工具与资源、期末创新项目与影像记录。",
        "../", "sections", body,
    )


def about_prose() -> str:
    progress = make_table(
        ["部分", "内容", "当前状态"],
        [
            ["Part 01", f"{N_COURSES} 次课程日志", "第 01、02、04、06、07、08、10 课正文已补全；第 09 课为 EDA-RobotPro 复刻，其余正文待补充"],
            ["Part 02", "8 个专题板块", "中期项目与期末“芯智臂”均已整理图文档案，期末成品已于 12 月 20 日留档"],
            ["影像", "照片与视频", "中期项目 02 张、期末芯智臂两日工作日志配图已归档，其余素材待整理"],
        ],
    )
    return (
        h2("author", "01", "作者")
        + f'<p><strong>{esc(AUTHOR)}</strong>，《从代码到实物》{esc(SEMESTER)}课程成员，这本日志的作者。中期项目为复刻 <strong>EDA-RobotPro AI 智能机器狗</strong>。</p>'
        + h2("course", "02", "课程")
        + f'<p><strong>从代码到实物：造你所想</strong>，{esc(SEMESTER)}。现有 {N_COURSES} 次课程记录，从创客与 Git 项目管理起步，经过 3D 设计、3D 打印、电子焊接、嵌入式计算与 PCB 设计，进入 EDA-RobotPro AI 智能机器狗的开源工程复刻，最后以“期末项目”记录“芯智臂”的实作与复盘。</p>'
        + h2("reading", "03", "这本日志怎么读")
        + '<ul>'
        f'<li><strong>课程日志（Part 01）</strong>——按上课顺序排列的 {N_COURSES} 次记录。每课四段：本节速览、课堂记录、实作与产出、问题与思考。</li>'
        '<li><strong>专题板块（Part 02）</strong>——按主题归档。中期项目、硬件、软件、问题、资源、期末项目与影像各有一个页面。</li>'
        '<li>课程页讲“这节课发生了什么”，专题页整理“这个主题沉淀了什么”。首页、顶部导航与每页左侧目录都可以直接跳转。</li>'
        '</ul>'
        + h2("progress", "04", "当前进度")
        + progress
        + h2("notes", "05", "联系与说明")
        + '<p class="muted">联系邮箱、Git 仓库等资料待补充。当前版本是本地静态页面，无外部依赖，可直接打开 <code>index.html</code> 阅读。</p>'
    )


def project_prose() -> str:
    facts = (
        '<div class="fact-row">'
        '<div class="fact"><span>项目类型</span><b>开源工程复刻</b></div>'
        f'<div class="fact"><span>主控</span><b>{esc(PROJECT["mcu"])}</b></div>'
        f'<div class="fact"><span>复刻成本</span><b>{esc(PROJECT["cost"])}</b></div>'
        f'<div class="fact"><span>开源协议</span><b>{esc(PROJECT["license"])}</b></div>'
        '</div>'
    )
    overview_table = make_table(
        ["项目信息", "内容"],
        [
            ["项目名称", esc(PROJECT["name"])],
            ["项目类型", "课程中期项目 · 开源工程复刻"],
            [
                "复刻来源",
                f'<a href="{esc(PROJECT["sourceUrl"])}" target="_blank" rel="noopener noreferrer">立创开源硬件平台 · EDA-RobotPro ↗</a>',
            ],
            ["课程记录", "第 9 课（2026.12.02）· 中期项目 · 自主制作"],
            ["当前资料", "开源工程说明、模块参数与朱宏骏的复刻实物照片 2 张"],
        ],
    )

    feature_tiles = [
        ("AI LLM", "小智 AI 对话", "支持小智 AI 提供的大语言模型，能进行自然语言理解与处理。"),
        ("MCP 协议", "用对话控制动作", "支持 MCP 协议服务，LLM 可以通过 MCP 协议控制机器狗动作。"),
        ("动作控制", "口语化指令", "通过自然语言控制动作，无需设置词条，均由 LLM 推理完成。"),
        ("自定义唤醒", "专属唤醒名称", "支持自定义名称唤醒机器狗，定制专属宠物。"),
    ]
    tiles_html = "".join(
        '<article class="info-tile">'
        f'<span class="info-tile__k">{esc(kicker)}</span>'
        f'<h3>{esc(title)}</h3><p>{esc(text)}</p></article>'
        for kicker, title, text in feature_tiles
    )
    feature_grid = f'<div class="info-grid">{tiles_html}</div>'

    hardware_table = make_table(
        ["模块", "开源工程中的器件", "作用与要点"],
        [
            ["主控", "ESP32-S3 系列（开源页写为 ESP32S3R8N16）", "内置 WiFi，承担语音交互、显示与动作控制；板载 USB 转串口芯片，便于程序下载和调试。"],
            ["语音输入", "INMP441 数字麦克风模块", "采集环境语音，作为大语言模型的输入。"],
            ["音频输出", "MAX98357 音频模块 + 扬声器", "支持 I2S 音频输入，驱动扬声器输出语音。"],
            ["显示", "SSD1306 / SSD1315 OLED", "128×64 分辨率，用于表情及 LLM 输入输出显示。"],
            ["执行机构", "SG90 / MG90 舵机（180° 版本）", "通过 PWM 信号控制角度，实现机器狗关节运动。"],
            ["供电", "双节串联 14500 电池 + 两路 LDO", "满电 8.4V，经 LDO 降至 5V 为舵机供电、3.3V 为 MCU 供电。"],
        ],
    )

    timeline_items = []
    for c in COURSES[-1:]:
        tag_html = "".join(f'<span class="tag">{esc(t)}</span>' for t in c["tags"])
        timeline_items.append(
            '<li class="is-milestone">'
            f'<span class="when">{esc(c["date"])} · 第 {int(c["id"])} 课</span>'
            f'<h3>{esc(c["shortTitle"])}</h3>'
            f'<p>{esc(c["summary"])}</p>'
            f'<p>{tag_html}</p>'
            f'<p><a href="../course/{c["id"]}.html">查看第 {int(c["id"])} 课记录 →</a></p>'
            '</li>'
        )

    return (
        h2("overview", "01", "项目速览")
        + f'<p><strong>{esc(PROJECT["name"])}</strong>是朱宏骏的课程中期项目。他以立创开源硬件平台公开的 <strong>EDA-RobotPro</strong> 工程为复刻对象，把“能听懂话”的机器狗从开源图纸做成手中的实物。</p>'
        + facts
        + overview_table
        + h2("build", "02", "复刻实物")
        + '<p>两张照片记录了中期项目的实物状态：透明结构件叠起电路板与双节 14500 电池，舵机、排线、显示转接板与扬声器已经就位。</p>'
        + build_gallery("../")
        + h2("source", "03", "复刻对象与来源")
        + source_card("../")
        + '<p>开源工程采用 <strong>GPL 3.0</strong> 协议，页面标注复刻成本约 <strong>¥85</strong>。本页只整理与本次课程复刻相关的公开信息，硬件设计、固件与工程文件以原开源页面为准。</p>'
        + h2("features", "04", "功能与交互")
        + '<p>按照开源工程介绍，这台机器狗的核心是用语音对话替代网页遥控：用户唤醒小智后说出“向前走”“向后走”等口语化指令，大语言模型理解并通过 MCP 调用动作。</p>'
        + feature_grid
        + h2("hardware", "05", "硬件组成")
        + hardware_table
        + h2("record", "06", "课程记录")
        + '<p>课程日志中与中期项目对应的记录：</p>'
        + f'<ol class="timeline">{"".join(timeline_items)}</ol>'
        + h2("archive", "07", "后续补充")
        + empty_block(
            "待补充",
            "这份复刻档案继续保留个人制作过程的位置：",
            ["焊接与装配过程", "固件版本、烧录步骤与小智 AI / MCP 配置", "上电检查、联调现象与修改记录", "遇到的问题、测试结果与复盘"],
        )
    )


def hardware_prose() -> str:
    project_table = make_table(
        ["模块", "器件", "作用与要点"],
        [
            ["主控", "ESP32-S3 系列", "内置 WiFi；处理语音交互、OLED 显示与舵机动作控制。"],
            ["语音输入", "INMP441 数字麦克风", "采集环境语音，作为小智 AI 的语言模型输入。"],
            ["音频输出", "MAX98357 音频模块 + 扬声器", "支持 I2S 音频输入，播放语音回复。"],
            ["显示", "SSD1306 / SSD1315 OLED", "0.96 或 1.3 英寸、128×64，用于表情及输入输出显示。"],
            ["关节执行", "SG90 / MG90 舵机", "180° 版本，由 PWM 信号控制角度。"],
            ["供电", "双节 14500 串联 + 两路 LDO", "满电 8.4V；5V 供舵机，3.3V 供 MCU。"],
        ],
    )
    course_table = make_table(
        ["环节", "来源", "现有线索"],
        [
            ["3D 打印", "第 3 课", "使用拓竹打印机，把 STL 切片、打印、取件和后处理走一遍；记录了打印过程中的问题。"],
            ["电子焊接", "第 5 课", "在练习板上焊电阻，焊多功能信号发生器板和 LED 训练板；提及电容反接爆裂、焊盘损坏和贴片虚焊的排查。"],
            ["PCB 设计", "第 8 课", "从原理图到布局、布线、3D 预览；用两个 LED、两个 100 Ω 限流电阻、电池盒和 USB 接口做一块小电路板，并把人物线稿放进板面。"],
        ],
    )
    return (
        h2("project", "01", "中期项目 · 硬件组成")
        + '<p>EDA-RobotPro 的硬件由现成模块与扩展板组合而成。开源工程页面按功能把电路分为主控、音频、显示、电源和舵机几部分，适合作为新手教学与复刻案例。</p>'
        + project_table
        + h2("course", "02", "课程中的硬件线索")
        + '<p>除了中期项目的模块清单，此前的课程还留下了 3D 打印、电子焊接与 PCB 设计的实践线索：</p>'
        + course_table
        + h2("details", "03", "详细记录")
        + empty_block(
            "待补充",
            "后续可以在这里补充：",
            ["复刻材料与完整器件清单", "焊接、装配的过程照片与文件", "上电检查步骤与实测结果", "故障现象、处理过程与复盘"],
        )
    )


def software_prose() -> str:
    firmware_table = make_table(
        ["固件能力", "开源工程中的说明"],
        [
            ["小智 AI / LLM", "支持小智 AI 提供的大语言模型，进行自然语言理解与处理。"],
            ["MCP 协议", "支持 MCP 协议服务，LLM 可以通过 MCP 控制机器狗的动作。"],
            ["动作控制", "通过自然语言控制，无需手动设置词条，由 LLM 推理完成。"],
            ["自定义唤醒", "支持自定义名称唤醒机器狗，定制专属宠物。"],
        ],
    )
    course_table = make_table(
        ["阶段", "来源", "现有线索"],
        [
            ["创客工具", "第 1 课", "Git / Gitee 项目管理：把课程资料和自己的日志放进可管理的仓库。"],
            ["开发环境", "第 4 课", "在 Windows 上安装 WSL、Debian、编译器和编辑器，把第一个 C 程序跑起来。"],
            ["嵌入式设计", "第 6–7 课", "Arduino / ESP32-IDF 环境、GPIO、PWM、ADC；ESP32 WiFi、舵机 PWM 与 WiFi 舵机综合实验。"],
            ["中期项目", "第 9 课", "复刻 EDA-RobotPro：ESP32-S3 固件、小智 AI 对话、MCP 动作控制与 OLED 显示。"],
        ],
    )
    return (
        h2("firmware", "01", "中期项目 · 固件能力")
        + '<p>按照开源工程页面的“固件功能”说明，EDA-RobotPro 把小智 AI 的语言理解、MCP 工具调用与机器狗动作控制串在一起：</p>'
        + firmware_table
        + h2("course", "02", "课程中的软件线索")
        + '<p>从版本管理、C 语言开发环境到嵌入式 I/O、WiFi 与舵机控制，此前课程的内容为中期项目做了铺垫：</p>'
        + course_table
        + h2("code", "03", "代码与调试")
        + empty_block(
            "待补充",
            "这一部分用于记录代码、接线与调试过程，目前保留以下位置：",
            ["复刻使用的固件版本与烧录步骤", "小智 AI、WiFi 与 MCP 的配置说明", "OLED 显示与舵机动作的调试记录", "联调现象、修改过程与结果"],
        )
    )


def problems_prose() -> str:
    table = make_table(
        ["问题线索", "来源", "当前记录"],
        [
            ["电容反接爆裂", "第 5 课 · 电子焊接", "课程简介已提及；排查经过与结论待补充"],
            ["焊盘损坏", "第 5 课 · 电子焊接", "课程简介已提及；原因与处理待补充"],
            ["贴片虚焊", "第 5 课 · 电子焊接", "课程简介已提及；排查方法待补充"],
            ["打印过程中的问题", "第 3 课 · 3D 打印", "课程简介已提及；具体问题待补充"],
            ["EDA-RobotPro 复刻中的问题", "第 9 课 · 中期项目", "焊接、装配与联调中的具体问题待补充"],
        ],
    )
    return (
        h2("clues", "01", "已提及的问题线索")
        + '<p>课程中已提及的问题先建立索引；中期项目的复刻排障记录等后续资料补齐。</p>'
        + table
        + h2("method", "02", "复盘方式")
        + empty_block(
            "待补充",
            "每条问题整理时，可以固定回答下面几件事：",
            ["现象：看到了什么、在什么情况下出现", "原因：当时如何定位，最终确认了什么", "处理：改了哪里、怎样验证", "经验：下次如何更早发现或避免"],
        )
        + h2("todo", "03", "待办与改进")
        + empty_block("待补充", "尚未解决的问题、后续验证与改进计划会列在这里。")
    )


def resources_prose() -> str:
    rows = [
        ["创客协作", "Git / Gitee", "第 1 课"],
        ["三维建模", "Fusion 360", "第 2 课"],
        ["3D 打印", "拓竹打印机", "第 3 课"],
        ["C 语言工作坊", "Windows、WSL2、Debian、GCC、GDB、Make、Valgrind、Git", "第 4 课"],
        ["电子焊接", "焊接工具、练习板、信号发生器板、LED 训练板", "第 5 课"],
        ["嵌入式设计（上）", "Arduino、ESP32-IDF、GPIO、PWM、ADC、光敏电阻", "第 6 课"],
        ["嵌入式设计（下）", "ESP32、WiFi、舵机、PWM、串口调试", "第 7 课"],
        ["PCB 设计", "嘉立创EDA标准版、CR2032、LED 0805、100Ω 电阻、3D 预览", "第 8 课"],
        ["中期项目", "EDA-RobotPro、小智 AI、MCP、ESP32-S3、INMP441、MAX98357、SSD1306/SSD1315、SG90/MG90、14500 电池", "第 9 课"],
    ]
    table = make_table(["类别", "工具、平台或器件", "出现课程"], rows)
    return (
        h2("project", "01", "中期项目 · 开源工程")
        + '<p>中期项目复刻的对象是立创开源硬件平台公开的 EDA-RobotPro。下面是工程入口与来源说明：</p>'
        + source_card("../")
        + h2("c-guide", "02", "课程参考 · C 语言工作坊")
        + '<p>第 04 课的安装步骤、编译命令与 FAQ 来自 FABLAB SWJTU 公开在 Gitee 的学习指南，原始文档入口如下：</p>'
        + c_workshop_guide()
        + h2("pcb-guide", "03", "课程参考 · 个人头像电子徽章 PCB")
        + '<p>第 08 课的原理图、布局布线、DRC 与交件要求来自飞书上课操作单，原始文档入口如下：</p>'
        + pcb_guide_card()
        + h2("tools", "04", "课程工具索引")
        + '<p>下面的名称来自课程内容、开源工程页面、C 语言工作坊指南与 PCB 操作单，按学习环节整理成清单；除上方的开源工程与两份课程指南外，暂未补入其他外部链接。</p>'
        + table
        + h2("links", "05", "其他资料")
        + empty_block("待补充", "工具官网、数据手册、课程资料与参考文章的链接会继续整理在这里。")
        + h2("submit", "06", "提交与命名说明")
        + empty_block("待补充", "资料命名、提交入口与归档规则待补充。")
    )


def final_prose() -> str:
    day2_timeline = [
        (
            "打印阶段 · 3D 打印与结构检查",
            "3D 打印与结构检查",
            "打印齿轮等结构件；发现齿轮变形，先后约两版都出现类似情况。结果：齿轮需继续返工，机构开始成形。",
        ),
        (
            "随后 · 初步装配",
            "初步装配",
            "打印件与底座、臂体初步装配，机构“初具雏形”，准备通电测试。样机成形，进入电控测试。",
        ),
        (
            "测试中 · 电机突然停转",
            "电机突然停转",
            "电机原本能转，测试过程中突然停转；随后测不到电压，读数一直为 0，一度怀疑电机损坏。转入供电排查。",
        ),
        (
            "测试后 · 12V 供电排查",
            "12V 供电排查",
            "检查供电线路，发现 12V 电压线被扯断。确认是供电线断开，不是电机本体损坏。",
        ),
        (
            "装配中 · 十字螺丝滑丝",
            "十字螺丝滑丝",
            "一颗十字螺丝被拧成圆形，拆卸耗时约半小时。装配进度受影响。",
        ),
        (
            "继续装配 · 中臂与爪子的结构问题",
            "中臂与爪子的结构问题",
            "发现中臂和爪子有问题，继续返工调整；机构进入“雏形”状态。问题继续处理，向整机推进。",
        ),
        (
            "调试阶段 · 步进电机与舵机调试",
            "步进电机与舵机调试",
            "进行步进电机调试和舵机调试。形成最终成品。",
        ),
        (
            "14:18 · 最终成品留档",
            "最终成品留档",
            "拍摄整机与手机端界面照片，作为最终成品记录。",
        ),
    ]
    day2_timeline_html = "".join(
        f'<li><span class="when">{esc(when)}</span><h3>{esc(title)}</h3><p>{esc(body)}</p></li>'
        for when, title, body in day2_timeline
    )
    day2_power_table = make_table(
        ["检查环节", "现场情况", "判断"],
        [
            ["初始状态", "电机原本能转动。", "电机与驱动原本处于可工作状态。"],
            ["测试过程", "电机突然停转。", "先怀疑电机、驱动或控制程序。"],
            ["电压测量", "读数持续为 0。", "供电中断的可能性升高。"],
            ["线路检查", "发现 12V 供电线被扯断。", "锁定为供电线故障。"],
            ["处理结果", "排除电机本体损坏，继续整机调试。", "不是电机烧坏。"],
        ],
    )
    day2_outputs_table = make_table(
        ["类别", "产出与记录", "状态"],
        [
            ["结构返工", "齿轮约两版变形；中臂与夹爪问题；最终结构用于整机。", "已完成并留档"],
            ["装配", "十字螺丝滑丝，拆卸约半小时；整机装配完成。", "已完成"],
            ["电控", "电机停转、电压 0V，定位为 12V 线被扯断；完成步进/舵机调试。", "已完成调试"],
            ["最终成品", "整机与手机端界面；14:18 成品照片。", "已留档"],
        ],
    )
    day2_next_table = make_table(
        ["方向", "具体事项", "检查点"],
        [
            ["线缆与供电", "固定 12V 供电线和舵机线束，做应力释放；通电前复测电压。", "通电测试不因扯线中断。"],
            ["结构与紧固", "更换滑丝螺丝；复查中臂、夹爪与齿轮啮合；备份易损打印件。", "紧固可靠，动作顺畅。"],
            ["结构打印", "记录齿轮打印参数、尺寸与两版差异，确认变形原因。", "参数可追溯，后续可复现。"],
            ["演示与验证", "用最终成品完成一次完整动作演示并录像；连续通电检查电机与舵机。", "演示流程稳定，无过热或断电。"],
            ["文档", "把最终成品图、本日志、代码与参数补入 HTMLLog；归档最终版本。", "资料完整可追溯。"],
        ],
    )
    day1_timeline = [
        (
            "09:50 起 · 建模与打印准备",
            "核对夹爪、齿轮与连杆模型，切片送打",
            "核对夹爪、齿轮与连杆模型，完成切片后送打；开始首件打印验证。",
        ),
        (
            "随后 · 打印异常排查",
            "两间教室、两种打印机交叉测试",
            "尝试 3MF → STL，核对打印机型与耗材，同时排除设备占用、故障及小件翘边等干扰；最终发现源文件缺少修改权限。",
        ),
        (
            "确认权限后 · 权限修复与首件打印",
            "恢复修改权限，重新打印",
            "修复文件修改权限后重新打印；首件打印成功，夹爪与连杆成形。",
        ),
        (
            "打印完成后 · 结构检查与夹爪装配",
            "清理检查打印件，完成夹爪装配",
            "完成夹爪装配，并确认 3 路舵机可以正常动作；随后转入步进电机调试。",
        ),
        (
            "约 19:17–20:27 · 供电与驱动排查",
            "实测 5V 时电机端仅 0.xV，核对型号后改用 12V",
            "核对步进电机型号及 12V 供电要求，改用 12V 并更换驱动后继续测试；供电体系已调整，步进电机仍不转动。",
        ),
        (
            "约 20:27–21:19 · 现场联调",
            "老师协助查线，更换两根线并修改控制代码",
            "上电后电机短时动作又停止，驱动板芯片发烫、电机不烫；问题范围收敛到电机本体。",
        ),
        (
            "约 21:19–21:30 · 替换验证与收尾",
            "更换同型号步进电机并重新上电",
            "更换同型号步进电机后正常转动；整理参数、照片与排查记录，当日调试闭环。",
        ),
    ]
    day1_timeline_html = "".join(
        f'<li><span class="when">{esc(when)}</span><h3>{esc(title)}</h3><p>{esc(body)}</p></li>'
        for when, title, body in day1_timeline
    )
    day1_print_table = make_table(
        ["顺序", "排查项", "操作", "观察到的情况", "判断"],
        [
            ["1", "文件格式", "将 3MF 转为 STL 后重试。", "仍无法打印。", "不是文件格式问题。"],
            ["2", "打印参数", "核对切片参数与打印机型选择。", "未发现明显设置错误，仍打印失败。", "不是机型选择问题。"],
            ["3", "耗材", "核对并调整耗材设置。", "调整后仍未解决。", "不是耗材问题。"],
            ["4", "设备状态", "换另一间教室、另一种打印机；观察设备与打印过程。", "多台打印机被占用或存在故障，小尺寸件容易翘边。", "设备因素增加了排查难度，但不是本次无法开始打印的直接原因。"],
            ["5", "文件权限", "检查源文件是否具备修改权限。", "文件缺少修改权限。", "定位到直接原因。"],
        ],
    )
    day1_motor_table = make_table(
        ["项目", "记录"],
        [
            ["型号", "NEMA17HS4023S（42BYGH23-A-21DH）"],
            ["供电", "12 V DC"],
            ["额定电流", "1.0 A"],
            ["相电阻 / 静力矩", "3.6 Ω/相；0.13 N·m"],
            ["机身与出轴", "机身 23 mm；出轴 5 mm（D 轴 4.5 mm）"],
        ],
    )
    day1_process_table = make_table(
        ["环节", "操作", "观察", "判断"],
        [
            ["供电", "5V 供电时实测电机端电压；随后改用 12V。", "电机端仅 0.xV；改用 12V 后仍不转。", "供电与电机规格不匹配，需修正，但不是全部原因。"],
            ["驱动", "更换驱动后测试。", "仍不转动。", "更换驱动未解决问题。"],
            ["接线", "请老师协助查线，更换两根线。", "上电后短时动作，随后停止；驱动板芯片发烫，电机不烫。", "接线有改善，仍不能持续运行，并出现发热风险。"],
            ["代码", "因代码阅读有困难，请老师协助修改。", "重新调试后仍不转。", "软件修改未恢复转动。"],
            ["本体", "更换同型号步进电机。", "正常转动。", "原步进电机本体异常。"],
        ],
    )
    day1_outputs_table = make_table(
        ["类别", "产出", "状态"],
        [
            ["结构模型", "夹爪、齿轮与连杆的 3D 模型。", "已完成"],
            ["结构实物", "首件 3D 打印完成，完成夹爪装配。", "已完成"],
            ["电控", "3 路舵机动作确认；更换步进电机后正常转动。", "单机构验证通过"],
            ["问题定位", "文件修改权限问题；原步进电机本体异常。", "已定位"],
            ["整机验证", "多关节联动、零位/限位、负载与连续运行。", "待开展"],
        ],
    )
    day1_next_table = make_table(
        ["方向", "具体事项", "验收标准"],
        [
            ["代码", "整理并注释老师修改的驱动代码，备份可运行版本；核对脉冲、方向、使能等控制逻辑。", "能独立说明并复现当前参数。"],
            ["结构", "检查连杆、齿轮啮合、紧固件与打印件翘边；视情况重打易损件。", "各关节手动转动顺畅，无明显干涉。"],
            ["整机联调", "进行 3 路舵机与步进电机的联合动作测试，确认零位、方向和限位。", "联动动作正确，连续运行无过热、无掉步、无复位。"],
            ["电源与温升", "在 12V 供电下复测电流、驱动芯片与电机温升，完善限流与散热。", "温升稳定，无过热。"],
            ["文档", "将本日志、照片与参数补入 HTMLLog；后续每日沿用“日期/时段—目标—过程—问题—结果—下一步”结构。", "页面更新，记录可追溯。"],
        ],
    )
    return (
        h2("overview", "01", "项目速览")
        + '<p>“芯智臂”是本日志所属的期末项目，一件由 3D 打印结构件、舵机与步进电机构成的机械臂。两天的项目日志记录了它从首件打印走到最终成品的过程：12 月 19 日完成夹爪首件打印与装配，并排查文件权限与步进电机；12 月 20 日进行结构返工、供电排查与最终调试，在 14:18 留下整机与手机端界面的成品照片。</p>'
        + '<div class="fact-row">'
        + '<div class="fact"><span>记录日期</span><b>2026.12.19—12.20</b></div>'
        + '<div class="fact"><span>最新留档</span><b>2026.12.20 14:18</b></div>'
        + '<div class="fact"><span>记录主体</span><b>芯智臂项目组</b></div>'
        + '<div class="fact"><span>当前状态</span><b>最终成品已留档</b></div>'
        + '</div>'
        + '<div class="info-grid">'
        + '<article class="info-tile"><span class="info-tile__k">FINAL / 最终成品</span><h3>12 月 20 日 14:18 留档</h3><p>完成步进电机与舵机调试后，整机成型；手机端界面与整机一同入镜，作为最终成品记录。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">REWORK / 结构返工</span><h3>齿轮、中臂与夹爪的问题</h3><p>齿轮先后约两版变形，中臂与爪子也在装配中暴露问题；继续返工调整后用于整机。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">POWER / 供电排查</span><h3>0V，不是电机烧坏</h3><p>原本能转的电机突然停转，电压读数持续为 0；检查线路后发现 12V 供电线被扯断。</p></article>'
        + '<article class="info-tile"><span class="info-tile__k">ASSEMBLY / 装配插曲</span><h3>一颗十字螺丝耗时半小时</h3><p>螺丝被拧成圆形、失去着力点；工具匹配、预紧力与备用螺丝需要在收尾时规范。</p></article>'
        + '</div>'
        + '<p class="muted">本档案对应课程日志：<a href="../course/10.html">第 10 课 · 期末项目 →</a>。第一天记录的时间说明、问题细节和当时计划保留在后半部分，方便对照两天的变化。</p>'
        + h2("final-result", "02", "最终成品 · 2026-12-20 14:18")
        + '<p>完成步进电机和舵机调试后，整机形成最终成品。照片拍摄于 2026 年 12 月 20 日 14:18，作为项目最终版留档：画面中可见白色底座、中臂、夹爪、3 路蓝色舵机和手机端界面，舵机线束沿臂体引出。</p>'
        + '<figure class="repo-shot">'
        + '<a href="../assets/img/final/xinzhibi-final.jpg" target="_blank" rel="noopener noreferrer" title="查看芯智臂最终成品原图">'
        + '<img src="../assets/img/final/xinzhibi-final.jpg" alt="芯智臂最终成品（2026-12-20 14:18）：白色底座、中臂、夹爪、3 路蓝色舵机、手机端界面与连接线束。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">FINAL · 12.20</span><span>图 2　芯智臂最终成品（2026-12-20 14:18）· 来自《芯智臂工作日志_2026-12-20》</span></figcaption>'
        + '</figure>'
        + h2("day2-process", "03", "第二天工作日志 · 2026-12-20")
        + '<p>下表按原始记录中“3D 打印—初具雏形—电机测试—拆螺丝—中臂与爪子—步进电机—舵机”的顺序整理。原始第二天文档没有注明当日开始和结束时刻，因此只保留事件锚点；14:18 是最终成品照片的时间。</p>'
        + f'<ol class="timeline">{day2_timeline_html}</ol>'
        + '<p class="muted">时间说明：本表未补写原始记录中没有的起止时刻；“14:18”为最终成品照片上的时间。原记录中的问题细节有限，具体原因与修复参数见后文各节说明。</p>'
        + h2("day2-issues", "04", "第二天问题记录 · 结构返工与供电排查")
        + '<h3>问题记录 01 · 结构件返工与装配</h3>'
        + '<figure class="repo-shot">'
        + '<a href="../assets/img/final/xinzhibi-print.jpg" target="_blank" rel="noopener noreferrer" title="查看 3D 打印现场原图">'
        + '<img src="../assets/img/final/xinzhibi-print.jpg" alt="芯智臂 3D 打印现场：白色打印机喷头正在打印平台上的白色结构件。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">FIG. 03</span><span>图 1　3D 打印现场 · 来自《芯智臂工作日志_2026-12-20》</span></figcaption>'
        + '</figure>'
        + '<p><strong>齿轮变形。</strong>3D 打印阶段，齿轮出现变形，先后约两版都出现类似情况。齿轮是夹爪传动的关键件，变形会影响啮合与动作一致性，因此需要继续检查和返工。原始记录只保留了“约两版”的现场判断，没有写明具体变形尺寸、打印参数和最终修复方法。</p>'
        + '<p><strong>中臂与夹爪问题。</strong>装配过程中又发现中臂和爪子有问题，具体表现原始记录没有展开。此后机构先进入“雏形”，再继续到最终成品，说明这些问题在后续调整中被处理，没有阻断整机完成。</p>'
        + '<p><strong>十字螺丝滑丝。</strong>一颗十字螺丝在装配中被拧成圆形，失去正常着力点，拆卸前后耗时约半小时。这一问题没有改变最终结构方案，但明显拖慢了装配进度；工具批头匹配、预紧力和备用螺丝需要在收尾时规范。</p>'
        + '<h3>问题记录 02 · 电机停转与 12V 供电线断开</h3>'
        + '<p><strong>现象。</strong>步进电机原本能转；在一次通电测试中，电机突然停转，随后电压测不出来，读数一直为 0。由于此前电机运行正常，现场一度认为电机损坏，组员情绪非常紧张。</p>'
        + '<p><strong>排查过程。</strong></p>'
        + day2_power_table
        + '<p><strong>结论与风险提示。</strong>电机停转的原因是 12V 供电线被扯断，而不是电机烧坏。0V 读数是一个供电侧信号：应先查供电电压、线缆和接头，再决定是否更换电机。最终成品重新组成后，仍需做线缆固定与应力释放，避免测试或演示过程中再次扯断；在未确认线缆安全前，不宜长时间通电。</p>'
        + empty_block("风险提示", "最终成品重新组成后，仍需固定 12V 供电线与舵机线束并做应力释放，避免测试或演示时再次扯断；在未确认线缆安全前，不宜长时间通电。", warm=True)
        + h2("day2-outputs", "05", "第二天产出与收尾计划")
        + '<h3>第二天产出</h3>'
        + day2_outputs_table
        + '<h3>收尾与下一步</h3>'
        + day2_next_table
        + h2("day2-review", "06", "第二天复盘与经验")
        + '<ul>'
        + '<li><strong>0V 不是电机损坏的直接证据。</strong>电机原本能转，测试中停转且电压读数一直为 0，最终确认是 12V 线被扯断；在检查供电、线缆和接头之前，不应急着判定电机烧坏。</li>'
        + '<li><strong>重复出现的打印缺陷要从源头排查。</strong>齿轮约两版都变形，只靠重打难以收敛；应补做尺寸测量、参数记录与切片/材料核对。原始记录没有留下这些参数，收尾时需要补齐。</li>'
        + '<li><strong>小零件也会拖慢总装。</strong>十字螺丝拧成圆形后，单颗螺丝的拆卸耗时约半小时；工具规格、扭矩和备件要提前准备。</li>'
        + '<li><strong>线缆管理是整机可靠性的一部分。</strong>12V 线被扯断说明测试过程中的走线需要固定和应力释放，尤其是需要反复搬动、插拔的样机。</li>'
        + '<li><strong>结构问题要边装边查。</strong>中臂和夹爪在装配阶段才暴露，提示后续应在小总成阶段先试装和测试，再进入整机装配。</li>'
        + '</ul>'
        + h2("day1-process", "07", "第一天工作日志 · 2026-12-19")
        + '<p>第一天从 09:50 工作到 21:30，共 11 小时 40 分。以下按工作日志记录的实际先后顺序整理；能从原始记录中确认的时刻写成具体时间，其余阶段保留先后关系。</p>'
        + f'<ol class="timeline">{day1_timeline_html}</ol>'
        + '<p class="muted">时间说明：09:50、21:30 为当日记录起止时间；19:17、20:27 来自群聊记录；20:51–21:19 为现场照片拍摄时间。中段工序未逐分钟留痕，按实际先后顺序记述。</p>'
        + h2("day1-issues", "08", "第一天问题记录 · 3D 打印与步进电机")
        + '<h3>问题记录 01 · 3D 打印无法开始</h3>'
        + '<p><strong>现象。</strong>模型切片后无法正常打印，前后在两间教室的两种打印机上都没有成功。最初怀疑文件格式、打印机型或耗材选择，排查在这些方向上来回进行了多轮；现场还遇到多台打印机被占用或故障、小尺寸件容易翘边等干扰。</p>'
        + '<p><strong>排查过程。</strong></p>'
        + day1_print_table
        + '<p><strong>处理与结论。</strong>最终确认不是模型格式、打印机型或耗材问题，而是源文件没有修改权限。恢复文件的修改权限后，第一件结构件打印成功。后续在打印前应把“文件可写、参数可保存”列入检查项；多台设备同时失败时，也要尽早回到源文件本身找原因。</p>'
        + '<h3>问题记录 02 · 步进电机不转</h3>'
        + '<p><strong>现象。</strong>上电后，3 路舵机均能正常动作，步进电机完全不转。最初怀疑控制程序、供电或驱动模块，随后按“供电—驱动—接线—代码—本体”的顺序逐项排查。</p>'
        + '<p><strong>电机参数核对。</strong></p>'
        + day1_motor_table
        + '<figure class="repo-shot repo-shot--narrow">'
        + '<a href="../assets/img/final/xinzhibi-motor-spec.jpg" target="_blank" rel="noopener noreferrer" title="查看步进电机参数图原图">'
        + '<img src="../assets/img/final/xinzhibi-motor-spec.jpg" alt="步进电机参数图：型号 NEMA17HS4023S（42BYGH23-A-21DH），机身 23 mm，出轴 5 mm，D 轴 4.5 mm，静力矩 0.13 N·m，额定电流 1.0 A，电阻 3.6 Ω/相。" loading="lazy">'
        + '<span class="repo-shot__zoom">查看原图 ↗</span></a>'
        + '<figcaption><span class="repo-shot__k">MOTOR SPEC</span><span>文档配图：NEMA17HS4023S（42BYGH23-A-21DH）参数与尺寸图</span></figcaption>'
        + '</figure>'
        + '<p><strong>排查过程。</strong></p>'
        + day1_process_table
        + '<p><strong>结论与风险提示。</strong>更换同型号步进电机后立即正常转动，说明导致完全不转的主要原因是原步进电机本体异常。过程中发现的 5V 供电不足、接线与控制代码问题均已调整，但单独调整这些环节都未能恢复转动。</p>'
        + empty_block("风险提示", "驱动板芯片曾明显发烫，是否存在损伤、长时间运行是否稳定仍需复测；在原因未查清前，不应长时间通电。", warm=True)
        + h2("day1-outputs", "09", "第一天产出与现场影像")
        + '<h3>第一天产出</h3>'
        + day1_outputs_table
        + '<h3>第一天的下一步计划</h3>'
        + day1_next_table
        + '<p class="muted">以上为 12 月 19 日日志记录的当时计划；部分事项已在第二天继续推进，最新收尾事项见“收尾与下一步”。</p>'
        + '<h3>第一天现场影像</h3>'
        + '<p>下面三张照片来自第一天的原始文档配图：实验台上的结构件与接线、约 21:00 的现场联调，以及约 21:19 的调试台。图片自带的时间水印与工作日志中的照片时间记录相对应。</p>'
        + final_photo_gallery("../")
        + h2("record-notes", "10", "资料与记录说明")
        + '<p class="muted">本页依据《我们要做的东西：机械臂“芯智臂”》、《芯智臂工作日志_2026-12-19》与《芯智臂工作日志_2026-12-20》整理，记录主体为芯智臂项目组。三份资料分别保留了原始线索、第一天和第二天的工作过程；2026-12-20 的日志把最终成品照片时间明确记为 14:18。</p>'
        + '<p class="muted">第一天记录起止 09:50—21:30，19:17、20:27 来自群聊记录，20:51–21:19 来自现场照片；第二天原始文档没有注明起止时刻，因此只保留事件锚点。第一天日志中的“待开展 / 下一步计划”是 12 月 19 日当时的状态；部分事项已在第二天推进，最终状态以两天的记录、最终成品和“收尾与下一步”为准。</p>'
    )


def gallery_prose() -> str:
    shots = [
        ("图 01 · 待补充", "课程现场"),
        ("图 02 · 待补充", "3D 设计与打印"),
        ("图 03 · 待补充", "电子焊接与 PCB"),
        ("图 04 · 待补充", "嵌入式与调试"),
    ]
    boxes = "".join(
        f'<figure class="shot"><div class="shot__box">{label}</div><figcaption>{caption}</figcaption></figure>'
        for label, caption in shots
    )
    return (
        h2("project-photos", "01", "中期项目 · 复刻实物")
        + '<p>两张实物照片记录了 EDA-RobotPro 复刻板的装配状态：电路板与透明结构件叠合，双节 14500 电池、舵机、排线、显示转接板与扬声器清晰可见。</p>'
        + build_gallery("../")
        + h2("final-photos", "02", "期末项目 · 芯智臂成品与现场")
        + '<p>从 12 月 20 日的 3D 打印现场与 14:18 最终成品，到第一天的结构件、接线联调与调试台，照片均来自期末项目工作日志。完整的过程、问题与收尾计划见 <a href="final.html">期末创新项目档案 →</a></p>'
        + final_photo_gallery("../", include_day2=True)
        + h2("course-photos", "03", "课程影像 · 待整理")
        + '<p>其余课程现场与制作过程照片，继续保留位置，等素材补齐后替换占位块。</p>'
        + f'<div class="shots">{boxes}</div>'
        + empty_block("待整理", "素材补齐后，会在这里标注日期、说明与对应课程链接。")
    )


def build() -> list[Path]:
    outputs: list[Path] = []

    def write(rel: str, content: str) -> None:
        path = ROOT / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")
        outputs.append(path)

    write("index.html", home_page())
    write("course/index.html", course_index_page())
    for i, course in enumerate(COURSES):
        write(f"course/{course['id']}.html", course_page(i))

    write("sections/index.html", sections_index_page())
    details = {
        "about.html": (
            f"作者、课程背景，以及这本日志的两个部分如何配合使用。",
            [AUTHOR, SEMESTER, f"{N_COURSES} 课 + 8 板块"],
            about_prose,
        ),
        "project.html": (
            "复刻 EDA-RobotPro AI 智能机器狗 —— 从开源工程到手中的一台实物。",
            ["中期项目", "开源工程复刻", "ESP32-S3", "小智 AI", "MCP", "GPL 3.0"],
            project_prose,
        ),
        "hardware.html": (
            "EDA-RobotPro 的硬件组成，以及 3D 打印、电子焊接与 PCB 设计中的课程线索。",
            ["ESP32-S3", "INMP441", "MAX98357", "SG90 / MG90", "双节 14500"],
            hardware_prose,
        ),
        "software.html": (
            "从 C 语言开发环境到嵌入式控制，再到小智 AI 与 MCP 的语音动作链路。",
            ["小智 AI", "MCP", "ESP32-S3", "C 语言", "ESP32", "WiFi"],
            software_prose,
        ),
        "problems.html": (
            "把遇到的问题、当时的判断与处理办法留在这里；目前先整理已提及的线索。",
            ["问题索引", "待补充", "复盘"],
            problems_prose,
        ),
        "resources.html": (
            "中期项目的开源工程入口，以及课程中已经出现的工具、平台与器件索引。",
            ["开源工程", "小智 AI", "MCP", "GPL 3.0"],
            resources_prose,
        ),
        "final.html": (
            "芯智臂：从首件打印、结构返工与供电排查，到 2026-12-20 14:18 最终成品留档。",
            ["芯智臂", "机械臂", "最终成品", "3D 打印", "步进电机", "2026.12.20"],
            final_prose,
        ),
        "gallery.html": (
            "中期 EDA-RobotPro 与期末“芯智臂”的实物、现场照片，以及后续补充的课程影像。",
            ["中期项目", "芯智臂", "复刻实物", "工作日志"],
            gallery_prose,
        ),
    }
    for sec in SECTIONS:
        lede, chips, prose_fn = details[sec["file"]]
        write(f"sections/{sec['file']}", section_page(sec, lede, chips, prose_fn()))

    return outputs


if __name__ == "__main__":
    written = build()
    print(f"Generated {len(written)} HTML pages in {ROOT}")
    for path in written:
        print(" -", path.relative_to(ROOT).as_posix())
