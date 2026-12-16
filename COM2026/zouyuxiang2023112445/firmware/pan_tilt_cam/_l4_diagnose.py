# H7-L4 诊断实验 T1 组（2026-12-02）：浪涌幅度 vs brownout 因果验证
# 背景：470µF 已装且稳态 4.84V 正常，但单轴 ap 大跳仍 BROWNOUT。需要区分：
#   H1 浪涌幅度决定论   —— 若 T1b 渐变不挂而 T1c 大跳挂，成立 → 固件渐变可解
#   H2 双舵机叠加论     —— 若 T1d(双轴) 与 T1c(单轴) 都挂，排除 → 错峰无用
#   H3 基线自身不稳论   —— T1a 应 0 失败（L1 已证，此处复核当前状态）
# 全程 HTTP，无需改硬件。每次 brownout 后自动等待板子 WiFi 重连。
import urllib.request
import time
import json
import os
import re
import sys

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.14.2"
BASE = "http://" + IP
o = urllib.request.build_opener(urllib.request.ProxyHandler({}))

def get(path, timeout=4):
    return o.open(BASE + path, timeout=timeout).read()

def info():
    d = get("/info").decode("utf-8", "ignore")
    p = re.search(r"pan=([\d.-]+)", d)
    r = re.search(r"reset:\s*(\S+)", d)
    v = re.search(r"battery:\s*([\d.]+)", d)
    return {"pan": float(p.group(1)) if p else None,
            "reset": r.group(1) if r else "?",
            "vbat": float(v.group(1)) if v else None}

def wait_ready(max_s=25):
    t0 = time.time()
    last = None
    while time.time() - t0 < max_s:
        try:
            last = info()
            return last
        except Exception:
            time.sleep(1.2)
    return last

R = {"date": "2026-12-02", "ip": IP, "exp": {}}

# ---- T1a 基线 30s 纯轮询 ----
i0 = wait_ready()
R["start"] = i0
fails = []
t0 = time.time()
while time.time() - t0 < 30:
    try:
        get("/capture")
    except Exception as e:
        fails.append((round(time.time() - t0, 1), type(e).__name__))
    time.sleep(2)
R["exp"]["T1a_baseline"] = {"poll_fails": fails,
                            "verdict": "PASS" if not fails else "FAIL"}
print("T1a 基线30s:", "PASS" if not fails else "FAIL %s" % fails[:4])

def run_action_exp(name, do_action, check_pan=None):
    """发动作→高频轮询→等复位恢复→读终态"""
    st = {"action": name, "cmd_fails": 0, "poll_fails": 0, "recovered_s": None}
    try:
        do_action()
    except Exception:
        st["cmd_fails"] += 1
    t0 = time.time()
    while time.time() - t0 < 8:
        try:
            get("/capture", timeout=2)
        except Exception:
            st["poll_fails"] += 1
        time.sleep(0.3)
    end = wait_ready()
    st["end"] = end
    if check_pan and end and end["pan"] is not None:
        st["pan_ok"] = abs(end["pan"] - check_pan) < 3
    st["brownout"] = bool(end and end["reset"].startswith("BROWNOUT"))
    st["verdict"] = ("SURVIVED" if not st["brownout"] and st["poll_fails"] == 0
                     else "BROWNOUT/DIED")
    R["exp"][name] = st
    print("%-14s -> %-12s poll_fails=%d pan=%s reset=%s" %
          (name, st["verdict"], st["poll_fails"],
           end and end.get("pan"), end and end.get("reset")))
    time.sleep(1.5)
    return st

# ---- T1b 渐变 12×5° ----
def t1b():
    for _ in range(12):
        try:
            get("/voicecmd?dp=5", timeout=3)
        except Exception:
            pass
        time.sleep(0.15)
run_action_exp("T1b_slew_12x5deg", t1b, check_pan=150)

# ---- T1c 单次大跳（此刻 pan≈150，跳回 90 = 60° 瞬变）----
run_action_exp("T1c_bigjump_60deg", lambda: get("/voicecmd?ap=90", timeout=3),
               check_pan=90)

# ---- T1d 双轴同时 ----
run_action_exp("T1d_dual_axis", lambda: get("/voicecmd?dp=-30&dt=15", timeout=3))

# ---- 汇总判定 ----
t1b_v = R["exp"]["T1b_slew_12x5deg"]["verdict"]
t1c_v = R["exp"]["T1c_bigjump_60deg"]["verdict"]
t1d_v = R["exp"]["T1d_dual_axis"]["verdict"]
if t1b_v == "SURVIVED" and t1c_v == "BROWNOUT/DIED":
    concl = "H1 成立：浪涌幅度是决定因素 → 固件角度渐变(slew)即可解，无需独立供电"
elif t1b_v == "BROWNOUT/DIED":
    concl = "H1 否定：小步进也挂 → 与幅度无关，指向供电路径/升压模块能力 → 走 T2/T3"
elif t1d_v == "SURVIVED" and t1c_v == "BROWNOUT/DIED":
    concl = "H2 成立：双轴叠加显著 → 错峰启动可解"
else:
    concl = "结果混合，见明细"
R["conclusion"] = concl
print("\n结论:", concl)

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "_l4_diagnose.json")
with open(out, "w", encoding="utf-8") as f:
    json.dump(R, f, ensure_ascii=False, indent=2)
print("written:", out)
