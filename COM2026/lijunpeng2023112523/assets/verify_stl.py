# -*- coding: utf-8 -*-
"""独立校验 STL —— 模拟切片器的判定条件
切片器（Bambu Studio / Orca / PrusaSlicer）判定"二进制 STL"的硬条件是
    文件长度 == 84 + 50 × 面数
长度不符时它会当成 ASCII 去解析，然后报"此文件不包含任何几何数据"。
另外检查：面数、NaN、包围盒、体积符号、零面积三角形（应为 0）。"""
import os, struct, glob
import numpy as np

BASE = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "STL")
REC = [("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]


def check(path):
    size = os.path.getsize(path)
    with open(path, "rb") as f:
        head = f.read(80)
        n = struct.unpack("<I", f.read(4))[0]
        buf = f.read()
    exp = 84 + 50 * n
    rec = np.frombuffer(buf, dtype=REC)
    v = rec["v"]                       # (n,3,3)
    verts = v.reshape(-1, 3)
    a, b, c = v[:, 0], v[:, 1], v[:, 2]
    area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
    degen = int((area < 1e-9).sum())
    vol = float(np.einsum("ij,ij->i", a, np.cross(b, c)).sum() / 6.0) / 1000.0
    bb = verts.max(0) - verts.min(0)
    return dict(size=size, exp=exp, n=n, degen=degen, vol=vol, bb=bb,
                finite=bool(np.isfinite(verts).all()),
                ascii_like=head[:5].lower() == b"solid")


def main():
    print(f"{'file':24s}{'size':>9s}{'expect':>9s}{'len':>5s}{'tris':>7s}"
          f"{'zeroArea':>9s}{'vol(cm3)':>10s}{'bbox(mm)':>26s}")
    bad = 0
    for f in sorted(glob.glob(os.path.join(BASE, "*.stl"))):
        r = check(f)
        ok = (r["size"] == r["exp"] and r["finite"] and r["degen"] == 0
              and not r["ascii_like"] and r["vol"] > 0)
        bad += 0 if ok else 1
        print(f"{os.path.basename(f):24s}{r['size']:9d}{r['exp']:9d}"
              f"{'OK' if r['size'] == r['exp'] else '!!':>5s}{r['n']:7d}"
              f"{r['degen']:9d}{r['vol']:10.1f}"
              f"{r['bb'][0]:8.1f}x{r['bb'][1]:6.1f}x{r['bb'][2]:6.1f}"
              f"  {'PASS' if ok else 'FAIL'}")
    print("\n全部通过，可直接拖进 Bambu Studio" if bad == 0 else f"\n{bad} 个文件有问题")


if __name__ == "__main__":
    main()
