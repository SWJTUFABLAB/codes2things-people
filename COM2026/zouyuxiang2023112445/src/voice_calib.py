#!/usr/bin/env python3
"""声纹标定——《声纹漂移与标定方案.md》「先量」步骤的工具化。

量化「条件变化」（距离/音量/噪声）对相似度的影响，判定固定阈值 0.5 是否够用。

用法（在真实使用环境下跑；换麦克风后必须重跑）:
  conda run -n deskpet --no-capture-output python src/voice_calib.py

前置: 已用 dual_modal.py --enroll 在【同一环境】注册（3 段平均模板）。

输出: 终端结果表 + data/voice/calib/calib_<日期>.json（可直接回填文档）。

判据（方案文档原文）:
  本人最低分 > 他人最高分 + 0.2 → 固定阈值够用，不做初始化逻辑
  间隙 < 0.1                    → 必须做开机自适应阈值（对策②：阈值 = S_self × 0.8）
"""
import json
import os
import sys
import time
import datetime

import numpy as np

import voice_demo as vd

# (类型, 条件名, 操作提示)
COND = [
    ("self",  "正常坐姿、正常音量（基线）", "坐在平时用它的位置，正常说话"),
    ("self",  "离麦克风 1 米",             "往后退到约 1 米，正常音量说话"),
    ("self",  "故意小声",                 "音量压到刚能听清的程度"),
    ("self",  "背景有音乐/开窗（噪声）",    "手机放点音乐或开窗，再正常音量说话"),
    ("self",  "换一天再录（可跳过）",       "另一天在同一位置再录一次基线"),
    ("other", "别人说一句（负样本）",       "换个人说，或手机外放一段别人的语音"),
]


def main():
    if not os.path.exists(vd.ENROLL_NPY):
        sys.exit("还没有声纹模板：先跑 dual_modal.py --enroll（在同一环境注册 3 段）")
    master = np.load(vd.ENROLL_NPY)
    extractor = vd.build_extractor()
    out_dir = os.path.join("data", "voice", "calib")
    os.makedirs(out_dir, exist_ok=True)
    tag = datetime.datetime.now().strftime("%Y%m%d")

    print("\n=== 声纹标定 ===")
    print("环境越接近真实使用场景越好。每段 3 秒；输入 s 可跳过该段。\n")
    rows = []
    for i, (kind, name, tip) in enumerate(COND, 1):
        cmd = input(f"[{i}/6] {name}\n    {tip}\n    回车开始 / s 跳过：").strip().lower()
        if cmd == "s":
            print("  （跳过）\n")
            rows.append({"i": i, "kind": kind, "cond": name, "score": None, "skipped": True})
            continue
        for k in (3, 2, 1):                      # 留时间摆好姿势/调音量
            print(f"    {k} 秒后开始录音...")
            time.sleep(1)
        samples = vd.record(f"    {i}/6 {name}", confirm=False)
        wav = os.path.join(out_dir, f"calib_{tag}_{i}_{kind}.wav")
        vd.save_wav(wav, samples)
        score = vd.cosine_similarity(master, vd.extract_embedding(extractor, wav))
        print(f"  相似度：{score:.3f}\n")
        rows.append({"i": i, "kind": kind, "cond": name,
                     "score": round(score, 3), "wav": wav})

    self_scores = [r["score"] for r in rows if r["kind"] == "self" and r.get("score") is not None]
    other_scores = [r["score"] for r in rows if r["kind"] == "other" and r.get("score") is not None]

    print("\n=== 标定结果 ===")
    for r in rows:
        s = "—（跳过）" if r.get("score") is None else f"{r['score']:.3f}"
        who = "本人" if r["kind"] == "self" else "他人"
        print(f"  {r['i']}. [{who}] {r['cond']}：{s}")

    if not self_scores:
        sys.exit("本人段全部跳过，无法判定")

    smin, smax = min(self_scores), max(self_scores)
    print(f"\n  本人区间：{smin:.3f} ~ {smax:.3f}")
    gap = None
    if other_scores:
        gap = smin - max(other_scores)
        print(f"  他人最高：{max(other_scores):.3f}")
        print(f"  间隙（本人最低 − 他人最高）：{gap:+.3f}")
        if gap >= 0.2:
            print("  结论：固定阈值 0.5 够用，暂不需要初始化逻辑（对策②③ 暂缓）")
        elif gap < 0.1:
            print("  结论：间隙 < 0.1，必须上开机自适应阈值（对策②：阈值 = S_self × 0.8）")
        else:
            print("  结论：间隙 0.1~0.2，建议上对策②（自适应阈值），③ 可选")
    else:
        print("  （无他人负样本，无法判间隙；补录条件 6 后重跑）")

    out = {"date": tag, "threshold": 0.5, "rows": rows,
           "self_min": round(smin, 3), "self_max": round(smax, 3),
           "other_max": round(max(other_scores), 3) if other_scores else None,
           "gap": round(gap, 3) if gap is not None else None}
    jpath = os.path.join(out_dir, f"calib_{tag}.json")
    with open(jpath, "w", encoding="utf-8") as f:
        json.dump(out, f, ensure_ascii=False, indent=2)
    print(f"\n已保存：{jpath}（数据可直接回填《声纹漂移与标定方案.md》）")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n已中断退出")
