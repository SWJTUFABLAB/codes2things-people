# -*- coding: utf-8 -*-
"""Raster image -> line-art DXF (45 x 45 mm).

Pipeline: grayscale -> Sobel edges -> threshold -> Zhang-Suen thinning ->
polyline tracing -> Douglas-Peucker simplify -> DXF R12 (POLYLINE).

Only numpy + Pillow are required.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

# ----------------------------------------------------------------- utilities


def sobel_mag(gray):
    g = gray.astype(np.float32) / 255.0
    kx = np.array([[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]], np.float32)
    ky = np.array([[-1, -2, -1], [0, 0, 0], [1, 2, 1]], np.float32)
    p = np.pad(g, 1, mode="edge")
    gx = (p[0:-2, 0:-2] * kx[0, 0] + p[0:-2, 1:-1] * kx[0, 1] + p[0:-2, 2:] * kx[0, 2]
          + p[1:-1, 0:-2] * kx[1, 0] + p[1:-1, 1:-1] * kx[1, 1] + p[1:-1, 2:] * kx[1, 2]
          + p[2:, 0:-2] * kx[2, 0] + p[2:, 1:-1] * kx[2, 1] + p[2:, 2:] * kx[2, 2])
    gy = (p[0:-2, 0:-2] * ky[0, 0] + p[0:-2, 1:-1] * ky[0, 1] + p[0:-2, 2:] * ky[0, 2]
          + p[1:-1, 0:-2] * ky[1, 0] + p[1:-1, 1:-1] * ky[1, 1] + p[1:-1, 2:] * ky[1, 2]
          + p[2:, 0:-2] * ky[2, 0] + p[2:, 1:-1] * ky[2, 1] + p[2:, 2:] * ky[2, 2])
    return np.hypot(gx, gy)


def zhang_suen(mask):
    I = (mask > 0).astype(np.uint8)
    for _ in range(200):
        changed = False
        for step in (0, 1):
            p = np.pad(I, 1)
            P2 = p[0:-2, 1:-1]
            P3 = p[0:-2, 2:]
            P4 = p[1:-1, 2:]
            P5 = p[2:, 2:]
            P6 = p[2:, 1:-1]
            P7 = p[2:, 0:-2]
            P8 = p[1:-1, 0:-2]
            P9 = p[0:-2, 0:-2]
            B = P2 + P3 + P4 + P5 + P6 + P7 + P8 + P9
            seq = [P2, P3, P4, P5, P6, P7, P8, P9, P2]
            A = np.zeros_like(P2)
            for i in range(8):
                A = A + ((seq[i] == 0) & (seq[i + 1] == 1)).astype(np.uint8)
            if step == 0:
                cond = (P2 * P4 * P6 == 0) & (P4 * P6 * P8 == 0)
            else:
                cond = (P2 * P4 * P8 == 0) & (P2 * P6 * P8 == 0)
            m = (I == 1) & (B >= 2) & (B <= 6) & (A == 1) & cond
            n = int(m.sum())
            if n:
                I[m] = 0
                changed = True
        if not changed:
            break
    return I


def trace_polylines(skel):
    pts = np.argwhere(skel > 0)
    if len(pts) == 0:
        return []
    S = set(map(tuple, pts))
    nbrs = {}
    for (y, x) in S:
        ns = []
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dy == 0 and dx == 0:
                    continue
                if (y + dy, x + dx) in S:
                    ns.append((y + dy, x + dx))
        nbrs[(y, x)] = ns

    nodes = {p for p, ns in nbrs.items() if len(ns) != 2}
    visited = set()
    lines = []

    def walk(start, nxt):
        path = [start, nxt]
        visited.add((start, nxt))
        visited.add((nxt, start))
        cur, prev = nxt, start
        while True:
            if cur in nodes:
                break
            cand = [q for q in nbrs[cur] if q != prev]
            if not cand:
                break
            q = cand[0]
            if (cur, q) in visited:
                break
            visited.add((cur, q))
            visited.add((q, cur))
            path.append(q)
            prev, cur = cur, q
        return path

    for n in nodes:
        for nb in nbrs[n]:
            if (n, nb) not in visited:
                lines.append(walk(n, nb))

    # remaining cycles
    for p in S:
        for nb in nbrs[p]:
            if (p, nb) not in visited:
                lines.append(walk(p, nb))

    return [[(x, y) for (y, x) in ln] for ln in lines]


def rdp(points, eps):
    if len(points) < 3:
        return points
    pts = np.asarray(points, dtype=np.float64)
    keep = np.zeros(len(pts), dtype=bool)
    keep[0] = keep[-1] = True
    stack = [(0, len(pts) - 1)]
    while stack:
        i, j = stack.pop()
        if j <= i + 1:
            continue
        a, b = pts[i], pts[j]
        seg = b - a
        L = np.hypot(seg[0], seg[1])
        if L < 1e-9:
            d = np.hypot(pts[i + 1:j, 0] - a[0], pts[i + 1:j, 1] - a[1])
        else:
            d = np.abs(np.cross(seg, pts[i + 1:j] - a)) / L
        k = int(np.argmax(d))
        if d[k] > eps:
            idx = i + 1 + k
            keep[idx] = True
            stack.append((i, idx))
            stack.append((idx, j))
    return [tuple(p) for p in pts[keep]]


# ---------------------------------------------------------------------- DXF

def dxf_r12(polylines, closed_flags, path, size):
    out = []
    w = out.append
    w("0\nSECTION\n2\nHEADER\n")
    w("9\n$ACADVER\n1\nAC1009\n")
    w("9\n$EXTMIN\n10\n0.0\n20\n0.0\n30\n0.0\n")
    w("9\n$EXTMAX\n10\n%.4f\n20\n%.4f\n30\n0.0\n" % (size, size))
    w("0\nENDSEC\n")
    w("0\nSECTION\n2\nTABLES\n")
    w("0\nTABLE\n2\nLAYER\n70\n3\n")
    for name, color in (("0", 7), ("FRAME", 7), ("LINES", 7), ("FILL", 8)):
        w("0\nLAYER\n2\n%s\n70\n0\n62\n%d\n6\nCONTINUOUS\n" % (name, color))
    w("0\nENDTAB\n0\nENDSEC\n")
    w("0\nSECTION\n2\nENTITIES\n")
    for pts, closed in zip(polylines, closed_flags):
        if len(pts) < 2:
            continue
        layer = "FRAME" if closed and len(pts) <= 5 else "LINES"
        w("0\nPOLYLINE\n8\n%s\n66\n1\n70\n%d\n" % (layer, 1 if closed else 0))
        for (x, y) in pts:
            w("0\nVERTEX\n8\n%s\n10\n%.4f\n20\n%.4f\n30\n0.0\n" % (layer, x, y))
        w("0\nSEQEND\n8\n%s\n" % layer)
    w("0\nENDSEC\n0\nEOF\n")
    with open(path, "w", encoding="ascii", newline="\n") as f:
        f.write("".join(out))
    return path


# ------------------------------------------------------------------- render

def render(polylines, closed_flags, path, size=45.0, px_per_mm=12):
    n = int(size * px_per_mm)
    img = Image.new("RGB", (n, n), (255, 255, 255))
    from PIL import ImageDraw
    d = ImageDraw.Draw(img)
    s = px_per_mm
    for pts, closed in zip(polylines, closed_flags):
        if len(pts) < 2:
            continue
        xy = [(x * s, (size - y) * s) for (x, y) in pts]
        if closed:
            xy.append(xy[0])
        d.line(xy, fill=(20, 20, 20), width=1)
    img.save(path)
    return path


# --------------------------------------------------------------------- main

def convert(src, out_dir, size=45.0, w_px=1200, percentile=93.0, eps=0.9, blur=2.4):
    os.makedirs(out_dir, exist_ok=True)
    im = Image.open(src).convert("RGB")
    w, h = im.size
    side = min(w, h)
    im = im.crop(((w - side) // 2, (h - side) // 2, (w - side) // 2 + side, (h - side) // 2 + side))
    im = im.resize((w_px, w_px), Image.LANCZOS)
    gray = im.convert("L").filter(ImageFilter.GaussianBlur(blur))

    g = np.asarray(gray, dtype=np.float32)
    # 暗线提取: 比局部背景明显更暗的细线 (适合动漫线稿, 比 Sobel 干净)
    bg = np.asarray(gray.filter(ImageFilter.GaussianBlur(3.0)), dtype=np.float32)
    detail = bg - g
    thr = float(np.percentile(detail, percentile))
    t = max(6.0, min(thr, 20.0))
    mask = detail > t
    mask &= (g < 150)

    # 3x3 closing to bridge tiny gaps
    p = np.pad(mask, 1)
    dil = (p[0:-2, 1:-1] | p[1:-1, 0:-2] | p[1:-1, 1:-1] | p[1:-1, 2:] | p[2:, 1:-1])
    p2 = np.pad(dil, 1)
    ero = (p2[0:-2, 1:-1] & p2[1:-1, 0:-2] & p2[1:-1, 1:-1] & p2[1:-1, 2:] & p2[2:, 1:-1])
    mask = ero | mask

    # 膨胀 2 次把断线连起来, 再细化成单像素骨架
    for _ in range(2):
        q = np.pad(mask, 1)
        mask = q[0:-2, 1:-1] | q[1:-1, 0:-2] | q[1:-1, 1:-1] | q[1:-1, 2:] | q[2:, 1:-1]

    skel = zhang_suen(mask)
    lines = trace_polylines(skel)
    lines = [rdp(ln, eps) for ln in lines if len(ln) >= 10]

    scale = size / float(w_px)
    inset = 0.5
    conv = []
    for ln in lines:
        conv.append([(inset + x * scale * (size - 2 * inset) / size,
                      inset + (w_px - 1 - y) * scale * (size - 2 * inset) / size) for (x, y) in ln])

    n_pts = sum(len(p) for p in conv)
    # frame
    frame = [(0.0, 0.0), (size, 0.0), (size, size), (0.0, size)]
    conv.append(frame)
    closed = [False] * (len(conv) - 1) + [True]

    dxf_path = os.path.join(out_dir, "portrait_45x45.dxf")
    dxf_r12(conv, closed, dxf_path, size)
    png_path = os.path.join(out_dir, "portrait_preview.png")
    render(conv, closed, png_path, size)
    return dict(polylines=len(conv) - 1, points=n_pts, dxf=dxf_path, png=png_path,
                threshold=float(thr))


if __name__ == "__main__":
    src = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else "out"
    print(convert(src, out))
