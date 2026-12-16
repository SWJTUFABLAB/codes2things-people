# -*- coding: utf-8 -*-
# Silero VAD 二次确认离线测试（2026-11-24）
import numpy as np, time, os, wave
from silero_gate import has_speech

def to_pcm(x):
    return (np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes()

cases = []
cases.append(("白噪声 2s", to_pcm(np.random.randn(32000) * 0.05), False))
t = np.arange(32000)
cases.append(("低频嗡声 2s", to_pcm(np.sin(2 * np.pi * 80 * t / 16000) * 0.15 + np.random.randn(32000) * 0.02), False))
cases.append(("静音 2s", to_pcm(np.zeros(32000)), False))
x = np.zeros(32000)
for s in (0, 0.3, 0.6, 0.9):
    i = int(s * 16000); x[i:i + 800] = np.random.randn(800) * 0.6
cases.append(("脉冲敲击串 2s", to_pcm(x), False))

for name, pcm, expect in cases:
    st = time.time(); ok, ms = has_speech(pcm); dt = (time.time() - st) * 1000
    mark = "OK" if ok == expect else "!! 不符"
    verdict = "语音" if ok else "非语音"
    print(f"{name}: 语音{ms}ms 判={verdict} ({dt:.0f}ms) [{mark}]")

print()
seg_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "segments")
hist = sorted((f for f in os.listdir(seg_dir) if f.endswith(".wav")), reverse=True)[:8] if os.path.isdir(seg_dir) else []
for f in hist:
    try:
        w = wave.open(os.path.join(seg_dir, f)); n = w.getnframes()
        pcm = w.readframes(n); w.close()
        st = time.time(); ok, ms = has_speech(pcm); dt = (time.time() - st) * 1000
        verdict = "语音" if ok else "拒"
        print(f"{f}: {n/16000:.1f}s -> 语音{ms}ms 判={verdict} ({dt:.0f}ms)")
    except Exception as e:
        print(f, "ERR", e)
if not hist:
    print("(segments 目录无历史分段，跳过实测)")
