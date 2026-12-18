#!/usr/bin/env python3
"""ScanFold｜折页：夹桌式手机俯拍扫描支架的参数化模型。

运行：
    python hardware/build_models.py

依赖：
    pip install trimesh manifold3d shapely numpy

脚本在“装配坐标”里定义零件，并额外导出：
    hardware/stl/*.stl         已放到床面的打印姿态（z min = 0）
    hardware/renders/scanfold.glb  用于展示的装配体
    hardware/validation.json   几何/尺寸/床面检查结果

注意：这是一个数字样机。没有实物打印之前，不要把这里的几何验证当作
强度、手感或真实打印成功率已经验证。
"""

from __future__ import annotations

import json
import math
from pathlib import Path

import numpy as np
import trimesh
from trimesh.boolean import difference, union
from trimesh.creation import box, cylinder
from trimesh.transformations import rotation_matrix

ROOT = Path(__file__).resolve().parent
STL_DIR = ROOT / "stl"
RENDERS_DIR = ROOT / "renders"
STL_DIR.mkdir(parents=True, exist_ok=True)
RENDERS_DIR.mkdir(parents=True, exist_ok=True)

# ---------------------------------------------------------------------------
# 尺寸（毫米）。改这里，再重跑脚本，就是“参数化”。
# ---------------------------------------------------------------------------
CLEAR = 0.30                 # 单边配合间隙
BED = 180.0                  # Bambu Lab A1 mini 盘面
CLAMP_W = 60.0
CLAMP_D = 80.0
CLAMP_BACK_T = 12.0
CLAMP_ARM_T = 12.0
CLAMP_TOP_Z = 72.0
CLAMP_GAP = 48.0             # 上下夹臂之间的净空
CLAMP_SCREW_Y = 60.0
DESK_MIN, DESK_MAX = 15.0, 40.0
PAD_T = 7.0
M8_SCREW_LEN = 50.0

BASE_FLANGE_W = 56.0
BASE_FLANGE_D = 44.0
BASE_FLANGE_T = 6.0
BASE_TUBE_W = 44.0
BASE_TUBE_D = 34.0
BASE_TUBE_H = 30.0
BASE_Z0 = 72.0
BASE_FLANGE_TOP = 78.0
BASE_TOP = 108.0

COL_W, COL_D = 34.0, 24.0
COL_WALL = 3.0
COL_H = 140.0
COL_LOWER_Z0 = 78.0
COL_LOWER_Z1 = COL_LOWER_Z0 + COL_H       # 218
COL_UPPER_Z0 = COL_LOWER_Z1               # 218
COL_UPPER_Z1 = COL_UPPER_Z0 + COL_H       # 358
COL_SLEEVE_Z0 = COL_UPPER_Z0 - 30.0       # 188
COL_SLEEVE_Z1 = COL_UPPER_Z0 + 30.0       # 248

# 整个上部结构由立柱顶推导，避免改一个数字后别的零件没跟上。
HINGE_BASE_Z0 = COL_UPPER_Z1              # 358
HINGE_BASE_H = 10.0
HINGE_EAR_Z0 = HINGE_BASE_Z0 + HINGE_BASE_H  # 368
HINGE_EAR_H = 34.0
HINGE_EAR_Z1 = HINGE_EAR_Z0 + HINGE_EAR_H    # 402
HINGE_PIVOT_Z = HINGE_EAR_Z0 + 20.0          # 388
HINGE_EAR_T = 8.0
HINGE_OUTER_W = 46.4
HINGE_EAR_GAP = 30.4

ARM_W, ARM_H = 30.0, 18.0
ARM_WALL = 2.5
ARM_CENTER_Z = HINGE_PIVOT_Z
ARM_Z0 = ARM_CENTER_Z - ARM_H / 2.0          # 379
ARM_Z1 = ARM_CENTER_Z + ARM_H / 2.0          # 397
ARM1_Y0, ARM1_Y1 = 40.0, 150.0
ARM2_Y0, ARM2_Y1 = 150.0, 250.0
ARM_JOINT_Y0, ARM_JOINT_Y1 = 125.0, 175.0

