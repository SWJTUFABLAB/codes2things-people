import adsk.core
import adsk.fusion
import traceback


# ============================================================
# 实验室置物框连接支架
# 全部尺寸单位：mm（Fusion API 内部用 cm，脚本里自动换算）
#
# 外形依据照片/扫描件：
#   总长 95，中间带筋主体 55，两端各 20
#   6 条环筋，筋宽 2，外径 12 x 10
#   端部开槽 4.2 x 20，形成上下两片弹性舌片
#   双面 C 形截面：前后对称，上下对称
#   单侧腔深 3.0，窄口 2.0，中央留 1.6 连接筋
#
# 说明：脚本只保证主要特征和参数；圆角、倒角、拔模等
#       细节请建模后自行处理。
# ============================================================

P = {
    "total_length": 95.0,   # 总长
    "body_length": 55.0,    # 中间带筋段（净长）
    "body_width": 9.6,      # 主体宽度 / C 形深度方向（Y）
    "body_height": 7.6,     # 主体高度（Z）

    "cavity_h": 4.2,        # C 形内腔高度，也是端部开槽高度（Z）
    "mouth_h": 2.0,         # 正反两面窄口高度（Z）
    "c_depth": 3.0,         # 单侧 C 形腔深（Y）
    "lip_t": 1.0,           # 前/后唇厚度（Y）

    "rib_count": 6,
    "rib_width": 2.0,       # 筋厚（X）
    "rib_width_y": 12.0,    # 筋外宽（Y）
    "rib_height": 10.0,     # 筋外高（Z）
}


def mm(value):
    """mm -> Fusion 内部 cm"""
    return value / 10.0


