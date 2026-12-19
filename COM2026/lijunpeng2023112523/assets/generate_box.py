# -*- coding: utf-8 -*-
"""
ESP32 智能光控花盆 · 长方体版（v2）
外形 150(X) × 80(Y) × 150(Z)
  01 种植箱    土箱(144×74×72) + 后壁风扇舵机口袋 + 两条走线槽(上半) + 光敏立杆 + 桅杆挂钩
  02 电子仓    双层面包板搁条(400 孔板 82×55) + 前检修口 + 两条走线槽(下半) + USB 缺口 + 定位角柱
  03 检修门    压入式门板
  04 遮阳桅杆  竖装 SG90（轴朝上），装在 +X 端外侧
  05 遮阳板    170×80，0° 盖住箱口 / 180° 转到侧面
  06 风扇摆臂  后舵机驱动 40mm 风扇，可摆到箱口上方 / 收到箱后
  07 光敏座    U 形卡座，粘在光敏立杆顶板
所有零件 Z=0 为热床面，单位 mm。
"""
import numpy as np, struct, math, os
from PIL import Image

D2R = math.pi / 180.0
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIR_STL = os.path.join(ROOT, "STL")
DIR_PNG = os.path.join(ROOT, "预览")
os.makedirs(DIR_STL, exist_ok=True); os.makedirs(DIR_PNG, exist_ok=True)
OV = 0.2

# ---------------------------------------------------------------- 网格
def merge(*ms):
    Vs, Fs, off = [], [], 0
    for V, F in ms:
        Vs.append(V); Fs.append(F + off); off += len(V)
    return np.vstack(Vs), np.vstack(Fs)

def signed_volume(V, F):
    a, b, c = V[F[:, 0]], V[F[:, 1]], V[F[:, 2]]
    return float(np.einsum('ij,ij->i', a, np.cross(b, c)).sum() / 6.0)

def is_closed(V, F):
    e = np.vstack([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]])
    _, cnt = np.unique(np.sort(e, axis=1), axis=0, return_counts=True)
    return bool((cnt == 2).all())

def primitive(V, F):
    V = np.asarray(V, float); F = np.asarray(F, int)
    if signed_volume(V, F) < 0:
        F = F[:, ::-1]
    assert is_closed(V, F), "primitive not closed!"
    return V, F

def box(x0, x1, y0, y1, z0, z1):
    assert x1 > x0 + 1e-9 and y1 > y0 + 1e-9 and z1 > z0 + 1e-9, \
        f"degenerate box {(x0,x1,y0,y1,z0,z1)}"
    V = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    F = [(0, 3, 2), (0, 2, 1), (4, 5, 6), (4, 6, 7),
         (0, 1, 5), (0, 5, 4), (1, 2, 6), (1, 6, 5),
         (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7)]
    return primitive(V, F)

def cyl_axis(axis, c1, c2, r, a0, a1, seg=40):
    """沿指定轴的圆柱。
    axis='z': 圆在 XY 面，c1=x, c2=y, a0..a1 = z 范围
    axis='y': 圆在 XZ 面，c1=x, c2=z, a0..a1 = y 范围
    axis='x': 圆在 YZ 面，c1=y, c2=z, a0..a1 = x 范围
    """
    ang = np.linspace(0, 2 * np.pi, seg, endpoint=False)
    u = c1 + r * np.cos(ang); v = c2 + r * np.sin(ang)
    if axis == 'z':
        P0 = np.c_[u, v, np.full(seg, a0)]; P1 = np.c_[u, v, np.full(seg, a1)]
        C0, C1 = [c1, c2, a0], [c1, c2, a1]
    elif axis == 'y':
        P0 = np.c_[u, np.full(seg, a0), v]; P1 = np.c_[u, np.full(seg, a1), v]
        C0, C1 = [c1, a0, c2], [c1, a1, c2]
    elif axis == 'x':
        P0 = np.c_[np.full(seg, a0), u, v]; P1 = np.c_[np.full(seg, a1), u, v]
        C0, C1 = [a0, c1, c2], [a1, c1, c2]
    else:
        raise ValueError(axis)
    V = np.vstack([P0, P1, [C0, C1]])
    F = []
    for i in range(seg):
        j = (i + 1) % seg
        F += [(i, j, seg + j), (i, seg + j, seg + i)]
        F.append((2 * seg, j, i)); F.append((2 * seg + 1, seg + i, seg + j))
    return primitive(V, F)

