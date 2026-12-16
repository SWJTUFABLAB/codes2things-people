"""demo1 人脸朝向：摄像头 + MediaPipe FaceLandmarker，实时输出偏航角 yaw。

运行：
    conda activate deskpet
    python src/face_demo.py

说明：mediapipe 1.x 移除了旧的 mp.solutions API，这里用 Tasks API + 本地模型文件
      models/face_landmarker.task。姿态用 solvePnP 解算：6 个关键点 + 通用人脸三维坐标。
"""

import os
import time

import cv2
import numpy as np
import mediapipe as mp
from mediapipe.tasks import python as mp_python
from mediapipe.tasks.python import vision

# 模型路径按脚本自身位置定位，这样从任何目录运行都找得到
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODEL_PATH = os.path.join(ROOT, "models", "face_landmarker.task")
CAMERA_INDEX = 0
YAW_THRESHOLD = 20.0  # |yaw| 小于该值判为"正对"

# 6 个关键点的通用人脸三维坐标（鼻尖为原点，Y 向上，Z 朝脸外）
MODEL_POINTS = np.array([
    (0.0, 0.0, 0.0),           # 1   鼻尖
    (0.0, -330.0, -65.0),      # 152 下巴
    (-225.0, 170.0, -135.0),   # 33  左眼外角
    (225.0, 170.0, -135.0),    # 263 右眼外角
    (-150.0, -150.0, -125.0),  # 61  左嘴角
    (150.0, -150.0, -125.0),   # 291 右嘴角
], dtype=np.float64)

LM_INDEXES = [1, 152, 33, 263, 61, 291]


def build_camera_matrix(width, height):
    """用画面尺寸估一个相机内参，焦距取画面宽度即可满足 demo 精度"""
    focal = float(width)
    return np.array([[focal, 0.0, width / 2.0],
                     [0.0, focal, height / 2.0],
                     [0.0, 0.0, 1.0]], dtype=np.float64)


def yaw_from_landmarks(landmarks, width, height):
    """输入归一化关键点，返回偏航角（度）。解不出返回 None"""
    pts = np.array(
        [[landmarks[i].x * width, landmarks[i].y * height] for i in LM_INDEXES],
        dtype=np.float64,
    )
    ok, rvec, _ = cv2.solvePnP(
        MODEL_POINTS, pts, build_camera_matrix(width, height), None
    )
    if not ok:
        return None
    rmat, _ = cv2.Rodrigues(rvec)
    angles, _, _, _, _, _ = cv2.RQDecomp3x3(rmat)
    return float(angles[1])  # 依次为 pitch、yaw、roll


def main():
    if not os.path.exists(MODEL_PATH):
        print(f"模型文件不存在：{MODEL_PATH}")
        print("下载方式见 docs/环境搭建.md 第 5 节")
        return

    options = vision.FaceLandmarkerOptions(
        base_options=mp_python.BaseOptions(model_asset_path=MODEL_PATH),
        running_mode=vision.RunningMode.VIDEO,
        num_faces=1,
        min_face_detection_confidence=0.5,
        min_face_presence_confidence=0.5,
        output_face_blendshapes=False,
        output_facial_transformation_matrixes=False,
    )

    cap = cv2.VideoCapture(CAMERA_INDEX)
    if not cap.isOpened():
        print(f"打不开摄像头（索引 {CAMERA_INDEX}），改文件顶部 CAMERA_INDEX 或检查设备占用")
        return

    landmarker = vision.FaceLandmarker.create_from_options(options)
    print("已启动，按 q 退出")

    try:
        while True:
            ok, frame = cap.read()
            if not ok:
                print("读取摄像头画面失败")
                break

            height, width = frame.shape[:2]
            rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
            mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb)
            result = landmarker.detect_for_video(mp_image, int(time.time() * 1000))

            if not result.face_landmarks:
                cv2.putText(frame, "未检测到人脸", (20, 40),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.9, (100, 100, 100), 2)
            else:
                yaw = yaw_from_landmarks(result.face_landmarks[0], width, height)
                if yaw is None:
                    cv2.putText(frame, "姿态解算失败", (20, 40),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.9, (100, 100, 100), 2)
                else:
                    front = abs(yaw) < YAW_THRESHOLD
                    text = f"yaw {yaw:+.1f}    {'正对' if front else '偏转'}"
                    color = (70, 160, 70) if front else (60, 60, 210)
                    cv2.putText(frame, text, (20, 40),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.9, color, 2)

            cv2.imshow("face_demo", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    finally:
        cap.release()
        cv2.destroyAllWindows()
        landmarker.close()


if __name__ == "__main__":
    main()