def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface

        # 保证有一个激活的设计文档
        design = app.activeProduct
        if not isinstance(design, adsk.fusion.Design):
            app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
            design = app.activeProduct

        try:
            design.unitsManager.defaultLengthUnits = 'mm'
        except Exception:
            pass

        root = design.rootComponent

        # 零件设计（Part Design）文档只能有一个零部件，
        # 不能再 addNewComponent，直接在当前根组件里建模。
        comp = root

        # ---------- 尺寸换算 ----------
        L = mm(P["total_length"])
        Lb = mm(P["body_length"])
        W = mm(P["body_width"])
        H = mm(P["body_height"])
        cav_h = mm(P["cavity_h"])
        mouth_h = mm(P["mouth_h"])
        c_depth = mm(P["c_depth"])
        lip_t = mm(P["lip_t"])
        rib_n = P["rib_count"]
        rib_w = mm(P["rib_width"])
        rib_W = mm(P["rib_width_y"])
        rib_H = mm(P["rib_height"])

        # 两端开槽长度由总长和主体长度推导：95 - 55 = 2 x 20
        prong = (L - Lb) / 2
        if prong <= 0:
            raise ValueError('总长必须大于主体长度')

        # 双面 C 形：两侧腔深 + 前后唇 + 中央连接筋 = 主体宽度
        web_t = W - 2 * (lip_t + c_depth)
        if web_t <= 0:
            raise ValueError('腔深/前唇太大，中央连接筋厚度必须大于 0')

        extrudes = comp.features.extrudeFeatures

        # ----------------------------------------------------
        # 1) 主体：95 x 9.6，沿 Z 对称拉伸 7.6
        # ----------------------------------------------------
        body_sk = comp.sketches.add(comp.xYConstructionPlane)
        body_sk.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(0, -W / 2, 0),
            adsk.core.Point3D.create(L, W / 2, 0),
        )
        body_prof = body_sk.profiles.item(0)

        ext_in = extrudes.createInput(
            body_prof, adsk.fusion.FeatureOperations.NewBodyFeatureOperation
        )
        ext_in.setSymmetricExtent(adsk.core.ValueInput.createByReal(H), True)
        body_ext = extrudes.add(ext_in)
        body = body_ext.bodies.item(0)
        body.name = '连接支架'
        body_sk.isVisible = False

        # ----------------------------------------------------
        # 2) 6 条环筋：2 x 12 x 10
        #    中心从 x=21 到 x=74，间距 10.6
        # ----------------------------------------------------
        rib_sk = comp.sketches.add(comp.xYConstructionPlane)
        first_cx = prong + rib_w / 2                 # 20 + 1 = 21
        last_cx = L - prong - rib_w / 2              # 95 - 20 - 1 = 74
        if rib_n > 1:
            step = (last_cx - first_cx) / (rib_n - 1)
            rib_centers = [first_cx + i * step for i in range(rib_n)]
        else:
            rib_centers = [(first_cx + last_cx) / 2]

        for cx in rib_centers:
            rib_sk.sketchCurves.sketchLines.addTwoPointRectangle(
                adsk.core.Point3D.create(cx - rib_w / 2, -rib_W / 2, 0),
                adsk.core.Point3D.create(cx + rib_w / 2, rib_W / 2, 0),
            )

        for i in range(rib_sk.profiles.count):
            rib_in = extrudes.createInput(
                rib_sk.profiles.item(i),
                adsk.fusion.FeatureOperations.JoinFeatureOperation,
            )
            rib_in.setSymmetricExtent(adsk.core.ValueInput.createByReal(rib_H), True)
            extrudes.add(rib_in)
        rib_sk.isVisible = False

        # ----------------------------------------------------
        # 3) 双面 C 形截面：前后各一个 C 口，中间留连接筋
        #    每个 C 形单独一个草图，沿 X 方向全切除
        #    YZ 草图局部坐标：x -> 全局 Y，y -> 全局 Z
        # ----------------------------------------------------
        # 单侧 C 形轮廓：内腔高 4.2、深 3.0；窄口高 2.0
        # 窄口向外切穿环筋前缘（W/2+1.5），保证整条缺口连续、不被筋断开
        # sign = +1 是 +Y 侧，sign = -1 是 -Y 侧，两边完全镜像
        for sign in (1, -1):
            c_sk = comp.sketches.add(comp.yZConstructionPlane)
            c_pts = [
                (sign * (W / 2 - lip_t), -cav_h / 2),   # 腔前下
                (sign * (web_t / 2), -cav_h / 2),       # 腔后下（连接筋）
                (sign * (web_t / 2), cav_h / 2),        # 腔后上（连接筋）
                (sign * (W / 2 - lip_t), cav_h / 2),    # 腔前上
                (sign * (W / 2 - lip_t), mouth_h / 2),  # 窄口内下
                (sign * (W / 2 + 1.5), mouth_h / 2),    # 窄口外上（切穿筋）
                (sign * (W / 2 + 1.5), -mouth_h / 2),   # 窄口外下（切穿筋）
                (sign * (W / 2 - lip_t), -mouth_h / 2), # 窄口内上
            ]
            # 镜像后反向，保持轮廓绕向一致
            if sign < 0:
                c_pts = list(reversed(c_pts))

            for i in range(len(c_pts)):
                p0 = c_pts[i]
                p1 = c_pts[(i + 1) % len(c_pts)]
                c_sk.sketchCurves.sketchLines.addByTwoPoints(
                    adsk.core.Point3D.create(p0[0], p0[1], 0),
                    adsk.core.Point3D.create(p1[0], p1[1], 0),
                )

            c_prof = c_sk.profiles.item(0)
            c_in = extrudes.createInput(
                c_prof, adsk.fusion.FeatureOperations.CutFeatureOperation
            )
            c_in.setAllExtent(adsk.fusion.ExtentDirections.SymmetricExtentDirection)
            extrudes.add(c_in)
            c_sk.isVisible = False

        # ----------------------------------------------------
        # 4) 两端开槽：高 4.2，贯穿整个 Y 方向，形成 20mm 舌片
        #    在 XZ 平面上画槽，沿 Y 方向全切除
        # ----------------------------------------------------
        slot_sk = comp.sketches.add(comp.xZConstructionPlane)
        for x0, x1 in ((-0.1, prong), (L - prong, L + 0.1)):
            slot_sk.sketchCurves.sketchLines.addTwoPointRectangle(
                adsk.core.Point3D.create(x0, -cav_h / 2, 0),
                adsk.core.Point3D.create(x1, cav_h / 2, 0),
            )

        for i in range(slot_sk.profiles.count):
            slot_in = extrudes.createInput(
                slot_sk.profiles.item(i),
                adsk.fusion.FeatureOperations.CutFeatureOperation,
            )
            slot_in.setAllExtent(adsk.fusion.ExtentDirections.SymmetricExtentDirection)
            extrudes.add(slot_in)
        slot_sk.isVisible = False

        # ----------------------------------------------------
        # 5) 外观
        # ----------------------------------------------------
        try:
            lib = app.materialLibraries.itemByName('Fusion 360 Appearance Library')
            appr = lib.appearances.itemByName('Plastic - Matte (Black)')
            if appr:
                body.appearance = appr
        except Exception:
            pass

        ui.messageBox(
            '✅ 连接支架建模完成\n\n'
            '总长 95 mm，带筋主体 55 mm，两端各 20 mm\n'
            '主体 9.6 × 7.6 mm，6 条筋 12 × 10 × 2 mm\n'
            '双面 C 形：前后、上下对称，单侧腔深 3.0 mm\n'
            '窄口 2.0 mm，中央连接筋 1.6 mm\n'
            '端部开槽 4.2 × 20 mm\n\n'
            '圆角/倒角未加，可按需处理。'
        )

    except Exception:
        if ui:
            ui.messageBox('建模失败：\n{}'.format(traceback.format_exc()))
