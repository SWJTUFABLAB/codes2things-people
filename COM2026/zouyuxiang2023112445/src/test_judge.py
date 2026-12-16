# -*- coding: utf-8 -*-
"""judge.py 双模态判定回归测试（2026-11-25 落盘，补审查缺口：单测可复现）。

运行：conda run -n deskpet --no-capture-output python src/test_judge.py
纯标准库 assert，无 pytest 依赖；全过打印 PASS，任何失败非零退出。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from judge import judge

CASES = [
    # (yaw, voice_score, wake, 期望respond, 期望说明含关键词)
    (10.0, 0.8, False, True,  "正脸"),          # 正脸+主人 → 响应
    (25.0, 0.8, True,  True,  "唤醒词"),         # 脸不正但唤醒词命中 → 响应
    (25.0, 0.8, False, False, "正对镜头"),        # 主人声音但脸不正
    (10.0, 0.4, False, False, "声音不是主人"),    # 脸正但非主人
    (None, None, False, False, "没看到正脸"),     # 两模态都没结果
    (None, 0.8, False, False, "正对镜头"),        # 没检测到脸，视为不正
    (10.0, None, False, False, "声音不是主人"),   # 声纹没结果，视为非主人
]

fails = 0
for i, (yaw, score, wake, want_respond, want_word) in enumerate(CASES, 1):
    respond, msg = judge(yaw, score, wake)
    ok = respond == want_respond and want_word in msg
    print(f"[{i}/{'%d' % len(CASES)}] judge({yaw},{score},wake={wake}) -> "
          f"{respond}, {msg!r}  {'ok' if ok else 'FAIL'}")
    if not ok:
        fails += 1

if fails:
    print(f"\nFAIL: {fails} case(s) failed")
    sys.exit(1)
print(f"\nPASS: {len(CASES)}/{len(CASES)}")
