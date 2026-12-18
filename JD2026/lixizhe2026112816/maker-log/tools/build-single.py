# -*- coding: utf-8 -*-
"""把整个网站打包成一个「单文件 HTML」。

用途：把一个文件直接发到手机 / 微信 / 网盘，点开就能看，不用带 assets 和 images 文件夹。
用法：在项目根目录运行
      python tools/build-single.py
输出：项目根目录下的「造物日志-单文件版.html」

说明：
  1. CSS 和 JS 会被写进文件里（包括首页、十篇日志的切换）；
  2. images/ 和 assets/img/ 里的图片会被压缩后转成 base64 写进文件里（原图不动）；
  3. 如果电脑上没装 Pillow，就按原图直接嵌入（文件会大很多，但能用）。
"""

import base64
import io
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent

# 手机打开速度的关键：内嵌图别太大。
MAX_SIDE = 1100
JPEG_QUALITY = 78

html = (ROOT / "index.html").read_text(encoding="utf-8")
css = (ROOT / "assets/css/style.css").read_text(encoding="utf-8")
entries = (ROOT / "assets/js/entries.js").read_text(encoding="utf-8")
main = (ROOT / "assets/js/main.js").read_text(encoding="utf-8")

banner = "<!-- 由 tools/build-single.py 自动生成：修改请改 index.html / assets 后重新打包 -->\n"

html = html.replace(
    '<link rel="stylesheet" href="assets/css/style.css" />',
    "<style>\n" + css + "\n</style>",
)
html = html.replace(
    '<script src="assets/js/entries.js"></script>',
    "<script>window.SINGLE_FILE = true;</script>\n<script>\n" + entries + "\n</script>",
)
html = html.replace(
    '<script src="assets/js/main.js"></script>',
    "<script>\n" + main + "\n</script>",
).replace("<!DOCTYPE html>", "<!DOCTYPE html>\n" + banner, 1)

try:
    from PIL import Image, ImageOps
    HAVE_PIL = True
except ImportError:
    HAVE_PIL = False

MIME = {
    ".jpg": "image/jpeg",
    ".jpeg": "image/jpeg",
    ".png": "image/png",
    ".webp": "image/webp",
    ".gif": "image/gif",
}


def data_uri(path):
    raw = path.read_bytes()
    ext = path.suffix.lower()
    out = raw
    mime = MIME.get(ext, "application/octet-stream")

    if HAVE_PIL and ext in MIME:
        try:
            img = Image.open(io.BytesIO(raw))
            img = ImageOps.exif_transpose(img)  # 手机照片的转向信息
            if img.mode not in ("RGB", "L", "RGBA", "P"):
                img = img.convert("RGB")

            w, h = img.size
            long_side = max(w, h)
            if long_side > MAX_SIDE:
                ratio = MAX_SIDE / long_side
                img = img.resize((max(1, round(w * ratio)), max(1, round(h * ratio))), Image.LANCZOS)

            buf = io.BytesIO()
            if img.mode in ("RGBA", "LA"):
                img.save(buf, format="PNG", optimize=True)
                mime = "image/png"
            else:
                img.convert("RGB").save(
                    buf, format="JPEG", quality=JPEG_QUALITY, optimize=True, progressive=True
                )
                mime = "image/jpeg"
            candidate = buf.getvalue()
            if len(candidate) < len(raw):
                out = candidate
        except Exception:
            out = raw

    return "data:%s;base64,%s" % (mime, base64.b64encode(out).decode("ascii"))


embedded = []


def embed(m):
    name = m.group(1)
    path = ROOT / "images" / name
    if not path.is_file():
        return m.group(0)
    embedded.append(name)
    return data_uri(path)


# 1. 日志里的照片
html = re.sub(r"images/([A-Za-z0-9._\-]+\.(?:jpe?g|png|webp|gif))", embed, html)

# 2. 背景图和角色设定图
for rel in ("assets/img/bg-heaven.jpg", "assets/img/character-sheet.jpg"):
    path = ROOT / rel
    if path.is_file():
        uri = data_uri(path)
        html = html.replace(rel, uri)
        html = html.replace("../" + rel.replace("assets/", ""), uri)
        embedded.append(rel)

out = ROOT / "造物日志-单文件版.html"
out.write_text(html, encoding="utf-8")

print("已生成:", out)
print("嵌入图片: %d 张 (%s)" % (len(set(embedded)), "已压缩" if HAVE_PIL else "未压缩"))
print("文件大小: %.2f MB" % (out.stat().st_size / 1024 / 1024))

if not HAVE_PIL:
    print("")
    print("提示：这台电脑没装 Pillow，图片是原样塞进去的，所以文件偏大。")
    print("      想让它小一点：先运行  python -m pip install pillow")
    print("      然后再运行一次本脚本。")
