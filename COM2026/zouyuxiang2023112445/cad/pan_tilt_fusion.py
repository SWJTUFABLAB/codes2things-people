# Fusion 360 参数化脚本：SG90 双轴云台三件套
# 文档：docs/云台结构设计.md
#
# 用法：Fusion 360 → 实用程序(Utilities) → 脚本和加载项(Shift+S) →
#       脚本(+) 选择本文件 → 运行（先打开一个设计文档）
# 生成 3 个零件（各为单一合并 body，按 X 轴排开）：
#   P1_base（底座，载 pan 舵机）/ P2_uframe（U 架，载 tilt 舵机）/ P3_toplate（顶板，载开发板）
#
# 所有尺寸集中在下面 P 字典。带 ★ 的参数装配前用卡尺实测后修改，重跑即可。
#
# ============ 2026-11-05 卡尺实测（加高版 SG90）带来的结构结论 ============
#   机身 22.6(宽) × 11.9(厚) × 24.3(高)，含凸耳高 28.6，凸耳厚 ~2.0
#   轴心：厚度方向居中（5.95/5.95）；竖直方向距顶 6.5、**距底 17.8**
#   凸耳孔：距底 18.5（比轴心高 0.7）、孔距 27.8（沿宽度方向伸出）
#   → 凸耳悬在机身中上部，上下都不靠边，"吊装/压条"方案失效；
#     改为「机身坐底 + 矮挡墙止口定位」，凸耳悬空不参与锁紧。
#   → 开发板 57×28 且无安装孔 → 顶板改「中央开口 + 底部托沿」嵌入式。
#
# 新版 Fusion API 注意（2026-11-04/05 在 Fusion 2705 实测踩坑记录）：
#   1) 新建"零件"文档不允许 addNewComponent —— 全部建为 root 下多 body + Combine 合并
#   2) Component 没有 .bodies，用 .bRepBodies
#   3) ExtrudeInput.setOneSideExtent 需要 3 参（DistanceExtentDefinition, 方向, 拔模角）
#      拔模角用 ValueInput.createByReal(0)，不要用 '0 mm'（无效表达式）
#   4) Cut 的草图面必须高于实体顶面、深度贯穿（贴面相切会报"未找到目标实体"）
#   5) 多 body 时 Cut 需显式设置 participantBodies
#   6) 移动 body：createInput 已废弃；createInput2(ObjectCollection) 只收实体，
#      变换矩阵放到 inp.defineAsFreeMove(transform) 里再 moveFeatures.add(inp)
#   7) 草图点必须是"平面局部 (U,V)"二维坐标，不能传世界 (x,y,z)！传 (0, y, z) 会
#      被当成 (U=0, V=y) → 孔心高度归零（柱上孔打到 z=0 的教训）
#   8) 水平孔：Plane.create 只收 (原点, 法向) 两参、U 轴不可指定，yZ 默认偏移面的
#      UV 也不可靠 → 正解是建草图后读 sketch.xDirection/yDirection，把目标世界点
#      投影成局部 UV（见 cut_cyl_yz，对任何朝向自适应）

import adsk.core
import adsk.fusion
import traceback

MM = ' mm'

