#!/usr/bin/env python3
"""为网站生成 ScanFold 的数字样机图。

这些是软件渲染，不是实物照片。网站图注必须保留“数字渲染”说明。
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

import cv2
import numpy as np
import trimesh
from PIL import Image, ImageDraw, ImageFilter
from trimesh.creation import box, cylinder

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build_models as bm  # noqa: E402

OUT = HERE / "renders"
OUT.mkdir(parents=True, exist_ok=True)
PAGE_TEXTURE = HERE.parent / "software" / "samples" / "output" / "01-straight_scan.jpg"

# 颜色是“数字样机的配色示意”，不是实拍材料色。
PLASTIC = (226, 220, 207)
PLASTIC_DARK = (192, 186, 173)
PHONE = (30, 31, 30)
SCREEN = (27, 43, 48)
DESK = (76, 59, 43)
METAL = (148, 147, 140)
PAGE = (247, 243, 233)

SS = 2  # 超采样倍数


def normalize(v):
    v = np.asarray(v, dtype=np.float64)
    n = np.linalg.norm(v)
    return v / n if n else v


def camera_axes(az_deg: float, el_deg: float):
    """相机在 +x,+y,+z 一侧，看向目标；返回 right/up_cam/forward/dir。"""
    az, el = math.radians(az_deg), math.radians(el_deg)
    # 从目标指向相机的方向
    direction = np.array([math.sin(az) * math.cos(el),
                          math.cos(az) * math.cos(el),
                          math.sin(el)])
    forward = -direction
    right = normalize(np.cross(forward, np.array([0.0, 0.0, 1.0])))
    up_cam = normalize(np.cross(right, forward))
    return right, up_cam, forward, direction


class View:
    def __init__(self, az, el, target, size, zoom=1.0, margin=0.90):
        self.az, self.el = az, el
        self.target = np.asarray(target, dtype=np.float64)
        self.size = size
        self.zoom = zoom
        self.margin = margin
        self.right, self.up, self.forward, self.direction = camera_axes(az, el)

    def basis(self, pts):
        pts = np.asarray(pts, dtype=np.float64)
        return (pts @ self.right, pts @ self.up, pts @ self.forward)


def render(objects, out_path: Path, view: View, bg_top=(248, 244, 234),
           bg_bottom=(232, 225, 211), underlay=None, page_quad=None,
           floor_z=None, shadow=True, page_texture=None):
    """objects: [(mesh, rgb)], underlay: same, page_quad: 4 个世界坐标点。

    page_quad 顺序为 TL,TR,BR,BL；会在 underlay 之后、产品之前贴上纸张照片。
    floor_z 不为空时，在物体之前投一个很轻的地面阴影。
    """
    w, h = view.size
    W, H = w * SS, h * SS

    # 背景：柔和的竖向渐变 + 轻微暗角
    top = np.array(bg_top, dtype=np.float32)
    bottom = np.array(bg_bottom, dtype=np.float32)
    yy = np.linspace(0, 1, H, dtype=np.float32)[:, None]
    bg = top[None, None, :] * (1 - yy[..., None]) + bottom[None, None, :] * yy[..., None]
    bg = np.repeat(bg, W, axis=1)
    # 纸面般的轻微颗粒
    rng = np.random.default_rng(11)
    bg += rng.normal(0, 1.4, bg.shape)
    bg = np.clip(bg, 0, 255).astype(np.uint8)
    image = Image.fromarray(bg, "RGB").convert("RGBA")

    # 视野自适应
    all_meshes = [m for m, _ in objects]
    if underlay:
        all_meshes = [m for m, _ in underlay] + all_meshes
    all_pts = np.vstack([m.vertices for m in all_meshes])
    X, Y, _ = view.basis(all_pts)
    x0, x1, y0, y1 = X.min(), X.max(), Y.min(), Y.max()
    # 让构图围绕 view.target，而不是自动把物体居中
    tx, ty, _ = view.basis([view.target])
    tx, ty = float(tx[0]), float(ty[0])
    half_w = max(abs(x0 - tx), abs(x1 - tx)) * 1.08
    half_h = max(abs(y0 - ty), abs(y1 - ty)) * 1.08
    scale = min(W * view.margin / (2 * half_w), H * view.margin / (2 * half_h)) * view.zoom

    def project(points):
        X, Y, _ = view.basis(points)
        px = (X - tx) * scale + W / 2.0
        py = H / 2.0 - (Y - ty) * scale
        return np.stack([px, py], axis=1)

    def draw_faces_painters(obj_list):
        """简单的画家算法，只给桌板这种凸物体使用。"""
        faces_data = []
        for mesh, color in obj_list:
            verts = np.asarray(mesh.vertices, dtype=np.float64)
            normals = np.asarray(mesh.face_normals, dtype=np.float64)
            centers = verts[mesh.faces].mean(axis=1)
            _, _, depth = view.basis(centers)
            facing = normals @ view.direction
            keep = (facing > -0.015)
            normals = np.where((facing < 0)[:, None], -normals, normals)
            light1 = normalize([-0.42, 0.58, 0.90])
            light2 = normalize([0.75, 0.10, 0.55])
            d1 = np.clip(normals @ light1, 0, 1)
            d2 = np.clip(normals @ light2, 0, 1)
            shade = 0.62 + 0.32 * d1 + 0.06 * d2
            base = np.array(color, dtype=np.float64)
            colors = np.clip(base[None, :] * shade[:, None], 0, 255).astype(np.uint8)
            for i in np.where(keep)[0]:
                tri = verts[mesh.faces[i]]
                p = project(tri)
                faces_data.append((float(depth[i]), p, tuple(int(c) for c in colors[i])))
        faces_data.sort(key=lambda t: t[0], reverse=True)
        draw = ImageDraw.Draw(image)
        for _, p, color in faces_data:
            pts = [tuple(map(float, q)) for q in p]
            draw.polygon(pts, fill=color, outline=color)

    def draw_faces_zbuffer(obj_list):
        """真正的深度缓冲：薄壁、空腔和贴合面不会穿帮。"""
        nonlocal image
        arr = np.asarray(image.convert("RGB"), dtype=np.float32).copy()
        zbuf = np.full((H, W), np.inf, dtype=np.float32)
        light1 = normalize([-0.42, 0.58, 0.90])
        light2 = normalize([0.75, 0.10, 0.55])
        for mesh, color in obj_list:
            verts = np.asarray(mesh.vertices, dtype=np.float64)
            normals = np.asarray(mesh.face_normals, dtype=np.float64)
            facing = normals @ view.direction
            # 不做背面剔除：网格个别面的朝向不可靠，交给深度缓冲去遮挡。
            normals = np.where((facing < 0)[:, None], -normals, normals)
            keep = np.ones(len(mesh.faces), dtype=bool)
            X, Y, depth = view.basis(verts)
            sx = (X - tx) * scale + W / 2.0
            sy = H / 2.0 - (Y - ty) * scale
            shade = 0.62 + 0.32 * np.clip(normals @ light1, 0, 1) + 0.06 * np.clip(normals @ light2, 0, 1)
            base = np.array(color, dtype=np.float32)
            colors = np.clip(base[None, :] * shade[:, None], 0, 255)
            for fi in np.where(keep)[0]:
                idx = mesh.faces[fi]
                px, py = sx[idx], sy[idx]
                d = depth[idx]
                minx = max(int(math.floor(px.min())), 0)
                maxx = min(int(math.ceil(px.max())), W - 1)
                miny = max(int(math.floor(py.min())), 0)
                maxy = min(int(math.ceil(py.max())), H - 1)
                if maxx < minx or maxy < miny:
                    continue
                xs = np.arange(minx, maxx + 1, dtype=np.float32) + 0.5
                ys = np.arange(miny, maxy + 1, dtype=np.float32) + 0.5
                xx, yy = np.meshgrid(xs, ys)
                denom = ((py[1] - py[2]) * (px[0] - px[2])
                         + (px[2] - px[1]) * (py[0] - py[2]))
                if abs(denom) < 1e-9:
                    continue
                w0 = ((py[1] - py[2]) * (xx - px[2])
                      + (px[2] - px[1]) * (yy - py[2])) / denom
                w1 = ((py[2] - py[0]) * (xx - px[2])
                      + (px[0] - px[2]) * (yy - py[2])) / denom
                w2 = 1.0 - w0 - w1
                inside = (w0 >= -1e-5) & (w1 >= -1e-5) & (w2 >= -1e-5)
                if not inside.any():
                    continue
                z = w0 * d[0] + w1 * d[1] + w2 * d[2]
                subz = zbuf[miny:maxy + 1, minx:maxx + 1]
                m = inside & (z < subz)
                if not m.any():
                    continue
                subz[m] = z[m]
                arr[miny:maxy + 1, minx:maxx + 1][m] = colors[fi]
        image = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGB").convert("RGBA")

    def draw_page():
        if page_quad is None or page_texture is None or not Path(page_texture).exists():
            return
        # 用 Pillow 读：Windows 上 cv2.imread 遇到中文路径会返回 None。
        src = np.asarray(Image.open(page_texture).convert("RGB"))
        sh, sw = src.shape[:2]
        src_pts = np.float32([[0, 0], [sw - 1, 0], [sw - 1, sh - 1], [0, sh - 1]])
        dst_pts = project(np.asarray(page_quad, dtype=np.float64)).astype(np.float32)
        matrix = cv2.getPerspectiveTransform(src_pts, dst_pts)
        warped = cv2.warpPerspective(src, matrix, (W, H), flags=cv2.INTER_LINEAR,
                                     borderMode=cv2.BORDER_CONSTANT, borderValue=(0, 0, 0))
        mask = np.zeros((H, W), np.uint8)
        cv2.fillConvexPoly(mask, dst_pts.astype(np.int32), 255)
        rgba = np.dstack([warped, mask])
        overlay = Image.fromarray(rgba, "RGBA")
        image.alpha_composite(overlay)

    def draw_floor_shadow(obj_list, z_plane):
        if not shadow or z_plane is None:
            return
        # 把每个物体沿主光方向投到 z_plane，得到一个模糊的软阴影。
        light = normalize([-0.42, 0.58, 0.90])
        smask = Image.new("L", (W, H), 0)
        sd = ImageDraw.Draw(smask)
        for mesh, _ in obj_list:
            pts = np.asarray(mesh.vertices, dtype=np.float64)
            if light[2] <= 1e-6:
                continue
            k = (pts[:, 2] - z_plane) / light[2]
            shadow_pts = pts.copy()
            shadow_pts[:, 0] -= light[0] * k
            shadow_pts[:, 1] -= light[1] * k
            shadow_pts[:, 2] = z_plane
            p2 = project(shadow_pts)
            hull = cv2.convexHull(p2.astype(np.float32)).reshape(-1, 2)
            sd.polygon([tuple(map(float, q)) for q in hull], fill=255)
        smask = smask.filter(ImageFilter.GaussianBlur(28 * SS))
        shadow_img = Image.new("RGBA", (W, H), (40, 35, 28, 0))
        # 把 L 通道变成 alpha
        alpha = smask.point(lambda a: int(a * 0.34))
        shadow_img.putalpha(alpha)
        image.alpha_composite(shadow_img)

    # 先画桌板之类的大底
    if underlay:
        draw_faces_painters(underlay)

    # 再贴纸张（如果有）
    draw_page()

    # 再投产品阴影
    if floor_z is not None:
        draw_floor_shadow(objects, floor_z)

    # 最后画产品
    draw_faces_zbuffer(objects)

    # 轻微暗角，让产品从纸色背景里浮出来
    final = image.convert("RGB")
    final = final.filter(ImageFilter.GaussianBlur(0.15))
    final = final.resize((w, h), Image.LANCZOS)
    # JPEG 不保留 alpha
    final.save(out_path, quality=93, subsampling=0)
    print("wrote", out_path)


def make_phone():
    m = trimesh.creation.box([bm.PHONE_W, bm.PHONE_LEN, bm.PHONE_T])
    m.apply_translation([0, 250 + bm.PHONE_LEN / 2.0, bm.PHONE_BOTTOM_Z + bm.PHONE_T / 2.0])
    screen = trimesh.creation.box([bm.PHONE_W - 8, bm.PHONE_LEN - 12, 0.4])
    screen.apply_translation([0, 250 + bm.PHONE_LEN / 2.0, bm.PHONE_BOTTOM_Z + bm.PHONE_T + 0.1])
    return m, screen


def make_desk(width=320, depth=420, thickness=30):
    m = trimesh.creation.box([width, depth, thickness])
    m.apply_translation([0, depth / 2.0, bm.DESK_TOP_Z - thickness / 2.0])
    return m


def make_screw():
    shank = cylinder(radius=4.0, height=bm.M8_SCREW_LEN, sections=32)
    shank.apply_translation([0, bm.CLAMP_SCREW_Y, bm.PAD_Z0 - bm.M8_SCREW_LEN / 2.0])
    head = cylinder(radius=6.5, height=5.5, sections=32)
    head.apply_translation([0, bm.CLAMP_SCREW_Y, bm.KNOB_TOP_Z - 2.75])
    return trimesh.boolean.union([shank, head], engine="manifold")


def object_list(parts, names, color=PLASTIC):
    return [(parts[n], color) for n in names]


def main():
    parts = bm.build_parts()
    phone, screen = make_phone()
    screw = make_screw()
    desk = make_desk()
    all_plastic = list(parts.keys())

    hero_objects = object_list(parts, all_plastic) + [
        (phone, PHONE), (screen, SCREEN), (screw, METAL)
    ]
    hero = View(az=31, el=17, target=(0, 208, 208), size=(1400, 1800), zoom=1.02, margin=0.93)
    render(hero_objects, OUT / "hero.jpg", hero, floor_z=0,
           bg_top=(249, 245, 235), bg_bottom=(232, 225, 210), shadow=True)

    # 夹桌特写：只取底部，保留桌板、压脚和旋钮
    clamp_names = ["clamp_body", "base_block", "column_lower", "clamp_pad", "clamp_knob"]
    clamp_objects = object_list(parts, clamp_names) + [(screw, METAL)]
    clamp_view = View(az=36, el=24, target=(0, 46, 58), size=(1400, 1200), zoom=1.10, margin=0.95)
    render(clamp_objects, OUT / "clamp.jpg", clamp_view, floor_z=None,
           underlay=[(make_desk(260, 260, 30), DESK)],
           bg_top=(249, 245, 235), bg_bottom=(232, 225, 210), shadow=False)

    # 手机夹特写：手机桥、侧轨、手机，和一小段横臂
    mount_names = ["arm_2", "phone_bridge", "phone_rail_L", "phone_rail_R"]
    mount_objects = object_list(parts, mount_names)
    # 只保留末端一段手臂会更好看；这里整段 arm_2 也不长
    mount_objects += [(phone, PHONE), (screen, SCREEN)]
    mount_view = View(az=29, el=18, target=(0, 282, 345), size=(1400, 1200), zoom=1.15, margin=0.94)
    render(mount_objects, OUT / "phone-mount.jpg", mount_view, floor_z=None,
           bg_top=(249, 245, 235), bg_bottom=(232, 225, 210), shadow=False)

    # 使用场景：放上桌板、纸张和手机，说明它是怎么用的
    inuse_objects = object_list(parts, all_plastic) + [
        (phone, PHONE), (screen, SCREEN), (screw, METAL)
    ]
    # 纸张四角（世界坐标 TL,TR,BR,BL）
    page_quad = np.array([
        [-105, 250 - 148.5, 60.16],
        [105, 250 - 148.5, 60.16],
        [105, 250 + 148.5, 60.16],
        [-105, 250 + 148.5, 60.16],
    ])
    inuse_view = View(az=33, el=27, target=(0, 205, 160), size=(1600, 1300), zoom=1.0, margin=0.94)
    render(inuse_objects, OUT / "inuse.jpg", inuse_view,
           underlay=[(desk, DESK)], page_quad=page_quad,
           page_texture=PAGE_TEXTURE, floor_z=bm.DESK_TOP_Z, shadow=True,
           bg_top=(249, 245, 235), bg_bottom=(232, 225, 210))

    # 全零件爆炸图：沿 y/z 把主要部件拉开，方便看结构关系
    # 不做严格标注，图注由网页说明。
    offsets = {
        "clamp_body": (0, 0, 0),
        "clamp_knob": (0, -30, -35),
        "clamp_pad": (0, 35, 25),
        "base_block": (0, 0, 80),
        "column_lower": (0, 0, 130),
        "column_joint": (0, 0, 260),
        "column_upper": (0, 0, 330),
        "hinge_head": (0, 0, 500),
        "arm_1": (0, 35, 550),
        "arm_joint": (0, 190, 550),
        "arm_2": (0, 245, 550),
        "phone_bridge": (0, 320, 570),
        "phone_rail_L": (-80, 320, 570),
        "phone_rail_R": (80, 320, 570),
    }
    exploded = []
    for name, offset in offsets.items():
        m = parts[name].copy()
        m.apply_translation(offset)
        exploded.append((m, PLASTIC))
    ex_view = View(az=33, el=17, target=(0, 265, 310), size=(1600, 2000),
                   zoom=1.0, margin=0.93)
    render(exploded, OUT / "exploded.jpg", ex_view, floor_z=None,
           bg_top=(249, 245, 235), bg_bottom=(232, 225, 210), shadow=False)


if __name__ == "__main__":
    main()
