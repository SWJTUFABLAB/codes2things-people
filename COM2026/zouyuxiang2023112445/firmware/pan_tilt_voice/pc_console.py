#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pc_console.py —— 语音链路可视化控制台（单一入口，L2~L6 全集）

把 pc_vad / pc_asr 的功能整合进一个网页界面，测试调试不再开三个终端：
    python pc_console.py --llm local --tts edge
    （浏览器打开 http://127.0.0.1:5000）
    双击 bat 默认 --llm siliconflow --tts edge（真大模型回复 + PC 音箱播报），
    界面上的 ASR/LLM/TTS/声纹锁 开关是唯一真相；
    声纹门禁（voiceprint_gate.py）在 ASR 之前拦掉非主人语音，
    TTS 播报期间 + 尾部 2 秒门控收流，切断"播报→拾音→再播报"回声自激。
    --s3-ip 默认 auto：自动发现 S3（探测本机网段 .2/.3 + 历史已知 IP 的 8080 端口），
    IP 换了不用重新输入；也可手动指定 --s3-ip 192.168.x.x 覆盖。

界面上能做的事（不想让 AI/自动链路执行时，手动点按钮即可）：
    - 实时状态：S3 连接、电平条、VAD 状态灯、帧计数
    - 开关：ASR / LLM / TTS 运行时随时切（不用重启）
    - 动作按钮组：向左/右/抬头/低头/回中/拍照 → 直接发给 S3 /voicecmd
    - 手动文本框：输入文字直接走"动作解析→LLM→TTS"（不经过语音链路）
    - 语音分段列表：试听每个 seg wav + 显示识别文本
    - 对话记录 + 事件日志

服务端架构：
    audio 线程：连 S3 收流 → 重缓冲 30ms → webrtcvad 分段 → 存 segments/seg_NNN.wav
                → （ASR 开启时）投递队列
    asr 线程：  wav → SenseVoice → （LLM 开启时）Qwen 回复 → （TTS 开启时）播报
    flask：     页面 + /api/state 轮询 + /api/action 动作 + /api/text 手动指令
    S3 断线自动重连；无 S3 也能启动（手动文本/界面可用）

