"""临时诊断脚本：等板子回来 + 读 /info + 可选触发一次小舵机动作并盯生死。

用法：
  python _diag_poll.py wait            # 等板子上线，打印 /info
  python _diag_poll.py move 10         # 发 /voicecmd?dp=10（10 度小动作），随后每 2s 探测 60s
"""
import sys
import time
import urllib.request

IP = "192.168.38.2"
o = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def info():
    return o.open(f"http://{IP}/info", timeout=5).read().decode()


def wait_board(max_s=90):
    t0 = time.time()
    while time.time() - t0 < max_s:
        try:
            r = info()
            print(f"UP after {time.time()-t0:.0f}s")
            print(r)
            return True
        except Exception:
            time.sleep(3)
    print("BOARD NOT BACK")
    return False


if __name__ == "__main__":
    mode = sys.argv[1] if len(sys.argv) > 1 else "wait"
    if mode == "wait":
        wait_board()
    elif mode == "move":
        deg = sys.argv[2] if len(sys.argv) > 2 else "10"
        try:
            r = o.open(f"http://{IP}/voicecmd?dp={deg}", timeout=5).read().decode()
            print(f"voicecmd reply: {r}")
        except Exception as e:
            print(f"voicecmd error: {e}")
        t0 = time.time()
        alive = 0
        while time.time() - t0 < 60:
            try:
                info()
                alive += 1
            except Exception:
                print(f"DEAD at t+{time.time()-t0:.0f}s")
                time.sleep(8)   # 等可能的自动重启
                wait_board()
                break
            time.sleep(2)
        else:
            print(f"board alive whole 60s ({alive} polls) - servo move did NOT kill it")
