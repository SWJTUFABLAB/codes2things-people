#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PC 端接收 S3 音频流（与 pan_tilt_voice.ino 配套，纯标准库无依赖）

用法：
    python pc_recv.py 192.168.76.2                 # 连接并一直收，Ctrl+C 停止保存
    python pc_recv.py 192.168.76.2 --secs 10      # 收 10 秒自动停止
    python pc_recv.py 192.168.76.2 --out test.wav

收流时实时打印电平（说话时 peak 明显变大 = 链路正常），
停止后保存 16kHz/16bit/mono wav，可直接播放听音质。
"""
import argparse
import socket
import struct
import time
import wave

FRAME_HDR = 5  # 'A' 'U' 'D' + uint16 len（小端）


def recvn(s: socket.socket, n: int) -> bytes:
    buf = b""
    while len(buf) < n:
        chunk = s.recv(n - len(buf))
        if not chunk:
            raise ConnectionError("connection closed by device")
        buf += chunk
    return buf


def main():
    ap = argparse.ArgumentParser(description="Receive audio stream from pan_tilt_voice")
    ap.add_argument("ip", help="ESP32 的 IP（串口 'i' 命令可查）")
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--out", default="s3_audio.wav", help="保存的 wav 文件名")
    ap.add_argument("--secs", type=float, default=0, help=">0 时收满指定秒数自动停止")
    a = ap.parse_args()

    s = socket.create_connection((a.ip, a.port), timeout=10)
    s.settimeout(10)
    print(f"connected {a.ip}:{a.port}  (Ctrl+C 停止并保存)")

    pcm = bytearray()
    t0 = time.time()
    last_print = t0
    peak = 0
    frames = 0
    try:
        while True:
            hdr = recvn(s, FRAME_HDR)
            if hdr[:3] != b"AUD":
                print(f"\nbad magic: {hdr!r} - stream out of sync")
                break
            (n,) = struct.unpack("<H", hdr[3:5])
            data = recvn(s, n)
            pcm += data
            frames += 1
            samples = struct.unpack(f"<{n // 2}h", data)
            peak = max(peak, max(samples))

            now = time.time()
            if now - last_print >= 1:
                last_print = now
                print(f"\r{now - t0:6.1f}s  {frames:5d} frames  peak={peak:6d}  ",
                      end="", flush=True)
                peak = 0
            if a.secs and now - t0 >= a.secs:
                break
    except KeyboardInterrupt:
        pass
    except (ConnectionError, socket.timeout) as e:
        print(f"\nconnection lost: {e}")

    secs = len(pcm) / 2 / 16000
    print(f"\ncaptured {len(pcm) // 2} samples ({secs:.1f}s) -> {a.out}")
    with wave.open(a.out, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(16000)
        w.writeframes(bytes(pcm))
    print("saved.")


if __name__ == "__main__":
    main()
