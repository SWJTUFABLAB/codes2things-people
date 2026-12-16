#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pc_vad.py —— L2：实时收 S3 音频流 + webrtcvad 语音分段（与 pan_tilt_voice.ino 配套）

用法：
    pip install webrtcvad            # 唯一依赖
    python pc_vad.py 192.168.76.2    # 连接 S3，实时分段，Ctrl+C 结束
    python pc_vad.py 192.168.76.2 --out-dir segs

每个语音片段保存为 <out-dir>/seg_NNN.wav（16kHz/16bit/mono），
片段即"一句话"，直接可送 ASR（L3 的 SenseVoice 输入格式）。

分段状态机（参数参考 ASR-LLM-TTS 开源项目实测值）：
    idle --连续 ONSET 帧 voiced--> speech（触发前回看 PAD_FRAMES 防剪头）
    speech --连续 OFFSET 帧 unvoiced--> 结束（<MIN_SEG 的噪声抖动丢弃）
"""

import argparse
import collections
import os
import socket
import struct
import time
import wave

try:
    import webrtcvad
except ImportError:
    raise SystemExit("缺少依赖：pip install webrtcvad")

# ---------- VAD 参数（调不好先动 AGGRESSIVENESS，再动 OFFSET） ----------
FRAME_MS = 30            # webrtcvad 合法帧长（10/20/30）
FRAME_BYTES = 960        # 16000 * 2bytes * 30ms
AGGRESSIVENESS = 2       # 0~3：越大越严格（抗噪强，但可能剪掉轻声）
ONSET = 3                # 连续 3 帧 voiced（90ms）→ 判定开始说话
OFFSET = 25              # 连续 25 帧 unvoiced（750ms）→ 判定说完
PAD_FRAMES = 10          # 触发前回看 300ms，防止剪掉句首
MIN_SEG_SECS = 0.5       # 短于 0.5s 的"片段"按噪声丢弃
RATE = 16000
FRAME_HDR = 5            # 'AUD' + uint16 len


def recvn(s, n):
    buf = b""
    while len(buf) < n:
        chunk = s.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("connection closed by device")
        buf += chunk
    return buf


def save_wav(path, pcm_bytes):
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(pcm_bytes)


def main():
    ap = argparse.ArgumentParser(description="L2: S3 音频流实时 VAD 分段")
    ap.add_argument("ip")
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--out-dir", default="segments")
    a = ap.parse_args()

    os.makedirs(a.out_dir, exist_ok=True)
    vad = webrtcvad.Vad(AGGRESSIVENESS)

    s = socket.create_connection((a.ip, a.port), timeout=10)
    s.settimeout(10)
    print(f"connected {a.ip}:{a.port}  (Ctrl+C 结束，片段存 {a.out_dir}/seg_NNN.wav)")

    stream = bytearray()        # 原始字节流（16ms 小帧 → 重缓冲成 30ms 帧）
    pad_ring = collections.deque(maxlen=PAD_FRAMES)   # 句首回看缓冲
    seg_frames = []             # 当前片段的 30ms 帧列表
    onset = 0                   # 连续 voiced 计数
    offset = 0                  # 连续 unvoiced 计数
    in_speech = False
    seg_idx = 0

    t0 = time.time()
    last_print = t0
    try:
        while True:
            hdr = recvn(s, FRAME_HDR)
            if hdr[:3] != b"AUD":
                print(f"\nbad magic {hdr!r} - stream out of sync")
                break
            (n,) = struct.unpack("<H", hdr[3:5])
            stream += recvn(s, n)

            # 重缓冲：凑满 30ms 帧才喂 VAD
            while len(stream) >= FRAME_BYTES:
                frame = bytes(stream[:FRAME_BYTES])
                del stream[:FRAME_BYTES]
                is_voice = vad.is_speech(frame, RATE)

                if not in_speech:
                    pad_ring.append(frame)
                    if is_voice:
                        onset += 1
                        if onset >= ONSET:
                            seg_frames = list(pad_ring)   # 句首 300ms 回看
                            pad_ring.clear()
                            in_speech = True
                            print(f"\n[{time.time() - t0:6.1f}s] speech start")
                    else:
                        onset = 0
                else:
                    seg_frames.append(frame)
                    if is_voice:
                        offset = 0
                    else:
                        offset += 1
                        if offset >= OFFSET:
                            in_speech = False
                            onset = 0
                            offset = 0
                            dur = len(seg_frames) * FRAME_MS / 1000
                            if dur >= MIN_SEG_SECS:
                                seg_idx += 1
                                path = os.path.join(a.out_dir, f"seg_{seg_idx:03d}.wav")
                                save_wav(path, b"".join(seg_frames))
                                print(f"[{time.time() - t0:6.1f}s] speech end: "
                                      f"{dur:.1f}s -> {path}")
                            else:
                                print(f"[{time.time() - t0:6.1f}s] too short "
                                      f"({dur:.1f}s) - dropped")
                            seg_frames = []

            # 1Hz 状态行
            now = time.time()
            if now - last_print >= 1:
                last_print = now
                state = "SPEECH" if in_speech else "quiet "
                print(f"\r{now - t0:6.1f}s  {state}  segs={seg_idx}  ", end="", flush=True)
    except KeyboardInterrupt:
        # Ctrl+C：正在说话的片段也保存
        if in_speech and len(seg_frames) * FRAME_MS / 1000 >= MIN_SEG_SECS:
            seg_idx += 1
            path = os.path.join(a.out_dir, f"seg_{seg_idx:03d}.wav")
            save_wav(path, b"".join(seg_frames))
            print(f"\ninterrupted - last segment saved -> {path}")
        else:
            print("\ninterrupted")
    except (ConnectionError, socket.timeout) as e:
        print(f"\nconnection lost: {e}")

    print(f"total segments: {seg_idx}")


if __name__ == "__main__":
    main()
