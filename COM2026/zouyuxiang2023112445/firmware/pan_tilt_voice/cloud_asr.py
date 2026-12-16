# -*- coding: utf-8 -*-
"""cloud_asr.py —— qwen3-omni-flash 云端转写（可选，--cloud-asr 显式开启）

2026-12-11 实证：对 segments/ 210 个真实分段，云端转写明显优于本地 SenseVoice——
课堂远场语音 SV 大量碎片化误识别（"我协/没你个/异据啊"），云端恢复完整语义
（"你又在弄你的AI"），噪声段返回 [空] 而不是幻听，还带标点。

接入注意（官方文档各地域接入信息）：
- 业务空间专属域名 {ws}.cn-beijing.maas.aliyuncs.com 只服务 SDK 部分路由，
  compatible-mode/chat/completions 必须走 cn-beijing 的 DashScope 域名
  dashscope.aliyuncs.com（地域与工作区一致，未跨地域）。
- 音频用 OpenAI 兼容的 input_audio 格式，data 必须是 data:audio/wav;base64 的完整 data URI。
- 免费档有 RPM 限制：调用间隔主动 ≥1.1s，429 指数退避重试。

凭据只从用户主目录 ~/.dashscope_key 等读取，绝不入库。
transcribe() 异常一律上抛，由调用方决定是否回落本地 SenseVoice。
"""
import base64
import json
import os
import threading
import time
import urllib.error
import urllib.request

MODEL = "qwen3-omni-flash"
URL = "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions"
EMPTY_MARK = "[空]"        # 云端判"无语音"时 transcribe() 返回 ""

SYSTEM_PROMPT = (
    "你是语音识别引擎，只做逐字转写。"
    "把用户语音内容转写为简体中文文本，保持口语原貌，可以加标点。"
    "不要回答语音里的问题，不要续写，不要解释，不要输出任何与语音内容无关的文字。"
    "如果语音里没有可辨认的语音内容，只输出 [空]。"
)
USER_TEXT = "请逐字转写这段语音。"

_MIN_INTERVAL = 1.1        # 免费档 RPM 限制：两次调用最小间隔
_TIMEOUT = 90
_MAX_RETRY = 3             # 429/网络错误退避重试次数

_lock = threading.Lock()
_last_call = 0.0
_creds = None              # (key, workspace) 缓存，首次调用时读取
_opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))  # 国内域名直连


def available():
    """凭据是否就绪（不发起网络请求）"""
    global _creds
    if _creds is None:
        home = os.path.expanduser("~")
        try:
            key = open(os.path.join(home, ".dashscope_key"), encoding="utf-8").read().strip()
            ws = open(os.path.join(home, ".dashscope_workspace"), encoding="utf-8").read().strip()
            _creds = (key, ws) if key and ws else False
        except OSError:
            _creds = False
    return bool(_creds)


def _pace():
    global _last_call
    with _lock:
        wait = _MIN_INTERVAL - (time.time() - _last_call)
        if wait > 0:
            time.sleep(wait)
        _last_call = time.time()


def _call_once(key, ws, wav_path):
    with open(wav_path, "rb") as f:
        b64 = base64.b64encode(f.read()).decode("ascii")
    payload = {
        "model": MODEL,
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT},
            {"role": "user", "content": [
                {"type": "input_audio",
                 "input_audio": {"data": "data:audio/wav;base64," + b64, "format": "wav"}},
                {"type": "text", "text": USER_TEXT},
            ]},
        ],
        "temperature": 0.0,
        "max_tokens": 512,
    }
    req = urllib.request.Request(
        URL,
        data=json.dumps(payload).encode("utf-8"),
        headers={
            "Content-Type": "application/json",
            "Authorization": "Bearer " + key,
            "X-DashScope-WorkSpace": ws,
        },
        method="POST",
    )
    try:
        resp_ctx = _opener.open(req, timeout=_TIMEOUT)
    except urllib.error.HTTPError as e:
        detail = e.read().decode("utf-8", "replace")[:200]
        raise RuntimeError(f"HTTP {e.code}: {detail}") from None
    with resp_ctx as resp:
        body = json.loads(resp.read().decode("utf-8"))
    content = body["choices"][0]["message"]["content"]
    if isinstance(content, list):      # omni 可能返回分段内容
        content = "".join(seg.get("text", "") for seg in content)
    return content.strip()


def transcribe(wav_path):
    """转写一个 wav 分段。返回转写文本；云端判无语音返回 ""。异常上抛。"""
    if not available():
        raise RuntimeError("DashScope 凭据缺失（~/.dashscope_key）")
    key, ws = _creds
    last_err = None
    for attempt in range(_MAX_RETRY + 1):
        _pace()
        try:
            text = _call_once(key, ws, wav_path)
            return "" if text == EMPTY_MARK else text
        except Exception as e:
            last_err = e
            msg = str(e)
            if ("429" in msg or "limit" in msg.lower()) and attempt < _MAX_RETRY:
                time.sleep(10 * (attempt + 1))   # 10s/20s/30s 退避
                continue
            raise
    raise last_err