def slab_with_slot(bx, by, bz, sl_y, sl_z, depth, side):
    """盒状薄壁 b=(x0,x1,y0,y1,z0,z1) 在一侧挖矩形盲槽
    side = 'x-' 从 x0 侧向内 / 'x+' 从 x1 侧 / 'y-' / 'y+' """
    x0, x1 = bx; y0, y1 = by; z0, z1 = bz
    sy0, sy1 = sl_y; sz0, sz1 = sl_z
    P = []
    if sz0 > z0 + 1e-6: P.append(box(x0, x1, y0, y1, z0, sz0))
    if sz1 < z1 - 1e-6: P.append(box(x0, x1, y0, y1, sz1, z1))
    if side in ('x-', 'x+'):
        if sy0 > y0 + 1e-6: P.append(box(x0, x1, y0, sy0, sz0, sz1))
        if sy1 < y1 - 1e-6: P.append(box(x0, x1, sy1, y1, sz0, sz1))
        if side == 'x-':
            P.append(box(x0 + depth, x1, sy0, sy1, sz0, sz1))
        else:
            P.append(box(x0, x1 - depth, sy0, sy1, sz0, sz1))
    else:
        if sy0 > y0 + 1e-6: P.append(box(x0, x1, y0, sy0, sz0, sz1))
        if sy1 < y1 - 1e-6: P.append(box(x0, x1, sy1, y1, sz0, sz1))
        if side == 'y-':
            P.append(box(x0, x1, y0 + depth, sy1, sz0, sz1))
        else:
            P.append(box(x0, x1, sy0, y1 - depth, sz0, sz1))
    return P

def write_stl(path, V, F):
    tri = V[F]
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    ln = np.linalg.norm(n, axis=1); ln[ln == 0] = 1.0
    rec = np.zeros(len(F), dtype=[('n', '<f4', 3), ('v', '<f4', (3, 3)), ('a', '<u2')])
    assert rec.itemsize == 50
    rec['n'] = n / ln[:, None]; rec['v'] = tri
    with open(path, 'wb') as f:
        f.write(b'\0' * 80); f.write(struct.pack('<I', len(F))); f.write(rec.tobytes())
    assert os.path.getsize(path) == 84 + 50 * len(F)

# ---------------------------------------------------------------- 参数
L, WD, HT = 150.0, 80.0, 150.0
X0, X1, Y0, Y1 = -75.0, 75.0, -40.0, 40.0
WT = 3.0
Z_PL, FL_T = 75.0, 3.0
Z_SOIL = Z_PL + FL_T
BOT_T = 4.0
CN = 8.0
DUC_X = (-40.0, 40.0)
DUC_W, DUC_D, DUC_T = 5.0, 6.0, 2.0
DUC_A_Z, DUC_B_Z = (54.0, 62.0), (20.0, 28.0)
SHELF = ((9.0, 12.0), (39.0, 42.0))
SHELF_Y = 13.0
DOOR_X, DOOR_Z = 50.0, (8.0, 62.0)
DOOR_PLUG, DOOR_FL = (100.6, 54.6), (106.0, 60.0)
DOOR_PLUG_T, DOOR_FL_T = 8.0, 2.6
SG_L, SG_W, SG_H = 23.1, 12.2, 22.8
PK_L, PK_W = 23.8, 13.2
MX0, MX1, MY = 75.0, 112.0, 10.0
MZ0, MZ1 = 128.0, 214.0
PIV_X, PIV_Z = 91.9, 214.0
SH_L, SH_W, SH_T, SH_LIP = 170.0, 80.0, 3.0, 4.0
Z_SH = PIV_Z + 1.5
FBX, FBY, FBZ = 18.0, (-58.0, -40.0), (134.0, 160.0)
FS_Y, FS_TOP = -46.75, 160.0
PK_Y0 = -53.5
ARM_Z0, ARM_Z1 = 161.5, 164.5
FAN_D = 40.0

