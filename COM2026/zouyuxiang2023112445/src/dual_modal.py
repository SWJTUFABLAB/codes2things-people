"""H4 双模态串联：ESP32 摄像头（或本地摄像头）+ 电脑麦克风 → 双模态判定。

把已经各自跑通的 G1（人脸朝向）和 G2（声纹）串成一条链路：
    看到正脸  &&  认出主人声音  →  判定"在跟它说话"

复用而非重写：判定逻辑取自 src/face_demo.py 与 src/voice_demo.py，本文件只做接线。
（本文件里的 judge() 是纯函数，将来要拆 src/judge.py 时可直接搬走。）

用法（conda run 在 Windows 会捕获 stdout，中文要加 --no-capture-output）：

    # 先注册主人声纹（只需做一次）
    conda run -n deskpet --no-capture-output python src/dual_modal.py --enroll

    # 用 ESP32 摄像头（推荐，这就是 H4 的目标形态）
    conda run -n deskpet --no-capture-output python src/dual_modal.py --ip 192.168.1.23

    # ESP32 没开机时，先用本地摄像头跑通逻辑
    conda run -n deskpet --no-capture-output python src/dual_modal.py --local

参数：
    --ip        ESP32 的 IP（串口监视器里 "浏览器打开 http://xxx" 那行）
    --local     用电脑摄像头（默认 index 0），不连 ESP32
    --cam       本地摄像头索引，默认 0
    --enroll    只做声纹注册，注册完退出
    --show      显示画面窗口（默认开），无显示器环境用 --no-show

每轮的判定流程：
    1. 抓一帧（ESP32 /capture 或 本地摄像头）
    2. MediaPipe 解算偏航角 → 是否正对（|yaw| < 20°）
    3. 按回车录 3 秒 → sherpa-onnx CAM++ 提 embedding → 与注册声纹比余弦相似度（>=0.5 判同一人）
    4. 两项都满足 → "在跟它说话"；否则指出是哪一项不满足

按 q + 回车退出。
"""

import argparse
import os
import sys
import time
from datetime import datetime

import cv2
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import cam_fetch
import face_demo
import judge as judge_mod
import voice_demo
import mediapipe as mp
from mediapipe.tasks import python as mp_python
from mediapipe.tasks.python import vision

# judge() 已拆出到 src/judge.py（2026-11-24，状态机设计 E7 口径：
# owner and (front or wake)，wake 未实现时与本文件旧逻辑等价）
judge = judge_mod.judge


class FrameSource:
    """帧来源：ESP32 抓拍 或 本地摄像头，对外只暴露 read()。"""

    def __init__(self, ip=None, cam_index=0):
        self.ip = ip
        self.cap = None
        if ip is None:
            self.cap = cv2.VideoCapture(cam_index)
            if not self.cap.isOpened():
                raise RuntimeError(f"打不开本地摄像头（索引 {cam_index}）")

    def read(self):
        if self.ip:
            data = cam_fetch.fetch_jpeg(f"http://{self.ip}/capture", timeout=5.0)
            img = cam_fetch.decode_jpeg(data)
            if img is None:
                raise RuntimeError("ESP32 返回的 JPEG 解码失败")
            return img
        ok, frame = self.cap.read()
        if not ok:
            raise RuntimeError("读取本地摄像头失败")
        return frame

    def release(self):
        if self.cap:
            self.cap.release()


def build_landmarker():
    if not os.path.exists(face_demo.MODEL_PATH):
        raise RuntimeError(f"人脸模型不存在：{face_demo.MODEL_PATH}（下载方式见 docs/环境搭建.md 第 5 节）")
    options = vision.FaceLandmarkerOptions(
        base_options=mp_python.BaseOptions(model_asset_path=face_demo.MODEL_PATH),
        running_mode=vision.RunningMode.VIDEO,
        num_faces=1,
        min_face_detection_confidence=0.5,
        min_face_presence_confidence=0.5,
    )
    return vision.FaceLandmarker.create_from_options(options)


def detect_yaw(landmarker, frame):
    """返回 (yaw 或 None, 是否检测到脸)"""
    height, width = frame.shape[:2]
    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb)
    result = landmarker.detect_for_video(mp_image, int(time.time() * 1000))
    if not result.face_landmarks:
        return None, False
    return face_demo.yaw_from_landmarks(result.face_landmarks[0], width, height), True


def annotate(frame, yaw, verdict, respond):
    """在画面上写判定结果，方便肉眼确认"""
    color = (70, 200, 70) if respond else (60, 60, 220)
    y = 40
    for text in [f"yaw {yaw:+.1f}" if yaw is not None else "未检测到人脸", verdict]:
        cv2.putText(frame, text, (20, y), cv2.FONT_HERSHEY_SIMPLEX, 0.9, color, 2)
        y += 40
    return frame


