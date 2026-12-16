#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
pc_asr.py —— L3~L6 一体：SenseVoice 识别 → Qwen 回复 → TTS 播报 → 云台动作回传
（与 pc_vad.py 串成链：pc_vad.py 分段产出 seg_NNN.wav → 本脚本识别 → LLM → 播报/动作）

依赖（一次性）：
    pip install torch --index-url https://download.pytorch.org/whl/cpu   # CPU 版
    pip install funasr modelscope
    首次运行自动从 ModelScope 下载 SenseVoiceSmall（~1GB，国内直连）

用法：
    python pc_asr.py                                   # L3：只识别（--llm none 默认）
    python pc_asr.py --llm ollama                      # L4：识别 + 本地 Qwen 对话
        （前置：本机装 ollama 并执行 ollama pull qwen2.5:0.5b，无网可用）
    python pc_asr.py --llm dashscope --api-key sk-xx   # L4：阿里云 Qwen API
        （省略 --api-key 时自动读环境变量 DASHSCOPE_API_KEY）
    python pc_asr.py --dir segs --lang yuen --device cuda:0
    python pc_asr.py --llm dashscope --tts edge            # 完整闭环：识别→回复→播报
    python pc_asr.py --s3-ip 192.168.76.2                  # 识别到动作词直接驱动云台

行为：
    - 每个新 seg_NNN.wav 识别一次，文本实时打印并追加到 segments/transcript.txt
    - --llm 非 none 时：识别文本送 Qwen（保留最近 6 轮上下文），回复打印 + 入 transcript
    - --tts 非 none 时：LLM 回复（或识别文本）TTS 播报；edge 需联网，失败自动降级 pyttsx3
    - --s3-ip 给出时：识别文本命中动作词（向左/向右/抬头/低头/回中/拍照）→
      GET http://<s3-ip>/voicecmd?dp=&dt=&ap=&at=&cap=1 驱动云台（需固件配合，见台账 L6）
    - 处理完的片段移入 segments/done/（重启不重复处理；--no-move 关闭此行为）
    - 与 pc_vad.py 同时运行即可：说一句话 → 几秒内 PC 打印识别文本和助手回复
