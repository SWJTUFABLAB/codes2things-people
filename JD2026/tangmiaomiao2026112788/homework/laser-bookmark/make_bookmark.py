# -*- coding: utf-8 -*-
"""
书签 2D 工程图生成器 (DXF / Fusion 360 兼容)
单位: mm  |  幅面: 40 x 100 (<= 100 x 100)
"""
import math, os
import ezdxf
from ezdxf.enums import TextEntityAlignment

OUT = os.path.dirname(os.path.abspath(__file__))

# ---------------- 基础几何 ----------------
W, H = 40.0, 100.0          # 幅面
R_TOP = W / 2.0             # 顶部半圆 R20
R_BOT = 6.0                 # 底部圆角 R6
HOLE_R = 3.0                # 挂绳孔 Ø6
HOLE_Y = 88.0


def bulge_from_arc(p0, p1, center):
    """已知圆心, 求 p0->p1 逆时针圆弧的 bulge 值"""
    a0 = math.atan2(p0[1] - center[1], p0[0] - center[0])
    a1 = math.atan2(p1[1] - center[1], p1[0] - center[0])
    sweep = (a1 - a0) % (2 * math.pi)
    if sweep == 0:
        sweep = 2 * math.pi
    return math.tan(sweep / 4.0)


def outer_contour():
    """外轮廓: 逆时针闭合, 返回 [(x,y,bulge), ...]"""
    pts = [
        (R_BOT, 0.0, 0.0),                       # 底边左端
        (W - R_BOT, 0.0, None),                  # 底边右端
        (W, R_BOT, None),                        # 右下圆角终点
        (W, H - R_TOP, None),                    # 右上
        (0.0, H - R_TOP, None),                  # 顶部半圆终点
        (0.0, R_BOT, None),                      # 左下
    ]
    # 逐段求 bulge
    out = []
    for i, (x, y, _) in enumerate(pts):
        nx, ny, _ = pts[(i + 1) % len(pts)]
        if i == 0:      # (6,0)->(34,0) 直线
            b = 0.0
        elif i == 1:    # (34,0)->(40,6) 圆心 (34,6)
            b = bulge_from_arc((x, y), (nx, ny), (W - R_BOT, R_BOT))
        elif i == 2:    # (40,6)->(40,80) 直线
            b = 0.0
        elif i == 3:    # (40,80)->(0,80) 顶部半圆, 圆心 (20,80)
            b = bulge_from_arc((x, y), (nx, ny), (W / 2, H - R_TOP))
        elif i == 4:    # (0,80)->(0,6) 直线
            b = 0.0
        else:           # (0,6)->(6,0) 圆心 (6,6)
            b = bulge_from_arc((x, y), (nx, ny), (R_BOT, R_BOT))
        out.append((x, y, b))
    return out


def leaf_poly(cx, cy, h, w, rot_deg):
    """叶形(两圆弧透镜): 高 h, 宽 w, 绕自身中心旋转 rot_deg 后移到 (cx,cy)"""
    a, b = h / 2.0, w / 2.0
    c = (a * a - b * b) / (2.0 * b)          # 圆心 x 偏移
    sweep = math.atan2(a, c)                 # 圆心到尖端张角
    bg = math.tan(sweep / 4.0)
    local = [(0.0, -a, bg), (b, 0.0, bg), (0.0, a, bg), (-b, 0.0, bg)]
    t = math.radians(rot_deg)
    ct, st = math.cos(t), math.sin(t)
    res = []
    for x, y, bu in local:
        res.append((cx + x * ct - y * st, cy + x * st + y * ct, bu))
    return res


def stadium_poly(x0, y0, x1, y1, width):
    """竖直胶囊形通槽: 两端 R=width/2 半圆, 逆时针闭合"""
    return [(x0, y0, 1.0), (x1, y0, 0.0), (x1, y1, 1.0), (x0, y1, 0.0)]


# ---------------- 几何校验 ----------------
def tess(pts, sag=0.01):
    """把 (x,y,bulge) 折线离散成密集点列 (弦高误差 <= sag)"""
    from ezdxf.math import bulge_to_arc
    out = []
    n = len(pts)
    for i in range(n):
        x0, y0, bu = pts[i][0], pts[i][1], pts[i][2]
        x1, y1 = pts[(i + 1) % n][0], pts[(i + 1) % n][1]
        out.append((x0, y0))
        if abs(bu) < 1e-12:
            continue
        center, a0, a1, r = bulge_to_arc((x0, y0), (x1, y1), bu)
        sweep = (a1 - a0) % (2 * math.pi)
        if sweep == 0:
            sweep = 2 * math.pi
        k = 1.0 - sag / r if r > sag else 0.0
        step = 2 * math.acos(max(-1.0, min(1.0, k)))
        nseg = max(2, int(math.ceil(sweep / max(step, 1e-4))))
        for j in range(1, nseg):
            a = a0 + sweep * j / nseg
            out.append((center[0] + r * math.cos(a), center[1] + r * math.sin(a)))
    return out


