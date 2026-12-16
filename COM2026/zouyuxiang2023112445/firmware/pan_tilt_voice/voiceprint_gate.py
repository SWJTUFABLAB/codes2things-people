#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""声纹门禁：把 src/voice_demo.py 的 CAM++/3D-Speaker 声纹接进控制台主链路。

与独立 demo 的区别（修掉原有初始化缺陷）：
  - 模板必须来自 S3 的 INMP441（与推流同链路），旧 PC 麦克风模板标记为 mismatch 并要求重录；
  - 加载时校验模型/模板存在、维度、NaN、全零，失败只返回状态不抛异常；
  - 阈值不再写死 0.5：注册时用段间自相似度 S_self 标定 threshold = clamp(S_self*0.72)，
    只在显式提供 data/voice/neg/neg_*.wav 负样本时再按负样本上限抬高，
    解决"跨设备漂移下固定阈值两尾交叠"与"历史主人语音被误当负样本抬高阈值"；
  - 注册模板归一化（原 voice_demo.enroll 只做 mean，未归一化）。

路径约定：本文件在 firmware/pan_tilt_voice/，仓库根往上两级。
模板与 profile 存 data/voice/enroll/，该目录已在 .gitignore，不入库。
"""
import json
import os
import threading
import time

import numpy as np

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
MODEL_PATH = os.path.join(ROOT, "models", "campplus", "model.onnx")
ENROLL_DIR = os.path.join(ROOT, "data", "voice", "enroll")
NPY = os.path.join(ENROLL_DIR, "s3_master_emb.npy")          # S3 链路模板
LEGACY_NPY = os.path.join(ENROLL_DIR, "master_emb.npy")      # 旧 PC 麦克风模板
PROFILE = os.path.join(ENROLL_DIR, "voiceprint_profile.json")
SAMPLE_RATE = 16000
DEFAULT_THRESHOLD = 0.5
MIN_THRESHOLD = 0.45
MAX_THRESHOLD = 0.90
MIN_GAP = 0.12                 # 主人与环境音的最小分数间隔，低于此判区分度不足
SELF_THRESHOLD_FACTOR = 0.72   # 2026-12-11：0.8 过严（self 0.77→thr 0.616，实测主人 0.568 被拒）

_extractor = None
_INFER_LOCK = threading.Lock()   # 2026-11-24 晚：模型跨线程并发调用曾死锁进程
_master = None
_status = {
    "ok": False, "reason": "未加载", "threshold": DEFAULT_THRESHOLD,
    "source": "", "dim": 0, "mismatch": False, "self_score": None,
    "neg_mean": None, "neg_max": None, "gap": None, "last_score": None,
}


def _unit(v):
    n = float(np.linalg.norm(v))
    return v / n if n > 1e-8 else v


def _check_emb(emb):
    if emb is None or emb.ndim != 1 or emb.size < 16:
        raise ValueError("模板维度异常")
    if not np.all(np.isfinite(emb)):
        raise ValueError("模板含 NaN/Inf")
    if float(np.linalg.norm(emb)) < 1e-6:
        raise ValueError("模板为全零向量")


def _build_extractor():
    global _extractor
    if _extractor is None:
        import sherpa_onnx as so
        cfg = so.SpeakerEmbeddingExtractorConfig(
            model=MODEL_PATH, num_threads=2, provider="cpu")
        _extractor = so.SpeakerEmbeddingExtractor(cfg)
    return _extractor


def load(force=False):
    """加载模型 + 模板。任何失败都记录 reason 并返回状态字典，绝不抛给调用方。"""
    global _master, _status
    if _status["ok"] and not force:
        return dict(_status)
    _status = {"ok": False, "reason": "未加载", "threshold": DEFAULT_THRESHOLD,
               "source": "", "dim": 0, "mismatch": False, "self_score": None,
               "neg_mean": None, "neg_max": None, "gap": None,
               "last_score": _status.get("last_score")}
    try:
        if not os.path.exists(MODEL_PATH):
            _status["reason"] = "声纹模型缺失（models/campplus/model.onnx）"
            return dict(_status)
        _build_extractor()                       # 先验证模型确实能加载
        if os.path.exists(NPY) and os.path.exists(PROFILE):
            emb = np.load(NPY).astype(np.float32)
            _check_emb(emb)
            with open(PROFILE, "r", encoding="utf-8") as f:
                prof = json.load(f)
            _master = _unit(emb)
            thr = float(prof.get("threshold", DEFAULT_THRESHOLD))
            gap = prof.get("gap")
            ok = gap is None or gap >= MIN_GAP
            _status.update(ok=ok,
                           reason=("已加载 S3 模板" if ok else
                                   f"区分度不足（间隔 {gap}），请安静环境重新注册声纹"),
                           threshold=thr,
                           source=prof.get("source", "S3-INMP441-TCP"),
                           dim=int(emb.size), mismatch=False,
                           self_score=prof.get("self_score"),
                           neg_mean=prof.get("neg_mean"), neg_max=prof.get("neg_max"),
                           gap=gap)
        elif os.path.exists(LEGACY_NPY):
            emb = np.load(LEGACY_NPY).astype(np.float32)
            _check_emb(emb)
            _master = _unit(emb)
            _status.update(ok=False, reason="旧模板来自 PC 麦克风，与 S3 链路不匹配：请点[重新注册声纹]",
                           source="legacy-PC-mic", dim=int(emb.size), mismatch=True)
        else:
            _status["reason"] = "没有声纹模板：请点[重新注册声纹]对 S3 说 3 句话"
    except Exception as e:
        _status["reason"] = f"加载失败: {e}"
    return dict(_status)


def status():
    return dict(_status)


def set_last_score(score):
    _status["last_score"] = round(float(score), 3)


def threshold():
    return float(_status["threshold"])


def ready():
    return bool(_status["ok"])


def extract_embedding(wav_path):
    """从 16kHz wav 提 192 维 embedding（归一化）"""
    import soundfile as sf
    samples, sr = sf.read(wav_path, dtype="float32")
    if samples.ndim > 1:
        samples = samples.mean(axis=1)
    if sr != SAMPLE_RATE:
        raise ValueError(f"采样率 {sr} != {SAMPLE_RATE}")
    if samples.size < SAMPLE_RATE // 2:
        raise ValueError("音频过短（<0.5s）")
    ex = _build_extractor()
    stream = ex.create_stream()
    stream.accept_waveform(SAMPLE_RATE, samples)
    stream.input_finished()
    with _INFER_LOCK:                     # 推理串行化（2026-11-24：跨线程并发曾死锁）
        emb = np.array(ex.compute(stream), dtype=np.float32)
    _check_emb(emb)
    return _unit(emb)


def score_wav(wav_path):
    """返回与当前模板的余弦相似度"""
    if _master is None:
        raise RuntimeError("声纹模板未加载")   # 区分度不足时也能算分，供界面诊断；ready() 单独管门禁
    emb = extract_embedding(wav_path)
    return float(np.dot(_master, emb) / (np.linalg.norm(_master) * np.linalg.norm(emb)))


def speech_stats(wav_path):
    """返回 (voiced 帧数, 总帧数, rms[int16 量纲])"""
    import soundfile as sf
    import webrtcvad
    samples, sr = sf.read(wav_path, dtype="float32")
    if samples.ndim > 1:
        samples = samples.mean(axis=1)
    rms = float(np.sqrt(np.mean(samples.astype(np.float64) ** 2))) * 32768
    if sr != SAMPLE_RATE:
        return 1, 1, rms
    pcm = (np.clip(samples, -1, 1) * 32767).astype(np.int16).tobytes()
    vad = webrtcvad.Vad(2)
    step = 960                       # 30ms @16kHz int16
    voiced = total = 0
    for off in range(0, len(pcm) - step + 1, step):
        total += 1
        if vad.is_speech(pcm[off:off + step], SAMPLE_RATE):
            voiced += 1
    return voiced, total, rms


def is_speech_wav(wav_path, min_voiced=3, min_ratio=0.15, min_rms=30):
    """前置过滤：音乐/噪声/纯回声段不参与声纹判定。

    CAM++ 对非语音段会输出趋同 embedding，余弦分数虚高（实测随机噪声可达 0.9），
    只靠余弦阈值会误放行。注意 VAD 分段自带 750ms 静音尾巴，整段 voiced 占比
    天然偏低，所以按"至少 3 帧连续语音 + 占比 15% + 最小能量"判定，不能用高占比。
    """
    voiced, total, rms = speech_stats(wav_path)
    return total > 0 and voiced >= min_voiced and voiced / total >= min_ratio and rms >= min_rms


def accept(score):
    """相对分数判定：抵消 CAM++ 余弦基线偏高。
    以环境负样本均值为 0、主人自相似度为 1，要求归一化分数 >= 0.5 且过绝对阈值。
    """
    thr = threshold()
    s_self, neg_mean = _status.get("self_score"), _status.get("neg_mean")
    if s_self and neg_mean is not None and s_self > neg_mean + 1e-6:
        rel = (score - neg_mean) / (s_self - neg_mean)
        return score >= thr and rel >= 0.5
    return score >= thr


def enroll_from_wavs(wav_paths, negative_paths=None):
    """用 S3 链路录的 N(>=2) 段语音重建模板。

    阈值标定（2026-12-11 修正）：
      - S_self = 注册段两两余弦均值；
      - 负样本只接受显式目录 data/voice/neg/neg_*.wav；不再把历史 seg_*.wav
        自动当非主人样本（里面常有主人本人语音，会把阈值抬到误拒）；
      - threshold = clamp(max(S_self*0.72, S_neg_max+0.03))；
      - gap = S_self - S_neg_max，< MIN_GAP 判区分度不足，不启用门禁并要求重录。
    """
    if len(wav_paths) < 2:
        raise ValueError("至少需要 2 段注册语音")
    embs = [extract_embedding(p) for p in wav_paths]
    self_scores = [float(np.dot(embs[i], embs[j]))
                   for i in range(len(embs)) for j in range(i + 1, len(embs))]
    s_self = float(np.mean(self_scores))
    master = _unit(np.mean(embs, axis=0))
    _check_emb(master)

    neg_scores = []
    for p in (negative_paths or [])[:10]:
        try:
            neg_scores.append(float(np.dot(master, extract_embedding(p))))
        except Exception:
            continue
    neg_max = max(neg_scores) if neg_scores else None
    neg_mean = float(np.mean(neg_scores)) if neg_scores else None
    gap = (s_self - neg_max) if neg_max is not None else None
    base = max(s_self * SELF_THRESHOLD_FACTOR,
               (neg_max + 0.03) if neg_max is not None else 0)
    thr = round(min(MAX_THRESHOLD, max(MIN_THRESHOLD, base)), 3)
    discriminative = gap is None or gap >= MIN_GAP

    os.makedirs(ENROLL_DIR, exist_ok=True)
    np.save(NPY, master.astype(np.float32))
    prof = {
        "source": "S3-INMP441-TCP", "threshold": thr,
        "self_score": round(s_self, 3),
        "neg_mean": round(neg_mean, 3) if neg_mean is not None else None,
        "neg_max": round(neg_max, 3) if neg_max is not None else None,
        "gap": round(gap, 3) if gap is not None else None,
        "n": len(wav_paths), "dim": int(master.size),
        "created": time.strftime("%Y-%m-%d %H:%M:%S"),
        "note": "S_self*0.72 + 显式负样本；历史分段不再自动当非主人样本",
    }
    with open(PROFILE, "w", encoding="utf-8") as f:
        json.dump(prof, f, ensure_ascii=False, indent=2)
    global _master
    _master = master
    _status.update(ok=discriminative,
                   reason=("已加载 S3 模板" if discriminative else
                           f"区分度不足（间隔 {prof['gap']}），请安静环境重新注册声纹"),
                   threshold=thr, source=prof["source"], dim=int(master.size),
                   mismatch=False, self_score=prof["self_score"],
                   neg_mean=prof["neg_mean"], neg_max=prof["neg_max"], gap=prof["gap"])
    return prof
