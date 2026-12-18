#!/usr/bin/env python3
"""把渲染图、扫描测试图和说明图整理到网站 assets 目录。"""

from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "img"
(OUT / "final").mkdir(parents=True, exist_ok=True)
(OUT / "midterm").mkdir(parents=True, exist_ok=True)
(OUT / "course").mkdir(parents=True, exist_ok=True)

FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"
FONT_REG = r"C:\Windows\Fonts\msyh.ttc"


def save_resized(src: Path, dst: Path, width=1200):
    with Image.open(src) as im:
        im = im.convert("RGB")
        if im.width > width:
            im = im.resize((width, round(im.height * width / im.width)), Image.LANCZOS)
        dst.parent.mkdir(parents=True, exist_ok=True)
        im.save(dst, quality=91, optimize=True)
    print("wrote", dst)


def make_compare():
    before = Image.open(ROOT / "software" / "samples" / "03-shadow.jpg").convert("RGB")
    after = Image.open(ROOT / "software" / "samples" / "output" / "03-shadow_scan.jpg").convert("RGB")
    before = ImageOps.contain(before, (720, 880), Image.LANCZOS)
    after = ImageOps.contain(after, (680, 880), Image.LANCZOS)
    W, H = 1800, 1100
    bg = (242, 236, 223)
    canvas = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(canvas)
    d.text((70, 54), "原始照片", font=ImageFont.truetype(FONT_BOLD, 34), fill=(26, 25, 22))
    d.text((70, 101), "合成测试图：桌面、透视、阴影", font=ImageFont.truetype(FONT_REG, 22), fill=(110, 104, 92))
    d.text((960, 54), "脚本输出", font=ImageFont.truetype(FONT_BOLD, 34), fill=(26, 25, 22))
    d.text((960, 101), "A4 · 300 dpi · 拉正 / 去阴影 / 提亮", font=ImageFont.truetype(FONT_REG, 22), fill=(110, 104, 92))
    d.line([(70, 150), (W - 70, 150)], fill=(26, 25, 22), width=2)
    # 面板
    canvas.paste(before, (70 + (720 - before.width) // 2, 180 + (880 - before.height) // 2))
    canvas.paste(after, (960 + (680 - after.width) // 2, 180 + (880 - after.height) // 2))
    d.rectangle([(70, 180), (790, 1060)], outline=(180, 170, 153), width=1)
    d.rectangle([(960, 180), (1640, 1060)], outline=(180, 170, 153), width=1)
    d.text((70, 1072), "合成样例 · 真实纸张照片仍待补测", font=ImageFont.truetype(FONT_REG, 18), fill=(130, 123, 110))
    path = OUT / "final" / "scan-compare.jpg"
    canvas.save(path, quality=92, optimize=True)
    print("wrote", path)


def main():
    # 渲染图
    for name in ("hero", "inuse", "clamp", "phone-mount", "exploded"):
        save_resized(ROOT / "hardware" / "renders" / f"{name}.jpg",
                     OUT / "final" / f"{name}.jpg", width=1400)
    # 软件测试图（网站只放缩小的版本，完整文件仍在 software/samples/output）
    save_resized(ROOT / "software" / "samples" / "03-shadow.jpg",
                 OUT / "final" / "scan-before.jpg", width=1200)
    save_resized(ROOT / "software" / "samples" / "output" / "03-shadow_scan.jpg",
                 OUT / "final" / "scan-after.jpg", width=1200)
    save_resized(ROOT / "software" / "samples" / "output" / "03-shadow_scan_debug.jpg",
                 OUT / "final" / "scan-debug.jpg", width=1200)
    make_compare()


if __name__ == "__main__":
    main()
