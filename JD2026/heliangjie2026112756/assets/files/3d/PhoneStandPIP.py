# -*- coding: utf-8 -*-
"""
折叠旋转手机支架 (print-in-place) — Autodesk Fusion 360 参数化建模脚本

参考款: 底座约 84x86, 背板 60x80, 折叠约 2.6cm 厚, 展开约 10cm, 360 度旋转。

一次打印两件, 免组装:
  BASE  : 84x86x6 底座, 中间 Ø30x4 圆槽, 前面 16mm 走线槽
  STAND : Ø29.4 插销 + Ø38 法兰(坐在底座上表面 -> 360 度旋转)
          + 45° 支撑肋 + 8x8 方轴 + 60x80x4 背板(68°)
          背板底部为"钩子", 直接钩在方轴上 -> 可折叠; 打印时钩子搭在方轴上自重定位

打完后把 STAND 的插销放进 BASE 的槽里即可, 无需螺丝/胶水/工具。
"""

import adsk.core
import adsk.fusion
import traceback
import os
import json
import math
import time

HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.getcwd()
OUT_DIR = os.path.join(HERE, "out_pip")
LOG_PATH = os.path.join(OUT_DIR, "fusion_log.txt")
MM = 0.1


def log(msg):
    try:
        os.makedirs(OUT_DIR, exist_ok=True)
        with open(LOG_PATH, "a", encoding="utf-8") as f:
            f.write("[%s] %s\n" % (time.strftime("%H:%M:%S"), msg))
    except Exception:
        pass


P = dict(
    BW=84.0, BD=86.0, BT=6.0, BR=10.0,
    SOCK_D=28.0, SOCK_Y=55.0, SOCK_DEPTH=4.0,
    SLOT_W=16.0, SLOT_Y0=18.0, SLOT_Y1=38.0,
    SPIG_D=27.4, SPIG_H=4.0, FLANGE_D=34.0, FLANGE_H=3.0,
    GUSSET_Y=38.0, GUSSET_Y1=48.0,
    BAR_Y0=40.0, BAR_Y1=46.0, BAR_Z0=12.0, BAR_Z1=18.0,
    PLATE_W=60.0, PLATE_L=80.0, PLATE_T=3.0, ANG=68.0,
    HOOK_W=22.0, HOOK_D=10.0, HOOK_H=12.0, HOOK_GAP=16.0,
    CLEAR=0.4, STAND_DX=95.0,
)


