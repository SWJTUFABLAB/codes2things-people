# -*- coding: utf-8 -*-
# =====================================================================
#  ESP32 桌面温湿度计 · 外壳生成器（Fusion 360 Python 脚本）
#
#  使用方法
#    1) Fusion 360 -> 实用程序 UTILITIES -> 脚本和附加模块 Scripts and Add-Ins
#    2) 选 "脚本 Scripts" 页 -> 创建 Create -> Python
#    3) 用本文件内容替换新建文件，保存后点 "运行 Run"
#    4) 脚本会新建一个设计，写入全部用户参数，并生成 3 个组件
#    5) 之后在 修改 MODIFY -> 更改参数 Change Parameters 里改数值，
#       再改下方 DEFAULTS 里的同名默认值或直接手动编辑特征
#
#  说明
#    · 生成的是「大致模型」：矩/圆角、沉槽、螺丝柱、开口都已到位，
#      细节圆角、导光柱美化建议在 Fusion 里手动补。
#    · 脚本不做草图尺寸标注，几何按参数值直接生成；
#      想要完全参数联动，请在关键尺寸上手动补 Dimension 并引用参数名。
# =====================================================================

import adsk.core
import adsk.fusion
import traceback
import os
import time

# 排查用：执行进度写到桌面 esp32_script_status.txt
STATUS_FILE = os.path.join(os.path.expanduser('~'), 'Desktop', 'esp32_script_status.txt')


def mark(msg):
    try:
        with open(STATUS_FILE, 'a', encoding='utf-8') as f:
            f.write(time.strftime('%H:%M:%S ') + msg + '\n')
    except Exception:
        pass

MM = 0.1          # Fusion 内部长度单位是 cm，1 mm = 0.1 cm
NEW_DOC = True    # True: 每次运行新建文档

# 只生成某个零件（方便单独重打）：
#   "all"  = 全部三件（默认）
#   "face" = 只生成前面板
#   "body" = 只生成主外壳
#   "back" = 只生成后盖板
BUILD_PART = "face"

# 默认值（mm）。脚本首次运行会写进用户参数；之后可直接在 Fusion 里改。
DEFAULTS = [
    ("oled_pcb_w", 27.3), ("oled_pcb_h", 27.8), ("oled_pcb_t", 1.6),
    ("oled_active_w", 21.744), ("oled_active_h", 10.864),
    ("oled_glass_w", 26.7), ("oled_glass_h", 19.268),
    ("oled_boss_dia", 3.5), ("oled_hole_dia", 2.0),
    ("oled_post_od", 3.6),
    # OLED 安装孔：x 从左边缘、y 从下边缘量（按模组图纸，非对称梯形布局）
    ("oled_h1x", 2.478), ("oled_h1y", 25.7),
    ("oled_h2x", 25.8), ("oled_h2y", 25.7),
    ("oled_h3x", 6.65), ("oled_h3y", 2.0),
    ("oled_h4x", 20.65), ("oled_h4y", 2.0),
    ("esp_w", 34.3), ("esp_h", 25.4), ("esp_t", 1.6),
    ("esp_typec_w", 8.9), ("esp_typec_h", 3.2),
    ("esp_lift", 6.0),                 # ESP32 离后盖的距离
    ("dupont_l", 11.0),                # 插头长（含被盖住的排针）
    ("dht_pcb_w", 15.0), ("dht_pcb_h", 25.0), ("dht_z", 10.0),
    ("wall", 1.6), ("faceplate_t", 3.0), ("back_t", 2.0),
    ("body_len", 37.0), ("case_w", 42.0), ("case_h", 42.0),
    ("case_r", 2.0), ("tol_cl", 0.4),
    ("post_od", 5.0), ("face_post_h", 4.0),
    ("tap_dia", 1.8), ("m3_clear", 3.2),
    ("body_tap_dia", 2.6),   # 主外壳四角柱孔：2.6=M3自攻可攻入；想让螺丝自由穿过改3.2(需配螺母)
    ("vent_w", 1.5), ("vent_len", 12.0), ("vent_gap", 2.0), ("vent_n", 4),
    ("dht_slot_d", 1.5), ("lightpipe_dia", 2.0),
]


