"""H2：把 ESP32 摄像头抓到的图传到电脑并存盘。

ESP32 端跑 firmware/cam_server，它的 /capture 接口返回单帧 JPEG。
本脚本按固定间隔去拉图，存到 data/capture/，并用 OpenCV 校验能正常解码。

用法（conda run 在 Windows 会捕获 stdout，中文要用 --no-capture-output）：

    conda run -n deskpet --no-capture-output python src/cam_fetch.py --ip 192.168.1.23
    conda run -n deskpet --no-capture-output python src/cam_fetch.py --ip 192.168.1.23 -n 30 -i 0.5
    conda run -n deskpet --no-capture-output python src/cam_fetch.py --ip 192.168.1.23 --info

参数：
    --ip        ESP32 的 IP（串口监视器里 "浏览器打开 http://xxx" 那行）
    -n/--count  抓几张，默认 1
    -i/--interval  间隔秒数，默认 1.0
    -o/--out    存图目录，默认 data/capture
    --info      只查询 /info 后退出，不抓图

说明：data/ 已加入 .gitignore，抓的图不会入库。
"""

import argparse
import os
import time
import urllib.request
from datetime import datetime

import cv2
import numpy as np

OUT_DIR = "data/capture"


# 直连局域网设备，绕开系统代理：开着 Clash 之类的系统代理时，
# 192.168.x.x 这种内网地址会被 urllib 送进代理，导致 URLError
# （浏览器有自己的代理规则，所以浏览器能打开、Python 却连不上）
OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def fetch_jpeg(url: str, timeout: float = 5.0) -> bytes:
    """从 /capture 取一帧，校验确实是 JPEG。"""
    with OPENER.open(url, timeout=timeout) as resp:
        data = resp.read()
    if not data.startswith(b"\xff\xd8"):
        raise ValueError(f"返回的不是 JPEG（开头 {data[:2].hex()}，长度 {len(data)}）")
    return data


def decode_jpeg(data: bytes):
    """解码成 OpenCV 图像，失败返回 None。"""
    return cv2.imdecode(np.frombuffer(data, dtype=np.uint8), cv2.IMREAD_COLOR)


def main():
    parser = argparse.ArgumentParser(description="从 ESP32 摄像头拉图存档")
    parser.add_argument("--ip", required=True, help="ESP32 的 IP")
    parser.add_argument("--port", type=int, default=80)
    parser.add_argument("-n", "--count", type=int, default=1, help="抓几张，默认 1")
    parser.add_argument("-i", "--interval", type=float, default=1.0, help="间隔秒数")
    parser.add_argument("-o", "--out", default=OUT_DIR, help="存图目录")
    parser.add_argument("--timeout", type=float, default=5.0, help="单次请求超时秒数")
    parser.add_argument("--info", action="store_true", help="只查询 /info 后退出")
    args = parser.parse_args()

    base = f"http://{args.ip}:{args.port}"

    if args.info:
        try:
            with OPENER.open(f"{base}/info", timeout=args.timeout) as resp:
                print(resp.read().decode("utf-8", "replace"))
        except urllib.error.URLError as e:
            print(f"连不上 {base}：{e.reason}")
            print("排查：1) IP 是否用的串口监视器里那行  2) 电脑与 ESP32 是否同一 WiFi")
            print("      3) ping <IP> 通不通  4) 浏览器打开该 /info 试试")
        except Exception as e:
            print(f"查询 /info 失败（{type(e).__name__}）：{e}")
        return

    os.makedirs(args.out, exist_ok=True)
    ok = 0
    for i in range(args.count):
        t0 = time.time()
        try:
            data = fetch_jpeg(f"{base}/capture", timeout=args.timeout)
        except urllib.error.URLError as e:
            print(f"[{i + 1}/{args.count}] 连不上 {base}：{e.reason}")
            print("网络不通，不再重试。排查：")
            print("  1) IP 用串口监视器里 '浏览器打开 http://xxx' 那行的地址")
            print("  2) 电脑和 ESP32 必须在同一个 WiFi（ESP32 连手机热点，电脑也要连同一个）")
            print("  3) 手机热点可能开了 AP 隔离，设备之间互相访问不了 —— 换路由器或电脑开热点")
            print("  4) 浏览器直接打开该地址，能出图就说明板子和网络没问题")
            break
        except Exception as e:
            print(f"[{i + 1}/{args.count}] 抓拍失败（{type(e).__name__}）：{e}")
            continue
        cost_ms = (time.time() - t0) * 1000

        img = decode_jpeg(data)
        if img is None:
            print(f"[{i + 1}/{args.count}] JPEG 解码失败，{len(data)} 字节")
            continue

        name = datetime.now().strftime("%Y%m%d_%H%M%S_%f")[:-3] + ".jpg"
        path = os.path.join(args.out, name)
        with open(path, "wb") as f:
            f.write(data)

        h, w = img.shape[:2]
        print(f"[{i + 1}/{args.count}] {name}  {w}x{h}  {len(data)} 字节  耗时 {cost_ms:.0f} ms")
        ok += 1

        if i + 1 < args.count:
            time.sleep(args.interval)

    print(f"\n完成：成功 {ok}/{args.count}，图片在 {args.out}")


if __name__ == "__main__":
    main()