def run_session(src, landmarker, extractor, show=True):
    print("\n每轮：倒计时 3 秒 → 抓一帧 → 录音 3 秒（此时说话）→ 出判定")
    n = 0
    while True:
        try:
            cmd = input(f"\n───── 第 {n + 1} 轮 ───── [回车] 开始  [q+回车] 退出：").strip().lower()
        except (EOFError, KeyboardInterrupt):
            print("\n已退出")
            break
        if cmd == "q":
            print("已退出")
            break
        n += 1

        # ---- 倒计时：留时间摆好姿势 ----
        for k in (3, 2, 1):
            print(f"  {k} 秒后抓拍 + 录音，请正对镜头准备说话...")
            time.sleep(1)

        # ---- 抓拍（此刻才抓，帧和音频同一时间窗） ----
        try:
            frame = src.read()
        except Exception as e:
            print(f"取帧失败：{e}")
            print("ESP32 的话检查 IP 与 WiFi；本地的话检查摄像头占用")
            break
        print("  [抓拍] 完成 → 正在判正脸")

        yaw, _ = detect_yaw(landmarker, frame)
        print("  [录音 3 秒] 开始说话")

        # ---- 声纹（不再二次确认，直接录） ----
        samples = voice_demo.record(confirm=False, duration=voice_demo.DURATION)
        wav_path = os.path.join("data", "voice", "test",
                                "dm_" + datetime.now().strftime("%Y%m%d_%H%M%S") + ".wav")
        os.makedirs(os.path.dirname(wav_path), exist_ok=True)
        voice_demo.save_wav(wav_path, samples)
        if not os.path.exists(voice_demo.ENROLL_NPY):
            print("还没注册声纹，先跑 --enroll")
            break
        master = np.load(voice_demo.ENROLL_NPY)
        score = voice_demo.cosine_similarity(master, voice_demo.extract_embedding(extractor, wav_path))

        respond, verdict = judge(yaw, score)
        yaw_text = "无" if yaw is None else f"{yaw:+.1f}°"
        print(f"  ── 结果 ──  正脸：{yaw_text}   声纹：{score:.3f}")
        print(f"  判定：{'✔ ' if respond else '✘ '}{verdict}")

        if show:
            # 窗口只在展示期存在（waitKey 在泵消息，窗口不会"未响应"），
            # 展示完立即销毁，绝不让窗口跨过下面的 input()——
            # 否则主线程阻塞在 stdin 时窗口失去消息泵，Windows 会判定无响应并死锁。
            cv2.imshow("dual_modal", annotate(frame, yaw, verdict, respond))
            cv2.waitKey(2500)
            cv2.destroyAllWindows()
        print("  （画面窗口已自动关闭）")


def main():
    parser = argparse.ArgumentParser(description="H4 双模态串联")
    parser.add_argument("--ip", help="ESP32 的 IP；不填且不加 --local 则报错")
    parser.add_argument("--port", type=int, default=80)
    parser.add_argument("--local", action="store_true", help="用电脑摄像头")
    parser.add_argument("--cam", type=int, default=0)
    parser.add_argument("--enroll", action="store_true", help="只做声纹注册")
    parser.add_argument("--no-show", action="store_true", help="不弹画面窗口")
    args = parser.parse_args()

    if args.enroll:
        if not os.path.exists(voice_demo.MODEL_PATH):
            print(f"声纹模型不存在：{voice_demo.MODEL_PATH}")
            return
        voice_demo.ensure_dirs()
        voice_demo.enroll(voice_demo.build_extractor())
        return

    if not args.ip and not args.local:
        parser.error("必须给 --ip（ESP32）或 --local（电脑摄像头）")

    if not os.path.exists(voice_demo.ENROLL_NPY):
        print(f"还没注册声纹（缺 {voice_demo.ENROLL_NPY}），先跑：")
        print("  conda run -n deskpet --no-capture-output python src/dual_modal.py --enroll")
        return

    src_ip = None if args.local else args.ip
    if src_ip:
        print(f"帧来源：ESP32 http://{src_ip}/capture")
    else:
        print(f"帧来源：本地摄像头 index {args.cam}")

    src = FrameSource(ip=src_ip, cam_index=args.cam)
    landmarker = build_landmarker()
    extractor = voice_demo.build_extractor()
    try:
        run_session(src, landmarker, extractor, show=not args.no_show)
    except KeyboardInterrupt:
        print("\n已中断退出")
    finally:
        src.release()
        landmarker.close()
        cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
