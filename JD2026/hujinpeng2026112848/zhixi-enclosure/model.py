# -*- coding: utf-8 -*-
"""
小智桌宠/桌面音箱外壳 —— 参数化 CAD 模型 (CadQuery)
坐标: X=宽(左右)  Y=深(前后, 前脸 y=-23, 后盖外表面 y=+23)  Z=高(0..62)
单位为 mm。所有零件按全局坐标建模, 装配时原点对齐。
"""
import math
import os
import sys

import cadquery as cq

# ----------------------------- 参数 -----------------------------
W, D, H = 118.0, 96.0, 62.0          # 外壳总尺寸 X/Y/Z
T = 2.5                              # 壁厚
R_OUT_V = 8.0                        # 外轮廓竖边圆角
R_OUT_H = 2.0                        # 外轮廓顶/底边圆角

FRONT_Y = -D / 2                     # -48
BACK_Y = D / 2                       # 48
RIM_Y = BACK_Y - T                   # 45.5  壳后开口 / 后盖内表面
INNER_X = W / 2 - T                  # 56.5
INNER_Z0 = T                         # 2.5
INNER_Z1 = H - T                     # 59.5
INNER_YF = FRONT_Y + T               # -45.5 内前壁

# OLED (0.96" 4针, 模块 27.3 x 27.8, 有效显示 21.7 x 10.9)
OLED_CX, OLED_CZ = 0.0, 38.0
OLED_W, OLED_H = 27.3, 27.8
OLED_T = 2.9                         # 玻璃 + PCB 估计厚度
WIN_W, WIN_H = 24.5, 13.5
WIN_R = 2.0
OLED_FRAME_WALL = 1.6
OLED_FRAME_DEPTH = 2.5               # 内前壁上的定位围墙高度

# 屏幕压框 (在屏幕模块后方, 面包板之前)
SCR_RETAINER_T = 2.0
SCR_RETAINER_EDGE = 2.2              # 左右压条宽
SCR_RETAINER_Z0, SCR_RETAINER_Z1 = 22.0, 54.0
SCR_BRIDGE_Z0, SCR_BRIDGE_Z1 = 36.0, 40.0
SCR_EAR_X0, SCR_EAR_X1 = 15.5, 20.5
SCR_SCREW_X = 18.0
SCR_BOSS_R = 2.5
SCR_BOSS_PILOT_R = 1.05
SCR_BOSS_PILOT_DEPTH = 4.0

# 面包板组件 (含 ESP32-S3 开发板 / 麦克风 / 功放等) —— 实测整体外框
# 长边沿 X (USB-C 端朝 +X 右侧), 宽边沿 Y
BB_L, BB_WD, BB_H = 107.7, 82.7, 21.7
BB_CX = 0.0
BB_FRONT_CLEAR = 1.0                  # 距屏幕压框背面
BB_FRONT_Y = INNER_YF + OLED_T + SCR_RETAINER_T + BB_FRONT_CLEAR   # -39.6
BB_CY = BB_FRONT_Y + BB_WD / 2.0      # 1.75
BB_Z0 = 11.0                          # 底面高度: 抬高 8.5mm, 避开后盖下角柱(顶 10.5)
BB_PAD_R = 3.5                        # 底部支撑柱半径
BB_TRAY_WALL = 1.6                    # 定位围壁厚
BB_TRAY_GAP = 0.4                     # 围壁与面包板间隙
BB_TRAY_TOP = BB_Z0 + 8.5             # 19.5  围壁顶 (包住面包板本体)
USB_SLOT_W, USB_SLOT_H = 26.0, 10.0   # 右侧 USB-C 槽 (Y × Z)
USB_SLOT_R = 2.5
USB_SLOT_CZ = 26.5                    # 槽中心高度 (按面包板底 + 排针板高度估算)