# ===================== 参数区（★ = 装配前实测复核） =====================
P = {
    # --- SG90（[实] 2026-11-05 卡尺实测，加高版） ---
    'body_w': 22.6,             # 宽度（凸耳从这一方向两侧伸出）
    'body_t': 11.9,             # 厚度（轴伸出面的短边，轴居中）
    'body_h': 24.3,             # 高度（24.3 = 6.5 + 17.8）
    'axle_h_from_bottom': 17.8, # [实] 轴心距底面
    'axle_from_top': 6.5,       # [实] 轴心距顶面
    'axle_d': 5.2,              # 轴孔 Φ5.0 + 0.2
    'flange_z': 18.5,           # [实] 凸耳孔中心距底面
    'flange_t': 2.0,            # [实] 凸耳厚
    'flange_span': 27.8,        # [实] 凸耳孔中心距
    'fit': 0.4,                 # 打印滑动配合单边间隙

    # --- P1 底座 ---
    'base_l': 75, 'base_w': 60, 'base_t': 6,
    'p1_wall': 4.0,             # 挡墙厚
    'p1_wall_h': 17.5,          # 挡墙高（顶面 23.5，恰在凸耳 23.5 以下 → 不挡凸耳）
    'wire_d': 8,
    'batt_dx': 67, 'batt_dy': 14, 'batt_d': 3.2,   # ★ 电池座孔距（实物量）
    'batt_cx': -22, 'batt_cy': -12,

    # --- P2 U 架 ---
    'p2_base': 34, 'p2_t': 4,
    'p2_wall': 4.0,
    'p2_wall_h': 16.0,          # 顶面 20.0，低于 tilt 凸耳 22.5
    'post_x': 8.5,              # 轴支撑柱内侧面（轴端伸入 0.35）
    'post_w': 8.5,              # 柱宽
    'post_h': 28.0,             # 柱高（z 4~32）

    # --- P3 顶板（开发板 57×28 无安装孔 → 嵌入式托框） ---
    'top_l': 62, 'top_w': 36, 'top_t': 3,
    'board_l': 57, 'board_w': 28,   # [实] 最长 57、宽 28
    'tray_t': 2.0,                  # 托沿厚（顶板下方）
    'tray_edge': 2.4,               # 托沿单边宽度（每侧）
    'port_w': 8,                    # USB / FPC 排线豁口宽
}

# 摆放布局：三个零件若都建在原点会完全重叠，按 X 轴排开便于查看。
LAYOUT = {
    'P1_base':    (0, 0, 0),
    'P2_uframe':  (60, 0, 0),
    'P3_toplate': (130, 0, 0),
}
_off = [0.0, 0.0, 0.0]


def pt(x_mm, y_mm):
    """XY 平面草图点（含摆放偏移）"""
    return adsk.core.Point3D.create((x_mm + _off[0]) / 10.0,
                                    (y_mm + _off[1]) / 10.0, 0)


def ptyz(u_mm, v_mm):
    """YZ 向构造面的草图点（局部 UV 坐标）：u→世界 Y, v→世界 Z

    关键：草图点必须是平面的局部 (U,V)，不是世界 (x,y,z)。
    平面原点已包含摆放偏移，故此处不再加偏移。
    """
    return adsk.core.Point3D.create(u_mm / 10.0, v_mm / 10.0, 0)


def plane_at(comp, z_mm):
    pi = comp.constructionPlanes.createInput()
    pi.setByOffset(comp.xYConstructionPlane,
                   adsk.core.ValueInput.createByReal((z_mm + _off[2]) / 10.0))
    return comp.constructionPlanes.add(pi)


def cut_cyl_yz(comp, u, v, r, x_start, depth, participants):
    """水平圆孔（轴向沿 X，从 x_start 向 -X），u→世界 Y、v→世界 Z

    本版 API 的 Plane.create 只收 (原点, 法向) 两参，U 轴由系统自选、不可指定；
    默认 yZ 偏移面的局部 UV 也不可靠。因此创建草图后**读取该草图实际的
    xDirection / yDirection**，把目标世界点投影到局部 UV —— 对任何朝向都正确。
    """
    x = (x_start + _off[0]) / 10.0
    o = adsk.core.Point3D.create(x, _off[1] / 10.0, _off[2] / 10.0)
    n = adsk.core.Vector3D.create(1, 0, 0)
    # sketches.add 只接受构造面，不接受裸 Plane → 用 setByPlane 包一层
    pi = comp.constructionPlanes.createInput()
    pi.setByPlane(adsk.core.Plane.create(o, n))
    pl = comp.constructionPlanes.add(pi)
    sk = comp.sketches.add(pl)

    # 目标世界点（孔心），投影到草图局部 UV
    pw = adsk.core.Point3D.create(x, (u + _off[1]) / 10.0, (v + _off[2]) / 10.0)
    org = sk.origin
    rel = adsk.core.Vector3D.create(pw.x - org.x, pw.y - org.y, pw.z - org.z)
    du = rel.dot(sk.xDirection)
    dv = rel.dot(sk.yDirection)

    sk.sketchCurves.sketchCircles.addByCenterRadius(
        adsk.core.Point3D.create(du, dv, 0), r / 10.0)
    _extrude(comp, sk, adsk.fusion.FeatureOperations.CutFeatureOperation, depth,
             negative=True, participants=participants)