def build(root):
    sketches = root.sketches
    extrudes = root.features.extrudeFeatures
    F = adsk.fusion.FeatureOperations

    def pt_yz(y, z):
        # YZ 平面: 局部 U -> 世界 -Z, 局部 V -> 世界 +Y
        return adsk.core.Point3D.create(-z * MM, y * MM, 0)

    def poly_yz(sketch, pts):
        lines = sketch.sketchCurves.sketchLines
        prev = pt_yz(*pts[0])
        first = prev
        for p in pts[1:]:
            cur = pt_yz(*p)
            lines.addByTwoPoints(prev, cur)
            prev = cur
        lines.addByTwoPoints(prev, first)

    def extrude_sym(prof, width, op):
        ei = extrudes.createInput(prof, op)
        ei.setSymmetricExtent(adsk.core.ValueInput.createByReal(width * MM), True)
        return extrudes.add(ei)

    # 支架专用 YZ 平面: 整体偏移 STAND_DX, 与底座并排, 互不粘连
    cp = root.constructionPlanes.createInput()
    cp.setByOffset(root.yZConstructionPlane, adsk.core.ValueInput.createByReal(P["STAND_DX"] * MM))
    pl_yz_stand = root.constructionPlanes.add(cp)

    def cyl(cx, cy, d, z0, z1, op, name=""):
        cp = root.constructionPlanes.createInput()
        cp.setByOffset(root.xYConstructionPlane, adsk.core.ValueInput.createByReal(z0 * MM))
        pl = root.constructionPlanes.add(cp)
        sk = sketches.add(pl)
        sk.sketchCurves.sketchCircles.addByCenterRadius(
            adsk.core.Point3D.create(cx * MM, cy * MM, 0), d / 2 * MM)
        ei = extrudes.createInput(sk.profiles.item(0), op)
        ei.setDistanceExtent(False, adsk.core.ValueInput.createByReal((z1 - z0) * MM))
        f = extrudes.add(ei)
        log("cyl %s d=%.1f z=%.1f..%.1f" % (name, d, z0, z1))
        return f

    # ---------------------------------------------------------- BASE
    sk = sketches.add(root.xYConstructionPlane)
    sk.sketchCurves.sketchLines.addTwoPointRectangle(
        adsk.core.Point3D.create(-P["BW"] / 2 * MM, 0, 0),
        adsk.core.Point3D.create(P["BW"] / 2 * MM, P["BD"] * MM, 0))
    ei = extrudes.createInput(sk.profiles.item(0), F.NewBodyFeatureOperation)
    ei.setDistanceExtent(False, adsk.core.ValueInput.createByReal(P["BT"] * MM))
    base = extrudes.add(ei).bodies.item(0)
    base.name = "Base"
    log("base plate")

    cyl(0, P["SOCK_Y"], P["SOCK_D"], P["BT"] - P["SOCK_DEPTH"], P["BT"] + 2, F.CutFeatureOperation, "socket")

    sk = sketches.add(root.xYConstructionPlane)
    sk.sketchCurves.sketchLines.addTwoPointRectangle(
        adsk.core.Point3D.create(-P["SLOT_W"] / 2 * MM, P["SLOT_Y0"] * MM, 0),
        adsk.core.Point3D.create(P["SLOT_W"] / 2 * MM, P["SLOT_Y1"] * MM, 0))
    ei = extrudes.createInput(sk.profiles.item(0), F.CutFeatureOperation)
    ei.setSymmetricExtent(adsk.core.ValueInput.createByReal((P["BT"] + 4) * MM), True)
    extrudes.add(ei)
    log("cable slot")

    try:
        coll = adsk.core.ObjectCollection.create()
        for e in base.edges:
            bb = e.boundingBox
            if abs(bb.minPoint.x - bb.maxPoint.x) < 1e-5 and abs(bb.minPoint.y - bb.maxPoint.y) < 1e-5 \
               and abs(abs(bb.minPoint.x) - P["BW"] / 2 * MM) < 1e-4:
                coll.add(e)
        fi = root.features.filletFeatures.createInput()
        fi.addConstantRadiusEdgeSet(coll, adsk.core.ValueInput.createByReal(P["BR"] * MM), True)
        root.features.filletFeatures.add(fi)
        log("base fillet ok (%d edges)" % coll.count)
    except Exception:
        log("base fillet FAILED: %s" % traceback.format_exc().splitlines()[-1])

    # ---------------------------------------------------------- STAND
    th = math.radians(P["ANG"])
    c, s = math.cos(th), math.sin(th)
    n = (-s, c)
    u = (c, s)

    cyl(P["STAND_DX"], P["SOCK_Y"], P["SPIG_D"], 0, P["SPIG_H"], F.NewBodyFeatureOperation, "spigot")
    stand = root.bRepBodies.item(root.bRepBodies.count - 1)
    stand.name = "Stand"
    cyl(P["STAND_DX"], P["SOCK_Y"], P["FLANGE_D"], P["SPIG_H"], P["SPIG_H"] + P["FLANGE_H"], F.JoinFeatureOperation, "flange")

    # 45 度支撑肋 + 方轴
    sk = sketches.add(pl_yz_stand)
    poly_yz(sk, [
        (P["GUSSET_Y"], P["FLANGE_H"]),
        (P["GUSSET_Y"], P["BAR_Z1"]),
        (P["BAR_Y1"], P["BAR_Z1"]),
        (P["BAR_Y1"], P["BAR_Z0"]),
        (P["GUSSET_Y1"] + (P["BAR_Z0"] - P["FLANGE_H"]), P["FLANGE_H"]),
    ])
    extrude_sym(sk.profiles.item(0), P["PLATE_W"], F.JoinFeatureOperation)
    log("bracket + bar")

    # 钩子 (U 形, 从后/上/下包住方轴, 前方开口)
    cl = P["CLEAR"]
    hx0, hx1 = P["BAR_Y0"] - 4.0, P["BAR_Y1"] + 4.0
    hz0, hz1 = P["BAR_Z0"] - 2.0, P["BAR_Z1"] + 1.5
    iy = P["BAR_Y1"] - cl
    iz0, iz1 = P["BAR_Z0"] + cl, P["BAR_Z1"] - cl
    sk = sketches.add(pl_yz_stand)
    poly_yz(sk, [
        (hx0, hz0), (hx1, hz0), (hx1, hz1), (hx0, hz1),
        (hx0, iz1), (iy, iz1), (iy, iz0), (hx0, iz0),
    ])
    extrude_sym(sk.profiles.item(0), P["PLATE_W"], F.JoinFeatureOperation)
    log("hook")

    # 钩子只保留两侧各 8mm (中间 44mm 切掉), 减小与方轴的粘接面积, 掰得开
    sk = sketches.add(pl_yz_stand)
    poly_yz(sk, [(hx0 - 1, hz0 - 1), (hx1 + 1, hz0 - 1), (hx1 + 1, hz1 - 0.5), (hx0 - 1, hz1 - 0.5)])
    ei = extrudes.createInput(sk.profiles.item(0), F.CutFeatureOperation)
    ei.setSymmetricExtent(adsk.core.ValueInput.createByReal((P["PLATE_W"] - 16.0) * MM), True)
    extrudes.add(ei)
    log("hook narrowed to 2 x 8mm")

    # 背板: 只与“钩子”顶部相连, 与方轴保留 0.4mm 间隙 -> 才是可动铰链
    pb = (hx1, hz1 - 0.5)
    top = (pb[0] + P["PLATE_L"] * u[0], pb[1] + P["PLATE_L"] * u[1])
    pbf = (pb[0] + P["PLATE_T"] * n[0], pb[1] + P["PLATE_T"] * n[1])
    topf = (top[0] + P["PLATE_T"] * n[0], top[1] + P["PLATE_T"] * n[1])
    sk = sketches.add(pl_yz_stand)
    poly_yz(sk, [pb, top, topf, pbf])
    extrude_sym(sk.profiles.item(0), P["PLATE_W"], F.JoinFeatureOperation)
    log("plate")

    # 前钩 (整条出, 再切中间缺口)
    a = pbf
    b = (a[0] + P["HOOK_D"] * n[0], a[1] + P["HOOK_D"] * n[1])
    cc = (b[0] + P["HOOK_H"] * u[0], b[1] + P["HOOK_H"] * u[1])
    d = (a[0] + P["HOOK_H"] * u[0], a[1] + P["HOOK_H"] * u[1])
    sk = sketches.add(pl_yz_stand)
    poly_yz(sk, [a, b, cc, d])
    extrude_sym(sk.profiles.item(0), P["PLATE_W"], F.JoinFeatureOperation)
    log("hook shelf")

    # 中间走线缺口: 只切掉钩子中段, 不碰背板
    cut = [
        (pbf[0] + 0.5 * n[0] - 1.0 * u[0], pbf[1] + 0.5 * n[1] - 1.0 * u[1]),
        (pbf[0] + (P["HOOK_D"] + 1.0) * n[0] - 1.0 * u[0], pbf[1] + (P["HOOK_D"] + 1.0) * n[1] - 1.0 * u[1]),
        (pbf[0] + (P["HOOK_D"] + 1.0) * n[0] + (P["HOOK_H"] + 1.0) * u[0],
         pbf[1] + (P["HOOK_D"] + 1.0) * n[1] + (P["HOOK_H"] + 1.0) * u[1]),
        (pbf[0] + 0.5 * n[0] + (P["HOOK_H"] + 1.0) * u[0], pbf[1] + 0.5 * n[1] + (P["HOOK_H"] + 1.0) * u[1]),
    ]
    sk2 = sketches.add(pl_yz_stand)
    poly_yz(sk2, cut)
    ei = extrudes.createInput(sk2.profiles.item(0), F.CutFeatureOperation)
    ei.setSymmetricExtent(adsk.core.ValueInput.createByReal(P["HOOK_GAP"] * MM), True)
    extrudes.add(ei)
    log("hook gap")

    # 3 个可掰断的定位脚: 打印时撑住背板, 打完后掰断即可折叠
    for tx in (-20.0, 0.0, 20.0):
        try:
            cp2 = root.constructionPlanes.createInput()
            cp2.setByOffset(root.yZConstructionPlane,
                            adsk.core.ValueInput.createByReal((P["STAND_DX"] + tx) * MM))
            pl2 = root.constructionPlanes.add(cp2)
            sk = sketches.add(pl2)
            poly_yz(sk, [(pb[0], P["BAR_Z1"] - 0.6), (pb[0] + 1.2, P["BAR_Z1"] - 0.6),
                         (pb[0] + 1.2, pb[1] + 0.6), (pb[0], pb[1] + 0.6)])
            ei = extrudes.createInput(sk.profiles.item(0), F.JoinFeatureOperation)
            ei.setSymmetricExtent(adsk.core.ValueInput.createByReal(1.2 * MM), True)
            extrudes.add(ei)
            log("tab at %.0f ok" % tx)
        except Exception:
            log("tab %.0f failed: %s" % (tx, traceback.format_exc().splitlines()[-1]))
    log("breakaway tabs done")

    return base, stand


