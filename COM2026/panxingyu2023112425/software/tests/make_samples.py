#!/usr/bin/env python3
"""生成用于扫描脚本测试的合成“手机俯拍”样例。

这些不是实拍照片，所以页面和测试结果都会明确标注为“合成测试图”。
真实纸张照片补入后，应当用同一套脚本再跑一次。
"""

from __future__ import annotations

import json
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
SAMPLES = HERE.parent / "samples"
SAMPLES.mkdir(parents=True, exist_ok=True)

FONT_REG = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"
FONT_MONO = r"C:\Windows\Fonts\consola.ttf"


def font(path: str, size: int):
    return ImageFont.truetype(path, size)


def make_page(title: str, subtitle: str, body: list[str], accent=(40, 100, 190)):
    """画一张干净的 A4 页面（1800×2546 左右）。"""
    w, h = 1240, 1754  # A4 比例
    page = Image.new("RGB", (w, h), (250, 249, 245))
    d = ImageDraw.Draw(page)

    # 顶部色条和页眉
    d.rectangle([0, 0, w, 18], fill=accent)
    d.text((86, 90), "ScanFold / 折页", font=font(FONT_REG, 30), fill=(80, 80, 80))
    d.text((86, 142), title, font=font(FONT_BOLD, 68), fill=(18, 18, 18))
    d.text((88, 232), subtitle, font=font(FONT_REG, 30), fill=(85, 85, 85))
    d.line([86, 292, w - 86, 292], fill=(190, 190, 185), width=2)

    # 信息表
    d.rounded_rectangle([86, 330, w - 86, 510], radius=14, fill=(239, 240, 235))
    d.text((116, 356), "测试条件", font=font(FONT_BOLD, 30), fill=(35, 35, 35))
    d.text((116, 420), "纸张：A4    ·    相机：手机主摄 1×    ·    支架高度：约 288 mm",
           font=font(FONT_REG, 26), fill=(60, 60, 60))
    d.text((116, 465), "环境：宿舍桌面 / 左侧窗户光 / 无闪光灯",
           font=font(FONT_REG, 26), fill=(60, 60, 60))

    # 正文
    y = 570
    for i, paragraph in enumerate(body):
        # 小标题
        d.text((86, y), f"0{i + 1}", font=font(FONT_MONO, 28), fill=accent)
        d.text((146, y - 2), paragraph[0], font=font(FONT_BOLD, 34), fill=(25, 25, 25))
        y += 56
        for line in paragraph[1]:
            d.text((86, y), line, font=font(FONT_REG, 27), fill=(45, 45, 45))
            y += 44
        y += 22

    # 手写感批注 + 高亮
    d.rectangle([90, y + 6, 370, y + 42], fill=(255, 225, 120))
    d.text((106, y + 11), "这一行被荧光笔标过", font=font(FONT_REG, 25), fill=(60, 50, 20))
    d.line([86, y + 110, 600, y + 104], fill=(190, 60, 50), width=4)
    d.text((620, y + 90), "手写批注：高度再抬高 20 mm",
           font=font(FONT_REG, 25), fill=(170, 45, 35))

    # 页脚
    d.line([86, h - 120, w - 86, h - 120], fill=(200, 200, 195), width=2)
    d.text((86, h - 88), "从代码到实物 · 期末项目 · 扫描脚本测试页",
           font=font(FONT_REG, 24), fill=(110, 110, 110))
    d.text((w - 150, h - 88), "1 / 1", font=font(FONT_MONO, 24), fill=(110, 110, 110))
    return page


def make_desk(w=1600, h=2200):
    rng = np.random.default_rng(20261218)
    base = np.zeros((h, w, 3), dtype=np.float32)
    # BGR：偏暖的深木色桌面
    base[:] = (37, 47, 58)
    # 低频光照
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    light = 0.78 + 0.38 * (1 - xx / w) * (1 - yy / h * 0.6)
    base *= light[..., None]
    # 木纹
    grain = (np.sin(xx * 0.018 + np.sin(yy * 0.01) * 2.2) * 4
             + np.sin(xx * 0.041 + yy * 0.003) * 2)
    base += grain[..., None]
    base += rng.normal(0, 4.0, (h, w, 1))
    return np.clip(base, 0, 255).astype(np.uint8)