# ---------------------------------------------------------------- 01 种植箱
def build_planter():
    P = []
    z0, z1 = Z_PL, Z_PL + FL_T
    # 法兰（土仓底），四角 8×8 缺口
    P.append(box(X0, X1, Y0, -32 + OV, z0, z1))
    P.append(box(X0, X1, -32, 32 + OV, z0, z1))
    P.append(box(-67, 67, 32, Y1, z0, z1))
    # 四壁
    P.append(box(X0, X1, 37, Y1, Z_SOIL - OV, HT))
    P.append(box(X0, X1, Y0, -37, Z_SOIL - OV, HT))
    P.append(box(X0, X0 + 3, Y0, Y1, Z_SOIL - OV, HT))
    P.append(box(X1 - 3, X1, Y0, Y1, Z_SOIL - OV, HT))
    # 风扇舵机口袋（后壁外侧）
    pz0 = FBZ[0] + 2.8                     # 136.8
    e0, e1 = pz0, pz0 + 2.5
    P.append(box(-FBX, FBX, FBY[0], FBY[1], FBZ[0], pz0 + OV))       # 底
    P.append(box(-FBX, FBX, FBY[0], PK_Y0, pz0, FBZ[1]))             # 外壁
    P.append(box(-FBX, FBX, -40.0 - OV, -38.0, 150.0, FBZ[1]))       # 口沿以上补内壁
    for s in (-1, 1):
        xa, xb = sorted((s * PK_L / 2, s * FBX))
        P += slab_with_slot((xa, xb), (PK_Y0, -40.0), (pz0, FBZ[1]),
                            (-52.85, -40.65), (e0, e1), 4.55,
                            'x-' if s > 0 else 'x+')
    # 两条走线槽（上半 75..150）
    for dx in DUC_X:
        P.append(box(dx - DUC_W / 2 - DUC_T, dx - DUC_W / 2,
                     -40 - DUC_D - DUC_T, -39.8, Z_PL, HT))
        P.append(box(dx + DUC_W / 2, dx + DUC_W / 2 + DUC_T,
                     -40 - DUC_D - DUC_T, -39.8, Z_PL, HT))
        P.append(box(dx - DUC_W / 2 - DUC_T, dx + DUC_W / 2 + DUC_T,
                     -40 - DUC_D - DUC_T, -40 - DUC_D, Z_PL, HT))
    # 光敏立杆（-X 端外侧）
    P.append(box(-86, -70, 22, 38, HT, HT + 3))
    P.append(box(-86, -74, 24, 36, HT + 3, HT + 16))
    P.append(box(-90, -70, 22, 38, HT + 16, HT + 19))
    return merge(*P)

# ---------------------------------------------------------------- 02 电子仓
def build_base():
    P = []
    P.append(box(X0 + 6, X1, Y0, Y1, 0, BOT_T + OV))
    P.append(box(X0, X0 + 6, Y0, -8, 0, BOT_T + OV))
    P.append(box(X0, X0 + 6, 8, Y1, 0, BOT_T + OV))
    # 左端壁（USB 缺口）
    P.append(box(X0, X0 + 3, Y0, Y1, 7, 75))
    P.append(box(X0, X0 + 3, Y0, -8, BOT_T - OV, 7))
    P.append(box(X0, X0 + 3, 8, Y1, BOT_T - OV, 7))
    P.append(box(X1 - 3, X1, Y0, Y1, BOT_T - OV, 75))
    # 前壁（检修口）
    P.append(box(X0, -DOOR_X, 37, Y1, BOT_T - OV, 75))
    P.append(box(DOOR_X, X1, 37, Y1, BOT_T - OV, 75))
    P.append(box(-DOOR_X, DOOR_X, 37, Y1, BOT_T - OV, DOOR_Z[0]))
    P.append(box(-DOOR_X, DOOR_X, 37, Y1, DOOR_Z[1], 75))
    # 后壁（两个出线口）
    for xa, xb, zs in ((X0, -45, [(BOT_T - OV, 75)]),
                       (-45, -35, [(BOT_T - OV, DUC_A_Z[0]), (DUC_A_Z[1], 75)]),
                       (-35, 35, [(BOT_T - OV, 75)]),
                       (35, 45, [(BOT_T - OV, DUC_B_Z[0]), (DUC_B_Z[1], 75)]),
                       (45, X1, [(BOT_T - OV, 75)])):
        for za, zb in zs:
            P.append(box(xa, xb, Y0, -37, za, zb))
    # 走线槽（下半段）
    for dx, zs in ((DUC_X[0], DUC_A_Z[1]), (DUC_X[1], DUC_B_Z[1])):
        P.append(box(dx - DUC_W / 2 - DUC_T, dx - DUC_W / 2,
                     -40 - DUC_D - DUC_T, -39.8, zs, 75))
        P.append(box(dx + DUC_W / 2, dx + DUC_W / 2 + DUC_T,
                     -40 - DUC_D - DUC_T, -39.8, zs, 75))
        P.append(box(dx - DUC_W / 2 - DUC_T, dx + DUC_W / 2 + DUC_T,
                     -40 - DUC_D - DUC_T, -40 - DUC_D, zs, 75))
    # 面包板搁条（两层）
    for za, zb in SHELF:
        P.append(box(-72, 72, 37 - SHELF_Y, 37, za, zb))
        P.append(box(-72, 72, -37, -37 + SHELF_Y, za, zb))
    # 定位角柱
    for sx in (-1, 1):
        for sy in (-1, 1):
            P.append(box(min(sx * 75, sx * 67), max(sx * 75, sx * 67),
                         min(sy * 40, sy * 32), max(sy * 40, sy * 32), 72, 78))
    return merge(*P)

