# -*- coding: utf-8 -*-
"""Image -> DXF by tonal contour lines (layered iso-lines)."""
import os
import sys

import numpy as np
from PIL import Image, ImageFilter, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from img2dxf import trace_polylines, rdp, dxf_r12


def erode(m):
    p = np.pad(m, 1)
    return p[0:-2, 1:-1] & p[1:-1, 0:-2] & p[1:-1, 1:-1] & p[1:-1, 2:] & p[2:, 1:-1]


def boundary(m):
    return m & ~erode(m)


def render(lines, path, size=45.0, ppm=12):
    n = int(size * ppm)
    img = Image.new("RGB", (n, n), (255, 255, 255))
    d = ImageDraw.Draw(img)
    for pts in lines:
        if len(pts) < 2:
            continue
        d.line([(x * ppm, (size - y) * ppm) for (x, y) in pts], fill=(15, 15, 15), width=1)
    img.save(path)


def convert(src, out_dir, size=45.0, w_px=1200, levels=(75, 130, 185), eps=0.8, min_len=14,
            min_bbox_px=10, min_area_px=260, edge_margin=3):
    os.makedirs(out_dir, exist_ok=True)
    im = Image.open(src).convert("RGB")
    w, h = im.size
    side = min(w, h)
    im = im.crop(((w - side) // 2, (h - side) // 2, (w - side) // 2 + side, (h - side) // 2 + side))
    im = im.resize((w_px, w_px), Image.LANCZOS)
    gray = np.asarray(im.convert("L").filter(ImageFilter.GaussianBlur(1.2)), dtype=np.float32)

    lines = []
    for t in levels:
        m = gray < t
        b = boundary(m)
        for ln in trace_polylines(b.astype(np.uint8)):
            if len(ln) < min_len:
                continue
            xs = [p[0] for p in ln]
            ys = [p[1] for p in ln]
            if max(max(xs) - min(xs), max(ys) - min(ys)) < min_bbox_px:
                continue
            # 面积过滤: 丢掉碎小的杂点
            area = 0.5 * abs(sum(xs[i] * ys[(i + 1) % len(xs)] - xs[(i + 1) % len(xs)] * ys[i]
                                  for i in range(len(xs))))
            if area < min_area_px:
                continue
            # 丢掉贴着图像边缘的伪轮廓
            if min(xs) <= edge_margin or min(ys) <= edge_margin \
               or max(xs) >= w_px - 1 - edge_margin or max(ys) >= w_px - 1 - edge_margin:
                continue
            lines.append(rdp(ln, eps))

    inset = 0.5
    sc = (size - 2 * inset) / (w_px - 1)
    conv = [[(inset + x * sc, inset + (w_px - 1 - y) * sc) for (x, y) in ln] for ln in lines]

    frame = [(0.0, 0.0), (size, 0.0), (size, size), (0.0, size)]
    conv.append(frame)
    dxf = os.path.join(out_dir, "portrait_contour_45x45.dxf")
    dxf_r12(conv, [False] * (len(conv) - 1) + [True], dxf, size)
    png = os.path.join(out_dir, "portrait_contour_preview.png")
    render(conv, png, size)
    return dict(polylines=len(conv) - 1, points=sum(len(p) for p in conv), dxf=dxf, png=png)


if __name__ == "__main__":
    print(convert(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "out"))
