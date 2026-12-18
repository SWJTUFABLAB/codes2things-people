#!/usr/bin/env python3
"""ScanFold｜折页：手机俯拍文档扫描脚本。

把手机拍到的纸张：
  1. 找四角
  2. 透视拉正
  3. 白平衡 / 去阴影 / 提亮文字
  4. 导出 300 dpi 的 JPEG 或 PNG，可合并多页 PDF

用法：
    python scan.py photo.jpg
    python scan.py photo.jpg -o scanned/photo_scan.jpg
    python scan.py photos/ -o scanned/ --pdf --debug
    python scan.py photo.jpg --preset a5 --dpi 200 --gray

依赖：
    pip install -r requirements.txt
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, ImageOps

# 纸张物理尺寸，单位 mm。A4 210×297 是最常用的默认值。
PRESETS = {
    "a4": (210.0, 297.0),
    "a5": (148.0, 210.0),
    "b5": (176.0, 250.0),
    "a3": (297.0, 420.0),
}
IMAGE_EXTS = {".jpg", ".jpeg", ".png", ".webp", ".bmp", ".tif", ".tiff"}
MAX_DETECT_EDGE = 1800


def read_image(path: Path) -> np.ndarray:
    """读图并应用 EXIF 旋转；返回 BGR。"""
    with Image.open(path) as im:
        im = ImageOps.exif_transpose(im).convert("RGB")
        rgb = np.asarray(im)
    return cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR)


def order_quad(pts: np.ndarray) -> np.ndarray:
    """把四个点排成 TL, TR, BR, BL 的顺时针顺序。"""
    pts = np.asarray(pts, dtype=np.float32).reshape(4, 2)
    s = pts.sum(axis=1)
    d = np.diff(pts, axis=1).reshape(-1)
    tl = pts[np.argmin(s)]
    br = pts[np.argmax(s)]
    tr = pts[np.argmin(d)]
    bl = pts[np.argmax(d)]
    return np.array([tl, tr, br, bl], dtype=np.float32)


def _quad_score(q: np.ndarray, image_area: float) -> float:
    area = abs(cv2.contourArea(q.astype(np.float32)))
    if area < image_area * 0.10:
        return 0.0
    # 长宽比限制，避免把桌面整条边当纸
    edges = [np.linalg.norm(q[(i + 1) % 4] - q[i]) for i in range(4)]
    if min(edges) < 1:
        return 0.0
    ratio = max(edges) / max(min(edges), 1e-6)
    if ratio > 4.0 or ratio < 1.05:
        return 0.0
    return float(area)


def _find_largest_quad(mask: np.ndarray, image_area: float) -> np.ndarray | None:
    contours, _ = cv2.findContours(mask, cv2.RETR_LIST, cv2.CHAIN_APPROX_SIMPLE)
    best = None
    best_area = 0.0
    for cnt in contours:
        if cv2.contourArea(cnt) < image_area * 0.10:
            continue
        peri = cv2.arcLength(cnt, True)
        for eps in (0.012, 0.018, 0.025, 0.035, 0.05, 0.07):
            approx = cv2.approxPolyDP(cnt, eps * peri, True)
            if len(approx) == 4:
                q = order_quad(approx)
                if not cv2.isContourConvex(approx):
                    continue
                score = _quad_score(q, image_area)
                if score > best_area:
                    best = q
                    best_area = score
                break
    return best


def detect_page(img: np.ndarray) -> tuple[np.ndarray, float, np.ndarray | None]:
    """找纸张四角。返回 (原图坐标的 quad, 缩放系数, 用于 debug 的小图)。"""
    h, w = img.shape[:2]
    scale = min(1.0, MAX_DETECT_EDGE / max(h, w))
    small = cv2.resize(img, None, fx=scale, fy=scale, interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(small, cv2.COLOR_BGR2GRAY)
    gray = cv2.GaussianBlur(gray, (5, 5), 0)
    area = h * w * scale * scale

    # 方法 1：Canny 边缘 + 膨胀。适合有明显桌面背景的照片。
    med = float(np.median(gray))
    lo = int(max(0, 0.66 * med))
    hi = int(min(255, 1.33 * med))
    edges = cv2.Canny(gray, lo, hi)
    edges = cv2.dilate(edges, np.ones((3, 3), np.uint8), iterations=2)
    edges = cv2.morphologyEx(edges, cv2.MORPH_CLOSE, np.ones((5, 5), np.uint8))
    q = _find_largest_quad(edges, area)

    # 方法 2：亮、低饱和的纸面分割。适合浅色纸放在深色桌面上的情况。
    if q is None:
        hsv = cv2.cvtColor(small, cv2.COLOR_BGR2HSV)
        bright = cv2.inRange(hsv, (0, 0, 110), (180, 95, 255))
        bright = cv2.morphologyEx(bright, cv2.MORPH_CLOSE, np.ones((15, 15), np.uint8))
        bright = cv2.morphologyEx(bright, cv2.MORPH_OPEN, np.ones((5, 5), np.uint8))
        q = _find_largest_quad(bright, area)

    # 方法 3：Otsu 二值 + 最大轮廓，作为最后兜底。
    if q is None:
        _, otsu = cv2.threshold(gray, 0, 255, cv2.THRESH_BINARY + cv2.THRESH_OTSU)
        otsu = cv2.morphologyEx(otsu, cv2.MORPH_CLOSE, np.ones((11, 11), np.uint8))
        q = _find_largest_quad(otsu, area)

    if q is None:
        # 找不到就使用整张图；后续仍会按目标纸张比例拉伸，工具不会崩溃。
        q = np.array([[0, 0], [w - 1, 0], [w - 1, h - 1], [0, h - 1]], dtype=np.float32)
        return q, 1.0, None

    return q / scale, scale, small


def target_size(preset: str, dpi: int) -> tuple[int, int]:
    mm_w, mm_h = PRESETS[preset]
    w = max(1, round(mm_w / 25.4 * dpi))
    h = max(1, round(mm_h / 25.4 * dpi))
    return w, h


def white_balance(img: np.ndarray) -> np.ndarray:
    """轻量灰世界白平衡：把纸面拉回中性白。"""
    f = img.astype(np.float32)
    means = f.reshape(-1, 3).mean(axis=0)
    target = float(means.mean())
    gains = np.clip(target / np.maximum(means, 1.0), 0.75, 1.35)
    f *= gains.reshape(1, 1, 3)
    return np.clip(f, 0, 255).astype(np.uint8)


def enhance(img: np.ndarray, gray: bool = False) -> np.ndarray:
    """去阴影 + 局部对比度 + 轻锐化。处理的是已经拉正的页面。"""
    img = white_balance(img)
    lab = cv2.cvtColor(img, cv2.COLOR_BGR2LAB)
    l_ch, a_ch, b_ch = cv2.split(lab)

    # 在低分辨率上估计纸面背景：先闭运算“填掉”文字，再模糊。
    small = cv2.resize(l_ch, None, fx=0.125, fy=0.125, interpolation=cv2.INTER_AREA)
    kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (15, 15))
    background = cv2.morphologyEx(small, cv2.MORPH_CLOSE, kernel)
    background = cv2.GaussianBlur(background, (0, 0), 8)
    background = cv2.resize(background, (l_ch.shape[1], l_ch.shape[0]),
                            interpolation=cv2.INTER_LINEAR)

    lf = l_ch.astype(np.float32) / np.maximum(background.astype(np.float32), 1.0) * 247.0
    lf = np.clip(lf, 0, 255).astype(np.uint8)
    lf = cv2.createCLAHE(clipLimit=1.7, tileGridSize=(8, 8)).apply(lf)

    # 轻微 unsharp mask，避免把纸纹和噪点也放大。
    blur = cv2.GaussianBlur(lf, (0, 0), 1.2)
    lf = cv2.addWeighted(lf, 1.25, blur, -0.25, 0)

    out = cv2.cvtColor(cv2.merge([lf, a_ch, b_ch]), cv2.COLOR_LAB2BGR)
    if gray:
        g = cv2.cvtColor(out, cv2.COLOR_BGR2GRAY)
        # 人眼对灰底文字更敏感；灰模式再拉一点白场。
        g = cv2.normalize(g, None, 0, 255, cv2.NORM_MINMAX)
        out = cv2.cvtColor(g, cv2.COLOR_GRAY2BGR)
    return out


def warp_page(img: np.ndarray, quad: np.ndarray, preset: str, dpi: int) -> np.ndarray:
    w, h = target_size(preset, dpi)
    dst = np.array([[0, 0], [w - 1, 0], [w - 1, h - 1], [0, h - 1]], dtype=np.float32)
    matrix = cv2.getPerspectiveTransform(quad.astype(np.float32), dst)
    warped = cv2.warpPerspective(img, matrix, (w, h), flags=cv2.INTER_CUBIC,
                                 borderMode=cv2.BORDER_REPLICATE)
    # 检测到的边往往落在纸边外侧 2~6 个像素，留着会有一条黑线。
    # 等比裁掉 0.4%，再缩回目标尺寸；文字离纸边一般远大于这个量。
    trim = 0.008
    dx, dy = int(w * trim), int(h * trim)
    if dx > 1 and dy > 1:
        warped = warped[dy:h - dy, dx:w - dx]
        warped = cv2.resize(warped, (w, h), interpolation=cv2.INTER_CUBIC)
    return warped


def save_image(img: np.ndarray, path: Path, dpi: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    rgb = cv2.cvtColor(img, cv2.COLOR_BGR2RGB)
    out = Image.fromarray(rgb)
    if path.suffix.lower() in (".jpg", ".jpeg"):
        out.save(path, quality=94, subsampling=0, dpi=(dpi, dpi), optimize=True)
    else:
        out.save(path, dpi=(dpi, dpi))


def save_debug(img: np.ndarray, quad: np.ndarray, path: Path) -> None:
    dbg = img.copy()
    cv2.polylines(dbg, [quad.astype(np.int32).reshape(-1, 1, 2)], True, (0, 170, 255), 6)
    for i, p in enumerate(quad.astype(int)):
        cv2.circle(dbg, tuple(p), 10, (0, 0, 255), -1)
        cv2.putText(dbg, str(i), tuple(p + 12), cv2.FONT_HERSHEY_SIMPLEX, 1.3, (0, 0, 255), 3)
    path.parent.mkdir(parents=True, exist_ok=True)
    save_image(dbg, path, 72)


def save_pdf(path: Path, images: list[np.ndarray], dpi: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if not images:
        raise ValueError("没有可以合并的页面")
    rgb = [Image.fromarray(cv2.cvtColor(im, cv2.COLOR_BGR2RGB)) for im in images]
    rgb[0].save(path, "PDF", resolution=float(dpi), save_all=True, append_images=rgb[1:])


def scan_one(src: Path, dst: Path, preset: str, dpi: int, gray: bool,
             debug: bool = False) -> tuple[np.ndarray, bool]:
    img = read_image(src)
    quad, _, _ = detect_page(img)
    found = not np.allclose(quad, [[0, 0], [img.shape[1] - 1, 0],
                                   [img.shape[1] - 1, img.shape[0] - 1], [0, img.shape[0] - 1]])
    warped = warp_page(img, quad, preset, dpi)
    out = enhance(warped, gray=gray)
    save_image(out, dst, dpi)
    if debug:
        save_debug(img, quad, dst.with_name(dst.stem + "_debug.jpg"))
    return out, found


def collect_inputs(src: Path) -> list[Path]:
    if src.is_dir():
        return sorted(p for p in src.iterdir()
                      if p.is_file() and p.suffix.lower() in IMAGE_EXTS)
    return [src]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="ScanFold 文档扫描：找边、拉正、去阴影、导出 PDF")
    parser.add_argument("input", type=Path, help="图片或图片目录")
    parser.add_argument("-o", "--output", type=Path, default=None,
                        help="输出文件或目录；默认是 input 同级的 scanned/")
    parser.add_argument("--preset", choices=sorted(PRESETS), default="a4", help="纸张尺寸")
    parser.add_argument("--dpi", type=int, default=300, help="输出分辨率，默认 300")
    parser.add_argument("--pdf", action="store_true", help="把所有输出合并为多页 PDF")
    parser.add_argument("--gray", action="store_true", help="输出灰度扫描件")
    parser.add_argument("--debug", action="store_true", help="额外保存角点检测叠图")
    args = parser.parse_args(argv)

    src = args.input.expanduser().resolve()
    if not src.exists():
        print(f"找不到输入：{src}", file=sys.stderr)
        return 2
    files = collect_inputs(src)
    if not files:
        print(f"目录里没有支持的图片：{src}", file=sys.stderr)
        return 2

    out = args.output.expanduser().resolve() if args.output else src.parent / "scanned"
    batch = src.is_dir()
    if batch:
        out.mkdir(parents=True, exist_ok=True)
    else:
        if out.suffix.lower() in IMAGE_EXTS:
            pass
        else:
            out.mkdir(parents=True, exist_ok=True)
            out = out / (files[0].stem + "_scan.jpg")

    outputs: list[np.ndarray] = []
    paths: list[Path] = []
    print(f"输入 {len(files)} 张，纸张 {args.preset.upper()}，{args.dpi} dpi")
    for i, f in enumerate(files, 1):
        if batch:
            dst = out / (f.stem + "_scan.jpg")
        else:
            dst = out
        page, found = scan_one(f, dst, args.preset, args.dpi, args.gray, args.debug)
        outputs.append(page)
        paths.append(dst)
        flag = "四角已找到" if found else "未找到四角，按整图处理"
        print(f"[{i}/{len(files)}] {f.name} -> {dst.name}  ({flag})")

    if args.pdf:
        if batch:
            pdf = out / f"{src.name or 'scanned'}.pdf"
        else:
            pdf = out.with_suffix(".pdf")
        save_pdf(pdf, outputs, args.dpi)
        print(f"PDF: {pdf}")
    print(f"完成：{len(paths)} 页")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