# ---------------------------------------------------------------- 03 检修门
def build_door():
    """压入式门板。自身坐标：z0=外表面；插板沿 +z 插入 8mm。
    插板内侧对应两条搁条（世界 z 9-12 / 39-42）开梳齿槽，避免干涉。
    世界 y_world = 42.6 - z_local,  z_world = 35 + y_local
      断面 9-12  -> 本地 y -26..-23
      断面 39-42 -> 本地 y   4..7
    """
    w, h = DOOR_PLUG; fw, fh = DOOR_FL
    zf = DOOR_FL_T                        # 法兰厚 2.6
    zi0, zi1 = zf - OV, zf + DOOR_PLUG_T  # 插板 2.4..10.6
    zshallow = zi0 + 3.2                  # 梳齿槽深度 5：2.4..5.6 为整板
    P = [box(-fw / 2, fw / 2, -fh / 2, fh / 2, 0.0, zf),
         box(-w / 2, w / 2, -h / 2, h / 2, zi0, zshallow)]
    # 梳齿段：本地 y 上留出 -26..-23 与 4..7 两个槽（槽宽 3 + 0.4 余量）
    P.append(box(-w / 2, w / 2, -h / 2, -26.2, zshallow - OV, zi1))
    P.append(box(-w / 2, w / 2, -22.8, 3.8, zshallow - OV, zi1))
    P.append(box(-w / 2, w / 2, 7.2, h / 2, zshallow - OV, zi1))
    return merge(*P)

# ---------------------------------------------------------------- 04 遮阳桅杆
def build_mast():
    x1 = MX1 - MX0                  # 37
    y0, y1 = -MY, MY
    z1 = MZ1 - MZ0                  # 86
    px0, px1 = 5.0, 5.0 + PK_L      # 口袋 5..28.8
    pz0 = z1 - SG_H                 # 63.2
    e0, e1 = pz0, pz0 + 2.5
    P = []
    # 下部空腔四壁
    P.append(box(0, 3, y0, y1, 0, pz0 - 2.8 + OV))
    P.append(box(x1 - 3, x1, y0, y1, 0, pz0 - 2.8 + OV))
    P.append(box(0, x1, y0, y0 + 3, 0, pz0 - 2.8 + OV))
    P.append(box(0, x1, y1 - 3, y1, 0, pz0 - 2.8 + OV))
    # 口袋底
    P.append(box(0, x1, y0, y1, pz0 - 2.8, pz0 + OV))
    # 前后壁
    P.append(box(px0 - OV, px1 + OV, y0, -PK_W / 2, pz0, z1))
    P.append(box(px0 - OV, px1 + OV, PK_W / 2, y1, pz0, z1))
    # 内/外壁（带耳片让位槽）
    P += slab_with_slot((0, px0), (y0, y1), (pz0, z1),
                        (-6.2, 6.2), (e0, e1), 4.5, 'x+')
    P += slab_with_slot((px1, x1), (y0, y1), (pz0, z1),
                        (-6.2, 6.2), (e0, e1), 4.6, 'x-')
    # 盆口挂钩：压在盆口顶面上（装配 z 150..153），防桅杆外倾
    P.append(box(-5.0, 0.0 + OV, y0, y1, 22.0, 25.0))
    return merge(*P)