依赖：flask webrtcvad funasr（ASR 用）requests edge-tts/playsound/pyttsx3（TTS 用）
"""

import argparse
import base64
import collections
import json
import os
import re

# 2026-11-24 晚实证：SenseVoice(torch) 加载后 Silero(torch) 概率全 0（语音量 0ms）
# ——torch 与 onnxruntime 的 OpenMP 运行时冲突。必须在任何 torch/onnx import 之前设置
os.environ.setdefault("OMP_NUM_THREADS", "1")
os.environ.setdefault("KMP_INIT_AT_FORK", "FALSE")

import threading
import queue
import socket
import struct
import sys
import threading
import time
import wave
import urllib.request

import numpy as np

from flask import Flask, jsonify, request, send_from_directory

import voiceprint_gate as vpg          # 声纹门禁（CAM++/3D-Speaker，模板来自 S3 链路）
import silero_gate                     # Silero VAD 二次确认（拦截 webrtcvad 误触发段）
import cloud_asr                       # qwen3-omni-flash 云端转写（--cloud-asr 可选）

_SRC = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "src")
if _SRC not in sys.path:
    sys.path.insert(0, _SRC)
import judge as judge_mod             # 双模态判定纯函数（E7：owner and (front or wake)）

# ---------------- 参数（与固件/pc_vad 对齐） ----------------
RATE = 16000
FRAME_MS = 30
FRAME_BYTES = 960          # 16000 * 2 * 30ms
FRAME_HDR = 5              # 'AUD' + uint16 len
SEG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "segments")

VAD_MS = FRAME_MS
VAD_BYTES = FRAME_BYTES
AGGRESSIVENESS = 2
ONSET = 5                  # 连续 150ms voiced → 开始（有底噪门限兜底，不再降到 90ms）
OFFSET = 15                # 连续 450ms unvoiced → 结束（原 750ms 尾巴太长）
PAD_FRAMES = 10            # 句首回看 300ms（短句首字靠它救）
PAD_TAIL = 6               # 句尾保留 180ms（2026-12-11：90ms 会削掉尾字）
MIN_VOICED_FRAMES = 5      # 分段内至少 5 帧真语音，否则丢弃（防"伪分段"）
MIN_SEG_SECS = 0.5
ENROLL_MIN_SECS = 1.0      # 声纹注册最短句长（短句embedding不稳）
ENROLL_MAX_SECS = 6.0      # 声纹注册最长句长（2026-12-11：曾误收22s长段污染模板）
MIC_GAIN = 8               # INMP441 软件增益（×8 ≈ +18dB；实测原声 rms 60~600 过低）

# 2026-12-11 底噪标定：实验室纯环境噪声 rms 434 仍被 webrtcvad 判 SPEECH。
# 连接后先安静 1.5s 建立噪声基线；之后帧能量必须高于基线 gate 才允许进入 VAD。
NOISE_CALIB_SECS = 1.5
NOISE_CALIB_FRAMES = max(10, int(NOISE_CALIB_SECS * 1000 / FRAME_MS))
ENERGY_GATE_RATIO = 2.2    # 门限 = 底噪 × 2.2
ENERGY_GATE_MIN = 300.0    # 防止底噪极低时门限过低
NOISE_EMA_ALPHA = 0.02     # 慢速跟随环境底噪变化，避免长期漂移

# 2026-12-11 热词/短句：SenseVoice 不支持热词偏置，用文本级同音纠偏兜底。
# 名字/唤醒词属于短句，不能只靠 ASR 原文；命令词仍走 detect_cmd 严格匹配。
DEVICE_NAME = "卢克"
NAME_VARIANTS = ("卢客", "鲁克", "路克", "露客", "卢格", "卢颗", "卢柯", "如贺", "顾客", "独个")
SHORT_WAKE_SECS = 1.6      # ≤1.6s 的低分短句只测名字/命令，不放行 LLM
SHORT_WAKE_SCORE = 0.42    # 短句声纹兜底阈值（正常阈值仍 0.533）
NEG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..",
                       "data", "voice", "neg")  # 显式非主人样本；不用历史分段猜负样本

# ---------------- 共享状态 ----------------
LOCK = threading.Lock()
STATE = {
    "connected": False,
    "s3_ip": "",
    "rms": 0.0,
    "peak": 0,
    "vad": "quiet",          # CALIB / quiet / SPEECH
    "noise_floor": 0.0,      # 连接后标定的底噪 RMS
    "energy_gate": 0.0,      # 动态能量门限：底噪 × 2.2，下限 300
    "frames": 0,
    "segs": [],              # [{file, secs, text}] 新的在前，最多 50
    "chat": [],              # [{role, text, ts}] 最多 100
    "log": [],               # [{ts, msg}] 最多 200
    "toggles": {"asr": True, "llm": False, "tts": False, "voiceprint": False,
                "facegate": False},   # E7 正脸通道：开=主人声纹还须正对镜头才进对话
    "vp": {},                # 声纹状态：ok/reason/threshold/source/last_score/self_score
    "fsm": "idle",           # 语音交互状态机：idle① / listen③ / dialog⑤
    "silero_rej": 0,         # Silero 二次确认拦截段数
    "device": {"ok": False, "ip": "", "vbat": None, "pct": None,
               "reset": "", "drop": None, "sent": None, "ts": 0},  # 板载 /info + /battery 遥测
}
ARGS = None                 # 命令行参数
STOP = threading.Event()
ASR_Q = queue.Queue()
TTS_ACTIVE = threading.Event()   # TTS 播报期间门控收流，切断"播报→拾音→再播报"回声自激
TTS_UNTIL = 0.0                 # 播报结束后的尾部冷却（挡混响/尾音被拾回）
NOISE_RECALIB = threading.Event()  # 用户点击“重新标定底噪”后置位，audio_thread 下一帧执行
LAST_ASR = {"text": "", "ts": 0.0}   # 重复识别节流
ENROLL = {"active": False, "need": 3, "wavs": [], "neg": [], "msg": ""}   # 用 S3 重录声纹的状态机
BOOT = str(int(time.time()))   # 分段文件名每次启动都从 seg_001 复用，用它给 URL 破浏览器缓存


def log(msg):
    with LOCK:
        STATE["log"].append({"ts": time.strftime("%H:%M:%S"), "msg": msg})
        del STATE["log"][:-200]


# ================= 语音交互状态机（2026-11-24 落地，状态机设计.md 第 10 节最小路径） =================
# ①idle 常开收流（E13 临时形态，①②下沉 ESP32 推迟到 H7-L5）→ ③listen（VAD 分段落盘）
# → ⑤dialog（主人声纹通过 + 有效输入）。每条出边必须有超时兜底（报告 5.4-4 硬要求）：
# ③ 3s 无后续回①（E4）；⑤ 5s 无输入回①+云台回中（E8/E11）；声纹拒段=E9 直接回①。
FSM_TIMEOUTS = {"listen": 3.0, "dialog": 5.0}
FSM = {"state": "idle", "deadline": 0.0}


def fsm_go(state, note=""):
    """状态迁移 + 超时重置；note 标注状态机出边编号。幂等：同态只刷新 deadline"""
    first = False
    with LOCK:
        first = FSM["state"] != state
        FSM["state"] = state
        FSM["deadline"] = time.time() + FSM_TIMEOUTS.get(state, 0.0)
        STATE["fsm"] = state
    if first:
        log(f"fsm: -> {state}" + (f" [{note}]" if note else ""))


def fsm_watchdog():
    """每 0.5s 检查超时出边：③ 超时 E4 回①；⑤ 超时 E8/E11 回①+云台回中"""
    while not STOP.is_set():
        time.sleep(0.5)
        with LOCK:
            st, dl = FSM["state"], FSM["deadline"]
        if st == "idle" or not dl or time.time() <= dl:
            continue
        if st == "dialog":
            ok, err = send_action({"ap": 90, "at": 90}, source="=E11")   # ⑤ 超时回中
            if not ok and err:
                log(f"fsm E11 center skip: {err}")
        fsm_go("idle", "E4 timeout" if st == "listen" else "E8/E11 timeout")


# ================= S3 自动发现 + 设备遥测 =================
# 2026-12-09 实机：板子在 192.168.94.2（热点 DHCP 又换网段）。
# auto 模式先扫本机同网段 .2/.3，再回退历史 IP；谁开 8080 就连谁。
KNOWN_IPS = ["192.168.14.2", "192.168.38.2", "192.168.76.2"]
S3_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))  # 局域网必须绕系统代理


def candidate_ips():
    """列出候选 IP：优先所有本地 192.168 私网段的 .2/.3，再回退历史 IP。

    2026-12-09 实机：本机有 PPPoE/VPN 虚拟网卡，socket 连 8.8.8.8 取“出口 IP”
    可能拿到 26.x/169.254.x，导致真实 LAN 192.168.94.2 排在最后、自动发现绕几轮。
    """
    cands, local_ips = [], []
    try:
        for info in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            ip = info[4][0]
            if not ip.startswith("127."):
                local_ips.append(ip)
    except Exception:
        pass
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))          # 补充默认出口 IP，不实际发包
        local_ips.append(s.getsockname()[0])
        s.close()
    except Exception:
        pass

    def prio(ip):
        if ip.startswith("192.168."):
            return (0, ip)
        if ip.startswith("10.") or ip.startswith("172."):
            return (1, ip)
        return (2, ip)

    for ip in sorted(dict.fromkeys(local_ips), key=prio):
        base = ".".join(ip.split(".")[:3])
        cands += [f"{base}.2", f"{base}.3", ip]
    cands += KNOWN_IPS                      # 历史网段兜底
    return list(dict.fromkeys(cands))


def resolve_s3_ip(port):
    """返回第一个 8080 可连的候选 IP；全部失败返回 None"""
    for ip in candidate_ips():
        s = socket.socket()
        s.settimeout(1.2)          # 2026-12-09 实测板子 8080 握手 ~0.6s，0.35s 会误报 not found
        try:
            if s.connect_ex((ip, port)) == 0:
                return ip
        finally:
            s.close()
    return None


def current_s3_ip():
    """界面/动作按钮用的当前 IP：优先已连上的，其次手动指定的"""
    with LOCK:
        return STATE["s3_ip"] or (ARGS.s3_ip if ARGS.s3_ip not in ("auto", "", None) else "")


def s3_status_thread():
    """每 5s 读板载 /battery 与 /info，写入 STATE['device'] 供 UI 显示。

    reset 字段是“本上电周期最近一次复位原因”，重复复位不换标签；
    mic drop 是 RAM 累积计数，重启必清零，才是判断真复位的可靠指纹。
    """
    low_logged = False
    while not STOP.is_set():
        time.sleep(5)
        ip = current_s3_ip()
        dev = {"ok": False, "ip": ip, "vbat": None, "pct": None,
               "reset": "", "drop": None, "sent": None, "ts": time.time()}
        if ip:
            try:
                raw = S3_OPENER.open(f"http://{ip}/battery", timeout=2).read()
                j = json.loads(raw.decode("utf-8", "replace"))
                if j.get("vbat") is not None:
                    dev["vbat"] = float(j["vbat"])
                if j.get("pct") is not None:
                    dev["pct"] = int(j["pct"])
            except Exception:
                pass
            try:
                txt = S3_OPENER.open(f"http://{ip}/info", timeout=2).read().decode("utf-8", "replace")
                m = re.search(r"(?m)^reset:\s*(.+)$", txt)
                if m:
                    dev["reset"] = m.group(1).strip()
                m = re.search(r"mic:.*\bsent=(\d+).*?\bdrop=(\d+)", txt)
                if m:
                    dev["sent"], dev["drop"] = int(m.group(1)), int(m.group(2))
                m = re.search(r"(?m)^battery:\s*([0-9.]+)\s*V", txt)
                if dev["vbat"] is None and m:
                    dev["vbat"] = float(m.group(1))
                m = re.search(r"(?m)^IP:\s*(\S+)", txt)
                if m and not dev["ip"]:
                    dev["ip"] = m.group(1)
            except Exception:
                pass
        dev["ok"] = dev["vbat"] is not None or bool(dev["reset"])
        with LOCK:
            first_ok = not STATE["device"].get("ok") and dev["ok"]
            STATE["device"] = dev
        if first_ok:
            log(f"设备遥测已接入：{dev['ip']} 电池 {dev['vbat']}V")
        if dev.get("vbat") is not None and dev["vbat"] < 3.4 and not low_logged:
            low_logged = True
            log(f"低电量告警：{dev['vbat']:.2f}V，先充电；舵机动作仍禁用")


# ================= 音频链路（收流 + VAD 分段） =================
def recvn(s, n):
    buf = b""
    while len(buf) < n:
        chunk = s.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("closed")
        buf += chunk
    return buf


def save_wav(path, pcm_bytes):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(pcm_bytes)


def frame_rms(frame_bytes):
    """30ms 帧 RMS，用于底噪门限；与 UI 电平的 16ms rms 口径不同但同量纲"""
    if not frame_bytes:
        return 0.0
    arr = np.frombuffer(frame_bytes, dtype=np.int16).astype(np.float64)
    return float(np.sqrt(np.mean(arr * arr)))


def audio_thread():
    import webrtcvad
    vad = webrtcvad.Vad(AGGRESSIVENESS)
    seg_idx = 0
    noise_samples = []
    noise_floor = 0.0
    energy_gate = ENERGY_GATE_MIN
    os.makedirs(SEG_DIR, exist_ok=True)

    while not STOP.is_set():
        pad_ring = collections.deque(maxlen=PAD_FRAMES)
        seg_frames = []
        onset = offset = 0
        tail_end = voiced_in_seg = 0
        in_speech = False
        stream = bytearray()

        try:
            ip = ARGS.s3_ip if ARGS.s3_ip not in ("auto", "", None) else resolve_s3_ip(ARGS.s3_port)
            if not ip:
                if not STOP.is_set():
                    log("S3 auto-discover: not found - retry in 2s")
                    STOP.wait(2.0)
                continue
            with LOCK:
                STATE["s3_ip"] = ip
            s = socket.create_connection((ip, ARGS.s3_port), timeout=5)
            s.settimeout(5)
            with LOCK:
                STATE["connected"] = True
                STATE["vad"] = "CALIB"
                STATE["noise_floor"] = 0.0
                STATE["energy_gate"] = 0.0
            noise_samples, noise_floor, energy_gate = [], 0.0, ENERGY_GATE_MIN
            log(f"connected {ip}:{ARGS.s3_port}")
            log(f"底噪标定中：请保持安静 {NOISE_CALIB_SECS:.1f}s")

            while not STOP.is_set():
                hdr = recvn(s, FRAME_HDR)
                if hdr[:3] != b"AUD":
                    log("bad magic - stream out of sync")
                    break
                (n,) = struct.unpack("<H", hdr[3:5])
                data = recvn(s, n)

                # 软件增益（2026-11-24 晚）：INMP441 MEMS 麦灵敏度低，正常说话 rms 仅
                # 60~600（满量程 1~2%），远距离说话时 Silero 判"语音量 0ms"整段误杀。
                # 收流入口统一放大，webrtcvad/Silero/ASR 全链受益（声纹对幅度不敏感）
                if MIC_GAIN != 1:
                    arr = np.frombuffer(data, dtype=np.int16).astype(np.int32)
                    arr = np.clip(arr * MIC_GAIN, -32768, 32767)
                    data = arr.astype(np.int16).tobytes()

                # 电平统计（16ms 帧）
                samples = struct.unpack(f"<{n // 2}h", data)
                peak = max(samples) if samples else 0
                rms = (sum(v * v for v in samples) / max(len(samples), 1)) ** 0.5
                with LOCK:
                    STATE["rms"] = rms
                    STATE["peak"] = peak
                    STATE["frames"] += 1

                if NOISE_RECALIB.is_set():
                    NOISE_RECALIB.clear()
                    noise_samples, noise_floor, energy_gate = [], 0.0, ENERGY_GATE_MIN
                    stream.clear()
                    pad_ring.clear()
                    seg_frames.clear()
                    in_speech = False
                    onset = offset = tail_end = voiced_in_seg = 0
                    with LOCK:
                        STATE["vad"] = "CALIB"
                        STATE["noise_floor"] = 0.0
                        STATE["energy_gate"] = 0.0
                    log(f"手动重标底噪：请保持安静 {NOISE_CALIB_SECS:.1f}s")
                    continue

                stream += data
                if TTS_ACTIVE.is_set() or time.time() < TTS_UNTIL:
                    # 播报声+尾音会被麦克风拾回：丢弃这段音频并复位 VAD，杜绝"自己听自己"
                    stream.clear()
                    pad_ring.clear()
                    seg_frames.clear()
                    in_speech = False
                    onset = offset = tail_end = voiced_in_seg = 0
                    with LOCK:
                        STATE["vad"] = "quiet"
                    continue
                while len(stream) >= VAD_BYTES:
                    frame = bytes(stream[:VAD_BYTES])
                    del stream[:VAD_BYTES]
                    f_rms = frame_rms(frame)

                    # 底噪标定阶段：只收样本，不进 VAD，不落分段
                    if len(noise_samples) < NOISE_CALIB_FRAMES:
                        noise_samples.append(f_rms)
                        if len(noise_samples) >= NOISE_CALIB_FRAMES:
                            ordered = sorted(noise_samples)
                            noise_floor = ordered[max(0, int(len(ordered) * 0.2) - 1)]
                            energy_gate = max(ENERGY_GATE_MIN, noise_floor * ENERGY_GATE_RATIO)
                            with LOCK:
                                STATE["noise_floor"] = noise_floor
                                STATE["energy_gate"] = energy_gate
                                STATE["vad"] = "quiet"
                            log(f"底噪标定完成：floor={noise_floor:.0f} gate={energy_gate:.0f}")
                        continue

                    # 能量门限：webrtcvad 单独在嘈杂环境会长期误报 SPEECH。
                    # 只有 webrtcvad 也判非语音的帧才更新底噪，避免人声把基线越抬越高。
                    raw_voice = vad.is_speech(frame, RATE)
                    if not raw_voice and f_rms <= energy_gate:
                        noise_floor = ((1 - NOISE_EMA_ALPHA) * noise_floor
                                       + NOISE_EMA_ALPHA * f_rms)
                        energy_gate = max(ENERGY_GATE_MIN, noise_floor * ENERGY_GATE_RATIO)
                        with LOCK:
                            STATE["noise_floor"] = noise_floor
                            STATE["energy_gate"] = energy_gate
                    is_voice = raw_voice and f_rms > energy_gate

                    if not in_speech:
                        pad_ring.append(frame)
                        if is_voice:
                            onset += 1
                            if onset >= ONSET:
                                seg_frames = list(pad_ring)
                                pad_ring.clear()
                                tail_end = len(seg_frames)
                                voiced_in_seg = ONSET
                                in_speech = True
                                with LOCK:
                                    STATE["vad"] = "SPEECH"
                        else:
                            onset = 0
                    else:
                        seg_frames.append(frame)
                        if is_voice:
                            offset = 0
                            voiced_in_seg += 1
                            tail_end = len(seg_frames)
                        else:
                            offset += 1
                            if offset >= OFFSET:
                                in_speech = False
                                onset = offset = 0
                                with LOCK:
                                    STATE["vad"] = "quiet"
                                kept = seg_frames[:min(len(seg_frames), tail_end + PAD_TAIL)]
                                secs = len(kept) * FRAME_MS / 1000
                                if secs >= MIN_SEG_SECS and voiced_in_seg >= MIN_VOICED_FRAMES:
                                    seg_idx += 1
                                    fname = f"seg_{seg_idx:03d}.wav"
                                    fpath = os.path.join(SEG_DIR, fname)
                                    save_wav(fpath, b"".join(kept))
                                    fsm_go("listen", "E3")   # 分段落盘=③候选
                                    with LOCK:
                                        STATE["segs"].insert(
                                            0, {"file": fname, "secs": round(secs, 1), "text": None})
                                        del STATE["segs"][50:]
                                    log(f"segment {fname} ({secs:.1f}s)")
                                    # 注册样本与对话样本统一进 ASR_Q，由 asr_thread 做
                                    # Silero 二筛后再分别处理，避免注册路径绕过二次确认。
                                    ASR_Q.put(fpath)
                                seg_frames = []
        except Exception as e:
            with LOCK:
                STATE["connected"] = False
                STATE["vad"] = "quiet"
            if not STOP.is_set():
                log(f"disconnected ({e}) - retry in 2s")
                STOP.wait(2.0)
        finally:
            try:
                s.close()
            except Exception:
                pass


# ================= ASR / LLM / TTS =================
def clean_asr(text):
    """洗掉 SenseVoice 的事件/情感标签与噪声识别结果，避免垃圾文本刷屏"""
    import re
    t = re.sub(r"<\|[^|]*\|>", "", str(text or ""))          # <|Music|> 等事件标签
    t = re.sub(r"[\U0001F300-\U0001FAFF\u2600-\u27BF]", "", t)  # 情感 emoji
    t = t.strip(" ，。,.!?、~：:\n\t ")
    if len(t) < 2:
        return ""
    if t.lower() in ("yeah", "yes", "ok", "hmm", "ha", "wow", "ah", "嗯", "啊"):
        return ""
    now = time.time()
    if t == LAST_ASR["text"] and now - LAST_ASR["ts"] < 5:
        return ""
    LAST_ASR.update(text=t, ts=now)
    return t


def normalize_asr_text(text):
    """文本级热词纠偏（SenseVoice 无热词接口，商业做法的低成本替代）。

    不做全词替换：'顾客' 只有在句首+命令/名字语境下才视为名字，避免误伤普通词。
    """
    import re
    t = str(text or "").strip()
    if not t:
        return ""
    variants = "|".join(re.escape(v) for v in NAME_VARIANTS)
    t = t.replace("名叫", "名字叫")           # “你的名叫克”→“你的名字叫克”
    # 句首名字：卢客/顾客/独个 请你左转 → 卢克，请你左转
    m = re.match(rf"^({variants})(?=[，,。,.!?！？\s]|(?:请|你|给|帮|看|拍|抬|低|向左|向右|回中))", t)
    if m:
        t = DEVICE_NAME + t[m.end():]
    # “名字叫X / 名叫X”上下文：X 是名字同音错字
    t = re.sub(rf"(名字叫|名叫|名字是)\s*(克|{variants})",
               lambda mo: mo.group(1) + DEVICE_NAME, t)
    # 单独喊名字或名字+短唤醒语
    t = re.sub(rf"^({variants}|克)\s*(在吗|在不在|你在吗|你好|听得到吗|在|呀|啊)?[。.!！]?$",
               DEVICE_NAME, t)
    # 常用动作词同音错字（只纠动作上下文，避免误伤普通文本）
    t = t.replace("台头", "抬头").replace("台下一", "低下")
    return t.strip()


def is_name_only(text):
    """是否是“喊名字/唤醒”短句；这类不走 LLM，直接本地短答"""
    import re
    t = normalize_asr_text(text)   # “卢客，在吗”也算喊名字
    t = re.sub(r"[，。,.!?！？\s]", "", str(t or ""))
    if t == DEVICE_NAME:
        return True
    for tail in ("在吗", "在不在", "你在吗", "你好", "听得到吗", "在", "呀", "啊"):
        if t == DEVICE_NAME + tail:
            return True
    return False


_asr_model = None
_ASR_MODEL_LOCK = threading.Lock()   # 启动预热线程与 asr_thread 可能同时进来，防重复加载 ~1GB 模型
_pytts_engine = None
_llm_history = []


def get_asr_model():
    global _asr_model
    if _asr_model is not None:
        return _asr_model
    with _ASR_MODEL_LOCK:
        if _asr_model is None:              # double-check：等锁时可能已被另一线程加载
            log("loading SenseVoiceSmall (首次需下载 ~1GB)...")
            from funasr import AutoModel
            from funasr.utils.postprocess_utils import rich_transcription_postprocess
            import torch
            device = "cuda:0" if torch.cuda.is_available() else "cpu"
            _asr_model = AutoModel(
                model="iic/SenseVoiceSmall",
                trust_remote_code=True,
                device=device,
                disable_update=True,
            )
            _asr_model._postproc = rich_transcription_postprocess
            log(f"ASR ready on {device}")
    return _asr_model


SYSTEM_PROMPT = (
    "你是一个云台设备上的语音助手，名字叫卢克，回复要简短口语化（一两句话），"
    "因为回复会被 TTS 播报给主人。闲聊就轻松回应，被要求做事就简短确认。"
    "ASR 可能把名字识别成卢客/独个/顾客/如贺，应在理解时当作卢克；"
    "用户说'我的意思是X'通常是在纠正上一句，不要当成改名字，除非明确说'你的名字叫X'。"
)


def siliconflow_key():
    """密钥只从 --api-key / 环境变量 / 用户主目录文件读取，绝不写进仓库或日志"""
    if ARGS.api_key:
        return ARGS.api_key.strip()
    k = os.environ.get("SILICONFLOW_API_KEY", "").strip()
    if k:
        return k
    try:
        with open(os.path.join(os.path.expanduser("~"), ".siliconflow_key"),
                  "r", encoding="utf-8") as f:
            return f.read().strip()
    except OSError:
        return ""


def llm_chat(user_text):
    import requests
    _llm_history.append({"role": "user", "content": user_text})
    messages = [{"role": "system", "content": SYSTEM_PROMPT}] + _llm_history[-12:]
    if ARGS.llm in ("local", "none"):
        # 离线调试模式（none 时由界面开关兜底）：不依赖 ollama / 网络，回显识别文本
        reply = f"收到：{user_text}"
    elif ARGS.llm == "siliconflow":
        key = siliconflow_key()
        if not key:
            return None, "缺少 SiliconFlow 密钥（--api-key / SILICONFLOW_API_KEY / ~/.siliconflow_key）"
        r = requests.post(
            "https://api.siliconflow.cn/v1/chat/completions",
            headers={"Authorization": f"Bearer {key}", "Content-Type": "application/json"},
            json={"model": ARGS.model or "Qwen/Qwen2.5-7B-Instruct",
                  "messages": messages, "max_tokens": 96, "stream": False},
            timeout=20)
        r.raise_for_status()
        reply = r.json()["choices"][0]["message"]["content"].strip()
    elif ARGS.llm == "dashscope":
        key = ARGS.api_key or os.environ.get("DASHSCOPE_API_KEY", "")
        if not key:
            return None, "缺少 API Key（--api-key 或 DASHSCOPE_API_KEY）"
        r = requests.post(
            "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions",
            headers={"Authorization": f"Bearer {key}"},
            json={"model": ARGS.model or "qwen-turbo",
                  "messages": messages, "max_tokens": 64},
            timeout=15)
        r.raise_for_status()
        reply = r.json()["choices"][0]["message"]["content"].strip()
    else:  # ollama
        r = requests.post(
            "http://127.0.0.1:11434/api/chat",   # 用 IPv4，避免 localhost 走 ::1 挂住
            json={"model": ARGS.model or "qwen2.5:0.5b",
                  "messages": messages, "stream": False,
                  "options": {"num_predict": 64}},
            timeout=5)                          # 调试场景快速失败，别让线程堆积
        r.raise_for_status()
        reply = r.json()["message"]["content"].strip()
    _llm_history.append({"role": "assistant", "content": reply})
    del _llm_history[:-20]
    return reply, None


def tts_speak(text):
    global _pytts_engine, TTS_UNTIL
    if not text:
        return
    backend = ARGS.tts
    if backend == "none":
        backend = "edge"              # 界面开关打开时用 edge 兜底
    TTS_ACTIVE.set()                  # 播报期间收流线程丢弃音频帧，切断回声自激
    while True:                       # 排队中的分段多为播报前的拾音，直接丢弃
        try:
            ASR_Q.get_nowait()
        except queue.Empty:
            break
    try:
        if backend == "pyttsx3":
            try:
                import pyttsx3
                if _pytts_engine is None:
                    _pytts_engine = pyttsx3.init()
                    _pytts_engine.setProperty("rate", 180)
                _pytts_engine.say(text)
                _pytts_engine.runAndWait()
            except Exception as e:
                log(f"tts error (pyttsx3): {e}")
            return
        # edge：合成 mp3 → 播放 → 删；失败降级 pyttsx3
        import asyncio
        import tempfile
        mp3 = None
        try:
            import edge_tts
            async def _save():
                await edge_tts.Communicate(text, ARGS.voice).save(mp3)
            mp3 = os.path.join(tempfile.gettempdir(), f"pt_{int(time.time())}.mp3")
            asyncio.run(_save())
            from playsound import playsound
            playsound(mp3)
        except Exception as e:
            log(f"tts edge failed ({e}) - fallback pyttsx3")
            ARGS.tts = "pyttsx3"
            tts_speak(text)
        finally:
            if mp3:
                try:
                    os.remove(mp3)
                except OSError:
                    pass
    finally:
        TTS_ACTIVE.clear()
        TTS_UNTIL = time.time() + 2.0   # 扬声器尾音/房间混响再挡 2 秒
        with LOCK:
            STATE["vad"] = "quiet"
        fsm_go("dialog")                # E8：播报完成刷新⑤超时，5s 无输入走 watchdog 回①


ACTION_PATTERNS = [
    # (匹配词, 指令键, 方向符号, 默认幅度)——2026-11-25 扩展：支持自定义角度
    (("向左", "左转", "往左"), "dp", -1, 30),
    (("向右", "右转", "往右"), "dp", 1, 30),
    (("抬头", "向上看", "往上", "看上面"), "dt", 1, 15),
    (("低头", "向下看", "往下", "看下面"), "dt", -1, 15),
    (("回中", "归位", "复位", "看中间"), "center", 1, 0),
    (("拍照", "拍一张", "拍个照", "拍张照"), "cap", 1, 1),
]


def detect_cmd(text):
    """动作词识别。2026-12-11：同句出现多个方向时，最后出现者优先。

    例：'低头...抬头' 应执行抬头，而不是按 ACTION_PATTERNS 顺序先命中抬头。
    自定义角度 '向左45度'→dp=-45；幅度 1~120°，越界回落默认步长。
    """
    m = re.search(r"(\d{1,3})\s*度", text)
    amp = int(m.group(1)) if m else None
    hits = []
    for words, key, sign, default in ACTION_PATTERNS:
        for w in words:
            pos = text.rfind(w)             # 该动作词最后一次出现的位置
            if pos >= 0:
                hits.append((pos, len(w), key, sign, default))
                break
    if not hits:
        return None
    _, _, key, sign, default = max(hits, key=lambda x: (x[0], x[1]))
    if key == "center":
        return {"ap": 90, "at": 90}
    if key == "cap":
        return {"cap": 1}
    a = amp if (amp is not None and 1 <= amp <= 120) else default
    return {key: sign * a}


_ACTION_GATE = {"last": 0.0, "fails": 0, "cool_until": 0.0}


def send_action(cmd, source="auto"):
    """发动作给 S3 /voicecmd；返回 (ok, err)。

    2026-12-02 实证：舵机动作电流尖峰经高阻供电通路触发 brownout 复位。
    2026-12-11 电池整机 L4 20 轮已 PASS；但默认仍禁用，
    只有显式 --servo-cmd 才驱动舵机，避免误触。
    """
    if not getattr(ARGS, "servo_cmd", False):
        return False, "舵机动作已禁用（启动控制台时加 --servo-cmd 开启）"
    now = time.time()
    with LOCK:
        if now < _ACTION_GATE["cool_until"]:
            return False, "动作词冷却中（连续失败保护）"
        if now - _ACTION_GATE["last"] < 1.5:
            return False, "动作词节流（1.5s 最小间隔）"
    ip = current_s3_ip()
    if not ip:
        return False, "S3 未发现/未连接"
    try:
        import requests
        session = requests.Session()
        session.trust_env = False          # 局域网请求绕开系统代理（校园网 PPPoE 代理会吞内网 IP）
        r = session.get(f"http://{ip}/voicecmd", params=cmd, timeout=3)
        with LOCK:
            _ACTION_GATE["last"] = time.time()
            _ACTION_GATE["fails"] = 0
        log(f"action{source}: {cmd} -> HTTP {r.status_code}")
        return r.status_code == 200, None
    except Exception as e:
        with LOCK:
            _ACTION_GATE["last"] = time.time()
            _ACTION_GATE["fails"] += 1
            if _ACTION_GATE["fails"] >= 2:
                _ACTION_GATE["cool_until"] = time.time() + 10.0
                log("动作词连续失败 2 次，冷却 10s（防打挂板子）")
        log(f"action error: {e}")
        return False, str(e)


_FACE_CHECK = {"landmarker": None}   # MediaPipe landmarker 懒加载缓存


def _grab_face_frame():
    """抓一帧并算 yaw，返回 (jpeg_bytes, frame, yaw, err)。facegate 与自检面板共用"""
    ip = current_s3_ip()
    if not ip:
        return None, None, None, "S3 未发现/未连接"
    try:
        import cam_fetch
        import dual_modal
        if _FACE_CHECK["landmarker"] is None:
            log("facegate: loading mediapipe landmarker (first call ~2s)")
            _FACE_CHECK["landmarker"] = dual_modal.build_landmarker()
        data = cam_fetch.fetch_jpeg(f"http://{ip}/capture", timeout=5.0)
        img = cam_fetch.decode_jpeg(data)
        if img is None:
            return None, None, None, "JPEG 解码失败"
        yaw, _ = dual_modal.detect_yaw(_FACE_CHECK["landmarker"], img)
        return data, img, yaw, None
    except Exception as e:
        return None, None, None, str(e)


def face_front_check():
    """E7 正脸通道（报告 5.4-2）：抓一帧 S3 /capture 判偏航角。
    返回 (yaw 或 None, err 或 None)。landmarker 首次调用加载（~2s），之后复用"""
    _, _, yaw, err = _grab_face_frame()
    return yaw, err


def add_chat(role, text):
    with LOCK:
        STATE["chat"].append({"role": role, "text": text,
                              "ts": time.strftime("%H:%M:%S")})
        del STATE["chat"][:-100]


def handle_text(text, source):
    """统一入口：动作词优先 → LLM → TTS。语音识别与手动文本都走这里"""
    text = normalize_asr_text(text)
    if is_name_only(text):
        fsm_go("dialog", "E7 wake by name")
        add_chat("user", text)
        add_chat("bot", "我在，请说。")
        tts_speak("我在，请说。")
        return
    fsm_go("dialog", "E7 valid input")   # 有效输入刷新⑤（E8 自环语义）
    add_chat("user", text)
    with LOCK:
        llm_on = STATE["toggles"]["llm"]
        tts_on = STATE["toggles"]["tts"]
    cmd = detect_cmd(text)
    if cmd:
        ok, err = send_action(cmd, source)
        if ok:
            reply = f"已执行动作: {cmd}"
            speak = tts_on
        else:
            log(f"action failed: {err}")
            reply = "（动作发送失败，详见日志）"
            speak = False
        add_chat("bot", reply)
        if speak:
            tts_speak(reply)
        return
    if not llm_on:
        add_chat("bot", "（LLM 已关闭，仅记录）")
        return
    speak = tts_on
    try:
        reply, err = llm_chat(text)
        if err:
            log(f"llm error: {err}")
            reply = "（LLM 暂时不可用，已跳过回复）"
            speak = False
    except Exception as e:
        log(f"llm error: {e}")
        reply = "（LLM 暂时不可用，已跳过回复）"
        speak = False
    add_chat("bot", reply)
    if speak:
        tts_speak(reply)


def asr_thread():
    while not STOP.is_set():
        try:
            fpath = ASR_Q.get(timeout=1)
        except queue.Empty:
            continue
        with LOCK:
            asr_on = STATE["toggles"]["asr"]
            vp_on = STATE["toggles"]["voiceprint"]
            enrolling = ENROLL["active"]
        if not (asr_on or vp_on or enrolling):
            continue
        fname = os.path.basename(fpath)
        with wave.open(fpath, "rb") as w:
            secs = w.getnframes() / float(w.getframerate())
        short_probe = False    # 短句低分只放行名字/动作，不放行自由对话
        silero_soft = False    # 短句被 Silero 拒时，仍给声纹低分白名单一次机会
        # Silero 二次确认（2026-11-24 晚从收流线程挪到本线程：torch 模型跨线程
        # 并发（收流线程 Silero × 本线程 CAM++/SenseVoice）曾把进程打死锁——
        # asr 线程 3 分钟无输出、只能杀进程。所有模型调用集中在单线程串行）
        if ARGS.silero:
            try:
                w = wave.open(fpath)
                pcm = w.readframes(w.getnframes())
                w.close()
                ok, ms = silero_gate.has_speech(pcm)
                if not ok:
                    with LOCK:
                        STATE["silero_rej"] = STATE.get("silero_rej", 0) + 1
                        for seg in STATE["segs"]:
                            if seg["file"] == fname:
                                seg["text"] = f"（Silero 判非语音 {ms}ms，已拦）"
                                break
                    if not enrolling and secs <= SHORT_WAKE_SECS and vp_on:
                        silero_soft = True
                        log(f"Silero 软拒 {fname}（{ms}ms，短句转声纹复核）")
                    else:
                        log(f"Silero 拒段 {fname}（语音量 {ms}ms，判环境音误触发）")
                        fsm_go("idle", "E2b silero reject")
                        continue
            except Exception as e:
                log(f"silero error (放行): {e}")   # 复核异常不拦语音
        # 注册样本也走完 Silero 才进模板（2026-12-11：注册路径曾绕过二次确认）
        with LOCK:
            enrolling = ENROLL["active"]
        if enrolling:
            if ENROLL_MIN_SECS <= secs <= ENROLL_MAX_SECS:
                ENROLL["wavs"].append(fpath)
                left = ENROLL["need"] - len(ENROLL["wavs"])
                if left > 0:
                    ENROLL["msg"] = f"已录 {len(ENROLL['wavs'])}/3 段，请再说一句（约 2 秒）"
                else:
                    ENROLL["msg"] = "3 段已收齐，正在生成声纹模板…"
                    threading.Thread(target=finish_enroll, daemon=True).start()
                log(f"注册样本通过 Silero：{fname} ({secs:.1f}s)")
                log(ENROLL["msg"])
            else:
                ENROLL["msg"] = f"这段 {secs:.1f}s 未采用：请说 1~6 秒短句"
                log(ENROLL["msg"])
            continue
        if vp_on and vpg.ready():
            try:
                if not vpg.is_speech_wav(fpath):
                    with LOCK:
                        for seg in STATE["segs"]:
                            if seg["file"] == fname:
                                seg["text"] = "（非语音，已过滤）"
                                break
                    log(f"non-speech {fname} - skipped")
                    continue
                score = vpg.score_wav(fpath)
                vpg.set_last_score(score)
                with LOCK:
                    STATE["vp"] = vpg.status()
                if not vpg.accept(score) or silero_soft:
                    # 2026-12-11：短句 embedding 天然不稳（0.6~1.1s 主人常只有 0.45），
                    # 只允许其进入“名字/动作词”白名单复核，不放行自由对话或改名。
                    if secs <= SHORT_WAKE_SECS and score >= SHORT_WAKE_SCORE:
                        short_probe = True
                        log(f"short-probe {fname}: {score:.3f}/{secs:.1f}s "
                            f"（Silero软拒={silero_soft}，仅测名字/动作）")
                    else:
                        with LOCK:
                            for seg in STATE["segs"]:
                                if seg["file"] == fname:
                                    seg["text"] = f"（非主人，已拦截 {score:.3f}）"
                                    break
                        log(f"voiceprint reject {fname}: {score:.3f} / thr {vpg.threshold()}")
                        fsm_go("idle", "E9 voiceprint reject")
                        continue
                log(f"voiceprint pass {fname}: {score:.3f}")
                # E7 正脸通道（facegate 开关，默认关）：主人声纹还须正对镜头才进⑤；
                # 唤醒词未实现（wake 恒 False），接口见 src/judge.py
                with LOCK:
                    facegate = STATE["toggles"].get("facegate", False)
                if facegate:
                    yaw, ferr = face_front_check()
                    if ferr:
                        log(f"facegate skip ({ferr}) - 放行进 ASR")
                    else:
                        respond, verdict = judge_mod.judge(yaw, score)
                        log(f"E7 facegate: yaw={yaw} -> {verdict}")
                        if not respond:
                            with LOCK:
                                for seg in STATE["segs"]:
                                    if seg["file"] == fname:
                                        seg["text"] = "（主人声纹，但未正对镜头，已拦截）"
                                        break
                            fsm_go("idle", "E7 not front")
                            continue
            except Exception as e:
                log(f"voiceprint error: {e}")   # 门禁异常时放行，避免链路死锁
        if not asr_on:
            continue
        try:
            engine = "SV"
            raw = ""
            if getattr(ARGS, "cloud_asr", False):
                try:
                    raw = cloud_asr.transcribe(fpath)
                    engine = "omni"
                except Exception as e:
                    log(f"cloud ASR 失败，回落 SenseVoice: {e}")
            if engine == "SV":     # 云端开启且成功（含判[空]）就不再跑本地，失败才落到这
                model = get_asr_model()
                res = model.generate(input=fpath, cache={},
                                     language=ARGS.lang, use_itn=True, batch_size_s=60)
                raw = model._postproc(res[0]["text"])
            text = clean_asr(normalize_asr_text(raw))
            with LOCK:
                for seg in STATE["segs"]:
                    if seg["file"] == fname:
                        seg["text"] = text or "（噪声，已过滤）"
                        break
            log(f"ASR[{engine}] {fname}: {raw}" + (f" -> {text}" if text != raw else ""))
            if not text:
                fsm_go("idle", "noise filtered")
            elif short_probe:
                # 低分短句只接受“喊名字/动作词”，不把可疑说话人送进 LLM 或改名字
                if is_name_only(text) or detect_cmd(text):
                    log(f"short-probe pass {fname}: {text}")
                    handle_text(text, "voice-short")
                else:
                    with LOCK:
                        for seg in STATE["segs"]:
                            if seg["file"] == fname:
                                seg["text"] = f"（短句声纹低分，已按白名单拦截：{text}）"
                                break
                    log(f"short-probe reject {fname}: {text}")
                    fsm_go("idle", "E9 short probe reject")
            else:
                fsm_go("dialog", "E6 owner input")   # 主人有效输入进⑤
                handle_text(text, "voice")
        except Exception as e:
            log(f"ASR error: {e}")


def finish_enroll():
    """收齐 3 段后重建 S3 声纹模板并自动标定阈值（不阻塞收流线程）"""
    try:
        prof = vpg.enroll_from_wavs(ENROLL["wavs"], ENROLL["neg"])
        vp = vpg.status()
        with LOCK:
            STATE["vp"] = vp
            STATE["toggles"]["voiceprint"] = bool(vp["ok"])
            if vp["ok"]:
                STATE["toggles"]["asr"] = True
                STATE["toggles"]["llm"] = True
        if vp["ok"]:
            gap_txt = f"{prof['gap']}" if prof["gap"] is not None else "未采到环境样本"
            ENROLL["msg"] = (f"声纹注册完成：阈值 {prof['threshold']}，"
                             f"区分度间隔 {gap_txt}")
        else:
            ENROLL["msg"] = f"区分度不足（间隔 {prof['gap']}）：请关背景音、靠近 S3 重录"
        log(ENROLL["msg"])
    except Exception as e:
        ENROLL["msg"] = f"声纹注册失败: {e}"
        log(ENROLL["msg"])
    finally:
        ENROLL["active"] = False
        ENROLL["wavs"] = []
        ENROLL["neg"] = []


# ================= Flask =================
app = Flask(__name__)

PAGE = """<!DOCTYPE html>
<html lang="zh"><head><meta charset="utf-8">
<title>云台语音控制台</title>
<style>
:root{--bg:#0f1117;--card:#1a1d27;--line:#2a2e3d;--fg:#e6e8f0;--dim:#8a90a5;
--ok:#4ade80;--warn:#facc15;--err:#f87171;--acc:#6c8cff}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--fg);font:14px/1.5 "Segoe UI",system-ui,sans-serif;padding:16px}
.wrap{max-width:1100px;margin:0 auto;display:grid;grid-template-columns:320px 1fr;gap:14px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}
h2{font-size:13px;color:var(--dim);text-transform:uppercase;letter-spacing:1px;margin-bottom:10px}
.row{display:flex;align-items:center;gap:8px;margin:6px 0}
.dot{width:10px;height:10px;border-radius:50%;background:#3a3f52;flex:none}
.dot.on{background:var(--ok);box-shadow:0 0 6px var(--ok)}
.dot.speech{background:var(--warn);box-shadow:0 0 6px var(--warn)}
.meter{flex:1;height:8px;background:#262a38;border-radius:4px;overflow:hidden}
.meter>i{display:block;height:100%;width:0;background:linear-gradient(90deg,#4ade80,#facc15,#f87171);transition:width .1s}
.switch{display:flex;justify-content:space-between;align-items:center;padding:6px 0}
.toggle{position:relative;width:40px;height:20px;background:#3a3f52;border-radius:10px;cursor:pointer;transition:.2s}
.toggle.on{background:var(--acc)}
.toggle::after{content:"";position:absolute;top:2px;left:2px;width:16px;height:16px;border-radius:50%;background:#fff;transition:.2s}
.toggle.on::after{left:22px}
.btns{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
button{background:#262b3d;color:var(--fg);border:1px solid var(--line);border-radius:8px;
padding:10px 6px;cursor:pointer;font-size:15px;transition:.15s}
button:hover{background:#323856;border-color:var(--acc)}
button:disabled{opacity:.35;cursor:not-allowed}
input[type=text]{width:100%;background:#12141c;border:1px solid var(--line);color:var(--fg);
border-radius:8px;padding:10px;font-size:14px;outline:none}
input[type=text]:focus{border-color:var(--acc)}
.chat{max-height:300px;overflow-y:auto}
.msg{padding:6px 10px;border-radius:8px;margin:5px 0;max-width:85%}
.msg.user{background:#2b3352;margin-left:auto}
.msg.bot{background:#232736}
.msg .ts{font-size:11px;color:var(--dim);margin-right:6px}
.seg{display:flex;align-items:center;gap:8px;padding:6px 0;border-bottom:1px solid var(--line)}
.seg audio{height:30px}
.log{max-height:160px;overflow-y:auto;font:12px/1.7 Consolas,monospace;color:var(--dim);white-space:pre-wrap}
.full{grid-column:1/-1}
.opmsg{margin-top:10px;padding:8px 10px;border-radius:8px;font-size:12px;line-height:1.5;
  background:#12141c;border:1px solid var(--line);color:var(--dim);white-space:pre-line}
.opmsg.ok{border-color:#2f6b45;color:#9be8b4}
.opmsg.err{border-color:#7f3a3a;color:#f8a5a5}
@media(max-width:800px){.wrap{grid-template-columns:1fr}}
</style></head><body>
<div class="wrap">
 <div>
  <div class="card"><h2>连接状态</h2>
   <div class="row"><span id="connDot" class="dot"></span><span id="connTxt">未连接</span>
    <span id="frames" style="margin-left:auto;color:var(--dim);font-size:12px"></span></div>
   <div class="row"><span style="width:38px;color:var(--dim)">电平</span>
    <div class="meter"><i id="meter"></i></div><span id="rmsNum" style="width:56px;text-align:right;color:var(--dim);font-size:12px"></span></div>
   <div class="row"><span style="width:38px;color:var(--dim)">VAD</span>
    <span id="vadDot" class="dot"></span><span id="vadTxt">quiet</span><span id="fsmTxt" style="color:var(--dim);font-size:12px;margin-left:auto"></span></div>
   <div class="row"><span style="width:38px;color:var(--dim)">底噪</span>
    <span id="noiseTxt" style="font-size:12px;color:var(--dim)">标定中…</span>
    <button onclick="recalibNoise()" style="margin-left:auto;font-size:11px;padding:4px 8px">重标</button></div>
   <div id="opMsg" class="opmsg">就绪：每次操作的成功/失败结果都会显示在这里</div>
  </div>
  <div class="card"><h2>设备遥测</h2>
   <div class="row"><span style="width:38px;color:var(--dim)">电池</span>
    <span id="devBat">--</span><span id="devWarn" style="margin-left:auto;color:#ff9c6c;font-size:12px"></span></div>
   <div class="row"><span style="width:38px;color:var(--dim)">复位</span>
    <span id="devReset" style="font-size:12px;color:var(--dim)">--</span></div>
   <div class="row"><span style="width:38px;color:var(--dim)">音频</span>
    <span id="devMic" style="font-size:12px;color:var(--dim)">--</span></div>
  </div>
  <div class="card"><h2>链路开关</h2>
   <div class="switch"><span>ASR 语音识别</span><div id="tg-asr" class="toggle" onclick="tg('asr')"></div></div>
   <div class="switch"><span>LLM 对话回复</span><div id="tg-llm" class="toggle" onclick="tg('llm')"></div></div>
   <div class="switch"><span>TTS 播报</span><div id="tg-tts" class="toggle" onclick="tg('tts')"></div></div>
   <div class="switch"><span>声纹锁（仅主人）</span><div id="tg-voiceprint" class="toggle" onclick="tg('voiceprint')"></div></div>
   <div class="switch"><span>正脸门禁 E7（须正对镜头）</span><div id="tg-facegate" class="toggle" onclick="tg('facegate')"></div></div>
   <div id="vpTxt" style="font-size:12px;color:var(--dim);line-height:1.6;white-space:pre-line;margin:6px 0"></div>
   <div class="row">
    <button id="enrollBtn" onclick="enroll()" style="flex:1;font-size:13px;padding:8px 6px">重新注册声纹（3 句短句）</button>
    <button id="enrollCancelBtn" onclick="enrollCancel()" style="flex:none;font-size:13px;padding:8px 10px;display:none">取消</button>
   </div>
  </div>
  <div class="card"><h2>正脸自检（录制前调坐姿）</h2>
   <div class="row"><button id="faceProbeBtn" onclick="faceProbe()" style="flex:1">抓一帧看 yaw</button></div>
   <img id="faceProbeImg" src="" alt="" style="width:100%;border-radius:8px;margin-top:8px;display:none">
   <div id="faceProbeTxt" style="font-size:13px;line-height:1.6;margin-top:6px;color:var(--dim)">未检测。点上方按钮抓一帧，看脸是否正对镜头。</div>
  </div>
  <div class="card"><h2>云台动作</h2>
   <div class="btns">
    <button onclick="act({dp:-30})">← 左转</button>
    <button onclick="act({dt:15})">↑ 抬头</button>
    <button onclick="act({dp:30})">右转 →</button>
    <button onclick="act({ap:90,at:90})">回中</button>
    <button onclick="act({dt:-15})">↓ 低头</button>
    <button onclick="act({cap:1})">拍照</button>
   </div>
  </div>
  <div class="card"><h2>手动指令（不经过语音）</h2>
   <div class="row"><input id="txt" type="text" placeholder="输入文字，如：向左转 / 今天天气怎么样" onkeydown="if(event.key=='Enter')sendText()">
   <button onclick="sendText()" style="flex:none;padding:10px 16px">发送</button></div>
  </div>
 </div>
 <div>
  <div class="card"><h2>对话记录</h2><div id="chat" class="chat"></div></div>
  <div class="card"><h2>语音分段</h2><div id="segs" style="max-height:220px;overflow-y:auto"></div></div>
  <div class="card"><h2>日志</h2><div id="log" class="log"></div></div>
 </div>
</div>
<script>
let toggles={};
async function refresh(){
  try{
    const r=await fetch('/api/state');const s=await r.json();
    document.getElementById('connDot').className='dot'+(s.connected?' on':'');
    document.getElementById('connTxt').textContent=s.connected?('已连接 '+s.s3_ip):'未连接';
    document.getElementById('frames').textContent=s.frames+' 帧';
    document.getElementById('meter').style.width=Math.min(100,s.rms/400)+'%';
    document.getElementById('rmsNum').textContent=Math.round(s.rms);
    document.getElementById('vadDot').className='dot'+(s.vad=='SPEECH'?' speech':'');
    document.getElementById('vadTxt').textContent=s.vad;
    document.getElementById('noiseTxt').textContent =
      'floor '+(s.noise_floor||0).toFixed(0)+' / gate '+(s.energy_gate||0).toFixed(0);
    document.getElementById('fsmTxt').textContent='fsm: '+(s.fsm||'idle')+(s.silero_rej?' | 拦截 '+s.silero_rej:'');
    const d=s.device||{};
    const bat=document.getElementById('devBat');
    if(d.ok && d.vbat!=null){
      bat.textContent=d.vbat.toFixed(2)+'V'+(d.pct!=null?' / '+d.pct+'%':'');
      bat.style.color=d.vbat<3.4?'#ff9c6c':'';
      document.getElementById('devWarn').textContent=d.vbat<3.4?'低电量，请先充电':'';
    }else{
      bat.textContent=d.ok?'读取中':'离线';
      bat.style.color='';
      document.getElementById('devWarn').textContent='';
    }
    document.getElementById('devReset').textContent=d.reset||'--';
    document.getElementById('devMic').textContent=(d.sent!=null&&d.drop!=null)?('sent '+d.sent+' / drop '+d.drop+'（重启清零）'):'--';
    toggles=s.toggles;
    for(const k of ['asr','llm','tts','voiceprint','facegate'])
      document.getElementById('tg-'+k).classList.toggle('on',!!toggles[k]);
    const vp=s.vp||{}, en=s.enroll||{};
    const NL=String.fromCharCode(10);   // 用 charCode 拼换行，避免 Python 三引号把转义吃掉
    let vt = vp.ok ? ('模板 '+vp.source+' | 阈值 '+vp.threshold) : ('模板未就绪：'+(vp.reason||''));
    if(vp.last_score!=null) vt += ' | 最近相似度 '+vp.last_score;
    if(!vp.ok) vt += NL+'建议：先点[重新注册声纹]；期间可先关 ASR/LLM 避免误识别';
    if(en.active) vt += NL+'注册中 '+en.done+'/'+en.need+'：'+en.msg;
    else if(en.msg) vt += NL+en.msg;
    document.getElementById('vpTxt').textContent=vt;
    const eb=document.getElementById('enrollBtn');
    eb.disabled=!!en.active;
    eb.textContent=en.active?('注册中 '+en.done+'/'+en.need+' …'):'重新注册声纹（3 句短句）';
    const cancelBtn=document.getElementById('enrollCancelBtn');
    if(cancelBtn) cancelBtn.style.display=en.active?'inline-block':'none';
    const chat=document.getElementById('chat');
    const chatKey=s.chat.map(m=>m.ts+m.text).join('|');
    if(window._chatKey!==chatKey){
      chat.innerHTML=s.chat.map(m=>`<div class="msg ${m.role=='bot'?'bot':'user'}"><span class="ts">${m.ts}</span>${esc(m.text)}</div>`).join('');
      chat.scrollTop=chat.scrollHeight;
      window._chatKey=chatKey;
    }
    const segKey=s.segs.map(g=>g.file+'|'+(g.text||'')).join('~');
    if(window._segKey!==segKey){
      document.getElementById('segs').innerHTML=s.segs.map(g=>
        `<div class="seg"><audio controls preload="metadata" src="/audio/${g.file}?v=${s.boot||0}"></audio>
         <span style="color:var(--dim);font-size:12px">${g.secs}s</span>
         <span style="font-size:13px">${esc(g.text||'（未识别）')}</span></div>`).join('');
      window._segKey=segKey;
    }
    document.getElementById('log').innerHTML=s.log.map(l=>`${l.ts}  ${esc(l.msg)}`).join('\\n');
  }catch(e){
    if(!window._lastErr||Date.now()-window._lastErr>4000){
      window._lastErr=Date.now();op('状态刷新失败（服务是否还在？）：'+e.message,true);
    }
  }
}
function esc(s){return String(s).replace(/[<>&"]/g,c=>({'<':'&lt;','>':'&gt;','&':'&amp;','"':'&quot;'}[c]))}
function op(msg,isErr){
  const e=document.getElementById('opMsg');if(!e)return;
  e.textContent='['+new Date().toLocaleTimeString()+'] '+msg;
  e.className='opmsg'+(isErr?' err':' ok');
}
async function api(path,body){
  try{
    const r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},
      body:body===undefined?undefined:JSON.stringify(body)});
    return await r.json();
  }catch(e){op('请求失败：'+e.message,true);return null;}
}
async function faceProbe(){
  const btn=document.getElementById('faceProbeBtn');btn.disabled=true;
  document.getElementById('faceProbeTxt').textContent='抓帧中…（首次需加载模型约 2s）';
  const d=await api('/api/face/probe',{});btn.disabled=false;if(!d)return;
  const img=document.getElementById('faceProbeImg'),txt=document.getElementById('faceProbeTxt');
  if(!d.ok){img.style.display='none';txt.textContent='自检失败：'+(d.err||'未知错误');return;}
  img.src=d.jpeg;img.style.display='block';
  const yaw=d.yaw==null?'未检测到人脸':('yaw '+d.yaw.toFixed(1)+'°');
  txt.textContent=yaw+' → '+d.verdict+(d.front?'':'；请把脸转向摄像头小孔，别看屏幕');
  txt.style.color=d.front?'#5ec26a':'#ff9c6c';
}
async function tg(k){
  const v=!toggles[k];
  const d=await api('/api/toggle',{key:k,value:v});
  if(!d)return;
  if(!d.ok){op(d.err||'开关未生效',true);}
  else{toggles[k]=v;op((v?'已开启 ':'已关闭 ')+k);}
  refresh();
}
async function enroll(){
  const d=await api('/api/enroll',{});
  if(!d)return;
  op(d.ok?'开始注册：请正对 S3 说第 1 句短句（1~6 秒）':(d.err||'无法开始注册'),!d.ok);
  refresh();
}
async function enrollCancel(){
  const d=await api('/api/enroll/cancel',{});
  if(!d)return;
  op(d.was_active?'已取消声纹注册，恢复普通对话':'当前未在注册中');
  refresh();
}
async function recalibNoise(){
  const d=await api('/api/noise/recalib',{});
  if(!d)return;
  op('底噪重标已排队：请保持安静');
  refresh();
}
async function act(c){
  const d=await api('/api/action',c);
  if(!d)return;
  op(d.ok?'动作已发送':'动作发送失败：'+(d.err||'未知原因'),!d.ok);
  refresh();
}
async function sendText(){
  const t=document.getElementById('txt').value.trim();
  if(!t){op('请输入文字再发送',true);return;}
  document.getElementById('txt').value='';
  const d=await api('/api/text',{text:t});
  if(!d)return;
  op('已发送：'+t);
  refresh();
}
refresh();setInterval(refresh,500);
</script></body></html>"""


@app.route("/")
def page():
    return PAGE


@app.route("/api/state")
def api_state():
    with LOCK:
        return jsonify({"connected": STATE["connected"], "s3_ip": STATE["s3_ip"],
                        "rms": STATE["rms"], "peak": STATE["peak"],
                        "vad": STATE["vad"], "noise_floor": STATE["noise_floor"],
                        "energy_gate": STATE["energy_gate"], "frames": STATE["frames"],
                        "segs": STATE["segs"], "chat": STATE["chat"],
                        "log": STATE["log"], "toggles": STATE["toggles"],
                        "fsm": STATE["fsm"], "silero_rej": STATE["silero_rej"],
                        "device": STATE["device"], "boot": BOOT, "vp": STATE["vp"],
                        "enroll": {"active": ENROLL["active"], "msg": ENROLL["msg"],
                                   "done": len(ENROLL["wavs"]), "need": ENROLL["need"]}})


@app.route("/api/face/probe", methods=["POST"])
def api_face_probe():
    """正脸自检：抓一帧 S3 /capture，返回画面 + yaw + 判定，方便录制前调整坐姿"""
    jpeg, _, yaw, err = _grab_face_frame()
    if err:
        return jsonify(ok=False, err=err)
    front = yaw is not None and abs(yaw) < judge_mod.YAW_THRESHOLD
    verdict = "正对镜头" if front else (
        f"偏转 {abs(yaw):.1f}°（阈值 {judge_mod.YAW_THRESHOLD:.0f}°）" if yaw is not None else "未检测到人脸")
    return jsonify(ok=True, yaw=yaw, front=front, verdict=verdict,
                   threshold=judge_mod.YAW_THRESHOLD,
                   jpeg="data:image/jpeg;base64," + base64.b64encode(jpeg).decode("ascii"))


@app.route("/api/noise/recalib", methods=["POST"])
def api_noise_recalib():
    """重新标定底噪：下一帧生效，保持安静约 1.5 秒"""
    NOISE_RECALIB.set()
    return jsonify(ok=True, secs=NOISE_CALIB_SECS)


@app.route("/api/toggle", methods=["POST"])
def api_toggle():
    d = request.get_json(force=True)
    k = d.get("key")
    if k == "voiceprint" and bool(d.get("value")) and not vpg.ready():
        log("声纹模板未就绪：请先点[重新注册声纹]对 S3 说 3 句话")
        return jsonify(ok=False, err="模板未就绪，请先重新注册声纹")
    if k in STATE["toggles"]:
        with LOCK:
            STATE["toggles"][k] = bool(d.get("value"))
        log(f"toggle {k} -> {STATE['toggles'][k]}")
        if k == "asr" and STATE["toggles"]["asr"] and ARGS.s3_ip:
            # 打开 ASR 时补识别已有的未识别分段
            with LOCK:
                pending = [os.path.join(SEG_DIR, s["file"]) for s in STATE["segs"]
                           if s["text"] is None]
            for p in reversed(pending[-5:]):   # 只补最近 5 段，避免打开开关瞬间刷屏
                ASR_Q.put(p)
    return jsonify(ok=True)


@app.route("/api/action", methods=["POST"])
def api_action():
    cmd = request.get_json(force=True)
    ok, err = send_action(cmd, "manual")
    return jsonify(ok=ok, err=err)


@app.route("/api/text", methods=["POST"])
def api_text():
    text = (request.get_json(force=True).get("text") or "").strip()
    if text:
        threading.Thread(target=handle_text, args=(text, "manual"), daemon=True).start()
    return jsonify(ok=True)


@app.route("/api/enroll", methods=["POST"])
def api_enroll():
    """用 S3 链路重录声纹：正对 S3 说 3 句话（每段约 2 秒），自动标定阈值"""
    if ENROLL["active"]:
        return jsonify(ok=False, err="正在注册中，请按界面提示继续说话")
    # 清空注册前残留的识别队列，防止旧段在注册过程中被当非主人语音拒绝
    while True:
        try:
            ASR_Q.get_nowait()
        except queue.Empty:
            break
    # 负样本只认 data/voice/neg/neg_*.wav，绝不拿历史 seg_*.wav 猜非主人
    neg = []
    try:
        neg = [os.path.join(NEG_DIR, n) for n in os.listdir(NEG_DIR)
               if n.startswith("neg_") and n.endswith(".wav")]
        neg.sort(key=os.path.getmtime, reverse=True)
        neg = neg[:10]
    except OSError:
        pass
    ENROLL.update(active=True, need=3, wavs=[], neg=neg,
                  msg="请正对 S3 麦克风说第 1 句短句（约 2 秒，1~6 秒有效）")
    log(f"声纹重录开始：请对 S3 说 3 句短句，每句 1~6 秒；显式负样本 {len(neg)} 段")
    return jsonify(ok=True)


@app.route("/api/enroll/cancel", methods=["POST"])
def api_enroll_cancel():
    """取消正在进行的声纹注册，恢复普通对话，不改动已保存模板"""
    was_active = ENROLL["active"]
    ENROLL.update(active=False, wavs=[], neg=[], msg="已取消声纹注册")
    while True:
        try:
            ASR_Q.get_nowait()
        except queue.Empty:
            break
    log("声纹注册已取消")
    return jsonify(ok=True, was_active=was_active)


@app.route("/audio/<path:fname>")
def audio(fname):
    r = send_from_directory(SEG_DIR, fname)
    r.headers["Cache-Control"] = "no-store, max-age=0"
    return r


def main():
    global ARGS
    ap = argparse.ArgumentParser(description="语音链路可视化控制台")
    ap.add_argument("--s3-ip", default="auto",
                    help="S3 的 IP：auto=自动发现（默认）；也可手动指定；传空串则不收流")
    ap.add_argument("--s3-port", type=int, default=8080)
    ap.add_argument("--port", type=int, default=5000, help="控制台网页端口")
    ap.add_argument("--lang", default="zh",
                    help="ASR 语言 zh/en/yuen/ja/ko/auto（2026-12-11 实测默认 zh 更稳）")
    ap.add_argument("--llm", choices=["none", "local", "siliconflow", "dashscope", "ollama"], default="none")
    ap.add_argument("--api-key", default=None)
    ap.add_argument("--model", default=None)
    ap.add_argument("--tts", choices=["none", "edge", "pyttsx3"], default="none")
    ap.add_argument("--voice", default="zh-CN-XiaoxiaoNeural")
    ap.add_argument("--no-browser", action="store_true", help="不自动打开浏览器")
    ap.add_argument("--no-silero", action="store_true",
                    help="关闭 Silero VAD 二次确认（默认开启，仅排障用）")
    ap.add_argument("--servo-cmd", action="store_true",
                    help="启用语音动作词发舵机指令（默认禁用；2026-12-11 电池整机 L4 "
                         "20 轮已 PASS，演示时可显式开启）")
    ap.add_argument("--cloud-asr", action="store_true",
                    help="ASR 用云端 qwen3-omni-flash 替代本地 SenseVoice（默认禁用；"
                         "2026-12-11 实测 210 段真实分段明显更准，噪声段返回[空]；"
                         "云端失败自动回落 SenseVoice；凭据读 ~/.dashscope_key）")
    ARGS = ap.parse_args()
    ARGS.silero = not ARGS.no_silero

    vp = vpg.load()                  # 校验模型/模板，失败只记状态不崩
    STATE["vp"] = vp
    if vp["ok"]:
        STATE["toggles"]["voiceprint"] = True
        log(f"声纹门禁已启用：阈值 {vp['threshold']}（{vp['source']}）")
    else:
        STATE["toggles"]["voiceprint"] = False
        log(f"声纹门禁未启用：{vp['reason']}")

    if ARGS.llm != "none":
        STATE["toggles"]["llm"] = True
    if ARGS.tts != "none":
        STATE["toggles"]["tts"] = True
    STATE["toggles"]["asr"] = False if ARGS.llm == "none" and ARGS.tts == "none" else True
    if not vp["ok"]:
        # 模板未就绪时门禁不生效，环境音会直接进 ASR/LLM 刷屏 → 默认先关，重录后自动开
        STATE["toggles"]["asr"] = STATE["toggles"]["llm"] = False
        log("模板未就绪：ASR/LLM 暂默认关闭，重录完成后自动开启")

    threading.Thread(target=asr_thread, daemon=True).start()
    threading.Thread(target=fsm_watchdog, daemon=True).start()   # 状态机超时出边（E4/E8/E11）
    threading.Thread(target=s3_status_thread, daemon=True).start()  # /battery + /info 遥测（电量/复位/drop）
    threading.Thread(target=get_asr_model, daemon=True).start()  # ASR 预热：启动即后台加载，消除首句 15~20s 等待
    if ARGS.cloud_asr:
        log(f"云端 ASR 已开启（{cloud_asr.MODEL}，凭据 {'就绪' if cloud_asr.available() else '缺失'}）"
            + ("，失败自动回落 SenseVoice" if cloud_asr.available() else "：~/.dashscope_key 未找到，将始终用 SenseVoice"))
    if ARGS.s3_ip:
        log("S3 发现模式: " + ("auto（自动探测网段/历史 IP）" if ARGS.s3_ip == "auto" else ARGS.s3_ip))
        threading.Thread(target=audio_thread, daemon=True).start()
    else:
        log("未配置 --s3-ip：仅界面/手动指令可用；收流需去掉空串参数重启")

    log(f"console http://127.0.0.1:{ARGS.port}")
    if not ARGS.no_browser:
        import webbrowser
        threading.Timer(1.5, lambda: webbrowser.open(
            f"http://127.0.0.1:{ARGS.port}")).start()
    app.run(host="0.0.0.0", port=ARGS.port, debug=False, use_reloader=False)


if __name__ == "__main__":
    main()
