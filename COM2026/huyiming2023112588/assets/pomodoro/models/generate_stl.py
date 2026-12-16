# -*- coding: utf-8 -*-
"""
番茄专注旗 · 单件 3D 打印生成器（纯 Python，无第三方库）

结构（2026-12-12 按实物试装反馈重做）：
  底座 = 高 50mm 的小台座（50×50 外廓，空心省料，四壁+顶盖+底盖）
  舵机盒 = 架在台座顶盖上，顶部开口放舵机（躺放，输出轴朝右 +X）
    - 右壁(+X)：出轴孔 26×16（加大！舵盘/轴套伸出、旗子在外侧摆动）
                盒子右面与底座右缘齐平(BX1=PED_W=50)，旗子贴底座外侧平面摆，不卡
    - 前壁(-Y)：走线孔 8×3（水平穿出），3 根线从前面出来、沿台座外侧下垂
      （后壁的正对面）
    - 左壁(-X)、后壁(+Y)：完整

为什么放大内腔：实物 SG90 含两侧安装耳约 32mm，旧内腔 X=30 塞不进去。
本版内腔 38(X)×36(Y)×20(Z)——舵机躺放(29×32×12.2)各边留足余量，顶部开口也能放进。

用法： python generate_stl.py   产出 pomodoro-box.stl（单件）
改尺寸：改下面「参数区」后重跑。
"""
import struct, math
from pathlib import Path

OUT = Path(__file__).resolve().parent

# ==================== 参数区（单位 mm）====================
# 台座（底座）：50mm 见方、高 50mm，空心
PED_W, PED_D, PED_H = 50.0, 50.0, 50.0
PW = 2.4                                   # 台座壁厚/顶盖厚/底盖厚

# 舵机盒 —— 内腔放大，容纳 SG90（含耳约 32×23×29，躺放 29×32×12.2）
IN_X, IN_Y, IN_Z = 38.0, 36.0, 20.0        # 内腔 X宽×Y长×Z高
WALL = 2.4                                 # 盒壁厚
TOP_GAP = 1.0                              # 内腔顶到盒口余量
BOX_X, BOX_Y = IN_X + 2*WALL, IN_Y + 2*WALL   # 42.8 × 40.8

Z0 = PED_H                                 # 盒底 = 台座顶面 = 50
ZT = Z0 + IN_Z + TOP_GAP                   # 盒壁顶(全局 Z) = 71

# 盒子水平位置：右壁与底座右缘齐平（出轴面与底座面重合，旗子贴外侧摆，不卡）
BX1 = PED_W                                # 右壁外表面 X = 50（与底座右面共面）
BX0 = BX1 - BOX_X                          # = 7.2
BY0 = (PED_D - BOX_Y)/2                    # Y 方向居中 = 4.6
BY1 = BY0 + BOX_Y

# 出轴孔（右壁 +X）——加大，让舵盘/轴套伸出，旗杆能摆动
AXIS_CY = BY0 + BOX_Y/2                    # 孔中心 Y（居中）= 25
AXIS_CZ = Z0 + IN_Z/2                      # 孔中心 Z = 60（内腔中部）
AXIS_W, AXIS_H = 26.0, 16.0                # 孔 宽26(Y) × 高16(Z)，旧版 22×9 偏小

# 走线孔（前壁 -Y），水平贯穿，离盒底 5mm；后壁的正对面
WIRE_CX = BX0 + BOX_X/2                    # 孔中心 X（居中）= 28.6
WIRE_W, WIRE_H = 8.0, 3.0                  # 宽8(X) × 高3(Z)
WIRE_CZ = Z0 + 5.0                         # = 55