# 喇叭 (实测腔体喇叭 69.4 x 31.0 x 16.5)
SPK_W, SPK_D, SPK_H = 69.4, 31.0, 16.5
SPK_Z1 = INNER_Z1                    # 59.5 贴内顶面
SPK_Z0 = SPK_Z1 - SPK_H              # 43.0
SPK_CX, SPK_CY = 0.0, 0.0
SPK_FRAME_GAP = 0.25
SPK_FRAME_WALL = 1.6
SPK_FRAME_DEPTH = 3.5
GRILLE_R = 17.0                      # 外表面圆形沉台半径
GRILLE_DEPTH = 1.0
GRILLE_HOLE_R = 1.5
GRILLE_PITCH = 5.0
GRILLE_AREA_R = 12.9

# 麦克风 INMP441 (圆形 Ø14) —— 避开加大后的喇叭定位框
MIC_X, MIC_Y = -47.0, -20.0
MIC_HOLE_D = 3.0
MIC_CBORE_D = 6.0
MIC_CBORE_DEPTH = 1.0
MIC_POCKET_R = 8.0
MIC_POCKET_DEPTH = 0.8

# 后盖
COVER_T = T
SCREW_X = 52.5                        # = INNER_X - POST_SIZE/2, 柱贴内壁
SCREW_Z = (6.5, 55.5)
SCREW_POS = [(sx * SCREW_X, z) for sx in (-1, 1) for z in SCREW_Z]
COVER_HOLE_D = 3.4
COVER_CBORE_D = 6.2
COVER_CBORE_DEPTH = 2.0
POST_SIZE = 8.0
POST_LEN = 9.0                       # y RIM_Y-9 .. RIM_Y
POST_PILOT_D = 2.6                    # 后盖 M3 自攻预孔
POST_PILOT_DEPTH = 8.0
VENT_POS = [(x, z) for x in range(-42, 43, 14) for z in (20, 27, 34, 41)]
VENT_D = 3.2

# 压条/压框
SPK_BAR_SCREW_X = 39.0
SPK_BAR_L, SPK_BAR_WID, SPK_BAR_T = 2.0 * (SPK_BAR_SCREW_X + 3.5), 7.0, 2.5
SPK_BAR_Z0 = SPK_Z0 - SPK_BAR_T      # 40.5
SPK_BOSS_R = 3.0
SPK_BOSS_PILOT_R = 1.3
SPK_BOSS_PILOT_DEPTH = 9.0


# ----------------------------- 工具函数 -----------------------------
def B(x0, x1, y0, y1, z0, z1):
    """轴对齐长方体 (全局坐标, z0..z1 为高度范围)"""
    return (
        cq.Workplane("XY")
        .box(x1 - x0, y1 - y0, z1 - z0, centered=(True, True, False))
        .translate(((x0 + x1) / 2.0, (y0 + y1) / 2.0, z0))
    )


def CZ(x, y, z0, z1, r):
    """沿 Z 的圆柱"""
    return (
        cq.Workplane("XY")
        .cylinder(z1 - z0, r)
        .translate((x, y, (z0 + z1) / 2.0))
    )


def CY(x, y0, y1, z, r):
    """沿 Y 的圆柱"""
    return (
        cq.Workplane("XY")
        .cylinder(y1 - y0, r)
        .rotate((0, 0, 0), (1, 0, 0), -90)
        .translate((x, (y0 + y1) / 2.0, z))
    )


def rounded_rect_cut_yz(yc, zc, w, h, r, x0, x1):
    """在 YZ 平面上的圆角矩形, 沿 X 拉伸 x0..x1 (用于侧壁开槽)"""
    L = x1 - x0
    sk = cq.Sketch().rect(w, h).vertices().fillet(r)
    wp = (
        cq.Workplane("YZ", origin=(x0, 0, 0))
        .center(yc, zc)
        .placeSketch(sk)
        .extrude(L)
    )
    return wp


# ----------------------------- 外壳主件 -----------------------------
def build_outer():
    o = cq.Workplane("XY").box(W, D, H, centered=(True, True, False))
    o = o.edges("|Z").fillet(R_OUT_V)
    o = o.edges(">Z").fillet(R_OUT_H)
    o = o.edges("<Z").fillet(R_OUT_H)
    return o