# ---------------------------------------------------------------------
# 基础工具
# ---------------------------------------------------------------------
def ensure_params(design):
    ups = design.userParameters
    for name, val in DEFAULTS:
        if ups.itemByName(name) is None:
            ups.add(name,
                    adsk.core.ValueInput.createByString("{} mm".format(val)),
                    "mm", "")


def P(design, name):
    """取用户参数，返回 cm"""
    return design.userParameters.itemByName(name).value


def new_component(root, name):
    occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    comp = occ.component
    comp.name = name
    return comp


def sketch_xy(design, comp, z_mm, name):
    inp = comp.constructionPlanes.createInput()
    inp.setByOffset(comp.xYConstructionPlane,
                    adsk.core.ValueInput.createByReal(z_mm * MM))
    sk = comp.sketches.add(comp.constructionPlanes.add(inp))
    sk.name = name
    try:
        design.activeComponent = comp
    except Exception:
        pass
    return sk


def sketch_yz(design, comp, x_mm, name):
    """YZ 平面草图。对偏移方向做自检，不假设法向正负。"""
    target = x_mm * MM
    inp = comp.constructionPlanes.createInput()
    inp.setByOffset(comp.yZConstructionPlane,
                    adsk.core.ValueInput.createByReal(target))
    sk = comp.sketches.add(comp.constructionPlanes.add(inp))
    origin = sk.sketchToModelSpace(adsk.core.Point3D.create(0, 0, 0))
    if abs(origin.x - target) > 0.001:  # 偏移方向与预期相反，反向重建
        inp2 = comp.constructionPlanes.createInput()
        inp2.setByOffset(comp.yZConstructionPlane,
                         adsk.core.ValueInput.createByReal(-target))
        sk = comp.sketches.add(comp.constructionPlanes.add(inp2))
    sk.name = name
    try:
        design.activeComponent = comp
    except Exception:
        pass
    return sk


def world_to_sketch(sk, wx, wy, wz):
    """世界坐标(cm) -> 草图局部坐标(cm)，自动适配局部轴方向与互换。"""
    p = adsk.core.Point3D.create
    o = sk.sketchToModelSpace(p(0, 0, 0))
    ax = sk.sketchToModelSpace(p(1, 0, 0))
    ay = sk.sketchToModelSpace(p(0, 1, 0))
    ux = (ax.x - o.x, ax.y - o.y, ax.z - o.z)
    uy = (ay.x - o.x, ay.y - o.y, ay.z - o.z)
    dx, dy, dz = wx - o.x, wy - o.y, wz - o.z
    return (dx * ux[0] + dy * ux[1] + dz * ux[2],
            dx * uy[0] + dy * uy[1] + dz * uy[2])


def rect_world(sk, y1, z1, y2, z2, x):
    """用世界坐标两个角点(均cm)画矩形，规避局部轴方向假设。"""
    a = world_to_sketch(sk, x, y1, z1)
    b = world_to_sketch(sk, x, y2, z2)
    u0, u1 = min(a[0], b[0]), max(a[0], b[0])
    v0, v1 = min(a[1], b[1]), max(a[1], b[1])
    p = adsk.core.Point3D.create
    pts = [p(u0, v0, 0), p(u1, v0, 0), p(u1, v1, 0), p(u0, v1, 0)]
    L = sk.sketchCurves.sketchLines
    for i in range(4):
        L.addByTwoPoints(pts[i], pts[(i + 1) % 4])


def add_rect(sk, cx, cy, w, h):
    L = sk.sketchCurves.sketchLines
    p = adsk.core.Point3D.create
    x0, x1, y0, y1 = cx - w / 2.0, cx + w / 2.0, cy - h / 2.0, cy + h / 2.0
    L.addByTwoPoints(p(x0, y0, 0), p(x1, y0, 0))
    L.addByTwoPoints(p(x1, y0, 0), p(x1, y1, 0))
    L.addByTwoPoints(p(x1, y1, 0), p(x0, y1, 0))
    L.addByTwoPoints(p(x0, y1, 0), p(x0, y0, 0))


