# -*- coding: utf-8 -*-
"""pc_console.detect_cmd 动作词识别回归测试（2026-11-25 落盘）。

背景：8b1e478 提交声称"单测9/9"但测试文件未入库，本文件补上可复现的回归。
运行：conda run -n deskpet --no-capture-output python test_actions.py
注意：import pc_console 只加载模块（Flask 服务在 __main__ 里，不会启动）。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pc_console import detect_cmd, normalize_asr_text, is_name_only

CASES = [
    # (语音文本, 期望指令 dict 或 None)
    ("向左",            {"dp": -30}),   # 默认步长 30
    ("右转一下",         {"dp": 30}),
    ("往左看",          {"dp": -30}),
    ("向左45度",        {"dp": -45}),   # 自定义角度
    ("抬头20度",        {"dt": 20}),
    ("低头",            {"dt": -15}),   # 默认 15
    ("往上",            {"dt": 15}),
    ("回中",            {"ap": 90, "at": 90}),
    ("拍照",            {"cap": 1}),
    ("向左200度",       {"dp": -30}),   # 幅度越界(>120)回落默认
    ("抬头0度",         {"dt": 15}),    # 0 越界(下限1)回落默认
    ("今天天气不错",     None),          # 非动作词
    # 2026-12-11：同一句多个动作词，最后出现者优先
    ("低头啊我让你低头低头抬头", {"dt": 15}),
    ("先抬头再低头",       {"dt": -15}),
    ("向左再向右",        {"dp": 30}),
    ("卢克请你左转",      {"dp": -30}),  # 名字+命令
]

fails = 0
for i, (text, want) in enumerate(CASES, 1):
    got = detect_cmd(text)
    ok = got == want
    print(f"[{i}/{len(CASES)}] detect_cmd({text!r}) -> {got}  {'ok' if ok else 'FAIL'}")
    if not ok:
        fails += 1

TEXT_CASES = [
    ("卢客请你左转", "卢克请你左转"),
    ("顾客请你左转", "卢克请你左转"),
    ("说你的名字叫独个。", "说你的名字叫卢克。"),
    ("你的名叫克。", "你的名字叫卢克。"),
    ("如贺，在吗", "卢克，在吗"),
    ("今天顾客很多", "今天顾客很多"),   # 非句首/命令语境，不误纠
]
for i, (src, want) in enumerate(TEXT_CASES, 1):
    got = normalize_asr_text(src)
    ok = got == want
    print(f"[T{i}/{len(TEXT_CASES)}] normalize({src!r}) -> {got!r}  {'ok' if ok else 'FAIL'}")
    if not ok:
        fails += 1

WAKE_CASES = [
    ("卢克", True), ("卢客，在吗", True), ("卢克请你左转", False), ("今天天气不错", False),
]
for i, (src, want) in enumerate(WAKE_CASES, 1):
    got = is_name_only(src)
    ok = got == want
    print(f"[W{i}/{len(WAKE_CASES)}] is_name_only({src!r}) -> {got}  {'ok' if ok else 'FAIL'}")
    if not ok:
        fails += 1

if fails:
    print(f"\nFAIL: {fails} case(s) failed")
    sys.exit(1)
print(f"\nPASS: {len(CASES)+len(TEXT_CASES)+len(WAKE_CASES)}/"
      f"{len(CASES)+len(TEXT_CASES)+len(WAKE_CASES)}")
