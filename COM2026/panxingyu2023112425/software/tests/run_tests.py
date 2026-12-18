#!/usr/bin/env python3
"""用合成样张跑扫描脚本，并记录可核查的结果。

注意：这里的输入是合成的“手机俯拍桌面”图片，不是实拍。
实拍照片到了以后，应该把同一份脚本再跑一次，并保留新结果。
"""

from __future__ import annotations

import json
import sys
import time
from datetime import datetime
from pathlib import Path

import cv2
import numpy as np

HERE = Path(__file__).resolve().parent
SOFTWARE = HERE.parent
sys.path.insert(0, str(SOFTWARE))

import scan  # noqa: E402

SAMPLES = SOFTWARE / "samples"
OUT = SAMPLES / "output"
OUT.mkdir(parents=True, exist_ok=True)
TRUTH = json.loads((HERE / "synthetic_truth.json").read_text(encoding="utf-8"))


def corner_error(gt, detected):
    gt = np.asarray(gt, dtype=np.float32)
    det = np.asarray(detected, dtype=np.float32)
    best = None
    for shift in range(4):
        d = np.roll(det, shift, axis=0)
        err = float(np.mean(np.linalg.norm(gt - d, axis=1)))
        best = err if best is None else min(best, err)
    return best


def main():
    results = []
    pages = []
    for name, info in TRUTH.items():
        src = SAMPLES / info["file"]
        t0 = time.perf_counter()
        img = scan.read_image(src)
        quad, _, _ = scan.detect_page(img)
        err = corner_error(info["quad"], quad)
        page, found = scan.scan_one(src, OUT / f"{name}_scan.jpg", "a4", 300, False, True)
        elapsed = time.perf_counter() - t0
        h, w = page.shape[:2]
        # 纸面亮区的均匀度（越小越平）：只看亮度 > 200 的像素。
        gray = cv2.cvtColor(page, cv2.COLOR_BGR2GRAY)
        bright = gray[gray > 200].astype(np.float32)
        cv = float(bright.std() / max(bright.mean(), 1e-6))
        pages.append(page)
        results.append({
            "case": name,
            "input": info["file"],
            "note": info["note"],
            "corners_found": bool(found),
            "corner_error_mean_px": round(err, 2),
            "output_size_px": [int(w), int(h)],
            "white_area_cv": round(cv, 4),
            "seconds": round(elapsed, 2),
        })
        print(f"{name}: found={found}, corner_err={err:.2f}px, {w}x{h}, {elapsed:.2f}s")

    scan.save_pdf(OUT / "all-pages.pdf", pages, 300)
    report = {
        "kind": "synthetic_test",
        "date": datetime.now().isoformat(timespec="seconds"),
        "preset": "a4",
        "dpi": 300,
        "max_corner_error_mean_px": max(r["corner_error_mean_px"] for r in results),
        "all_found": all(r["corners_found"] for r in results),
        "cases": results,
        "pdf": "all-pages.pdf",
        "note": "输入为合成图。真实照片测试尚未进行。",
    }
    (HERE / "results.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    print(json.dumps(report, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