def _extrude(comp, sk, op, depth_mm, negative=False, participants=None):
    ef = comp.features.extrudeFeatures
    inp = ef.createInput(sk.profiles.item(0), op)
    dist = adsk.core.ValueInput.createByReal(depth_mm / 10.0)
    extent = adsk.fusion.DistanceExtentDefinition.create(dist)
    d = adsk.fusion.ExtentDirections
    inp.setOneSideExtent(
        extent,
        d.NegativeExtentDirection if negative else d.PositiveExtentDirection,
        adsk.core.ValueInput.createByReal(0))
    if participants is not None:
        inp.participantBodies = participants
    return ef.add(inp)


def add_box(comp, x0, y0, x1, y1, z0, h):
    sk = comp.sketches.add(plane_at(comp, z0))
    sk.sketchCurves.sketchLines.addTwoPointRectangle(
        pt(min(x0, x1), min(y0, y1)), pt(max(x0, x1), max(y0, y1)))
    _extrude(comp, sk, adsk.fusion.FeatureOperations.NewBodyFeatureOperation, h)


def cut_box(comp, x0, y0, x1, y1, z_top, depth, participants):
    """竖直矩形切除：草图在 z_top+2，向下切 depth+2（贯穿）"""
    sk = comp.sketches.add(plane_at(comp, z_top + 2))
    sk.sketchCurves.sketchLines.addTwoPointRectangle(
        pt(min(x0, x1), min(y0, y1)), pt(max(x0, x1), max(y0, y1)))
    _extrude(comp, sk, adsk.fusion.FeatureOperations.CutFeatureOperation,
             depth + 2, negative=True, participants=participants)


def cut_cyl(comp, cx, cy, r, z_top, depth, participants):
    sk = comp.sketches.add(plane_at(comp, z_top + 2))
    sk.sketchCurves.sketchCircles.addByCenterRadius(pt(cx, cy), r / 10.0)
    _extrude(comp, sk, adsk.fusion.FeatureOperations.CutFeatureOperation,
             depth + 2, negative=True, participants=participants)


def part_bodies(root, n0):
    return [root.bRepBodies.item(i) for i in range(n0, root.bRepBodies.count)]


def finish_part(root, n0, name):
    bodies = part_bodies(root, n0)
    if len(bodies) > 1:
        cf = root.features.combineFeatures
        coll = adsk.core.ObjectCollection.create()
        for b in bodies[1:]:
            coll.add(b)
        inp = cf.createInput(bodies[0], coll)
        inp.operation = adsk.fusion.FeatureOperations.JoinFeatureOperation
        cf.add(inp)
    root.bRepBodies.item(n0).name = name


# ===================== P1 底座（载 pan 舵机，轴朝上） =====================

def p1_base(root):
    _off[:] = LAYOUT['P1_base']
    n0 = root.bRepBodies.count
    L, W, T = P['base_l'], P['base_w'], P['base_t']
    add_box(root, -L / 2, -W / 2, L / 2, W / 2, 0, T)

    ix = P['body_t'] / 2 + P['fit']      # 内腔半厚 6.35（机身厚度方向，X）
    iy = P['body_w'] / 2 + P['fit']      # 内腔半宽 11.7（凸耳伸出方向，Y）
    wt = P['p1_wall']
    wh = P['p1_wall_h']                  # 墙顶 z = 6+17.5 = 23.5 < 凸耳底 23.5
    # 三面矮挡墙（Y+ 前方开口，便于舵机滑入与走线）
    add_box(root, -ix - wt, -iy, -ix, iy + wt, T, wh)        # X- 侧墙
    add_box(root, ix, -iy, ix + wt, iy + wt, T, wh)          # X+ 侧墙
    add_box(root, -ix, -iy - wt, ix, -iy, T, wh)             # Y- 后墙

    bodies = part_bodies(root, n0)
    cut_cyl(root, -24, 8, P['wire_d'] / 2, T, T, bodies)     # pan 走线孔
    dx, dy, r = P['batt_dx'] / 2, P['batt_dy'] / 2, P['batt_d'] / 2
    for sx in (-1, 1):
        for sy in (-1, 1):
            cut_cyl(root, P['batt_cx'] + sx * dx, P['batt_cy'] + sy * dy,
                    r, T, T, bodies)                         # 电池座孔 ×4
    finish_part(root, n0, 'P1_base')


