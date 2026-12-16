# -*- coding: utf-8 -*-
"""qwen3-omni-flash 转写复测：对 segments/ 下真实分段做逐字转写。

凭据读用户目录（不入库）。基座 URL / workspace 与已验证的 qwen-plus 配置一致。
用法：
  conda run -n deskpet --no-capture-output python firmware/pan_tilt_voice/_retry_omni_asr.py
  conda run -n deskpet --no-capture-output python firmware/pan_tilt_voice/_retry_omni_asr.py --only seg_001 seg_012
  conda run -n deskpet --no-capture-output python firmware/pan_tilt_voice/_retry_omni_asr.py --all
"""
import argparse
import base64
import glob
import json
import os
import sys
import time
import urllib.request

HOME = os.path.expanduser("~")
SEG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "segments")
OUT_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "_omni_retry_result.json")

MODEL = "qwen3-omni-flash"

SYSTEM_PROMPT = (
    "你是语音识别引擎，只做逐字转写。"
    "把用户语音内容转写为简体中文文本，保持口语原貌，可以加标点。"
    "不要回答语音里的问题，不要续写，不要解释，不要输出任何与语音内容无关的文字。"
    "如果语音里没有可辨认的语音内容，只输出 [空]。"
)
USER_TEXT = "请逐字转写这段语音。"


# 工作区专属端点只服务部分路由（直接拼 chat/completions 会 404），
# 语音多模态走官方兼容模式端点，key/workspace 不变
COMPAT_URL = "https://dashscope.aliyuncs.com/compatible-mode/v1/chat/completions"

# 国内域名直连，绕开系统代理（与 urllib 访问板子同理）
_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def load_creds():
    key = open(os.path.join(HOME, ".dashscope_key"), encoding="utf-8").read().strip()
    base = open(os.path.join(HOME, ".dashscope_base_url"), encoding="utf-8").read().strip()
    ws = open(os.path.join(HOME, ".dashscope_workspace"), encoding="utf-8").read().strip()
    return key, base, ws


def wav_to_b64(path):
    with open(path, "rb") as f:
        return base64.b64encode(f.read()).decode("ascii")


def call_omni(key, ws, wav_path, timeout=120):
    url = COMPAT_URL
    payload = {
        "model": MODEL,
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT},
            {"role": "user", "content": [
                {"type": "input_audio",
                 "input_audio": {"data": "data:audio/wav;base64," + wav_to_b64(wav_path), "format": "wav"}},
                {"type": "text", "text": USER_TEXT},
            ]},
        ],
        "temperature": 0.0,
        "max_tokens": 256,
    }
    req = urllib.request.Request(
        url,
        data=json.dumps(payload).encode("utf-8"),
        headers={
            "Content-Type": "application/json",
            "Authorization": "Bearer " + key,
            "X-DashScope-WorkSpace": ws,
        },
        method="POST",
    )
    t0 = time.time()
    try:
        resp_ctx = _OPENER.open(req, timeout=timeout)
    except urllib.error.HTTPError as e:
        detail = e.read().decode("utf-8", "replace")[:500]
        raise RuntimeError(f"HTTP {e.code}: {detail}") from None
    with resp_ctx as resp:
        body = json.loads(resp.read().decode("utf-8"))
    dt = time.time() - t0
    try:
        text = body["choices"][0]["message"]["content"]
        if isinstance(text, list):  # omni 可能返回分段内容
            text = "".join(seg.get("text", "") for seg in text)
    except (KeyError, IndexError, TypeError):
        text = "<解析失败> " + json.dumps(body, ensure_ascii=False)[:300]
    return text.strip(), dt, body.get("usage")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", default=None, help="只跑指定分段名，如 seg_001")
    ap.add_argument("--all", action="store_true", help="跑全部分段（默认只跑前 5 个试通）")
    ap.add_argument("--fill", action="store_true", help="只补跑结果文件里非 OK 的分段")
    args = ap.parse_args()

    wavs = sorted(glob.glob(os.path.join(SEG_DIR, "seg_*.wav")))
    if args.fill and os.path.exists(OUT_PATH):
        done = json.load(open(OUT_PATH, encoding="utf-8"))
        wavs = [w for w in wavs
                if done.get(os.path.splitext(os.path.basename(w))[0], {}).get("status") != "OK"]
    elif args.only:
        want = set(args.only)
        wavs = [w for w in wavs if os.path.splitext(os.path.basename(w))[0] in want]
    elif not args.all:
        wavs = wavs[:5]
    if not wavs:
        print("没有匹配的分段")
        sys.exit(1)

    key, _base, ws = load_creds()
    print(f"共 {len(wavs)} 个分段，模型 {MODEL}")

    results = {}
    if args.fill and os.path.exists(OUT_PATH):
        results = json.load(open(OUT_PATH, encoding="utf-8"))
    for w in wavs:
        name = os.path.splitext(os.path.basename(w))[0]
        for attempt in range(4):  # 免费档 RPM 限制：429 退避重试
            try:
                text, dt, usage = call_omni(key, ws, w)
                status = "OK"
                break
            except Exception as e:
                text, dt, usage, status = f"<{type(e).__name__}: {e}>", 0.0, None, "ERR"
                msg = str(e)
                if "429" in msg or "limit" in msg.lower():
                    time.sleep(10 * (attempt + 1))
                    continue
                break
        results[name] = {"text": text, "secs": round(dt, 2), "usage": usage, "status": status}
        print(f"[{status}] {name} ({dt:.1f}s): {text}")
        time.sleep(1.0)  # 主动限速，避免再触发 429

    with open(OUT_PATH, "w", encoding="utf-8") as f:
        json.dump(results, f, ensure_ascii=False, indent=2)
    print("结果已存 " + OUT_PATH)


if __name__ == "__main__":
    main()
