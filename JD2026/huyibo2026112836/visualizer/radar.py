"""
ESP32 超声波雷达云台 —— Python 可视化客户端
==============================================
功能：读取 ESP32 串口数据，实时绘制极坐标雷达扫描图

硬件连接：
  ESP32 (LOLIN S2 Mini) → USB → 电脑 COM 口

串口协议：
  ESP32 输出 "角度,距离\n" (例如 "90,42.3")
  波特率：115200

使用方法：
  1. 烧录 firmware/radar.ino 到 ESP32
  2. 打开串口监视器确认输出正常
  3. 修改下面 SERIAL_PORT 为你的 COM 端口（如 'COM7'）
  4. 运行：python radar.py
"""

import serial
import serial.tools.list_ports
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import numpy as np
import time

# ============================================================
# 配置区
# ============================================================
SERIAL_PORT = 'COM7'        # ESP32 连接的 COM 口（请修改）
BAUD_RATE   = 115200        # 波特率（与固件一致）
MAX_RANGE   = 200.0         # 雷达最大显示范围（cm）
POINT_LIFETIME = 50         # 点云保留帧数（越大轨迹越长）
SCAN_START  = 0             # 扫描起始角度
SCAN_END    = 180           # 扫描结束角度
# ============================================================


class RadarVisualizer:
    """雷达可视化核心类"""

    def __init__(self):
        self.ser = None
        self.points = []          # [(angle_deg, distance), ...]
        self.scan_line_angle = SCAN_START
        self.current_reading = None
        self._stop = False

    def connect(self):
        """连接串口"""
        available = [p.device for p in serial.tools.list_ports.comports()]
        print(f"可用串口: {available}")

        try:
            self.ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.1)
            time.sleep(2)  # 等待 ESP32 复位
            print(f"[OK] 已连接 {SERIAL_PORT} @ {BAUD_RATE} bps")
            # 清空初始缓存
            self.ser.reset_input_buffer()
            return True
        except Exception as e:
            print(f"[ERR] 无法连接 {SERIAL_PORT}: {e}")
            if available:
                print(f"提示：尝试把 SERIAL_PORT 改为 {available[0]}")
            return False

    def read_serial(self):
        """读取一行串口数据"""
        if not self.ser or not self.ser.in_waiting:
            return None

        try:
            line = self.ser.readline().decode('utf-8', errors='ignore').strip()
            if not line:
                return None

            # 解析 "角度,距离" 格式
            if ',' in line:
                parts = line.split(',')
                angle = float(parts[0])
                dist  = float(parts[1])
                return angle, dist
            return None
        except (ValueError, IndexError):
            return None

    def update_animation(self, frame, ax, scan_line, point_collection):
        """matplotlib 动画更新回调"""
        # 尽可能多地读取串口缓冲
        last_point = None
        while True:
            data = self.read_serial()
            if data is None:
                break
            angle, dist = data
            self.scan_line_angle = angle
            last_point = (angle, dist)

        # 添加新点
        if last_point:
            self.points.append(last_point)

        # 限制点数量（防止内存膨胀）
        if len(self.points) > POINT_LIFETIME * 100:
            self.points = self.points[-POINT_LIFETIME * 50:]

        # 转换为弧度/米 并绘制
        if self.points:
            angles_rad = np.deg2rad([p[0] for p in self.points])
            distances  = [p[1] for p in self.points]
            point_collection.set_offsets(
                np.column_stack([angles_rad, distances])
            )
        else:
            point_collection.set_offsets(np.empty((0, 2)))

        # 更新扫描线
        scan_line.set_data(
            [np.deg2rad(self.scan_line_angle), np.deg2rad(self.scan_line_angle)],
            [0, MAX_RANGE]
        )

        return scan_line, point_collection

    def run(self):
        """启动雷达可视化"""
        if not self.connect():
            return

        # ---------- 创建极坐标图 ----------
        fig = plt.figure(figsize=(8, 8), facecolor='#0a0a1a')
        ax = fig.add_subplot(111, projection='polar', facecolor='#0a0a1a')

        # 极坐标配置
        ax.set_ylim(0, MAX_RANGE)
        ax.set_thetamin(SCAN_START)
        ax.set_thetamax(SCAN_END)
        ax.set_theta_direction(-1)    # 顺时针旋转（模拟雷达）
        ax.set_theta_zero_location('N')  # 角度 0° 在顶部

        # 网格样式
        ax.tick_params(colors='#88ff88', labelsize=10)
        ax.grid(color='#225522', linestyle='--', alpha=0.6)
        ax.set_facecolor('#0a0a1a')

        # 标题
        fig.suptitle('ESP32 Ultrasonic Radar',
                     color='#88ff88', fontsize=16, fontweight='bold', y=0.98)

        # 扫描线
        scan_line, = ax.plot([], [], color='#00ff88', lw=2, alpha=0.9)

        # 点云（障碍物）
        point_collection = ax.scatter([], [], s=35,
                                       c='#00ff88', alpha=0.9,
                                       edgecolors='#ffffff',
                                       linewidths=0.3)

        # 雷达最外圈装饰
        for r in np.linspace(MAX_RANGE * 0.25, MAX_RANGE, 4):
            ax.plot(np.linspace(0, np.pi, 50),
                    [r]*50, color='#114422', linewidth=0.5)

        # ---------- 启动动画 ----------
        anim = animation.FuncAnimation(
            fig, self.update_animation, fargs=(ax, scan_line, point_collection),
            interval=30, blit=False, cache_frame_data=False
        )

        print("[INFO] 雷达启动，按 Ctrl+C 或关闭窗口退出")
        try:
            plt.show()
        except KeyboardInterrupt:
            pass
        finally:
            if self.ser:
                self.ser.close()
                print("[OK] 串口已关闭")


def list_serial_ports():
    """列出所有可用串口"""
    ports = serial.tools.list_ports.comports()
    if not ports:
        print("未检测到任何串口设备")
    else:
        print("\n可用串口列表：")
        for p in ports:
            print(f"  {p.device:10s} - {p.description}")
    return ports


if __name__ == '__main__':
    print("=" * 50)
    print("  ESP32 超声波雷达可视化")
    print("=" * 50)
    print()

    list_serial_ports()
    print()

    radar = RadarVisualizer()
    radar.run()
