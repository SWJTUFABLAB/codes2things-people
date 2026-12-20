#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
把 tools/base.html + tools/pages/*.html 组装成 html/ 下的静态站点。

用法：
    python tools/build.py

改页面内容只需要改 tools/pages/ 里的片段，改公共头尾只需要改 tools/base.html，
然后重新运行本脚本。
"""
from pathlib import Path
import re
import sys

try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
except Exception:
    pass

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "tools"
OUT = ROOT / "html"

PAGES = [
    ("index", "index.html", "Likai · HTMLLog ｜ 从代码到实物 学习日志",
     "从代码到实物课程的个人学习日志：每周一页，记录 3D 设计、3D 打印、电子焊接、嵌入式计算、PCB、中期与期末项目的制作过程。",
     "HOME"),
    ("about", "about.html", "0 · 关于我 ｜ Likai · HTMLLog",
     "个人简介：我是谁、我参与的团队，以及为什么选这门课。", ""),
    ("maker", "maker.html", "1 · 什么是创客 ｜ Likai · HTMLLog",
     "从 Maker Movement 到 Fab Lab，我对“创客”这个概念的理解和本周的动手练习。", ""),
    ("git", "git.html", "2 · Git 项目管理 ｜ Likai · HTMLLog",
     "用 Git 管自己的代码：工作区、暂存区、版本库，以及第一次团队协作的踩坑记录。", ""),
    ("3d-design", "3d-design.html", "3 · 3D 设计 ｜ Likai · HTMLLog",
     "从二维草图到三维实体：约束、参数化建模、倒角与公差，以及导出 STL 的过程。", ""),
    ("3d-printing", "3d-printing.html", "4 · 3D 打印 ｜ Likai · HTMLLog",
     "切片参数怎么选、首层为什么重要、翘边和拉丝怎么救，以及打印失败后的复盘。", ""),
    ("soldering", "soldering.html", "5 · 电子焊接 ｜ Likai · HTMLLog",
     "电烙铁、助焊剂、焊锡丝的正确用法，通孔与贴片的区别，虚焊和连锡的排查方法。", ""),
    ("embedded", "embedded.html", "6 · 嵌入式计算 ｜ Likai · HTMLLog",
     "让芯片真正动起来：GPIO、ADC、I2C、PWM，以及光控步进电机小项目的调试记录。", ""),
    ("midterm", "midterm.html", "7 · 中期项目：见光就转的装置 ｜ Likai · HTMLLog",
     "中期创客项目：光敏电阻判断明暗，ESP32-S2 驱动 DRV8825，42 步进电机转 90°，记录团队、制作过程、遇到的问题与成果。", "MID"),
    ("pcb", "pcb.html", "8 · PCB 设计 ｜ Likai · HTMLLog",
     "从原理图到打样：封装、布局、布线、DRC、Gerber 导出和焊接验证。", ""),
    ("laser-cutting", "laser-cutting.html", "9 · 激光切割 ｜ Likai · HTMLLog",
     "矢量图、DXF 导出、切割参数与 45×45 mm 徽章的拼装记录。", ""),
    ("design-thinking", "design-thinking.html", "10 · 设计思维 ｜ Likai · HTMLLog",
     "双钻模型：同理心、定义问题、发散构思、原型与测试，以及它如何改变我的项目。", ""),
    ("final-project", "final-project.html", "11 · 期末项目：MSL 暴露计时保管箱 ｜ Likai · HTMLLog",
     "期末创新项目：用 ESP32-S3、OLED、限位开关和继电器做的 MSL 暴露计时保管箱，记录创意、系统组成、遇到的问题、解决过程与验收合影。", "FINAL"),
    ("bom", "bom.html", "附录 · 物料清单 ｜ Likai · HTMLLog",
     "中期与期末两套装置的物料、耗材和工具清单：器件、规格、数量与用途。", ""),
    ("issues", "issues.html", "附录 · 问题日志 ｜ Likai · HTMLLog",
     "这一学期真正卡住的问题：Git、3D 打印、焊接、嵌入式、PCB、激光切割与网站，逐条记录现象、原因、解决和教训。", ""),
]

def build():
    base = (TOOLS / "base.html").read_text(encoding="utf-8")
    OUT.mkdir(exist_ok=True)
    built = []
    for key, out_name, title, desc, active in PAGES:
        part_path = TOOLS / "pages" / f"{key}.html"
        if not part_path.exists():
            print(f"  ! 缺少片段 {part_path}")
            continue
        body = part_path.read_text(encoding="utf-8")
        page = (base
                .replace("{{TITLE}}", title)
                .replace("{{DESC}}", desc)
                .replace("{{BODY}}", body.rstrip() + "\n"))
        for flag in ("HOME", "MID", "FINAL"):
            page = page.replace("{{" + flag + "}}", 'aria-current="page"' if flag == active else "")
        leftover = re.findall(r"\{\{[A-Z_]+\}\}", page)
        if leftover:
            print(f"  ! {out_name} 还有未替换的占位符: {leftover}")
        (OUT / out_name).write_text(page, encoding="utf-8")
        built.append(out_name)

    (ROOT / "index.html").write_text(REDIRECT, encoding="utf-8")
    print(f"✓ 已生成 {len(built)} 个页面 -> {OUT}")
    return built


REDIRECT = """<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Likai · HTMLLog</title>
<meta name="description" content="从代码到实物课程的个人学习日志，正在跳转…">
<link rel="canonical" href="html/index.html">
<meta http-equiv="refresh" content="0; url=html/index.html">
<style>
  html,body{height:100%;margin:0}
  body{display:grid;place-items:center;background:#f7f5ef;color:#171a17;
       font-family:-apple-system,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif}
  a{color:#0f6b5c;font-size:15px;text-decoration:none;border-bottom:1px solid currentColor;padding-bottom:2px}
  p{font-size:13px;color:#6f7469;margin-top:18px}
  .box{text-align:center}
</style>
</head>
<body>
  <div class="box">
    <a href="html/index.html">正在进入学习日志 →</a>
    <p>如果没有自动跳转，请点击上面的链接。</p>
  </div>
</body>
</html>
"""


if __name__ == "__main__":
    sys.exit(0 if build() else 1)
