# -*- coding: utf-8 -*-
"""
silero_gate.py —— Silero VAD 二次确认（2026-11-24 落码）

文档定位（状态机设计.md L72 / 供电与低功耗方案.md L243）：
  webrtcvad 在 audio 线程逐帧快筛（省 CPU），分段完成后用 Silero 整段复核，
  拦截 webrtcvad 的环境音误触发（风扇/敲击/交通噪声等）——被拒段不进声纹门禁/ASR。

用法：
  from silero_gate import has_speech
  ok, speech_ms = has_speech(pcm_bytes)   # s16le/16kHz/mono

模型懒加载（首次调用 ~2s，此后常驻）；CPU 上复核 2 秒段约 60ms，
放在段提交点同步跑即可，不阻塞 30ms 帧节奏（stream 缓冲本就允许短暂累积）。
"""

import threading

import numpy as np

MIN_SPEECH_MS = 100    # 段内语音总时长下限（低于此视为误触发段）
THRESHOLD = 0.25       # Silero 语音概率阈值（2026-11-25：耳语/压嗓发声概率落在
                       # 0.25~0.5，默认 0.5 会整段误杀；降阈后环境音误放行由
                       # 声纹门禁兜底——CAM++ 分数不受耳语影响，实测耳语模板
                       # self 0.79 vs 环境 ~0.5，区分度 0.154 合格）

_model = None
_TORCH_LOCK = threading.Lock()   # 2026-11-24 晚：torch 模型跨线程并发调用曾死锁进程


def _get_model():
    global _model
    if _model is None:
        from silero_vad import load_silero_vad
        _model = load_silero_vad()
    return _model


def has_speech(pcm_bytes):
    """整段复核。返回 (是否含语音, 语音总毫秒数)"""
    import warnings
    with warnings.catch_warnings():
        warnings.simplefilter("ignore")   # 压掉 torch.jit.load FutureWarning
        from silero_vad import get_speech_timestamps
        pcm = np.frombuffer(pcm_bytes, dtype=np.int16).astype(np.float32) / 32768.0
        if pcm.size < 1600:               # <100ms 不值得复核
            return False, 0
        with _TORCH_LOCK:                 # 模型推理串行化（防跨线程死锁）
            ts = get_speech_timestamps(pcm, _get_model(), sampling_rate=16000,
                                       threshold=THRESHOLD, min_speech_duration_ms=150)
        ms = sum(t["end"] - t["start"] for t in ts) / 16   # 样本数 / 16 = ms
        return ms >= MIN_SPEECH_MS, int(ms)