# ---------------------------------------------------------------- 05 遮阳板
def build_shade():
    xa = -SH_L
    return merge(
        box(xa, -5.0, -SH_W / 2, SH_W / 2, 0, SH_T),
        box(-5.0, 0.0, -SH_W / 2, -11.8, 0, SH_T),
        box(-5.0, 0.0, -4.2, 4.2, 0, SH_T),
        box(-5.0, 0.0, 11.8, SH_W / 2, 0, SH_T),
        box(xa, -6.0, -SH_W / 2, -SH_W / 2 + 3.0, -SH_LIP, SH_T + OV),
        box(xa, -6.0, SH_W / 2 - 3.0, SH_W / 2, -SH_LIP, SH_T + OV),
        box(xa, xa + 3.0, -SH_W / 2, SH_W / 2, -SH_LIP, SH_T + OV))

# ---------------------------------------------------------------- 06 风扇摆臂
def build_fan_arm():
    """自身坐标：舵机轴心在原点；风扇装在 20mm 外的竖板上，朝 +Y 吹。
    装配：y += FS_Y(-46.75)，z += ARM_Z0(161.5)"""
    P = []
    # 摇臂座（两条开放槽，槽口在 ±X，对应摇臂 ±X 两个孔）
    P.append(box(-11.5, 11.5, -6.0, -1.2, 0, ARM_Z1 - ARM_Z0))
    P.append(box(-11.5, 11.5, 1.2, 6.0, 0, ARM_Z1 - ARM_Z0))
    P.append(box(-4.2, 4.2, -1.2, 1.2, 0, ARM_Z1 - ARM_Z0))
    # 横向臂（伸到箱口上方靠后位置）
    P.append(box(-7.0, 7.0, 5.8, 20.5, 0, 3.0))
    # 风扇安装板（XZ 平面，板下沿 z=-1.5 -> 装配 160）
    P.append(box(-22.0, 22.0, 20.0, 23.0, -1.5, 42.5))
    # 4 个 M3 自攻柱（40mm 风扇孔距 32×32），朝 +Y 伸出 5mm
    for sx in (-1, 1):
        for sz in (-1, 1):
            P.append(cyl_axis('y', sx * 16.0, 20.5 + sz * 16.0, 3.0, 23.0 - OV, 28.0, seg=24))
    return merge(*P)

# ---------------------------------------------------------------- 07 光敏座
def build_ldr_socket():
    return merge(box(-8, 8, -6, 6, 0.0, 1.5),
                 box(-6, 6, 2.6, 4.6, 1.4, 6.0),
                 box(-6, 6, -4.6, -2.6, 1.4, 6.0))

# ---------------------------------------------------------------- 装配变换
def rot_z(V, deg):
    W = V.copy(); a = deg * D2R
    x, y = W[:, 0].copy(), W[:, 1].copy()
    W[:, 0] = x * math.cos(a) - y * math.sin(a)
    W[:, 1] = x * math.sin(a) + y * math.cos(a)
    return W

def asm_mast(V):
    W = V.copy(); W[:, 0] += MX0; W[:, 2] += MZ0; return W

def asm_shade(V, deg):
    W = rot_z(V, deg); W[:, 0] += PIV_X; W[:, 2] += Z_SH; return W

def asm_arm(V, deg):
    W = rot_z(V, deg); W[:, 1] += FS_Y; W[:, 2] += ARM_Z0; return W

def asm_door(V):
    W = V.copy(); ys, zs = W[:, 1].copy(), W[:, 2].copy()
    W[:, 1] = 42.6 - zs; W[:, 2] = 35.0 + ys
    return W

def asm_ldr(V):
    W = V.copy(); W[:, 0] += -82.0; W[:, 1] += 30.0; W[:, 2] += HT + 19.0; return W

# ---------------------------------------------------------------- 假体
def proxy_sg90(cx, cy, zbot):
    return merge(box(cx - SG_L / 2, cx + SG_L / 2, cy - SG_W / 2, cy + SG_W / 2,
                     zbot, zbot + SG_H),
                 box(cx - 16.15, cx - SG_L / 2, cy - 6.1, cy + 6.1, zbot, zbot + 2.5),
                 box(cx + SG_L / 2, cx + 16.15, cy - 6.1, cy + 6.1, zbot, zbot + 2.5),
                 box(cx - 13.25, cx + 13.25, cy - 2.0, cy + 2.0,
                     zbot + SG_H, zbot + SG_H + 1.5),
                 box(cx - 2.0, cx + 2.0, cy - 13.25, cy + 13.25,
                     zbot + SG_H, zbot + SG_H + 1.5))