# ===================== P2 U 架（载 tilt 舵机，轴沿 X） =====================

def p2_uframe(root):
    _off[:] = LAYOUT['P2_uframe']
    n0 = root.bRepBodies.count
    B, T = P['p2_base'], P['p2_t']
    add_box(root, -B / 2, -B / 2, B / 2, B / 2, 0, T)

    # tilt 舵机：轴沿 +X，机身 X 向为厚度 11.9，Y 向为宽度 22.6
    ix = P['body_t'] / 2 + P['fit']      # 6.35
    iy = P['body_w'] / 2 + P['fit']      # 11.7
    wt = P['p2_wall']
    wh = P['p2_wall_h']                  # 墙顶 z = 4+16 = 20 < 凸耳底 22.5
    add_box(root, -10, -iy - wt, 10, -iy, T, wh)             # Y- 侧墙
    add_box(root, -10, iy, 10, iy + wt, T, wh)               # Y+ 侧墙
    add_box(root, -ix - wt, -iy - wt, -ix, iy + wt, T, wh)   # X- 后墙

    # 轴端支撑柱（限制 tilt 输出轴摆动）
    px, pw, ph = P['post_x'], P['post_w'], P['post_h']
    add_box(root, px, -pw / 2, px + pw, pw / 2, T, ph)

    bodies = part_bodies(root, n0)
    az = T + P['axle_h_from_bottom']     # 轴心 z = 4+17.8 = 21.8
    # 2026-11-05：零件(DirectDesign)模式下 setByPlane 报 "Environment is not
    # supported"，水平孔放弃脚本化 —— 生成后在 Fusion 里手动打，参数：
    #   孔径 Φ5.2、通孔、孔轴沿 X 贯穿支撑柱、圆心距底板顶面 17.8
    # cut_cyl_yz(root, 0, az, P['axle_d'] / 2, B / 2 + 2, B + 4, bodies)
    finish_part(root, n0, 'P2_uframe')


# ===================== P3 顶板（开发板 57×28 无孔 → 托框嵌入） =====================

def p3_top(root):
    _off[:] = LAYOUT['P3_toplate']
    n0 = root.bRepBodies.count
    L, W, T = P['top_l'], P['top_w'], P['top_t']
    bl, bw = P['board_l'], P['board_w']
    add_box(root, -L / 2, -W / 2, L / 2, W / 2, 0, T)          # 顶板
    fl = bl + 2 * P['tray_edge']                               # 托框外 61.8
    fw = bw + 2 * P['tray_edge']                               # 32.8
    add_box(root, -fl / 2, -fw / 2, fl / 2, fw / 2,
            -P['tray_t'], P['tray_t'])                         # 托框（顶板下方）

    bodies = part_bodies(root, n0)
    # 中央通口：贯穿顶板 + 托框（草图 5 → 切到 -4）
    cut_box(root, -(bl / 2 + P['fit']), -(bw / 2 + P['fit']),
            bl / 2 + P['fit'], bw / 2 + P['fit'], T, T + P['tray_t'] + 4, bodies)
    # X+ 侧 USB 线豁口（断开托沿）
    cut_box(root, fl / 2 - P['tray_edge'] - 0.5, -P['port_w'] / 2,
            fl / 2 + 0.5, P['port_w'] / 2, 0, P['tray_t'] + 2.5, bodies)
    # Y- 侧 FPC 排线豁口
    cut_box(root, -P['port_w'] / 2, -fw / 2 - 0.5,
            P['port_w'] / 2, -fw / 2 + P['tray_edge'] + 0.5, 0,
            P['tray_t'] + 2.5, bodies)
    finish_part(root, n0, 'P3_toplate')


# ============================ 入口 ============================

def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        design = adsk.fusion.Design.cast(app.activeProduct)
        if not design:
            ui.messageBox('请先新建/打开一个 Fusion 设计再运行本脚本。')
            return
        root = design.rootComponent
        p1_base(root)
        p2_uframe(root)
        p3_top(root)
        names = [root.bRepBodies.item(i).name for i in range(root.bRepBodies.count)]
        ui.messageBox('生成完成：' + ', '.join(names))
    except:
        if ui:
            ui.messageBox('脚本失败：\n{}'.format(traceback.format_exc()))
