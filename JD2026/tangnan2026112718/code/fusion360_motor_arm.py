import adsk.core, adsk.fusion, traceback

def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        design = app.activeProduct
        
        if design is None:
            ui.messageBox('请先新建或打开一个可编辑的设计文件！')
            return
            
        rootComp = design.rootComponent

        # ==========================================
        # 参数区（如需修改尺寸，改这里即可）
        # ==========================================
        # --- 底座参数 ---
        base_size = 60.0          # 底座外框大小 60x60mm
        base_th = 5.0             # 底座厚度 5mm
        hole_d = 40.2             # 电机凸盘穿孔直径 (39.8 + 0.4公差)
        screw_dist = 31.0         # 电机安装孔距 (NEMA17标准31x31)
        screw_d = 3.2             # M3电机安装孔
        
        # --- 摆臂参数 ---
        hub_hole_d = 15.0         # 中心孔直径 (齿轮大边14.4 + 公差)
        hub_outer_r = 13.0        # 摆臂根部圆盘半径 (直径26)
        arm_length = 45.0         # 摆臂总长 (根据开关距离可改)
        arm_width = 12.0          # 摆臂臂宽
        arm_th = 6.0              # 摆臂厚度
        slit_width = 1.5          # 夹紧缝隙宽度
        ear_screw_d = 3.2         # M3夹紧螺丝孔直径
        
        # 摆臂平移距离 (画在底座的右侧)
        cx = 80.0                 # 摆臂中心的 X 坐标
        cy = 0.0                  # 摆臂中心的 Y 坐标
        # ==========================================

        extFeats = rootComp.features.extrudeFeatures

        # --- 1. 创建底座 ---
        sk_base = rootComp.sketches.add(rootComp.xYConstructionPlane)
        # 外围方框
        sk_base.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(-base_size/2, -base_size/2, 0),
            adsk.core.Point3D.create(base_size/2, base_size/2, 0))
        # 中心大孔
        sk_base.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(0,0,0), hole_d/2)
        # 四角螺丝孔
        sk_base.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(-screw_dist/2, -screw_dist/2, 0), screw_d/2)
        sk_base.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(-screw_dist/2, screw_dist/2, 0), screw_d/2)
        sk_base.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(screw_dist/2, -screw_dist/2, 0), screw_d/2)
        sk_base.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(screw_dist/2, screw_dist/2, 0), screw_d/2)

        # 将底座草图的所有轮廓全部打包拉伸（最稳妥的做法，Fusion会自动处理中间的空洞）
        coll_base = adsk.core.ObjectCollection.create()
        for p in sk_base.profiles:
            coll_base.add(p)
        
        extIn_base = extFeats.createInput(coll_base, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
        extIn_base.setDistanceExtent(False, adsk.core.ValueInput.createByReal(base_th))
        baseBody = extFeats.add(extIn_base).bodies.item(0)
        baseBody.name = "底座"


        # --- 2. 创建摆臂主体 ---
        sk_arm = rootComp.sketches.add(rootComp.xYConstructionPlane)
        # 根部大圆
        sk_arm.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(cx, cy, 0), hub_outer_r)
        # 长条手臂
        sk_arm.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(cx - arm_width/2, cy, 0),
            adsk.core.Point3D.create(cx + arm_width/2, cy + arm_length, 0))
        # 按压头
        sk_arm.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(cx, cy + arm_length, 0), 5.0)
        # 夹紧耳朵
        sk_arm.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(cx - 6.5, cy - hub_outer_r, 0), 
            adsk.core.Point3D.create(cx - 0.75, cy - hub_outer_r - 8, 0))
        sk_arm.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(cx + 0.75, cy - hub_outer_r, 0), 
            adsk.core.Point3D.create(cx + 6.5, cy - hub_outer_r - 8, 0))

        # 将摆臂草图的轮廓打包拉伸（重叠的部分会自动融合为一个实体）
        coll_arm = adsk.core.ObjectCollection.create()
        for p in sk_arm.profiles:
            coll_arm.add(p)

        extIn_arm = extFeats.createInput(coll_arm, adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
        extIn_arm.setDistanceExtent(False, adsk.core.ValueInput.createByReal(arm_th))
        armBody = extFeats.add(extIn_arm).bodies.item(0)
        armBody.name = "摆臂"


        # --- 3. 摆臂打孔 (切除) ---
        sk_cut = rootComp.sketches.add(rootComp.xYConstructionPlane)
        # 中心齿轮孔
        sk_cut.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(cx, cy, 0), hub_hole_d/2)
        # 夹紧螺丝孔
        sk_cut.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(cx - 4.25, cy - hub_outer_r - 4, 0), ear_screw_d/2)
        sk_cut.sketchCurves.sketchCircles.addByCenterRadius(adsk.core.Point3D.create(cx + 4.25, cy - hub_outer_r - 4, 0), ear_screw_d/2)
        # 夹紧缝隙
        sk_cut.sketchCurves.sketchLines.addTwoPointRectangle(
            adsk.core.Point3D.create(cx - slit_width/2, cy - hub_outer_r - 10, 0),
            adsk.core.Point3D.create(cx + slit_width/2, cy + 5, 0))
            
        # 打包切除的轮廓
        coll_cut = adsk.core.ObjectCollection.create()
        for p in sk_cut.profiles:
            coll_cut.add(p)
            
        # 切除深度略大于实体厚度，确保完全贯穿
        extIn_cut = extFeats.createInput(coll_cut, adsk.fusion.FeatureOperations.CutFeatureOperation)
        extIn_cut.setDistanceExtent(False, adsk.core.ValueInput.createByReal(arm_th + 1.0))
        extFeats.add(extIn_cut)
            
        # --- 4. 清理多余草图 ---
        try:
            sk_cut.deleteMe()
            sk_arm.deleteMe()
            sk_base.deleteMe()
        except:
            pass

        ui.messageBox('生成成功！\n\n左侧为底座，右侧为摆臂（已自动打孔）。\n全平铺结构，无悬空，可直接导出STL打印！')

    except Exception as e:
        if ui:
            ui.messageBox('Failed:\n{}'.format(traceback.format_exc()))