def build_body(outer):
    # 内腔: 前壁/侧壁/顶底壁留 T, 从内前壁一直敞开到后侧
    cav_len_y = D + 0.5
    cav_cy = INNER_YF + cav_len_y / 2.0   # 开口越过 RIM_Y, 与后腔连通
    cav = cq.Workplane("XY").box(
        2 * INNER_X, cav_len_y, H - 2 * T, centered=(True, True, False)
    )
    cav = cav.translate((0, cav_cy, INNER_Z0))  # z 2.5..59.5
    cav = cav.edges("|Z").fillet(4.0)

    body = outer.cut(cav)

    # 只保留 y <= RIM_Y 的部分 -> 后开口
    keep = B(-200, 200, -200, RIM_Y, -100, 200)
    body = body.intersect(keep)

    # ---------------- 前面 OLED ----------------
    # 窗口
    win_sk = cq.Sketch().rect(WIN_W, WIN_H).vertices().fillet(WIN_R)
    win = (
        cq.Workplane("XZ", origin=(0, INNER_YF + 1.5, 0))
        .center(OLED_CX, OLED_CZ)
        .placeSketch(win_sk)
        .extrude(6.0)
    )
    body = body.cut(win)

    # 内前壁定位围墙
    ofx = OLED_W / 2 + 0.1 + OLED_FRAME_WALL  # 15.35
    ofz0 = OLED_CZ - OLED_H / 2 - 0.1 - OLED_FRAME_WALL  # 22.4
    ofz1 = OLED_CZ + OLED_H / 2 + 0.1 + OLED_FRAME_WALL  # 53.6
    ifx = OLED_W / 2 + 0.1    # 13.75
    ifz0 = OLED_CZ - OLED_H / 2 - 0.1   # 24.0
    ifz1 = OLED_CZ + OLED_H / 2 + 0.1   # 52.0
    frame = (
        B(-ofx, ofx, INNER_YF, INNER_YF + OLED_FRAME_DEPTH, ofz0, ofz1)
        .cut(B(-ifx, ifx, INNER_YF - 6, INNER_YF + OLED_FRAME_DEPTH + 1, ifz0, ifz1))
    )
    body = body.union(frame)

    # 压框螺丝柱 (两根, 沿 Y; 端面与压框前脸齐平, 不让柱体穿过压框)
    for sx in (-1, 1):
        body = body.union(CY(sx * SCR_SCREW_X, INNER_YF, INNER_YF + OLED_T, OLED_CZ, SCR_BOSS_R))

    # ---------------- 顶面喇叭 ----------------
    sfx = SPK_W / 2 + SPK_FRAME_GAP + SPK_FRAME_WALL   # 26.85
    sfy = SPK_D / 2 + SPK_FRAME_GAP + SPK_FRAME_WALL   # 19.85
    six = SPK_W / 2 + SPK_FRAME_GAP                    # 25.25
    siy = SPK_D / 2 + SPK_FRAME_GAP                    # 18.25
    sframe = (
        B(-sfx, sfx, -sfy, sfy, INNER_Z1 - SPK_FRAME_DEPTH, INNER_Z1)
        .cut(B(-six, six, -siy, siy, INNER_Z1 - SPK_FRAME_DEPTH - 2, INNER_Z1 + 2))
    )
    body = body.union(sframe)

    # 喇叭压条螺丝柱 (从内顶面下垂, 沿 Z)
    for sx in (-1, 1):
        body = body.union(CZ(sx * SPK_BAR_SCREW_X, 0, SPK_Z0, INNER_Z1, SPK_BOSS_R))

    # 顶面圆形沉台
    body = body.cut(CZ(0, 0, H - GRILLE_DEPTH - 0.1, H + 0.1, GRILLE_R))

    # 格栅孔 (六边形排布)
    dy = GRILLE_PITCH * math.sqrt(3) / 2.0
    for j in range(-6, 7):
        y = j * dy
        off = GRILLE_PITCH / 2.0 if j % 2 else 0.0
        for i in range(-7, 8):
            x = i * GRILLE_PITCH + off
            if x * x + y * y <= GRILLE_AREA_R ** 2:
                body = body.cut(CZ(x, y, INNER_Z1 - 1.0, H + 0.1, GRILLE_HOLE_R))

    # 麦克风: 通孔 + 外沉孔 + 内凹圆
    body = body.cut(CZ(MIC_X, MIC_Y, INNER_Z1 - 1.0, H + 0.1, MIC_HOLE_D / 2))
    body = body.cut(CZ(MIC_X, MIC_Y, H - MIC_CBORE_DEPTH, H + 0.1, MIC_CBORE_D / 2))
    body = body.cut(CZ(MIC_X, MIC_Y, INNER_Z1 - 0.1, INNER_Z1 + MIC_POCKET_DEPTH, MIC_POCKET_R))

    # ---------------- 右侧 USB-C 开槽 ----------------
    slot = rounded_rect_cut_yz(
        BB_CY, USB_SLOT_CZ, USB_SLOT_W, USB_SLOT_H, USB_SLOT_R, INNER_X - 1.5, W / 2 + 1.0
    )
    body = body.cut(slot)

    # ---------------- 面包板围框 ----------------
    # 左/前/后三面定位围壁 (+X 侧敞开, 对着 USB 槽)
    tray_in = [
        BB_CX - BB_L / 2 - BB_TRAY_GAP,
        BB_CX + BB_L / 2 + BB_TRAY_GAP,
        BB_FRONT_Y - BB_TRAY_GAP,
        BB_FRONT_Y + BB_WD + BB_TRAY_GAP,
    ]
    tw = BB_TRAY_WALL
    tray_out = [tray_in[0] - tw, tray_in[1], tray_in[2] - tw, tray_in[3] + tw]
    tray = B(tray_out[0], tray_out[1], tray_out[2], tray_out[3], INNER_Z0, BB_TRAY_TOP)
    tray = tray.cut(B(tray_in[0], 60, tray_in[2], tray_in[3], INNER_Z0 - 1, BB_TRAY_TOP + 1))
    body = body.union(tray)

    # 4 个支撑柱: 把面包板抬到 BB_Z0, 高于后盖下角柱
    for px in (BB_CX - (BB_L / 2 - 12.0), BB_CX + (BB_L / 2 - 12.0)):
        for py in (BB_FRONT_Y + 0.25 * BB_WD, BB_FRONT_Y + 0.75 * BB_WD):
            body = body.union(CZ(px, py, INNER_Z0, BB_Z0, BB_PAD_R))

    # ---------------- 后盖螺丝柱 ----------------
    for sx in (-1, 1):
        for zc in SCREW_Z:
            body = body.union(
                B(
                    min(sx * (INNER_X - POST_SIZE), sx * INNER_X),
                    max(sx * (INNER_X - POST_SIZE), sx * INNER_X),
                    RIM_Y - POST_LEN,
                    RIM_Y,
                    zc - POST_SIZE / 2,
                    zc + POST_SIZE / 2,
                )
            )

    # 螺柱预孔
    for sx in (-1, 1):
        for zc in SCREW_Z:
            body = body.cut(CY(sx * SCREW_X, RIM_Y - POST_PILOT_DEPTH, RIM_Y + 0.1, zc, POST_PILOT_D / 2))

    # 压框/压条螺丝预孔
    y0 = INNER_YF + OLED_T
    for sx in (-1, 1):
        body = body.cut(CY(sx * SCR_SCREW_X, y0 - SCR_BOSS_PILOT_DEPTH, y0 + 0.6, OLED_CZ, SCR_BOSS_PILOT_R))
    for sx in (-1, 1):
        body = body.cut(CZ(sx * SPK_BAR_SCREW_X, 0, SPK_Z0 - 0.1, SPK_Z0 + SPK_BOSS_PILOT_DEPTH, SPK_BOSS_PILOT_R))

    return body