def export_all(app, doc, root, base, stand):
    design = adsk.fusion.Design.cast(app.activeProduct)
    exp = design.exportManager
    os.makedirs(OUT_DIR, exist_ok=True)

    f3d = os.path.join(OUT_DIR, "phone_stand_pip.f3d")
    step = os.path.join(OUT_DIR, "phone_stand_pip.step")
    stl = os.path.join(OUT_DIR, "phone_stand_pip.stl")
    png = os.path.join(OUT_DIR, "phone_stand_pip.png")
    for f in (f3d, step, stl, png):
        try:
            if os.path.exists(f):
                os.remove(f)
        except Exception:
            pass

    try:
        exp.execute(exp.createFusionArchiveExportOptions(f3d, root))
        log("f3d ok")
    except Exception:
        log("f3d failed: %s" % traceback.format_exc().splitlines()[-1])
    try:
        exp.execute(exp.createSTEPExportOptions(step, root))
        log("step ok")
    except Exception:
        log("step failed: %s" % traceback.format_exc().splitlines()[-1])
    try:
        to = exp.createSTLExportOptions(root, stl)
        try:
            to.isBinary = True
        except Exception:
            pass
        try:
            to.meshRefinement = adsk.core.MeshRefinementTypes.HighFeaturePreset
        except Exception:
            pass
        exp.execute(to)
        log("stl ok")
    except Exception:
        log("stl failed: %s" % traceback.format_exc().splitlines()[-1])

    try:
        vp = app.activeViewport
        cam = vp.camera
        cam.isPerspective = True
        cam.eye = adsk.core.Point3D.create(-18.0, -22.0, 16.0)
        cam.target = adsk.core.Point3D.create(5.5, 4.5, 5.0)
        cam.upVector = adsk.core.Vector3D.create(0.0, 0.0, 1.0)
        vp.camera = cam
        vp.refresh()
        vp.fit()
        vp.saveAsImageFile(png, 1800, 1350)
        log("png ok")
    except Exception:
        log("png failed: %s" % traceback.format_exc().splitlines()[-1])

    try:
        info = {}
        for b in root.bRepBodies:
            bb = b.boundingBox
            info[b.name] = dict(
                size_mm=[round((bb.maxPoint.x - bb.minPoint.x) * 10, 2),
                         round((bb.maxPoint.y - bb.minPoint.y) * 10, 2),
                         round((bb.maxPoint.z - bb.minPoint.z) * 10, 2)],
                min_mm=[round(bb.minPoint.x * 10, 2), round(bb.minPoint.y * 10, 2), round(bb.minPoint.z * 10, 2)],
                volume_cm3=round(b.volume, 2),
                faces=b.faces.count,
                solid=b.isSolid,
            )
        with open(os.path.join(OUT_DIR, "summary.json"), "w", encoding="utf-8") as f:
            json.dump(dict(bodies=info, params=P), f, indent=2)
        log("SUMMARY " + json.dumps(info))
    except Exception:
        log("summary failed: %s" % traceback.format_exc().splitlines()[-1])


def main():
    app = adsk.core.Application.get()
    doc = app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
    design = adsk.fusion.Design.cast(app.activeProduct)
    root = design.rootComponent
    base, stand = build(root)
    log("bodies=%d base=%s stand=%s" % (root.bRepBodies.count, base.isSolid, stand.isSolid))
    export_all(app, doc, root, base, stand)
    log("DONE")


def run(context):
    log("=== run start %s ===" % adsk.core.Application.get().version)
    try:
        main()
    except Exception:
        log("FATAL: %s" % traceback.format_exc())


def stop(context):
    pass


if __name__ == "__main__":
    run(None)