def add_rrect(sk, w, h, r):
    """居中圆角矩形（单位 cm）"""
    L = sk.sketchCurves.sketchLines
    A = sk.sketchCurves.sketchArcs
    p = adsk.core.Point3D.create
    W, H = w / 2.0, h / 2.0
    r = min(r, min(W, H) - 0.0001)
    L.addByTwoPoints(p(W, -(H - r), 0), p(W, H - r, 0))
    A.addByCenterStartEnd(p(W - r, H - r, 0), p(W, H - r, 0), p(W - r, H, 0))
    L.addByTwoPoints(p(W - r, H, 0), p(-(W - r), H, 0))
    A.addByCenterStartEnd(p(-(W - r), H - r, 0), p(-(W - r), H, 0), p(-W, H - r, 0))
    L.addByTwoPoints(p(-W, H - r, 0), p(-W, -(H - r), 0))
    A.addByCenterStartEnd(p(-(W - r), -(H - r), 0), p(-W, -(H - r), 0), p(-(W - r), -H, 0))
    L.addByTwoPoints(p(-(W - r), -H, 0), p(W - r, -H, 0))
    A.addByCenterStartEnd(p(W - r, -(H - r), 0), p(W - r, -H, 0), p(W, -(H - r), 0))


def add_circle(sk, cx, cy, d):
    sk.sketchCurves.sketchCircles.addByCenterRadius(
        adsk.core.Point3D.create(cx, cy, 0), d / 2.0)


def extrude(comp, sk, dist_mm, op, ring_only=False, symmetric=False, targets=None):
    feats = comp.features.extrudeFeatures
    profs = sk.profiles
    picked = None
    if ring_only:
        for i in range(profs.count):
            if profs.item(i).profileLoops.count == 2:
                picked = profs.item(i)
                break
    if picked is None:
        coll = adsk.core.ObjectCollection.create()
        for i in range(profs.count):
            coll.add(profs.item(i))
        if coll.count == 0:
            return None
        picked = coll
    inp = feats.createInput(picked, op)
    if targets is not None:
        try:
            inp.participantBodies = targets
        except Exception as e:
            mark('participantBodies 设置失败: %s' % e)
    inp.setDistanceExtent(symmetric,
                          adsk.core.ValueInput.createByReal(abs(dist_mm) * MM))
    return feats.add(inp)


def screw_xy(design):
    """四角螺丝柱/过孔的统一中心坐标（mm）。
    柱外缘与外壳墙体重叠 0.4mm；前面板、后盖板必须用同一个值，否则孔与柱错位。
    """
    cw = P(design, "case_w") / MM
    ch = P(design, "case_h") / MM
    wall = P(design, "wall") / MM
    pod = P(design, "post_od") / MM
    return (cw / 2.0 - wall - pod / 2.0 + 0.4,
            ch / 2.0 - wall - pod / 2.0 + 0.4)


def _obb(x1, x2, y1, y2, z1, z2):
    """轴对齐盒 -> OrientedBoundingBox3D（长度沿 X，宽度沿 Y，高度沿 Z）"""
    return adsk.core.OrientedBoundingBox3D.create(
        adsk.core.Point3D.create((x1 + x2) / 2.0 * MM,
                                 (y1 + y2) / 2.0 * MM,
                                 (z1 + z2) / 2.0 * MM),
        adsk.core.Vector3D.create(1, 0, 0),
        adsk.core.Vector3D.create(0, 1, 0),
        abs(x2 - x1) * MM, abs(y2 - y1) * MM, abs(z2 - z1) * MM)


def _add_body(comp, temp, base_feat):
    """参数化设计里 bRepBodies.add 需要 BaseFeature（编辑态）"""
    try:
        return comp.bRepBodies.add(temp, base_feat)
    except TypeError:
        return comp.bRepBodies.add(temp)