def build_cover(outer):
    keep = B(-200, 200, RIM_Y, BACK_Y, -100, 200)
    cover = outer.intersect(keep)

    # 螺丝通孔 + 沉孔
    for (x, z) in SCREW_POS:
        cover = cover.cut(CY(x, RIM_Y - 0.5, BACK_Y + 1.0, z, COVER_HOLE_D / 2))
        cover = cover.cut(CY(x, BACK_Y - COVER_CBORE_DEPTH, BACK_Y + 1.0, z, COVER_CBORE_D / 2))

    # 散热孔
    for (x, z) in VENT_POS:
        cover = cover.cut(CY(x, RIM_Y - 0.5, BACK_Y + 1.0, z, VENT_D / 2))

    return cover


def build_screen_retainer():
    y0 = INNER_YF + OLED_T               # -17.6 压框前脸 (贴 OLED PCB 背面)
    y1 = y0 + SCR_RETAINER_T             # -15.6
    x_out = SCR_EAR_X0                    # 15.5
    x_in = x_out - SCR_RETAINER_EDGE      # 13.3
    ret = B(-x_out, -x_in, y0, y1, SCR_RETAINER_Z0, SCR_RETAINER_Z1)
    ret = ret.union(B(x_in, x_out, y0, y1, SCR_RETAINER_Z0, SCR_RETAINER_Z1))
    ret = ret.union(B(-x_out, x_out, y0, y1, SCR_BRIDGE_Z0, SCR_BRIDGE_Z1))
    for sx in (-1, 1):
        ret = ret.union(B(min(sx * x_out, sx * SCR_EAR_X1), max(sx * x_out, sx * SCR_EAR_X1),
                          y0, y1, SCR_BRIDGE_Z0, SCR_BRIDGE_Z1))
        ret = ret.cut(CY(sx * SCR_SCREW_X, y0 - 0.5, y1 + 0.5, OLED_CZ, 1.35))
    return ret