BRIDGE_W, BRIDGE_D, BRIDGE_T = 160.0, 20.0, 12.0
BRIDGE_Y = 250.0
BRIDGE_Z0 = HINGE_PIVOT_Z - 26.0              # 362
BRIDGE_Z1 = BRIDGE_Z0 + BRIDGE_T              # 374
PHONE_TOP_Z = BRIDGE_Z0 - 6.0                 # 356
PHONE_BOTTOM_Z = PHONE_TOP_Z - 8.0            # 348
PHONE_LEN = 160.0
PHONE_W = 76.0
PHONE_T = 8.0
PHONE_MIN_W, PHONE_MAX_W = 65.0, 95.0
DESK_TOP_Z = 60.0
ASSEMBLY_DESK_T = 30.0
PAD_Z0 = DESK_TOP_Z - ASSEMBLY_DESK_T - PAD_T     # 23
KNOB_TOP_Z = PAD_Z0 - M8_SCREW_LEN                # -27

# 螺栓孔直径：M3 / M4 / M5 / M8 的 clearance
M3_CLEAR, M4_CLEAR, M5_CLEAR, M8_CLEAR = 3.4, 4.4, 5.4, 9.0


# ---------------------------------------------------------------------------
# 小工具
# ---------------------------------------------------------------------------
def bbox(x0, x1, y0, y1, z0, z1):
    """一个由两个角点定义的轴对齐长方体。"""
    return box([x1 - x0, y1 - y0, z1 - z0]).apply_translation(
        [(x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0]
    )


def cyl(radius, height, center, axis="z", sections=40):
    """圆柱。axis 表示圆柱轴。"""
    m = cylinder(radius=radius, height=height, sections=sections)
    if axis == "x":
        m.apply_transform(rotation_matrix(math.pi / 2.0, [0, 1, 0]))
    elif axis == "y":
        m.apply_transform(rotation_matrix(math.pi / 2.0, [1, 0, 0]))
    m.apply_translation(center)
    return m


def hex_cut(across_flats, depth, center, axis="z"):
    """六角螺母槽的切削体。across_flats 是对边距离。"""
    radius = across_flats / math.sqrt(3.0)
    return cyl(radius, depth, center, axis=axis, sections=6)


def join(parts):
    if len(parts) == 1:
        return parts[0]
    return union(parts, engine="manifold")


def cut(mesh, cutters):
    return difference([mesh] + list(cutters), engine="manifold")


def frustum(z0, w0, d0, z1, w1, d1, cx=0.0, cy=40.0):
    """矩形台：下底 w0×d0，上底 w1×d1。用于打印时不产生大悬垂的过渡。"""
    verts = np.array(
        [
            [cx - w0 / 2, cy - d0 / 2, z0],
            [cx + w0 / 2, cy - d0 / 2, z0],
            [cx + w0 / 2, cy + d0 / 2, z0],
            [cx - w0 / 2, cy + d0 / 2, z0],
            [cx - w1 / 2, cy - d1 / 2, z1],
            [cx + w1 / 2, cy - d1 / 2, z1],
            [cx + w1 / 2, cy + d1 / 2, z1],
            [cx - w1 / 2, cy + d1 / 2, z1],
        ]
    )
    faces = [
        [0, 2, 1],
        [0, 3, 2],
        [4, 5, 6],
        [4, 6, 7],
        [0, 1, 5],
        [0, 5, 4],
        [1, 2, 6],
        [1, 6, 5],
        [2, 3, 7],
        [2, 7, 6],
        [3, 0, 4],
        [3, 4, 7],
    ]
    m = trimesh.Trimesh(vertices=verts, faces=faces, process=True)
    # 不用 fix_normals()：它依赖 scipy 的连通分量。这里只需保证外法向。
    if m.volume < 0:
        m.invert()
    return m


def orient_and_bed(mesh, rotate=None, flip_socket=False, center_xy=False):
    """把零件放到打印姿态，并让 z_min=0。"""
    m = mesh.copy()
    if rotate is not None:
        angle, axis = rotate
        m.apply_transform(rotation_matrix(angle, axis))
    if flip_socket:
        m.apply_transform(rotation_matrix(math.pi, [1, 0, 0]))
    zmin = m.bounds[0][2]
    m.apply_translation([0, 0, -zmin])
    if center_xy:
        b = m.bounds
        m.apply_translation([-(b[0][0] + b[1][0]) / 2.0, -(b[0][1] + b[1][1]) / 2.0, 0])
    return m


# ---------------------------------------------------------------------------
# 1. 夹桌 C 形夹
# ---------------------------------------------------------------------------
def make_clamp_body():
    back = bbox(-CLAMP_W / 2, CLAMP_W / 2, -CLAMP_BACK_T, 0, 0, CLAMP_TOP_Z)
    top = bbox(-CLAMP_W / 2, CLAMP_W / 2, 0, CLAMP_D, CLAMP_TOP_Z - CLAMP_ARM_T, CLAMP_TOP_Z)
    bottom = bbox(-CLAMP_W / 2, CLAMP_W / 2, 0, CLAMP_D, 0, CLAMP_ARM_T)
    m = join([back, top, bottom])

    cutters = []
    # M8 螺杆：从下方穿过下夹臂，螺母在下夹臂上表面内的六角槽里
    cutters.append(cyl(M8_CLEAR / 2.0, 80, [0, CLAMP_SCREW_Y, 18], "z"))
    cutters.append(hex_cut(13.8, 7.2, [0, CLAMP_SCREW_Y, 8.4], "z"))
    # 底座法兰的 4 颗 M3：从上方穿入，螺母藏在上夹臂下表面的六角槽中
    for x in (-24.0, 24.0):
        for y in (20.0, 60.0):
            cutters.append(cyl(M3_CLEAR / 2.0, 22, [x, y, 66], "z"))
            cutters.append(hex_cut(5.8, 3.4, [x, y, 61.5], "z"))
    m = cut(m, cutters)
    return m


# ---------------------------------------------------------------------------
# 2. 底座（法兰 + 立柱插座）
# ---------------------------------------------------------------------------
def make_base_block():
    flange = bbox(-BASE_FLANGE_W / 2, BASE_FLANGE_W / 2,
                  -BASE_FLANGE_D / 2, BASE_FLANGE_D / 2,
                  BASE_Z0, BASE_FLANGE_TOP)
    flange.apply_translation([0, 40, 0])
    tube = bbox(-BASE_TUBE_W / 2, BASE_TUBE_W / 2,
                -BASE_TUBE_D / 2, BASE_TUBE_D / 2,
                77, BASE_TOP)
    tube.apply_translation([0, 40, 0])
    m = join([flange, tube])

    cutters = [
        # 立柱插座：34×24 的柱，单边 0.3 间隙
        bbox(-17.3, 17.3, 27.7, 52.3, 78, 112),
    ]
    for x in (-24.0, 24.0):
        for y in (20.0, 60.0):
            cutters.append(cyl(M3_CLEAR / 2.0, 14, [x, y, 75], "z"))
    for z in (88.0, 100.0):
        cutters.append(cyl(M3_CLEAR / 2.0, 40, [0, 40, z], "y"))
    return cut(m, cutters)


# ---------------------------------------------------------------------------
# 3. 立柱：两段 140 mm 方管 + 中空接头
# ---------------------------------------------------------------------------
def make_column(z0):
    outer = bbox(-COL_W / 2, COL_W / 2, 40 - COL_D / 2, 40 + COL_D / 2, z0, z0 + COL_H)
    inner = bbox(-(COL_W / 2 - COL_WALL), COL_W / 2 - COL_WALL,
                 40 - (COL_D / 2 - COL_WALL), 40 + (COL_D / 2 - COL_WALL),
                 z0 - 1, z0 + COL_H + 1)
    m = cut(outer, [inner])
    return m


def add_column_holes(mesh, zs):
    cutters = [cyl(M3_CLEAR / 2.0, 40, [0, 40, z], "y") for z in zs]
    return cut(mesh, cutters)


def make_column_lower():
    return add_column_holes(make_column(COL_LOWER_Z0), (88.0, 100.0, COL_LOWER_Z1 - 18.0))


def make_column_upper():
    return add_column_holes(
        make_column(COL_UPPER_Z0),
        (COL_UPPER_Z0 + 18.0, HINGE_BASE_Z0 - 18.0, HINGE_BASE_Z0 - 8.0),
    )


def make_column_joint():
    m = bbox(-13.7, 13.7, 40 - 8.7, 40 + 8.7, COL_SLEEVE_Z0, COL_SLEEVE_Z1)
    return cut(
        m,
        [cyl(M3_CLEAR / 2.0, 40, [0, 40, z], "y")
         for z in (COL_LOWER_Z1 - 18.0, COL_UPPER_Z0 + 18.0)],
    )


# ---------------------------------------------------------------------------
# 4. 顶部铰链座
# ---------------------------------------------------------------------------
def make_hinge_head():
    # 插入上段立柱内部的插头
    spigot = bbox(-13.7, 13.7, 40 - 8.7, 40 + 8.7, HINGE_BASE_Z0 - 30.0, HINGE_BASE_Z0 + 5.0)
    # 从 27.4×17.4 张开到 46.4×34 的过渡块，避免大悬垂
    taper = frustum(
        HINGE_BASE_Z0, 27.4, 17.4,
        HINGE_EAR_Z0, HINGE_OUTER_W, 34,
        cx=0, cy=40,
    )
    ears = []
    x_inner = HINGE_EAR_GAP / 2.0
    x_outer = HINGE_OUTER_W / 2.0
    ears.append(bbox(-x_outer, -x_inner, 28, 52, HINGE_EAR_Z0 - 1, HINGE_EAR_Z1))
    ears.append(bbox(x_inner, x_outer, 28, 52, HINGE_EAR_Z0 - 1, HINGE_EAR_Z1))
    m = join([spigot, taper] + ears)
    cutters = [
        cyl(M3_CLEAR / 2.0, 40, [0, 40, z], "y")
        for z in (HINGE_BASE_Z0 - 18.0, HINGE_BASE_Z0 - 8.0)
    ]
    cutters.append(cyl(M5_CLEAR / 2.0, 60, [0, 40, HINGE_PIVOT_Z], "x"))
    return cut(m, cutters)


# ---------------------------------------------------------------------------
# 5. 悬臂：两段 30×18 方管 + 中空接头
# ---------------------------------------------------------------------------
def make_arm1():
    beam = bbox(-ARM_W / 2, ARM_W / 2, ARM1_Y0, ARM1_Y1, ARM_Z0, ARM_Z1)
    eye = bbox(-ARM_W / 2, ARM_W / 2, 25, 55, ARM_Z0, ARM_Z1)
    m = join([beam, eye])
    cavity = bbox(-(ARM_W / 2 - ARM_WALL), ARM_W / 2 - ARM_WALL,
                  55, ARM1_Y1,
                  ARM_Z0 + ARM_WALL, ARM_Z1 - ARM_WALL)
    m = cut(m, [cavity])
    cutters = [
        cyl(M5_CLEAR / 2.0, 50, [0, 40, HINGE_PIVOT_Z], "x"),
        cyl(M3_CLEAR / 2.0, 50, [0, 137.5, HINGE_PIVOT_Z], "x"),
    ]
    return cut(m, cutters)


def make_arm2():
    beam = bbox(-ARM_W / 2, ARM_W / 2, ARM2_Y0, ARM2_Y1, ARM_Z0, ARM_Z1)
    end_block = bbox(-ARM_W / 2, ARM_W / 2, 240, 260, ARM_Z0, ARM_Z1)
    m = join([beam, end_block])
    cavity = bbox(-(ARM_W / 2 - ARM_WALL), ARM_W / 2 - ARM_WALL,
                  150, 240,
                  ARM_Z0 + ARM_WALL, ARM_Z1 - ARM_WALL)
    m = cut(m, [cavity])
    cutters = [
        # 给桥的矩形凸台留 0.3 间隙的插座
        bbox(-10.3, 10.3, 243.7, 256.3, ARM_Z0 - 0.5, ARM_Z0 + 10.0),
        # M4 从臂的上表面穿到底座桥
        cyl(M4_CLEAR / 2.0, 14, [0, BRIDGE_Y, ARM_Z1 - 4.0], "z"),
        # 与第一段臂接头
        cyl(M3_CLEAR / 2.0, 50, [0, 162.5, HINGE_PIVOT_Z], "x"),
    ]
    return cut(m, cutters)


def make_arm_joint():
    m = bbox(-12.2, 12.2, ARM_JOINT_Y0, ARM_JOINT_Y1, ARM_CENTER_Z - 6.2, ARM_CENTER_Z + 6.2)
    return cut(m, [cyl(M3_CLEAR / 2.0, 20, [0, y, HINGE_PIVOT_Z], "x")
                   for y in (137.5, 162.5)])


# ---------------------------------------------------------------------------
# 6. 手机桥 + 可滑动侧轨
# ---------------------------------------------------------------------------
def make_phone_bridge():
    bridge = bbox(-BRIDGE_W / 2, BRIDGE_W / 2, BRIDGE_Y - BRIDGE_D / 2,
                  BRIDGE_Y + BRIDGE_D / 2, BRIDGE_Z0, BRIDGE_Z1)
    boss = bbox(-10, 10, BRIDGE_Y - 6, BRIDGE_Y + 6, BRIDGE_Z1 - 1, ARM_Z0 + 10)
    m = join([bridge, boss])
    cutters = [
        # 左右各一条 40 mm 的长槽，侧轨在其中滑动
        bbox(-60, -20, 246, 254, BRIDGE_Z0 - 1, BRIDGE_Z1 + 1),
        bbox(20, 60, 246, 254, BRIDGE_Z0 - 1, BRIDGE_Z1 + 1),
        # M4 从手臂端部穿过这整块桥
        cyl(M4_CLEAR / 2.0, 50, [0, BRIDGE_Y, (BRIDGE_Z0 + ARM_Z1) / 2.0], "z"),
    ]
    return cut(m, cutters)


def make_phone_rail(sign):
    center = sign * 40.0
    x0, x1 = sorted([center - 2.0, center + 2.0])
    side = bbox(x0, x1, 245, 365, PHONE_BOTTOM_Z, BRIDGE_Z0)
    if sign > 0:
        lip = bbox(center - 10.0, center - 2.0, 245, 365,
                   PHONE_BOTTOM_Z - 6.0, PHONE_BOTTOM_Z)
    else:
        lip = bbox(center + 2.0, center + 10.0, 245, 365,
                   PHONE_BOTTOM_Z - 6.0, PHONE_BOTTOM_Z)
    tab = bbox(center - 7.0, center + 7.0, 245, 255, PHONE_TOP_Z + 1.0, BRIDGE_Z0)
    m = join([side, lip, tab])
    # 锁紧螺母槽：从 tab 底面往上开，避开手机顶边 1 mm
    return cut(
        m,
        [
            cyl(M3_CLEAR / 2.0, 12, [center, 250, PHONE_TOP_Z + 3.0], "z"),
            hex_cut(5.8, 3.4, [center, 250, PHONE_TOP_Z + 2.6], "z"),
        ],
    )


# ---------------------------------------------------------------------------
# 7. 压脚 + 旋钮
# ---------------------------------------------------------------------------
def make_clamp_pad():
    # 局部坐标：底面 z=0；装配时放到桌板下面。
    m = cylinder(radius=16, height=PAD_T, sections=64)
    m.apply_translation([0, 0, PAD_T / 2.0])
    # 上表面一道浅圆槽，让螺杆端面自己找中心
    groove = cylinder(radius=8, height=2.0, sections=48)
    groove.apply_translation([0, 0, PAD_T - 0.5])
    m = cut(m, [groove])
    m.apply_translation([0, CLAMP_SCREW_Y, PAD_Z0])
    return m


def make_clamp_knob():
    # 星形手拧旋钮：中心圆柱 + 6 个瓣；局部坐标下顶面 z=0，向下 18 mm。
    parts = [cylinder(radius=16, height=18, sections=48)]
    for i in range(6):
        a = i * math.pi / 3.0
        lobe = cylinder(radius=7, height=18, sections=24)
        lobe.apply_translation([15 * math.cos(a), 15 * math.sin(a), 0])
        parts.append(lobe)
    m = join(parts)
    m.apply_translation([0, 0, -9.0])
    # 六角槽从顶面 z=0 向下，用来套住 M8 螺栓头。
    m = cut(m, [hex_cut(14.2, 7.5, [0, 0, -3.75], "z")])
    m.apply_translation([0, CLAMP_SCREW_Y, KNOB_TOP_Z])
    return m


# ---------------------------------------------------------------------------
# 组装与导出
# ---------------------------------------------------------------------------
def build_parts():
    parts = {
        "clamp_body": make_clamp_body(),
        "base_block": make_base_block(),
        "column_lower": make_column_lower(),
        "column_upper": make_column_upper(),
        "column_joint": make_column_joint(),
        "hinge_head": make_hinge_head(),
        "arm_1": make_arm1(),
        "arm_2": make_arm2(),
        "arm_joint": make_arm_joint(),
        "phone_bridge": make_phone_bridge(),
        "phone_rail_L": make_phone_rail(-1),
        "phone_rail_R": make_phone_rail(1),
        "clamp_pad": make_clamp_pad(),
        "clamp_knob": make_clamp_knob(),
    }
    return parts


def add_phone_and_desk(scene):
    """仅用于视觉检查的参考物，不进入 STL。"""
    phone = trimesh.creation.box([PHONE_W, PHONE_LEN, PHONE_T])
    phone.apply_translation([0, 250 + PHONE_LEN / 2.0, PHONE_BOTTOM_Z + PHONE_T / 2.0])
    desk = trimesh.creation.box([300, 450, 30])
    desk.apply_translation([0, 225, 45])
    page = trimesh.creation.box([210, 297, 0.3])
    page.apply_translation([0, 250, 60.15])
    scene.add_geometry(phone, node_name="PHONE_REFERENCE", geom_name="phone")
    scene.add_geometry(desk, node_name="DESK_REFERENCE", geom_name="desk")
    scene.add_geometry(page, node_name="PAGE_REFERENCE", geom_name="page")
    # 仅用于展示的 M8 螺杆。没有螺纹细节，但能看清旋钮、压脚和桌面的关系。
    shank = cylinder(radius=4.0, height=M8_SCREW_LEN, sections=32)
    shank.apply_translation([0, CLAMP_SCREW_Y, PAD_Z0 - M8_SCREW_LEN / 2.0])
    head = cylinder(radius=6.5, height=5.5, sections=32)
    head.apply_translation([0, CLAMP_SCREW_Y, KNOB_TOP_Z - 2.75])
    scene.add_geometry(join([shank, head]), node_name="M8_SCREW_REFERENCE", geom_name="clamp_screw")


def print_pose(name, mesh):
    """每个零件的推荐打印姿态。返回 (mesh, note)。"""
    if name == "clamp_body":
        # 侧躺：原 x 方向变成竖直方向，C 形截面落在床面
        return orient_and_bed(mesh, rotate=(math.pi / 2.0, [0, 1, 0]), center_xy=True), "侧躺，C 形开口朝上"
    if name == "arm_2":
        # 翻面，让原先朝下的插座朝上，避免内部悬空
        return orient_and_bed(mesh, flip_socket=True, center_xy=True), "翻面，插座朝上"
    if name == "clamp_knob":
        return orient_and_bed(mesh, flip_socket=True, center_xy=True), "翻面，六角槽朝上"
    return orient_and_bed(mesh, center_xy=True), "直放，底面朝下"


def main():
    assembly = build_parts()

    # 导出打印姿态 STL
    print_parts = {}
    notes = {}
    for name, mesh in assembly.items():
        p, note = print_pose(name, mesh)
        p.export(STL_DIR / f"{name}.stl")
        print_parts[name] = p
        notes[name] = note

    # 导出装配体，供渲染/检查
    scene = trimesh.Scene()
    for name, mesh in assembly.items():
        scene.add_geometry(mesh, node_name=name, geom_name=name)
    add_phone_and_desk(scene)
    scene.export(RENDERS_DIR / "scanfold.glb")

    # 检查表
    rows = []
    for name, mesh in assembly.items():
        p = print_parts[name]
        b = p.bounds
        dims = b[1] - b[0]
        rows.append(
            {
                "part": name,
                "watertight": bool(p.is_watertight),
                "is_volume": bool(p.is_volume),
                "volume_cm3": round(float(p.volume) / 1000.0, 2),
                "print_bounds_mm": [round(float(x), 1) for x in dims],
                "z_min_mm": round(float(b[0][2]), 3),
                "fits_bed_180": bool(all(float(x) <= BED for x in dims)),
                "orientation": notes[name],
                "triangles": int(len(p.faces)),
            }
        )

    # 关键配合与视野
    camera_height = PHONE_BOTTOM_Z - DESK_TOP_Z
    fov_vertical = math.radians(60.0)
    fov_horizontal = math.radians(45.0)
    coverage_vertical = 2 * camera_height * math.tan(fov_vertical / 2)
    coverage_horizontal = 2 * camera_height * math.tan(fov_horizontal / 2)
    validation = {
        "project": "ScanFold / 折页",
        "units": "mm",
        "printer_reference": "Bambu Lab A1 mini / 180×180×180",
        "physical_print_done": False,
        "notes": [
            "这里的 watertight / volume / bounds 是网格几何检查，不是实物打印测试。",
            "尺寸适配按 0.3 mm 单边间隙估算；实际以打印机和材料为准。",
            "手机视野按 1× 主摄、60°(竖)/45°(横) 的保守视场估算。",
        ],
        "key_dimensions": {
            "clamp_gap_mm": CLAMP_GAP,
            "max_desk_with_pad_mm": CLAMP_GAP - PAD_T,
            "phone_width_range_mm": [PHONE_MIN_W, PHONE_MAX_W],
            "camera_height_mm": camera_height,
            "arm_reach_mm": BRIDGE_Y - 40.0,
            "bridge_width_mm": BRIDGE_W,
            "column_height_mm": COL_UPPER_Z1 - COL_LOWER_Z0,
            "total_height_mm": HINGE_EAR_Z1,
        },
        "fov_check": {
            "assumption": "1× 主摄，FOV 60°(竖) × 45°(横)，手机竖装",
            "camera_height_mm": camera_height,
            "coverage_mm": [round(coverage_horizontal, 1), round(coverage_vertical, 1)],
            "a4_mm": [210.0, 297.0],
            "covers_a4": bool(coverage_horizontal >= 210 and coverage_vertical >= 297),
        },
        "parts": rows,
        "total_print_volume_cm3": round(sum(r["volume_cm3"] for r in rows), 2),
        "estimated_solid_pla_g": round(sum(r["volume_cm3"] for r in rows) * 1.24, 1),
    }
    (ROOT / "validation.json").write_text(
        json.dumps(validation, ensure_ascii=False, indent=2), encoding="utf-8"
    )

    print("ScanFold parts:", len(rows))
    for r in rows:
        print(
            f"{r['part']:14s}  watertight={r['watertight']}  "
            f"vol={r['volume_cm3']:7.2f} cm3  "
            f"dims={r['print_bounds_mm']}  fit={r['fits_bed_180']}"
        )
    bad = [r["part"] for r in rows if not r["watertight"] or not r["fits_bed_180"]]
    print("BAD:", bad or "none")
    print("FOV coverage:", round(coverage_horizontal, 1), "×", round(coverage_vertical, 1), "mm")
    print("Validation:", ROOT / "validation.json")


if __name__ == "__main__":
    main()