"""

import argparse
import os
import shutil
import time


# ---------- L4：LLM 对话（Qwen，双后端可切） ----------
SYSTEM_PROMPT = (
    "你是一个云台设备上的语音助手，回复要简短口语化（一两句话），"
    "因为回复会被 TTS 播报给主人。闲聊就轻松回应，被要求做事就简短确认。"
)


def llm_chat(args, history, user_text):
    """追加用户输入并生成回复；失败时返回 None 不打断主循环"""
    import requests
    history.append({"role": "user", "content": user_text})
    messages = [{"role": "system", "content": SYSTEM_PROMPT}] + history[-12:]

    if args.llm == "dashscope":
        key = args.api_key or os.environ.get("DASHSCOPE_API_KEY", "")
        if not key:
            print("[llm] 缺少 Key：加 --api-key 或设环境变量 DASHSCOPE_API_KEY")
            history.pop()
            return None
        r = requests.post(
            "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions",
            headers={"Authorization": f"Bearer {key}"},
            json={"model": args.model or "qwen-turbo",
                  "messages": messages, "max_tokens": 64},
            timeout=15,
        )
        r.raise_for_status()
        reply = r.json()["choices"][0]["message"]["content"].strip()

    else:  # ollama
        r = requests.post(
            "http://localhost:11434/api/chat",
            json={"model": args.model or "qwen2.5:0.5b",
                  "messages": messages, "stream": False,
                  "options": {"num_predict": 64}},
            timeout=60,        # ollama 首次加载模型慢，超时放宽
        )
        r.raise_for_status()
        reply = r.json()["message"]["content"].strip()

    history.append({"role": "assistant", "content": reply})
    return reply


# ---------- L5：TTS 播报（edge-tts 在线优先，pyttsx3 离线兜底） ----------
_PYTTS_ENGINE = None       # pyttsx3 引擎全局单例（重复 init 会积累资源）


def tts_speak(args, text):
    if args.tts == "none" or not text:
        return
    if args.tts == "pyttsx3":
        global _PYTTS_ENGINE
        try:
            import pyttsx3
            if _PYTTS_ENGINE is None:
                _PYTTS_ENGINE = pyttsx3.init()
                _PYTTS_ENGINE.setProperty("rate", 180)   # 语速，字/分钟
            _PYTTS_ENGINE.say(text)
            _PYTTS_ENGINE.runAndWait()
        except Exception as e:
            print(f"[tts error] pyttsx3: {e}")
        return

    # edge：合成 mp3 → playsound → 删临时文件；无网自动降级 pyttsx3
    import asyncio
    import tempfile
    mp3 = None
    try:
        import edge_tts
        async def _save():
            await edge_tts.Communicate(text, args.voice).save(mp3)
        mp3 = os.path.join(tempfile.gettempdir(), f"pt_voice_{int(time.time())}.mp3")
        asyncio.run(_save())
        from playsound import playsound
        playsound(mp3)
    except Exception as e:
        print(f"[tts] edge failed ({e}) -> fallback pyttsx3")
        args.tts = "pyttsx3"
        tts_speak(args, text)
    finally:
        if mp3:
            try:
                os.remove(mp3)
            except OSError:
                pass


# ---------- L6：动作词 → 云台指令（GET /voicecmd，需固件配合） ----------
# 规则匹配用户语音文本；增量指令 dp/dt、绝对指令 ap/at、拍照 cap=1
# 注意 tilt 增量符号取决于安装方向，实机不对就翻符号
ACTION_PATTERNS = [
    (("向左", "左转", "往左"), {"dp": -30}),
    (("向右", "右转", "往右"), {"dp": 30}),
    (("抬头", "向上看", "往上", "看上面"), {"dt": 15}),
    (("低头", "向下看", "往下", "看下面"), {"dt": -15}),
    (("回中", "归位", "复位", "看中间"), {"ap": 90, "at": 90}),
    (("拍照", "拍一张", "拍个照", "拍张照"), {"cap": 1}),
]


def detect_cmd(text):
    for words, cmd in ACTION_PATTERNS:
        if any(w in text for w in words):
            return cmd
    return None


def send_cmd(args, cmd):
    """发动作指令给 S3 固件 /voicecmd 端点；未配 s3-ip 或失败只打印不打断"""
    if not args.s3_ip:
        print(f"[action] 检测到动作 {cmd}，但未配 --s3-ip，跳过")
        return
    try:
        import requests
        r = requests.get(f"http://{args.s3_ip}/voicecmd", params=cmd, timeout=3)
        print(f"[action] -> {args.s3_ip} {cmd}  HTTP {r.status_code}")
    except Exception as e:
        print(f"[action error] {e}")


def main():
    ap = argparse.ArgumentParser(description="L3+L4: SenseVoice 识别 + Qwen 对话")
    ap.add_argument("--dir", default="segments", help="pc_vad.py 的输出目录")
    ap.add_argument("--lang", default="auto", help="zh/en/yuen/ja/ko/auto")
    ap.add_argument("--device", default=None, help="cpu / cuda:0，默认自动")
    ap.add_argument("--no-move", action="store_true", help="处理后不移动文件")
    ap.add_argument("--llm", choices=["none", "dashscope", "ollama"], default="none",
                    help="none=只做 ASR(L3)；dashscope=阿里云 Qwen API；ollama=本地 ollama")
    ap.add_argument("--api-key", default=None, help="DashScope API Key（或环境变量 DASHSCOPE_API_KEY）")
    ap.add_argument("--model", default=None,
                    help="模型名：dashscope 默认 qwen-turbo；ollama 默认 qwen2.5:0.5b")
    ap.add_argument("--tts", choices=["none", "edge", "pyttsx3"], default="none",
                    help="none=不播报；edge=微软 Edge-TTS（需联网，音质好）；pyttsx3=离线 SAPI5")
    ap.add_argument("--voice", default="zh-CN-XiaoxiaoNeural",
                    help="edge-tts 音色（如 zh-CN-XiaoyiNeural / zh-CN-YunxiNeural）")
    ap.add_argument("--s3-ip", default=None,
                    help="S3 的 IP：给出时动作词命中即驱动云台（/voicecmd，需固件配合）")
    a = ap.parse_args()

    import torch
    device = a.device or ("cuda:0" if torch.cuda.is_available() else "cpu")
    print(f"loading SenseVoiceSmall on {device} (首次运行下载 ~1GB 模型)...")
    from funasr import AutoModel
    from funasr.utils.postprocess_utils import rich_transcription_postprocess

    model = AutoModel(
        model="iic/SenseVoiceSmall",
        trust_remote_code=True,
        device=device,
    )
    print("model ready.")

    watch = a.dir
    done_dir = os.path.join(watch, "done")
    os.makedirs(done_dir, exist_ok=True)
    transcript = os.path.join(watch, "transcript.txt")

    processed = set()      # 本次会话已处理的文件名
    history = []           # L4 对话历史（最近 6 轮）
    print(f"watching {watch}/ ...  (Ctrl+C 退出)")

    while True:
        try:
            wavs = sorted(
                f for f in os.listdir(watch)
                if f.endswith(".wav") and f not in processed
            )
        except FileNotFoundError:
            print(f"目录不存在: {watch}，等待 pc_vad.py 创建...")
            os.makedirs(watch, exist_ok=True)
            wavs = []

        for f in wavs:
            path = os.path.join(watch, f)
            t0 = time.time()
            try:
                res = model.generate(
                    input=path,
                    cache={},
                    language=a.lang,
                    use_itn=True,
                    batch_size_s=60,
                )
                text = rich_transcription_postprocess(res[0]["text"])
            except Exception as e:
                print(f"[asr error] {f}: {e}")
                processed.add(f)          # 标记已处理，避免死循环
                continue

            dt = time.time() - t0
            line = f"{time.strftime('%H:%M:%S')}  {f}  ({dt:.1f}s): {text}"
            print(line)
            with open(transcript, "a", encoding="utf-8") as fh:
                fh.write(line + "\n")

            # L6：动作词优先于对话（"向左转"不需要 LLM 介入）
            cmd = detect_cmd(text)
            if cmd:
                send_cmd(a, cmd)

            # L4：识别文本送 Qwen 生成回复
            if a.llm != "none" and text:
                try:
                    reply = llm_chat(a, history, text)
                except Exception as e:
                    print(f"[llm error] {e}")
                    reply = None
                if reply:
                    bot_line = f"        [助手] {reply}"
                    print(bot_line)
                    with open(transcript, "a", encoding="utf-8") as fh:
                        fh.write(bot_line + "\n")
                    # L5：播报助手回复
                    tts_speak(a, reply)
            # 注意：无 LLM 或 LLM 失败时不播报任何内容（避免复读用户语音）

            processed.add(f)
            if not a.no_move:
                try:
                    shutil.move(path, os.path.join(done_dir, f))
                except OSError as e:
                    print(f"[warn] move failed: {e}")

        time.sleep(1)


if __name__ == "__main__":
    main()