def poly_area(pts):
    s = 0.0
    for i in range(len(pts)):
        x0, y0 = pts[i][0], pts[i][1]
        x1, y1 = pts[(i + 1) % len(pts)][0], pts[(i + 1) % len(pts)][1]
        s += x0 * y1 - x1 * y0
    return abs(s) / 2.0


def seg_dist(A, B):
    """两组线段集合的最小距离 (近似, 顶点投影)"""
    import numpy as np
    A = np.asarray(A); B = np.asarray(B)
    best = 1e9
    for i in range(len(A) - 1):
        p = A[i]
        q = B[:-1]; r = B[1:]
        d = r - q
        L2 = (d * d).sum(1)
        L2[L2 == 0] = 1e-12
        t = ((p - q) * d).sum(1) / L2
        t = np.clip(t, 0, 1)
        proj = q + d * t[:, None]
        best = min(best, float(np.hypot(*(proj - p).T).min()))
    for i in range(len(B) - 1):
        p = B[i]
        q = A[:-1]; r = A[1:]
        d = r - q
        L2 = (d * d).sum(1)
        L2[L2 == 0] = 1e-12
        t = ((p - q) * d).sum(1) / L2
        t = np.clip(t, 0, 1)
        proj = q + d * t[:, None]
        best = min(best, float(np.hypot(*(proj - p).T).min()))
    return best


def point_in_poly(pt, poly):
    x, y = pt
    inside = False
    n = len(poly)
    for i in range(n):
        x0, y0 = poly[i][0], poly[i][1]
        x1, y1 = poly[(i + 1) % n][0], poly[(i + 1) % n][1]
        if (y0 > y) != (y1 > y):
            xin = x0 + (y - y0) * (x1 - x0) / (y1 - y0)
            if x < xin:
                inside = not inside
    return inside


# ---------------- 图纸内容 ----------------
def build_leaf_bookmark():
    """方案A: 三片叶形通孔, 植物感"""
    outer = outer_contour()
    leaves = [
        leaf_poly(W / 2, 20.0, 18.0, 6.5, +20),
        leaf_poly(W / 2, 44.0, 19.0, 7.0, -20),
        leaf_poly(W / 2, 67.0, 18.0, 6.5, +20),
    ]
    return outer, leaves, [(W / 2, HOLE_Y, HOLE_R)]


def build_min_bookmark():
    """方案B: 极简, 一条圆角长孔"""
    outer = outer_contour()
    slot = stadium_poly(W / 2 - 2.0, 24.0, W / 2 + 2.0, 58.0, 4.0)
    holes = [(W / 2, HOLE_Y, HOLE_R)]
    return outer, [slot], holes


# ---------------- 写 DXF ----------------
def write_dxf(path, outer, inner_polys, circles, title):
    doc = ezdxf.new(dxfversion="AC1024", setup=True)
    doc.units = ezdxf.units.MM
    doc.header["$INSUNITS"] = 4          # 毫米
    doc.header["$MEASUREMENT"] = 1
    doc.header["$LUNITS"] = 2

    if "CUT" not in doc.layers:
        doc.layers.add("CUT", color=1)
    doc.layers.get("CUT").dxf.linetype = "CONTINUOUS"

    msp = doc.modelspace()

    def add_poly(pts, label):
        e = msp.add_lwpolyline(
            [(round(x, 4), round(y, 4), round(b, 6)) for x, y, b in pts],
            format="xyb", close=True, dxfattribs={"layer": "CUT"},
        )
        e.dxf.const_width = 0
        return e

    add_poly(outer, "outline")
    for p in inner_polys:
        add_poly(p, "cut")
    for cx, cy, r in circles:
        msp.add_circle((round(cx, 4), round(cy, 4)), r,
                       dxfattribs={"layer": "CUT"})

    # 纯切割文件: 不放文字/标注, 避免误切
    doc.saveas(path)
    return path