def proxy_fan(cx, cy, cz):
    return merge(box(cx - FAN_D / 2, cx + FAN_D / 2, cy, cy + 10,
                     cz - FAN_D / 2, cz + FAN_D / 2),
                 cyl_axis('y', cx, cz, 8.0, cy - 1.0, cy + 10.0, seg=28))

def proxy_bb(z):
    return merge(box(-41, 41, -27.5, 27.5, z, z + 8.5),
                 box(-38, 38, -3, 3, z + 8.5, z + 9.5))

def proxy_esp(z):
    return merge(box(-25.7, 25.7, -14.2, 14.2, z, z + 1.6),
                 box(-9, 9, -6, 6, z + 1.6, z + 3.0))

# ---------------------------------------------------------------- 渲染
def render(parts, path, size=(900, 900), azim=38.0, elev=26.0,
           target=None, zoom=1.0, bg=(0.99, 0.99, 0.99)):
    allV = np.vstack([p[0] for p in parts])
    lo, hi = allV.min(axis=0), allV.max(axis=0)
    if target is None:
        target = (lo + hi) / 2
    target = np.asarray(target, float)
    az, el = azim * D2R, elev * D2R
    w = np.array([math.cos(el) * math.cos(az), math.cos(el) * math.sin(az), math.sin(el)])
    e1 = np.cross([0, 0, 1.0], w); e1 /= np.linalg.norm(e1)
    e2 = np.cross(w, e1)
    P = allV - target
    ext = max(np.ptp(P @ e1), np.ptp(P @ e2))
    S = (min(size) * 0.88 * zoom) / ext
    SS = 2
    W, H = size[0] * SS, size[1] * SS
    img = np.ones((H, W, 3), np.float32) * np.array(bg, np.float32)
    zbuf = np.full((H, W), -1e12, np.float32)
    L1 = w + np.array([0.0, 0.0, 0.85]); L1 /= np.linalg.norm(L1)
    L2 = (-w) * 0.6 + np.array([0.0, 0.0, 0.8]); L2 /= np.linalg.norm(L2)
    for V, F, col in parts:
        Pc = V - target
        sx = (Pc @ e1) * S + W / 2
        sy = H / 2 - (Pc @ e2) * S
        depth = Pc @ w
        tri = V[F]
        nrm = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        ln = np.linalg.norm(nrm, axis=1); ln[ln == 0] = 1
        nrm /= ln[:, None]
        sh = 0.52 + 0.46 * np.clip(nrm @ L1, 0, 1) + 0.16 * np.clip(nrm @ L2, 0, 1)
        base = np.array(col, np.float32)
        for t in range(len(F)):
            i0, i1, i2 = F[t]
            x0, y0, x1, y1, x2, y2 = sx[i0], sy[i0], sx[i1], sy[i1], sx[i2], sy[i2]
            xmin = int(max(0, math.floor(min(x0, x1, x2))))
            xmax = int(min(W - 1, math.ceil(max(x0, x1, x2))))
            ymin = int(max(0, math.floor(min(y0, y1, y2))))
            ymax = int(min(H - 1, math.ceil(max(y0, y1, y2))))
            if xmin > xmax or ymin > ymax:
                continue
            area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if abs(area) < 1e-9:
                continue
            gx, gy = np.meshgrid(np.arange(xmin, xmax + 1) + 0.5,
                                 np.arange(ymin, ymax + 1) + 0.5)
            w0 = ((x1 - gx) * (y2 - gy) - (x2 - gx) * (y1 - gy)) / area
            w1 = ((x2 - gx) * (y0 - gy) - (x0 - gx) * (y2 - gy)) / area
            w2 = 1.0 - w0 - w1
            m = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6)
            if not m.any():
                continue
            z = w0 * depth[i0] + w1 * depth[i1] + w2 * depth[i2]
            sub = zbuf[ymin:ymax + 1, xmin:xmax + 1]
            upd = m & (z > sub)
            if not upd.any():
                continue
            sub[upd] = z[upd]
            img[ymin:ymax + 1, xmin:xmax + 1][upd] = base * sh[t]
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)) \
         .resize(size, Image.LANCZOS).save(path)

