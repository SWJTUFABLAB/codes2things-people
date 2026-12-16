# -*- coding: utf-8 -*-
"""SenseVoiceSmall 基线：转写 segments/ 全部分段，与 _omni_retry_result.json 并排对比。"""
import glob
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SEG_DIR = os.path.join(HERE, "segments")
OMNI_RESULT = os.path.join(HERE, "_omni_retry_result.json")
OUT_PATH = os.path.join(HERE, "_sv_baseline_result.json")


def main():
    from funasr import AutoModel
    from funasr.utils.postprocess_utils import rich_transcription_postprocess
    import torch

    device = "cuda:0" if torch.cuda.is_available() else "cpu"
    print(f"loading SenseVoiceSmall on {device} ...", flush=True)
    model = AutoModel(model="iic/SenseVoiceSmall", trust_remote_code=True,
                      device=device, disable_update=True)

    wavs = sorted(glob.glob(os.path.join(SEG_DIR, "seg_*.wav")))
    print(f"共 {len(wavs)} 个分段", flush=True)

    results = {}
    t0 = time.time()
    for w in wavs:
        name = os.path.splitext(os.path.basename(w))[0]
        try:
            res = model.generate(input=w, language="zh", use_itn=False)
            text = rich_transcription_postprocess(res[0]["text"])
        except Exception as e:
            text = f"<{type(e).__name__}: {e}>"
        results[name] = text.strip()
        print(f"{name}: {text}", flush=True)

    with open(OUT_PATH, "w", encoding="utf-8") as f:
        json.dump(results, f, ensure_ascii=False, indent=2)
    print(f"耗时 {time.time()-t0:.0f}s，结果已存 {OUT_PATH}", flush=True)

    # 与 omni 结果并排打印差异
    if os.path.exists(OMNI_RESULT):
        omni = json.load(open(OMNI_RESULT, encoding="utf-8"))
        print("\n==== 并排对比（SV | OMNI）====", flush=True)
        for name in results:
            o = omni.get(name, {})
            sv_t, om_t = results[name], o.get("text", "<无>")
            if o.get("status") != "OK":
                om_t = f"<{o.get('status')}: {om_t[:60]}>"
            if sv_t != om_t:
                print(f"{name}\n  SV  : {sv_t}\n  OMNI: {om_t}", flush=True)


if __name__ == "__main__":
    sys.exit(main())
