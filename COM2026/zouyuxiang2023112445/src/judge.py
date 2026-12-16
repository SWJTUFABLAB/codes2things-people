# -*- coding: utf-8 -*-
"""judge.py —— 双模态判定纯函数（2026-11-24 从 dual_modal.py 拆出，H6 行为层共用）

判据（状态机设计.md E7）：owner and (front or wake)
  owner：声纹相似度 >= VOICE_THRESHOLD（CAM++ 余弦相似度，出处 src/voice_demo.py）
  front：|yaw| < YAW_THRESHOLD（MediaPipe 偏航角，出处 src/face_demo.py）
  wake ：唤醒词命中（尚未实现，恒 False；接口保留，接通后只需传入参数）

入参均可为 None（该模态没拿到结果 -> 判 False）。
"""

YAW_THRESHOLD = 20.0     # 度；与 face_demo 保持一致
VOICE_THRESHOLD = 0.5    # 余弦相似度；与 voice_demo 保持一致


def judge(yaw, voice_score, wake=False):
    """双模态判定纯函数。返回 (是否响应, 一句话说明)"""
    front = yaw is not None and abs(yaw) < YAW_THRESHOLD
    owner = voice_score is not None and voice_score >= VOICE_THRESHOLD

    if owner and (front or wake):
        why = "唤醒词" if (wake and not front) else "正脸"
        return True, f"主人声音 + {why} → 在跟它说话"
    if not owner and not front and not wake:
        return False, "没看到正脸，也不是主人声音"
    if not owner:
        return False, "脸正对着，但声音不是主人"
    return False, "声音是主人，但脸没正对（请正对镜头或说唤醒词）"