def cut_solids(comp, boxes, cyls=None):
    """世界坐标(mm)生成临时实体并布尔切割。
    boxes: [(x1, x2, y1, y2, z1, z2), ...]
    cyls : [(x1, x2, y, z, r), ...]   圆柱轴向 X，从 x1 到 x2
    """
    try:
        if comp.bRepBodies.count == 0:
            mark('cut_solids: 无实体可切')
            return False
        target = comp.bRepBodies.item(0)
        n0 = comp.bRepBodies.count
        tbm = adsk.fusion.TemporaryBRepManager.get()
        bf = comp.features.baseFeatures.add()
        bf.startEdit()
        try:
            for (x1, x2, y1, y2, z1, z2) in boxes:
                tb = tbm.createBox(_obb(x1, x2, y1, y2, z1, z2))
                _add_body(comp, tb, bf)
            for (x1, x2, y, z, r) in (cyls or []):
                tb = tbm.createCylinderOrCone(
                    adsk.core.Point3D.create(x1 * MM, y * MM, z * MM), r * MM,
                    adsk.core.Point3D.create(x2 * MM, y * MM, z * MM), r * MM)
                _add_body(comp, tb, bf)
        finally:
            bf.finishEdit()

        # finishEdit 后编辑态里的实体引用会失效，必须按索引重新取
        mark('cut_solids bodies %d -> %d' % (n0, comp.bRepBodies.count))
        tools = adsk.core.ObjectCollection.create()
        for i in range(n0, comp.bRepBodies.count):
            tools.add(comp.bRepBodies.item(i))
        if tools.count == 0:
            mark('cut_solids: 刀具实体未生成')
            return False
        ci = comp.features.combineFeatures.createInput(comp.bRepBodies.item(0), tools)
        ci.operation = adsk.fusion.FeatureOperations.CutFeatureOperation
        ci.isKeepToolBodies = False
        comp.features.combineFeatures.add(ci)
        return True
    except Exception as e:
        mark('cut_solids 失败: %s' % e)
        return False