# ---------------- 预览图 ----------------
def render_png(path, outer, inner_polys, circles, title):
    from PIL import Image, ImageDraw, ImageFont
    S = 12  # px/mm
    SS = 3
    pad = 14
    Wpx = int((W + pad * 2) * S)
    Hpx = int((H + pad * 2) * S)
    img = Image.new("RGB", (Wpx * SS, Hpx * SS), (245, 245, 243))
    d = ImageDraw.Draw(img)

    def T(p):
        return ((p[0] + pad) * S * SS, (H - p[1] + pad) * S * SS)

    body = [T(p) for p in tess(outer)]
    d.polygon(body, fill=(58, 92, 78))          # 纸面(实色)

    for p in inner_polys:
        d.polygon([T(q) for q in tess(p)], fill=(245, 245, 243))
    for cx, cy, r in circles:
        pts = [T((cx + r * math.cos(a * math.pi / 90), cy + r * math.sin(a * math.pi / 90)))
               for a in range(0, 180)]
        d.polygon(pts, fill=(245, 245, 243))

    img = img.resize((Wpx, Hpx), Image.LANCZOS)
    d = ImageDraw.Draw(img)
    try:
        f_big = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", 22)
        f_sm = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", 16)
    except Exception:
        f_big = f_sm = ImageFont.load_default()
    d.text((10, 8), title, fill=(40, 40, 40), font=f_big)
    d.text((10, Hpx - 28), "40 x 100 mm  |  1:1  |  DXF", fill=(110, 110, 110), font=f_sm)
    img.save(path, quality=95)
    return path


def render_print_1to1(path, outer, inner_polys, circles, title, dpi=300):
    """A4 竖版 1:1 打印稿: 按「实际大小」打印后可裁下试尺寸"""
    from PIL import Image, ImageDraw, ImageFont
    S = dpi / 25.4
    PW, PH = 210.0, 297.0                     # A4 mm
    img = Image.new("RGB", (int(PW * S), int(PH * S)), (255, 255, 255))
    d = ImageDraw.Draw(img)
    ox, oy = 85.0, 85.0                       # 书签左下角在纸上的位置

    def T(p):
        return ((p[0] + ox) * S, (PH - (p[1] + oy)) * S)

    d.polygon([T(p) for p in tess(outer)], fill=(252, 251, 247), outline=(110, 110, 110))
    for p in inner_polys:
        d.polygon([T(q) for q in tess(p)], fill=(255, 255, 255), outline=(110, 110, 110))
    for cx, cy, r in circles:
        d.polygon([T((cx + r * math.cos(a * math.pi / 90),
                      cy + r * math.sin(a * math.pi / 90))) for a in range(0, 180)],
                  fill=(255, 255, 255), outline=(110, 110, 110))

    try:
        f1 = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", int(4.0 * S))
        f2 = ImageFont.truetype("C:/Windows/Fonts/msyh.ttc", int(3.0 * S))
    except Exception:
        f1 = f2 = ImageFont.load_default()

    d.text((20 * S, 12 * S), f"{title}  ·  40 x 100 mm", fill=(25, 25, 25), font=f1)
    d.text((20 * S, 20 * S), "打印设置选「实际大小 / 100%」，不要选「适应页面」，", fill=(90, 90, 90), font=f2)
    d.text((20 * S, 26 * S), "打印后沿外轮廓裁下，即可直接试书签尺寸。", fill=(90, 90, 90), font=f2)

    # 40mm 校核标尺
    bx, by = 152.0, 95.0
    d.line([(bx * S, (PH - by) * S), (bx * S, (PH - by - 40) * S)], fill=(20, 20, 20), width=2)
    for mm in range(0, 41, 10):
        d.line([((bx) * S, (PH - by - mm) * S), ((bx + 5) * S, (PH - by - mm) * S)],
               fill=(20, 20, 20), width=2)
        d.text(((bx + 6) * S, (PH - by - mm - 2) * S), f"{mm}", fill=(60, 60, 60), font=f2)
    d.text((bx * S, (PH - by - 46) * S), "40 mm 校核", fill=(60, 60, 60), font=f2)

    img.save(path, dpi=(dpi, dpi))
    return path


if __name__ == "__main__":
    jobs = [
        ("bookmark_leaf_40x100", "书签 · 叶纹", build_leaf_bookmark()),
        ("bookmark_min_40x100", "书签 · 极简", build_min_bookmark()),
    ]
    for name, title, (outer, inner, holes) in jobs:
        dxf = os.path.join(OUT, name + ".dxf")
        png = os.path.join(OUT, name + ".png")
        write_dxf(dxf, outer, inner, holes, title)
        render_png(png, outer, inner, holes, title)
        if "leaf" in name:
            render_print_1to1(os.path.join(OUT, name + "_print_1to1.png"),
                              outer, inner, holes, title)
        print("OK", dxf, png)