def build_speaker_retainer():
    y0 = -SPK_BAR_WID / 2
    y1 = SPK_BAR_WID / 2
    ret = B(-SPK_BAR_L / 2, SPK_BAR_L / 2, y0, y1, SPK_BAR_Z0, SPK_Z0)
    for sx in (-1, 1):
        ret = ret.cut(CZ(sx * SPK_BAR_SCREW_X, 0, SPK_BAR_Z0 - 0.5, SPK_Z0 + 0.5, 1.7))
    return ret


def build_all():
    outer = build_outer()
    body = build_body(outer)
    cover = build_cover(outer)
    scr = build_screen_retainer()
    spk = build_speaker_retainer()
    return {"body": body, "rear_cover": cover, "screen_retainer": scr, "speaker_retainer": spk}


def export_all(outdir):
    os.makedirs(outdir, exist_ok=True)
    parts = build_all()
    colors = {
        "body": cq.Color(0.82, 0.84, 0.87, 1.0),
        "rear_cover": cq.Color(0.25, 0.27, 0.30, 1.0),
        "screen_retainer": cq.Color(0.10, 0.10, 0.11, 1.0),
        "speaker_retainer": cq.Color(0.10, 0.10, 0.11, 1.0),
    }
    asm = cq.Assembly(name="zhixi_enclosure")
    for name, part in parts.items():
        val = part.val()
        print(f"[part] {name}: volume={val.Volume()/1000:.2f} cm^3, bbox={val.BoundingBox().xmin:.1f}..{val.BoundingBox().xmax:.1f},"
              f"{val.BoundingBox().ymin:.1f}..{val.BoundingBox().ymax:.1f},{val.BoundingBox().zmin:.1f}..{val.BoundingBox().zmax:.1f}")
        cq.exporters.export(part, os.path.join(outdir, f"{name}.step"))
        cq.exporters.export(part, os.path.join(outdir, f"{name}.stl"), tolerance=0.05, angularTolerance=0.2)
        asm.add(part, name=name, color=colors[name])
    asm.save(os.path.join(outdir, "zhixi_enclosure.step"))
    print("exported to", outdir)
    return parts


if __name__ == "__main__":
    # -P 模式: sys.argv[0] 是脚本路径; 输出目录取同级 build
    base = os.path.dirname(os.path.abspath(__file__))
    out = os.path.join(base, "build")
    export_all(out)