# ---------------------------------------------------------------------
# ① 前面板
# ---------------------------------------------------------------------
def build_faceplate(design, comp):
    ft = P(design, "faceplate_t") / MM
    cw = P(design, "case_w") / MM
    ch = P(design, "case_h") / MM
    cr = P(design, "case_r") / MM
    ow = P(design, "oled_pcb_w") / MM
    oh = P(design, "oled_pcb_h") / MM
    ot = P(design, "oled_pcb_t") / MM
    aw = P(design, "oled_active_w") / MM
    ah = P(design, "oled_active_h") / MM
    gw = P(design, "oled_glass_w") / MM
    gh = P(design, "oled_glass_h") / MM
    hd = P(design, "oled_hole_dia") / MM
    bod = P(design, "oled_boss_dia") / MM
    m2od = P(design, "oled_post_od") / MM
    tol = P(design, "tol_cl") / MM
    pod = P(design, "post_od") / MM
    fph = P(design, "face_post_h") / MM
    tap = P(design, "tap_dia") / MM
    m3 = P(design, "m3_clear") / MM
    lp = P(design, "lightpipe_dia") / MM
    wall = P(design, "wall") / MM

    # OLED 四个安装孔（相对 PCB 中心；参数按"距左边缘 / 距下边缘"记录）
    holes = []
    for i in (1, 2, 3, 4):
        holes.append((P(design, "oled_h%dx" % i) / MM - ow / 2.0,
                      P(design, "oled_h%dy" % i) / MM - oh / 2.0))

    # 板
    sk = sketch_xy(design, comp, 0, "face_plate")
    add_rrect(sk, cw * MM, ch * MM, cr * MM)
    extrude(comp, sk, ft, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)

    # 背面沉槽（深度 = 板厚）
    sk = sketch_xy(design, comp, ft - ot, "oled_pocket")
    z0 = ft - ot
    # 用草图坐标系：该平面原点在 (0,0,z0)
    add_rect(sk, 0, 0, (ow + 2 * tol) * MM, (oh + 2 * tol) * MM)
    extrude(comp, sk, ot + 0.3, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # 显示窗口：按整片玻璃尺寸 + 间隙开（原来只按显示区开，玻璃边缘会被面板挡住、屏放不平）
    # 玻璃 26.7 x 19.268 -> 窗口 27.2 x 20.068；仍小于 PCB(27.3x27.8)，不会露出板外
    sk = sketch_xy(design, comp, -0.2, "window")
    add_rect(sk, 0, 0, (gw + 0.5) * MM, (gh + 0.8) * MM)
    extrude(comp, sk, ft + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # 导光柱孔
    sk = sketch_xy(design, comp, -0.2, "lightpipe")
    add_circle(sk, 0, -(ch / 2.0 - 5.0) * MM, lp * MM)
    extrude(comp, sk, ft + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # M3 四角过孔（与主外壳螺丝柱共用同一坐标）
    post_x, post_y = screw_xy(design)
    sk = sketch_xy(design, comp, -0.2, "m3_holes")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, m3 * MM)
    extrude(comp, sk, ft + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # OLED 贯穿孔 + 正面沉孔
    sk = sketch_xy(design, comp, -0.2, "oled_holes")
    for (hx, hy) in holes:
        add_circle(sk, hx * MM, hy * MM, hd * MM)
    extrude(comp, sk, ft + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)

    sk = sketch_xy(design, comp, -0.2, "oled_cbore")
    for (hx, hy) in holes:
        add_circle(sk, hx * MM, hy * MM, (bod + 0.5) * MM)
    extrude(comp, sk, 1.2, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # 背面 4 根 OLED 螺丝柱（M2 自攻，柱径小于 PCB，避免顶到玻璃）
    sk = sketch_xy(design, comp, ft, "oled_posts")
    for (hx, hy) in holes:
        add_circle(sk, hx * MM, hy * MM, m2od * MM)
    extrude(comp, sk, fph, adsk.fusion.FeatureOperations.JoinFeatureOperation)

    # 柱内自攻底孔
    sk = sketch_xy(design, comp, ft, "oled_taps")
    for (hx, hy) in holes:
        add_circle(sk, hx * MM, hy * MM, tap * MM)
    extrude(comp, sk, fph + 0.1, adsk.fusion.FeatureOperations.CutFeatureOperation)


# ---------------------------------------------------------------------
# ② 主外壳
# ---------------------------------------------------------------------
def build_body(design, comp):
    ft = P(design, "faceplate_t") / MM
    bl = P(design, "body_len") / MM
    cw = P(design, "case_w") / MM
    ch = P(design, "case_h") / MM
    cr = P(design, "case_r") / MM
    wall = P(design, "wall") / MM
    pod = P(design, "post_od") / MM
    tap = P(design, "tap_dia") / MM
    tw = P(design, "esp_typec_w") / MM
    th = P(design, "esp_typec_h") / MM
    lift = P(design, "esp_lift") / MM
    et = P(design, "esp_t") / MM
    bt = P(design, "back_t") / MM
    tol = P(design, "tol_cl") / MM
    dpw = P(design, "dht_pcb_w") / MM
    dph = P(design, "dht_pcb_h") / MM
    dz = P(design, "dht_z") / MM
    sld = P(design, "dht_slot_d") / MM
    vw = P(design, "vent_w") / MM
    vl = P(design, "vent_len") / MM
    vg = P(design, "vent_gap") / MM
    vn = max(1, int(round(P(design, "vent_n") / MM)))

    z_back = ft + bl
    usb_z = z_back - bt - lift - et / 2.0

    # 四壁框体
    sk = sketch_xy(design, comp, ft, "frame")
    add_rrect(sk, cw * MM, ch * MM, cr * MM)
    add_rrect(sk, (cw - 2 * wall) * MM, (ch - 2 * wall) * MM,
              max(cr - wall, 0.2) * MM)
    extrude(comp, sk, bl, adsk.fusion.FeatureOperations.NewBodyFeatureOperation,
            ring_only=True)

    # 四角贯穿柱（压进墙体 0.4 保证融合；坐标与前后板过孔一致）
    post_x, post_y = screw_xy(design)
    sk = sketch_xy(design, comp, ft, "corner_posts")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, pod * MM)
    extrude(comp, sk, bl, adsk.fusion.FeatureOperations.JoinFeatureOperation)

    # 两端柱孔（孔径 body_tap_dia，比 OLED 的 M2 自攻孔大）
    btap = P(design, "body_tap_dia") / MM
    sk = sketch_xy(design, comp, ft, "tap_front")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, btap * MM)
    extrude(comp, sk, 5.1, adsk.fusion.FeatureOperations.CutFeatureOperation)

    sk = sketch_xy(design, comp, z_back - 5.0, "tap_back")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, btap * MM)
    extrude(comp, sk, 5.1, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # ---- 侧壁特征：世界坐标实心体 + 布尔切割（不依赖草图平面方向）----
    # Type-C 胶囊口（右壁）：直段盒 + 两端圆柱
    x_in = cw / 2.0 - wall - 2.0      # 切割起始 x（墙体内部）
    x_out = cw / 2.0 + 2.0            # 切出外壁
    R = th / 2.0 + 0.4                # 端部圆半径 = 孔高一半
    W = tw + 0.8                      # 孔宽（沿 Y，接口宽方向）
    straight = max(W - 2 * R, 1.0)
    yc = W / 2.0 - R
    ok = cut_solids(
        comp,
        [(x_in, x_out, -straight / 2.0, straight / 2.0,
          usb_z - R, usb_z + R)],
        [(x_in, x_out, -yc, usb_z, R),
         (x_in, x_out, yc, usb_z, R)])
    mark('typec cut=%s (x %.2f~%.2f, z %.2f, wy %.2f)' % (ok, x_in, x_out, usb_z, W))

    # DHT11 内凹槽（左壁）：盲槽，深度不超过壁厚-0.6，避免切穿
    dep2 = max(0.4, min(sld, wall - 0.6))
    x_face = -cw / 2.0 + wall
    ok = cut_solids(comp, [(x_face - dep2, x_face,
                            -(dpw + 2 * tol) / 2.0, (dpw + 2 * tol) / 2.0,
                            dz, dz + dph + 2 * tol)])
    mark('dht_slot cut=%s (depth %.2f)' % (ok, dep2))

    # 通风缝（左壁，切穿）
    xv1 = -cw / 2.0 - 2.0
    xv2 = -cw / 2.0 + wall + 2.0
    z_vent = dz + (dph + 2 * tol) / 2.0
    vent_boxes = []
    for i in range(vn):
        y = (i - (vn - 1) / 2.0) * (vw + vg)
        vent_boxes.append((xv1, xv2, y - vw / 2.0, y + vw / 2.0,
                           z_vent - vl / 2.0, z_vent + vl / 2.0))
    ok = cut_solids(comp, vent_boxes)
    mark('vents cut=%s (n=%d)' % (ok, vn))


# ---------------------------------------------------------------------
# ③ 后盖板（兼 ESP32 托板）
# ---------------------------------------------------------------------
def build_back(design, comp):
    ft = P(design, "faceplate_t") / MM
    bl = P(design, "body_len") / MM
    bt = P(design, "back_t") / MM
    cw = P(design, "case_w") / MM
    ch = P(design, "case_h") / MM
    cr = P(design, "case_r") / MM
    wall = P(design, "wall") / MM
    pod = P(design, "post_od") / MM
    m3 = P(design, "m3_clear") / MM
    lift = P(design, "esp_lift") / MM
    ew = P(design, "esp_w") / MM
    eh = P(design, "esp_h") / MM
    tol = P(design, "tol_cl") / MM

    z_back = ft + bl
    post_x, post_y = screw_xy(design)

    # 板
    sk = sketch_xy(design, comp, z_back, "back_plate")
    add_rrect(sk, cw * MM, ch * MM, cr * MM)
    extrude(comp, sk, bt, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)

    # 加强筋（边框式，避开 ESP32 区）
    sk = sketch_xy(design, comp, z_back - 1.5, "back_rib")
    add_rrect(sk, (cw - 2 * wall - 4) * MM, (ch - 2 * wall - 4) * MM, 1.0 * MM)
    add_rrect(sk, (cw - 2 * wall - 6.4) * MM, (ch - 2 * wall - 6.4) * MM, 1.0 * MM)
    extrude(comp, sk, 1.6, adsk.fusion.FeatureOperations.JoinFeatureOperation,
            ring_only=True)

    # ESP32 托柱 ×4
    sk = sketch_xy(design, comp, z_back - lift, "esp_posts")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * (ew / 2.0 - 4) * MM, sy * (eh / 2.0 - 4) * MM,
                       5.0 * MM)
    extrude(comp, sk, lift + 0.2, adsk.fusion.FeatureOperations.JoinFeatureOperation)

    # ESP32 防滑挡边 ×2（两条短边外侧）
    sk = sketch_xy(design, comp, z_back - 7.0, "esp_stops")
    for sy in (-1, 1):
        add_rect(sk, 0, sy * (eh / 2.0 + tol + 1.0) * MM, 10.0 * MM, 2.0 * MM)
    extrude(comp, sk, 7.2, adsk.fusion.FeatureOperations.JoinFeatureOperation)

    # M3 贯穿孔（最后切，避免被筋挡住）
    sk = sketch_xy(design, comp, z_back - 0.2, "back_m3")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, m3 * MM)
    extrude(comp, sk, bt + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # 外侧沉头
    sk = sketch_xy(design, comp, z_back + bt - 1.2, "back_cbore")
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_circle(sk, sx * post_x * MM, sy * post_y * MM, 6.5 * MM)
    extrude(comp, sk, 1.3, adsk.fusion.FeatureOperations.CutFeatureOperation)

    # 散热缝
    sk = sketch_xy(design, comp, z_back - 0.2, "back_slits")
    for i in (-1, 1):
        add_rect(sk, i * 6.0 * MM, 0, 1.0 * MM, 8.0 * MM)
    extrude(comp, sk, bt + 0.6, adsk.fusion.FeatureOperations.CutFeatureOperation)


# ---------------------------------------------------------------------
# 主入口
# ---------------------------------------------------------------------
def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        mark('start')

        if NEW_DOC:
            app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)

        design = adsk.fusion.Design.cast(app.activeProduct)
        if design is None:
            ui.messageBox("请先在 Fusion 中打开/新建一个设计再运行。")
            return

        try:
            design.designType = adsk.fusion.DesignTypes.ParametricDesignType
        except Exception:
            pass

        ensure_params(design)
        mark('params ok')
        root = design.rootComponent
        # 注意：根组件不能改名（root.name = ... 会抛 RuntimeError 3），保持文档名即可。

        if BUILD_PART in ("all", "face"):
            face = new_component(root, "前面板_Faceplate")
            build_faceplate(design, face)
            mark('faceplate ok')

        if BUILD_PART in ("all", "body"):
            body = new_component(root, "主外壳_MainBody")
            build_body(design, body)
            mark('body ok')

        if BUILD_PART in ("all", "back"):
            back = new_component(root, "后盖板_BackCover")
            build_back(design, back)
            mark('back ok')

        # 注意：design.activeComponent 为只读属性，不能赋值
        try:
            app.activeViewport.fit()
        except Exception:
            pass

        mark('done')
        names = {"all": "3 个组件（前面板 / 主外壳 / 后盖板）",
                 "face": "仅前面板", "body": "仅主外壳", "back": "仅后盖板"}
        ui.messageBox(
            "生成完成：" + names.get(BUILD_PART, BUILD_PART) + "。\n"
            "导出 STL：浏览器里展开该组件 -> 实体 -> 右键实体 -> 保存为网格(STL)。\n"
            "改尺寸：修改 -> 更改参数，改完重跑本脚本即可重建。")

    except Exception:
        mark('ERROR\n' + traceback.format_exc())
        if ui:
            ui.messageBox("运行失败：\n{}".format(traceback.format_exc()))
