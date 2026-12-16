# H7-L4 复测（2026-12-02 电容装好后）：主动连发 20 次动作词 + 全程抓帧/读回验证
# 旧版只被动轮询 /capture，舵机没动也能"通过"，导致 11-23 首测失败未定性（审查报告 1.2-1）。
# 验收口径：供电方案 L4「连续扫视 20 次不复位/不掉帧/不断连」——此处用 20 次
# ap=30<->150 大角度往复替代匀速扫视，点动冲击电流更大，更贴近语音动作词真实负载。
# 用法：python -X utf8 _l4_monitor.py [板子IP]
import urllib.request
import time
import json
import os
import re
import sys

IP = sys.argv[1] if len(sys.argv) > 1 else "192.168.14.2"
BASE = "http://" + IP
ROUNDS = 20
o = urllib.request.build_opener(urllib.request.ProxyHandler({}))   # 绕开系统代理

def get(path, timeout=5):
    return o.open(BASE + path, timeout=timeout).read()

def info_text():
    return get("/info").decode("utf-8", "ignore")

def parse_info(txt):
    d = {}
    m = re.search(r"pan=([\d.]+)\s+tilt=([\d.]+)", txt)
    if m:
        d["pan"], d["tilt"] = float(m.group(1)), float(m.group(2))
    m = re.search(r"reset:\s*(\S+)", txt)
    if m:
        d["reset"] = m.group(1)
    m = re.search(r"battery:\s*([\d.]+)", txt)
    if m:
        d["vbat"] = float(m.group(1))
    # mic drop 是 RAM 累积计数，重启必清零；reset 字段是"本上电周期最近一次原因"，会误导
    m = re.search(r"drop=(\d+)", txt)
    if m:
        d["drop"] = int(m.group(1))
    return d

result = {"date": "2026-12-11", "ip": IP, "rounds": ROUNDS,
          "steps": [], "fails": [], "cap_fails": [], "drop_resets": []}
t0 = time.time()

try:
    i0 = parse_info(info_text())
except Exception as e:
    print("板子开局就不通：", repr(e))
    sys.exit(2)
result["start"] = i0
print("开局:", i0)

pans = [i0.get("pan")]
last_drop = i0.get("drop")
for r in range(1, ROUNDS + 1):
    angle = 30 if r % 2 else 150            # 大角度往复，每次都是真实转动
    step = {"round": r, "ap": angle}
    try:
        get("/voicecmd?ap=%d" % angle, timeout=5)     # 动作词端点（queued 生效）
    except Exception as e:
        step["cmd_error"] = type(e).__name__
        result["fails"].append((r, "cmd", type(e).__name__))
    time.sleep(0.9)                                   # 等舵机转到位
    try:
        get("/capture", timeout=5)                    # 抓帧：相机/WiFi 存活
        step["capture"] = "ok"
    except Exception as e:
        step["capture"] = type(e).__name__
        result["cap_fails"].append((r, type(e).__name__))
    try:
        inf = parse_info(info_text())
        step["info"] = inf
        if inf.get("pan") is not None:
            pans.append(inf["pan"])
        drop_now = inf.get("drop")
        if drop_now is not None and last_drop is not None and drop_now < last_drop:
            result["drop_resets"].append((r, last_drop, drop_now))
        if drop_now is not None:
            last_drop = drop_now
    except Exception as e:
        step["info_error"] = type(e).__name__
        result["fails"].append((r, "info", type(e).__name__))
    result["steps"].append(step)
    print("round %2d ap=%3d | capture=%-10s | pan=%s vbat=%s" %
          (r, angle, step.get("capture"), step.get("info", {}).get("pan"),
           step.get("info", {}).get("vbat")))
    time.sleep(0.6)

# 结束态：reset 必须仍是 POWERON（brownout 会变 BROWNOUT/复位计数），pan 必须有真实变化
try:
    iend = parse_info(info_text())
except Exception as e:
    iend = {"error": type(e).__name__}
    result["fails"].append((-1, "final_info", type(e).__name__))
result["end"] = iend
if iend.get("drop") is not None and last_drop is not None and iend["drop"] < last_drop:
    result["drop_resets"].append(("final", last_drop, iend["drop"]))
result["pan_distinct"] = len(set(pans))
result["pan_samples"] = pans
result["seconds"] = round(time.time() - t0, 1)

moved = result["pan_distinct"] >= 3          # 至少 30/90/150 中出现多个值 = 舵机真动了
no_fail = not result["fails"] and not result["cap_fails"]
no_reset = iend.get("reset") == i0.get("reset") == "POWERON"
no_drop_reset = not result["drop_resets"]    # 真正可靠的重启指纹
ok = moved and no_fail and no_reset and no_drop_reset
result["VERDICT"] = ("PASS: 20x action words, no reset/no drop, servo really moved"
                     if ok else
                     "FAIL: moved=%s no_fail=%s no_reset=%s no_drop_reset=%s "
                     "drop_resets=%s fails=%s cap_fails=%s" %
                     (moved, no_fail, no_reset, no_drop_reset,
                      result["drop_resets"][:6], result["fails"][:6], result["cap_fails"][:6]))

print("\n%s | %s | drop %s→%s | pan_distinct=%d | vbat %s→%s | %ss" %
      (result["VERDICT"][:100], "reset=" + str(iend.get("reset")),
       i0.get("drop"), iend.get("drop"), result["pan_distinct"],
       i0.get("vbat"), iend.get("vbat"), result["seconds"]))

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "_l4_result.json")
with open(out, "w", encoding="utf-8") as f:
    json.dump(result, f, ensure_ascii=False, indent=2)
print("written:", out)
sys.exit(0 if ok else 1)