class Mesh:
    def __init__(self):
        self.t = []

    def tri(self, a, b, c):
        ux, uy, uz = b[0]-a[0], b[1]-a[1], b[2]-a[2]
        vx, vy, vz = c[0]-a[0], c[1]-a[1], c[2]-a[2]
        nx, ny, nz = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
        L = math.sqrt(nx*nx+ny*ny+nz*nz) or 1.0
        self.t.append(((nx/L, ny/L, nz/L), a, b, c))

    def quad(self, a, b, c, d):
        self.tri(a, b, c); self.tri(a, c, d)

    def box(self, x0, y0, z0, x1, y1, z1):
        if x1 <= x0 or y1 <= y0 or z1 <= z0:
            return
        self.quad((x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1))
        self.quad((x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0))
        self.quad((x0,y1,z0),(x0,y1,z1),(x1,y1,z1),(x1,y1,z0))
        self.quad((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1))
        self.quad((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1))
        self.quad((x0,y0,z0),(x0,y1,z0),(x1,y1,z0),(x1,y0,z0))

    def save(self, path, tag="PomodoroFlag by WorkBuddy"):
        with open(path, "wb") as f:
            f.write(tag.encode("ascii", "ignore").ljust(80, b" ")[:80])
            f.write(struct.pack("<I", len(self.t)))
            for nrm, a, b, c in self.t:
                f.write(struct.pack("<12fH", nrm[0],nrm[1],nrm[2],
                         a[0],a[1],a[2],b[0],b[1],b[2],c[0],c[1],c[2], 0))
        xs=[v[0] for _,a,b,c in self.t for v in (a,b,c)]
        ys=[v[1] for _,a,b,c in self.t for v in (a,b,c)]
        zs=[v[2] for _,a,b,c in self.t for v in (a,b,c)]
        print(f"{Path(path).name:18s} tris={len(self.t):5d} "
              f"bbox=({min(xs):.1f},{min(ys):.1f},{min(zs):.1f})->"
              f"({max(xs):.1f},{max(ys):.1f},{max(zs):.1f}) "
              f"size={Path(path).stat().st_size}B")


m = Mesh()

# ==================== 台座：空心方柱 ====================
m.box(0, 0, 0, PED_W, PED_D, PW)                          # 底盖
m.box(0, 0, PW, PW, PED_D, PED_H-PW)                      # 左壁
m.box(PED_W-PW, 0, PW, PED_W, PED_D, PED_H-PW)            # 右壁
m.box(PW, 0, PW, PED_W-PW, PW, PED_H-PW)                  # 前壁
m.box(PW, PED_D-PW, PW, PED_W-PW, PED_D, PED_H-PW)        # 后壁
m.box(0, 0, PED_H-PW, PED_W, PED_D, PED_H)                # 顶盖（兼舵机盒底）

# ==================== 舵机盒：四壁 ====================
# 左壁(-X)：完整（走线孔在后壁）
m.box(BX0, BY0, Z0, BX0+WALL, BY1, ZT)

# 右壁(+X)：出轴孔 -> 前/后/上/下四块（水平孔，轴沿 X）
rx0, rx1 = BX1 - WALL, BX1
ay0, ay1 = AXIS_CY - AXIS_W/2, AXIS_CY + AXIS_W/2
az0, az1 = AXIS_CZ - AXIS_H/2, AXIS_CZ + AXIS_H/2
m.box(rx0, BY0, Z0, rx1, ay0, ZT)          # 前块
m.box(rx0, ay1, Z0, rx1, BY1, ZT)          # 后块
m.box(rx0, ay0, Z0, rx1, ay1, az0)         # 下块
m.box(rx0, ay0, az1, rx1, ay1, ZT)         # 上块

# 前壁(-Y)：走线孔 -> 左/右/上/下四块（水平孔，轴沿 Y）
fy0, fy1 = BY0, BY0 + WALL
wx0, wx1 = WIRE_CX - WIRE_W/2, WIRE_CX + WIRE_W/2
wz0, wz1 = WIRE_CZ - WIRE_H/2, WIRE_CZ + WIRE_H/2
m.box(BX0, fy0, Z0, wx0, fy1, ZT)          # 左块
m.box(wx1, fy0, Z0, BX1, fy1, ZT)          # 右块
m.box(wx0, fy0, Z0, wx1, fy1, wz0)         # 下块
m.box(wx0, fy0, wz1, wx1, fy1, ZT)         # 上块
# 后壁(+Y)：完整
by0, by1 = BY1 - WALL, BY1
m.box(BX0, by0, Z0, BX1, by1, ZT)

m.save(OUT/"pomodoro-box.stl")

print("台座 %.0f×%.0f×%.0f(空心) | 内腔 %.0f×%.0f×%.0f | 壁厚 %.1f | 总高 %.0f" %
      (PED_W, PED_D, PED_H, IN_X, IN_Y, IN_Z, WALL, ZT))
print("出轴孔 %.0f×%.0f(右壁, 与底座右缘齐平) | 走线孔 %.0f×%.0f(前壁水平, 后壁的正对面)" %
      (AXIS_W, AXIS_H, WIRE_W, WIRE_H))
print("盒子 X[%.1f~%.1f] Y[%.1f~%.1f] | 出轴面 X=%.0f == 底座右缘" %
      (BX0, BX1, BY0, BY1, BX1))
print("OK: pomodoro-box.stl generated in", OUT)
