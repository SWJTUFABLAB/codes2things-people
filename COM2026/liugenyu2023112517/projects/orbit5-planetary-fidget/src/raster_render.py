#!/usr/bin/env python3
"""Small dependency-light orthographic z-buffer renderer for Orbit-5.

No OpenGL, GPU, scipy or browser is needed: triangles are rasterised with
NumPy, supersampled, then composited over a warm studio background.  This
gives clean flat-shaded CAD views without painter's-algorithm artefacts.
"""

from __future__ import annotations

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter


def _normalise(v: np.ndarray) -> np.ndarray:
    n = np.linalg.norm(v)
    return v / n if n else v


def camera_basis(elev_deg: float, azim_deg: float):
    elev = math.radians(elev_deg)
    azim = math.radians(azim_deg)
    view = np.array(
        [
            math.cos(elev) * math.cos(azim),
            math.cos(elev) * math.sin(azim),
            math.sin(elev),
        ],
        dtype=np.float64,
    )
    view = _normalise(view)
    up_ref = np.array([0.0, 0.0, 1.0])
    right = _normalise(np.cross(up_ref, view))
    up = _normalise(np.cross(view, right))
    return view, right, up


def rasterize(
    objects: list[dict],
    size: tuple[int, int] = (2400, 2000),
    *,
    elev: float = 55.0,
    azim: float = -55.0,
    supersample: int = 2,
    margin: float = 0.075,
    light: np.ndarray | None = None,
    background: tuple[int, int, int] = (244, 240, 232),
    shadow: bool = True,
    bottom_reserve: float = 0.04,
) -> Image.Image:
    """Render `objects` = [{vertices, faces, color, roughness?}, ...]."""
    w, h = size
    W, H = w * supersample, h * supersample
    view, right, up = camera_basis(elev, azim)
    if light is None:
        light = np.array([-0.38, -0.58, 0.72], dtype=np.float64)
    light = _normalise(light)
    half = _normalise(light + view)

    projected = []
    for obj in objects:
        verts = np.asarray(obj["vertices"], dtype=np.float64)
        projected.append(np.stack([verts @ right, verts @ up], axis=-1))
    allp = np.concatenate(projected, axis=0)
    minx, miny = allp.min(axis=0)
    maxx, maxy = allp.max(axis=0)
    spanx = max(maxx - minx, 1e-9)
    spany = max(maxy - miny, 1e-9)
    avail_w = W * (1.0 - 2.0 * margin)
    avail_h = H * (1.0 - 2.0 * margin - bottom_reserve)
    scale = min(avail_w / spanx, avail_h / spany)
    cx, cy = (minx + maxx) / 2.0, (miny + maxy) / 2.0
    # Leave extra room at the bottom for the soft contact shadow.
    shift_y = -H * bottom_reserve * 0.5

    rgba = np.zeros((H, W, 4), dtype=np.uint8)
    zbuf = np.full((H, W), -np.inf, dtype=np.float64)

    for obj, proj in zip(objects, projected):
        verts = np.asarray(obj["vertices"], dtype=np.float64)
        faces = np.asarray(obj["faces"], dtype=np.int64)
        rgb = np.asarray(obj["color"], dtype=np.float64)
        tri = verts[faces]
        cross = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        lengths = np.linalg.norm(cross, axis=1, keepdims=True)
        lengths[lengths == 0.0] = 1.0
        normals = cross / lengths
        facing = normals @ view
        visible = facing > 0.005
        if not np.any(visible):
            continue
        tri = tri[visible]
        normals = normals[visible]
        faces_vis = faces[visible]
        p = proj[faces_vis]

        sx = ((p[:, :, 0] - cx) * scale + W / 2.0).astype(np.float64)
        sy = (H / 2.0 + shift_y - (p[:, :, 1] - cy) * scale).astype(np.float64)
        sz = (tri @ view).astype(np.float64)

        diffuse = 0.40 + 0.60 * np.clip(normals @ light, 0.0, 1.0)
        specular = np.clip(normals @ half, 0.0, 1.0) ** 38
        shade = 0.09 + 0.03 * float(obj.get("specular", 1.0))
        colors = np.clip(rgb[None, :] * diffuse[:, None] + shade * specular[:, None], 0.0, 1.0)
        colors8 = np.rint(colors * 255.0).astype(np.uint8)

        for k in range(len(tri)):
            x0, x1, x2 = sx[k]
            y0, y1, y2 = sy[k]
            z0, z1, z2 = sz[k]
            minxi = max(0, int(math.floor(min(x0, x1, x2))))
            maxxi = min(W - 1, int(math.ceil(max(x0, x1, x2))))
            minyi = max(0, int(math.floor(min(y0, y1, y2))))
            maxyi = min(H - 1, int(math.ceil(max(y0, y1, y2))))
            if minxi > maxxi or minyi > maxyi:
                continue
            denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
            if abs(denom) < 1e-10:
                continue
            xs = np.arange(minxi, maxxi + 1, dtype=np.float64) + 0.5
            ys = np.arange(minyi, maxyi + 1, dtype=np.float64) + 0.5
            X, Y = np.meshgrid(xs, ys)
            w0 = ((y1 - y2) * (X - x2) + (x2 - x1) * (Y - y2)) / denom
            w1 = ((y2 - y0) * (X - x2) + (x0 - x2) * (Y - y2)) / denom
            w2 = 1.0 - w0 - w1
            inside = (w0 >= -1e-7) & (w1 >= -1e-7) & (w2 >= -1e-7)
            if not np.any(inside):
                continue
            z = w0 * z0 + w1 * z1 + w2 * z2
            zview = zbuf[minyi : maxyi + 1, minxi : maxxi + 1]
            mask = inside & (z > zview)
            if not np.any(mask):
                continue
            zview[mask] = z[mask]
            roi = rgba[minyi : maxyi + 1, minxi : maxxi + 1]
            roi[mask, :3] = colors8[k]
            roi[mask, 3] = 255

    obj_img = Image.fromarray(rgba, mode="RGBA").resize((w, h), Image.Resampling.LANCZOS)

    # Warm, very subtle studio gradient.
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float64)
    nx = (xx - w * 0.5) / (w * 0.5)
    ny = (yy - h * 0.45) / (h * 0.55)
    vignette = np.clip(1.0 - 0.055 * (nx * nx + ny * ny), 0.9, 1.0)
    base = np.zeros((h, w, 3), dtype=np.float64)
    for c in range(3):
        base[:, :, c] = background[c] * vignette
    base_img = Image.fromarray(np.rint(base).astype(np.uint8), mode="RGB").convert("RGBA")

    if shadow:
        alpha = np.asarray(obj_img.getchannel("A")) > 8
        ys, xs = np.where(alpha)
        if len(xs):
            left, right_ = int(xs.min()), int(xs.max())
            top, bottom = int(ys.min()), int(ys.max())
            ow = right_ - left
            oh = bottom - top
            s1 = Image.new("RGBA", (w, h), (0, 0, 0, 0))
            d1 = ImageDraw.Draw(s1)
            cx_s = (left + right_) / 2.0
            cy_s = bottom - oh * 0.035
            rx_s = ow * 0.47
            ry_s = max(12.0, oh * 0.085)
            d1.ellipse(
                [cx_s - rx_s, cy_s - ry_s, cx_s + rx_s, cy_s + ry_s],
                fill=(26, 24, 20, 58),
            )
            s1 = s1.filter(ImageFilter.GaussianBlur(max(12.0, ow * 0.023)))
            s2 = Image.new("RGBA", (w, h), (0, 0, 0, 0))
            d2 = ImageDraw.Draw(s2)
            d2.ellipse(
                [cx_s - rx_s * 0.78, cy_s - ry_s * 0.55, cx_s + rx_s * 0.78, cy_s + ry_s * 0.55],
                fill=(20, 18, 15, 42),
            )
            s2 = s2.filter(ImageFilter.GaussianBlur(max(6.0, ow * 0.010)))
            base_img = Image.alpha_composite(base_img, s1)
            base_img = Image.alpha_composite(base_img, s2)

    out = Image.alpha_composite(base_img, obj_img).convert("RGB")
    return out