def place_page(desk: np.ndarray, page: Image.Image, quad: np.ndarray,
               shadow: str = "soft") -> np.ndarray:
    """把页面透视贴到桌面上，保留已知的四角。"""
    h, w = desk.shape[:2]
    src = cv2.cvtColor(np.asarray(page), cv2.COLOR_RGB2BGR)
    ph, pw = src.shape[:2]
    corners = np.float32([[0, 0], [pw - 1, 0], [pw - 1, ph - 1], [0, ph - 1]])
    dst = np.float32(quad)
    matrix = cv2.getPerspectiveTransform(corners, dst)
    warped = cv2.warpPerspective(src, matrix, (w, h), flags=cv2.INTER_CUBIC,
                                 borderMode=cv2.BORDER_CONSTANT, borderValue=(255, 255, 255))
    mask = np.zeros((h, w), np.uint8)
    cv2.fillConvexPoly(mask, dst.astype(np.int32), 255)

    # 页面下方的投影：将纸面轮廓偏移、模糊后乘到桌面上
    if shadow != "none":
        sm = np.zeros((h, w), np.float32)
        offset = np.array([[22, 26], [22, 26], [22, 26], [22, 26]], dtype=np.float32)
        cv2.fillConvexPoly(sm, (dst + offset).astype(np.int32), 1.0)
        k = 51 if shadow == "soft" else 31
        sm = cv2.GaussianBlur(sm, (k, k), 0)
        desk = (desk.astype(np.float32) * (1 - 0.55 * sm[..., None])).clip(0, 255).astype(np.uint8)

    out = desk.copy()
    out[mask == 255] = warped[mask == 255]
    return out


def add_shadow_gradient(img: np.ndarray, strength: float = 0.32) -> np.ndarray:
    """模拟手/手机挡住左侧光，形成一块斜向阴影。"""
    h, w = img.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    # 从左上向右下的渐变，中间有一下凹
    t = np.clip((xx / w) * 0.8 + (1 - yy / h) * 0.55, 0, 1)
    shade = 1.0 - strength * np.clip((0.6 - t) / 0.6, 0, 1)
    out = img.astype(np.float32) * shade[..., None]
    return np.clip(out, 0, 255).astype(np.uint8)


def add_camera_softness(img: np.ndarray, blur: float = 0.7, noise: float = 3.0) -> np.ndarray:
    rng = np.random.default_rng(7)
    out = cv2.GaussianBlur(img, (0, 0), blur)
    out = out.astype(np.float32) + rng.normal(0, noise, out.shape)
    return np.clip(out, 0, 255).astype(np.uint8)


def main():
    page = make_page(
        "把纸拍成一张纸",
        "手机俯拍测试页 · 合成样例",
        [
            ("需求", [
                "要扫描的不是“照片”，是纸上的字。",
                "手举着拍，距离、角度和阴影每次都不一样，",
                "于是先做一个能把手机固定住的俯拍支架。",
            ]),
            ("结构", [
                "夹桌式底座不占桌面，立柱可以拆成两段。",
                "横臂向前伸 210 mm，手机竖放在桥形夹上。",
                "镜头离纸面约 288 mm，主摄 1× 可以覆盖 A4。",
            ]),
            ("处理", [
                "脚本找纸张四角，拉正，做白平衡和去阴影。",
                "输出 300 dpi，多个页面可以合并成一个 PDF。",
                "这张测试页放在深色桌面上，故意拍歪并加了阴影。",
            ]),
        ],
    )
    desk = make_desk()

    # 四角是真值，用于计算检测误差。坐标顺序是 TL, TR, BR, BL。
    cases = {
        "01-straight": {
            "quad": [[300, 265], [1260, 250], [1290, 1930], [275, 1945]],
            "shadow": "soft",
            "shade": 0.0,
            "note": "轻微倾斜、轻微投影",
        },
        "02-perspective": {
            "quad": [[230, 305], [1300, 190], [1380, 1888], [195, 1980]],
            "shadow": "soft",
            "shade": 0.10,
            "note": "更大的透视，右上方离相机更近",
        },
        "03-shadow": {
            "quad": [[280, 250], [1260, 315], [1360, 1910], [235, 1960]],
            "shadow": "hard",
            "shade": 0.36,
            "note": "强侧光阴影 + 纸上高亮",
        },
    }
    truths = {}
    for name, spec in cases.items():
        img = place_page(desk.copy(), page, np.array(spec["quad"], dtype=np.float32), spec["shadow"])
        if spec["shade"]:
            img = add_shadow_gradient(img, spec["shade"])
        img = add_camera_softness(img)
        path = SAMPLES / f"{name}.jpg"
        # cv2.imwrite 在 Windows 的非 ASCII 路径上会静默失败，改用 imencode。
        ok, buf = cv2.imencode(".jpg", img, [cv2.IMWRITE_JPEG_QUALITY, 94])
        if not ok:
            raise RuntimeError("JPEG encode failed")
        path.write_bytes(buf.tobytes())
        truths[name] = {
            "file": path.name,
            "quad": spec["quad"],
            "shadow": spec["shadow"],
            "shade": spec["shade"],
            "note": spec["note"],
        }
        print("wrote", path)

    (HERE / "synthetic_truth.json").write_text(
        json.dumps(truths, ensure_ascii=False, indent=2), encoding="utf-8"
    )


if __name__ == "__main__":
    main()