# ---------------------------------------------------------------- 主流程
def main():
    specs = [
        ("01_种植箱",   build_planter,    (0.86, 0.84, 0.80)),
        ("02_电子仓",   build_base,       (0.84, 0.82, 0.78)),
        ("03_检修门",   build_door,       (0.40, 0.42, 0.45)),
        ("04_遮阳桅杆", build_mast,       (0.93, 0.93, 0.91)),
        ("05_遮阳板",   build_shade,      (0.97, 0.97, 0.95)),
        ("06_风扇摆臂", build_fan_arm,    (0.93, 0.93, 0.91)),
        ("07_光敏座",   build_ldr_socket, (0.40, 0.42, 0.45)),
    ]
    built = {}
    print(f"{'part':14s}{'tris':>7s}{'bbox(mm)':>28s}{'closed':>8s}{'vol(cm3)':>10s}")
    for name, fn, col in specs:
        V, F = fn()
        bb = V.max(0) - V.min(0)
        built[name] = (V, F, col)
        write_stl(os.path.join(DIR_STL, name + ".stl"), V, F)
        print(f"{name:14s}{len(F):7d}{bb[0]:9.1f}x{bb[1]:7.1f}x{bb[2]:7.1f}"
              f"{str(is_closed(V, F)):>8s}{signed_volume(V, F)/1000:10.1f}")
    for n, (az, el) in {"01_种植箱": (35, 26), "02_电子仓": (40, 30),
                        "03_检修门": (50, 45), "04_遮阳桅杆": (26, 20),
                        "05_遮阳板": (58, 38), "06_风扇摆臂": (42, 28),
                        "07_光敏座": (48, 40)}.items():
        V, F, c = built[n]
        render([(V, F, c)], os.path.join(DIR_PNG, n + ".png"),
               size=(760, 760), azim=az, elev=el)

    def asm(shade_deg, arm_deg):
        out = []
        out.append((built["02_电子仓"][0], built["02_电子仓"][1], built["02_电子仓"][2]))
        out.append((built["01_种植箱"][0], built["01_种植箱"][1], built["01_种植箱"][2]))
        out.append((asm_door(built["03_检修门"][0]), built["03_检修门"][1],
                    built["03_检修门"][2]))
        out.append((asm_mast(built["04_遮阳桅杆"][0]), built["04_遮阳桅杆"][1],
                    built["04_遮阳桅杆"][2]))
        out.append((asm_shade(built["05_遮阳板"][0], shade_deg), built["05_遮阳板"][1],
                    built["05_遮阳板"][2]))
        out.append((asm_arm(built["06_风扇摆臂"][0], arm_deg), built["06_风扇摆臂"][1],
                    built["06_风扇摆臂"][2]))
        out.append((asm_ldr(built["07_光敏座"][0]), built["07_光敏座"][1],
                    built["07_光敏座"][2]))
        V, F = proxy_sg90(PIV_X, 0.0, PIV_Z - SG_H); out.append((V, F, (0.30, 0.46, 0.64)))
        V, F = proxy_sg90(0.0, FS_Y, FS_TOP - SG_H); out.append((V, F, (0.30, 0.46, 0.64)))
        V, F = proxy_bb(SHELF[0][1]); out.append((V, F, (0.18, 0.32, 0.24)))
        V, F = proxy_bb(SHELF[1][1]); out.append((V, F, (0.18, 0.32, 0.24)))
        V, F = proxy_esp(SHELF[1][1] + 8.5); out.append((V, F, (0.16, 0.40, 0.28)))
        # 风扇随摆臂旋转
        Vf, Ff = proxy_fan(0.0, 33.0, 20.5)
        Vf = rot_z(Vf, arm_deg); Vf[:, 1] += FS_Y; Vf[:, 2] += ARM_Z0
        out.append((Vf, Ff, (0.28, 0.30, 0.32)))
        V, F = cyl_axis('z', -82.0, 30.0, 2.4, HT + 19.0 + 1.5, HT + 19.0 + 3.9, seg=24)
        out.append((V, F, (0.78, 0.34, 0.24)))
        return out

    render(asm(0, 0), os.path.join(DIR_PNG, "00_装配_遮阳+风扇.png"),
           size=(1000, 1000), azim=38, elev=24, zoom=1.22)
    render(asm(0, 0), os.path.join(DIR_PNG, "00_装配_背面.png"),
           size=(1000, 1000), azim=206, elev=18, zoom=1.22)
    render(asm(180, 90), os.path.join(DIR_PNG, "00_装配_收拢.png"),
           size=(1000, 1000), azim=-34, elev=22, zoom=1.12)
    print("\n箱体 150×80×150，装配总高 %.1f mm" % (Z_SH + SH_T))

if __name__ == "__main__":
    main()


