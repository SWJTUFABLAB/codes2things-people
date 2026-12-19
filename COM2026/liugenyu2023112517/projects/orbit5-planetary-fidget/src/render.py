#!/usr/bin/env python3
"""Generate presentation renders for Orbit-5 from the same CAD source.

Run from the project root:
  python src/render.py
"""

from __future__ import annotations

import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.collections import PolyCollection
from matplotlib.patches import Circle
from PIL import Image

import orbit5 as o

plt.rcParams.update(
    {
        "font.sans-serif": ["Microsoft YaHei", "SimHei", "Noto Sans CJK SC", "DejaVu Sans"],
        "font.family": "sans-serif",
        "axes.unicode_minus": False,
        "savefig.facecolor": "#f4f0e8",
    }
)

ROOT = Path(__file__).resolve().parents[1]
RENDERS = ROOT / "renders"

BG = "#f4f0e8"
RING = "#3a4048"
RING_DARK = "#2b3037"
RING_EDGE = "#1f2328"
SUN = "#eab308"
SUN_EDGE = "#7a5200"
PLANET = "#2563eb"
PLANET_EDGE = "#12306d"
INK = "#1f2937"
MUTED = "#6b7280"


def _filled_polygons(ax, polys, color, edge=None, lw=0.8, alpha=1.0, zorder=1, offset=(0.0, 0.0)):
    ox, oy = offset
    verts = [np.asarray(p, dtype=float) + np.array([ox, oy]) for p in polys]
    pc = PolyCollection(
        verts,
        facecolors=color,
        edgecolors=edge if edge else "none",
        linewidths=lw if edge else 0.0,
        alpha=alpha,
        zorder=zorder,
        antialiased=True,
    )
    ax.add_collection(pc)
    return pc


def _ring_polys(scale: float = 1.0):
    cs = o.build_ring_section()
    polys = cs.to_polygons()
    areas = [abs(o._shoelace(np.asarray(p))) for p in polys]
    outer = polys[int(np.argmax(areas))]
    cutter = polys[int(np.argmin(areas))]
    return np.asarray(outer) * scale, np.asarray(cutter) * scale


def _gear_polys(kind: str, phase_deg: float):
    specs = o.gear_specs()
    pts = o.rotate_degrees(specs[kind]["contour"], specs[kind]["phase_deg"] + phase_deg)
    return [pts]


def _draw_assembly(ax, *, ghost: bool = False, show_base: bool = True, zbase: float = 1.0):
    outer, cutter = _ring_polys()
    base_poly = o.mf.CrossSection.circle(o.P.base_radius, 160).to_polygons()
    if show_base:
        _filled_polygons(ax, base_poly, RING_DARK, zorder=zbase - 0.2)
    _filled_polygons(ax, [outer], RING, edge=RING_EDGE, lw=1.2, zorder=zbase)
    _filled_polygons(ax, [cutter], RING_DARK, zorder=zbase + 0.1)

    orbit = o.P.orbit_radius
    phase = 0.0
    for i in range(o.P.planet_count):
        phi = phase + 2.0 * math.pi * i / o.P.planet_count
        polys = _gear_polys("planet", 0.0)
        # planet contour already carries its half-pitch phase
        offset = (orbit * math.cos(phi), orbit * math.sin(phi))
        if ghost:
            _filled_polygons(
                ax, polys, PLANET, edge=PLANET_EDGE, lw=0.9, alpha=0.18, zorder=zbase + 0.2, offset=offset
            )
        else:
            _filled_polygons(
                ax, polys, PLANET, edge=PLANET_EDGE, lw=1.0, zorder=zbase + 0.3, offset=offset
            )
    sun_polys = _gear_polys("sun", 0.0)
    if ghost:
        _filled_polygons(ax, sun_polys, SUN, edge=SUN_EDGE, lw=0.9, alpha=0.2, zorder=zbase + 0.2)
    else:
        _filled_polygons(ax, sun_polys, SUN, edge=SUN_EDGE, lw=1.1, zorder=zbase + 0.4)


def render_top():
    fig, ax = plt.subplots(figsize=(10, 10), dpi=240)
    fig.patch.set_facecolor(BG)
    ax.set_facecolor(BG)
    _draw_assembly(ax)
    ax.set_xlim(-43, 43)
    ax.set_ylim(-43, 43)
    ax.set_aspect("equal")
    ax.axis("off")
    fig.subplots_adjust(0, 0, 1, 1)
    out = RENDERS / "orbit5_top.png"
    fig.savefig(out, facecolor=BG, bbox_inches="tight", pad_inches=0.15)
    plt.close(fig)
    return out


def _rgb(hex_color: str) -> tuple[float, float, float]:
    color = matplotlib.colors.to_rgb(hex_color)
    return tuple(float(v) for v in color)


def _load_meshes():
    import trimesh

    ring = trimesh.load_mesh(o.STL_DIR / "orbit5_ring_base.stl")
    sun = trimesh.load_mesh(o.STL_DIR / "orbit5_sun.stl")
    planet = trimesh.load_mesh(o.STL_DIR / "orbit5_planet.stl")
    # STL files are print-ready with Z=0 at the build plate; lift the gears to
    # their working height above the 1.2 mm base floor for assembly renders.
    sun.apply_translation((0.0, 0.0, o.P.gear_bottom_z))
    planet.apply_translation((0.0, 0.0, o.P.gear_bottom_z))
    return ring, sun, planet


def _object(mesh, color: str) -> dict:
    return {
        "vertices": np.asarray(mesh.vertices, dtype=np.float64).copy(),
        "faces": np.asarray(mesh.faces, dtype=np.int64).copy(),
        "color": _rgb(color),
    }


def _planet_copy(planet, xy=(0.0, 0.0), dz=0.0):
    p = planet.copy()
    p.apply_translation((float(xy[0]), float(xy[1]), float(dz)))
    return p


def render_hero():
    """Clean z-buffered 3/4 assembly view from the real STL triangles."""
    import raster_render as rr

    ring, sun, planet = _load_meshes()
    objects = [_object(ring, RING), _object(sun, SUN)]
    for i in range(o.P.planet_count):
        phi = 2.0 * math.pi * i / o.P.planet_count
        xy = (o.P.orbit_radius * math.cos(phi), o.P.orbit_radius * math.sin(phi))
        objects.append(_object(_planet_copy(planet, xy), PLANET))
    img = rr.rasterize(
        objects,
        size=(2400, 1980),
        elev=54.0,
        azim=-57.0,
        supersample=2,
        margin=0.055,
        bottom_reserve=0.02,
    )
    out = RENDERS / "orbit5_hero.png"
    img.save(out, optimize=True)
    return out


def render_exploded():
    """Exploded 3/4 view: ring base, lifted sun, five raised/outboard planets."""
    import raster_render as rr

    ring, sun, planet = _load_meshes()
    sun_up = sun.copy()
    sun_up.apply_translation((0.0, 0.0, 17.0))
    objects = [_object(ring, RING), _object(sun_up, SUN)]
    for i in range(o.P.planet_count):
        phi = 2.0 * math.pi * i / o.P.planet_count
        r = o.P.orbit_radius + 10.5
        xy = (r * math.cos(phi), r * math.sin(phi))
        objects.append(_object(_planet_copy(planet, xy, 21.0), PLANET))
    img = rr.rasterize(
        objects,
        size=(2400, 2200),
        elev=40.0,
        azim=-57.0,
        supersample=2,
        margin=0.05,
        bottom_reserve=0.015,
    )
    out = RENDERS / "orbit5_exploded.png"
    img.save(out, optimize=True)
    return out


def _annotated_assembly_step(ax, *, base: bool, sun_alpha: float, planets: bool, ghost: bool, title: str):
    outer, cutter = _ring_polys()
    base_poly = o.mf.CrossSection.circle(o.P.base_radius, 160).to_polygons()
    if base:
        _filled_polygons(ax, base_poly, RING_DARK, zorder=1)
    _filled_polygons(ax, [outer], RING, edge=RING_EDGE, lw=1.0, zorder=2)
    _filled_polygons(ax, [cutter], RING_DARK, zorder=2.1)
    if sun_alpha > 0:
        _filled_polygons(
            ax, _gear_polys("sun", 0.0), SUN, edge=SUN_EDGE, lw=0.8, alpha=sun_alpha, zorder=4
        )
    if planets:
        orbit = o.P.orbit_radius
        for i in range(o.P.planet_count):
            phi = 2.0 * math.pi * i / o.P.planet_count
            off = (orbit * math.cos(phi), orbit * math.sin(phi))
            if ghost:
                _filled_polygons(
                    ax, _gear_polys("planet", 0.0), PLANET, edge=PLANET_EDGE, lw=0.7,
                    alpha=0.26, zorder=3, offset=off
                )
                ax.add_patch(
                    Circle(off, 10.2, fill=False, edgecolor=PLANET, lw=1.0, ls=(0, (4, 3)), alpha=0.85, zorder=2.8)
                )
                ax.text(
                    off[0], off[1], str(i + 1),
                    ha="center", va="center", fontsize=12, color="#dbeafe", zorder=7, fontweight="bold",
                )
            else:
                _filled_polygons(
                    ax, _gear_polys("planet", 0.0), PLANET, edge=PLANET_EDGE, lw=0.8,
                    zorder=5, offset=off
                )
    ax.set_xlim(-45, 45)
    ax.set_ylim(-48, 47)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_title(title, fontsize=14.5, color=INK, pad=14, fontweight="bold")


def render_assembly_steps():
    fig, axes = plt.subplots(1, 3, figsize=(16, 6.6), dpi=220)
    fig.patch.set_facecolor(BG)
    for ax in axes:
        ax.set_facecolor(BG)
    _annotated_assembly_step(
        axes[0], base=True, sun_alpha=1.0, planets=False, ghost=False,
        title="1 · 环座平放，日轮居中",
    )
    _annotated_assembly_step(
        axes[1], base=True, sun_alpha=1.0, planets=True, ghost=True,
        title="2 · 5 个行星轮按 72° 对位",
    )
    _annotated_assembly_step(
        axes[2], base=True, sun_alpha=1.0, planets=True, ghost=False,
        title="3 · 转动日轮，完成啮合",
    )
    fig.text(
        0.5, 0.015,
        "零件：环座 ×1 · 日轮 ×1 · 行星轮 ×5    |    PLA · 0.4 mm 喷嘴 · 0.20 mm 层高 · 无需支撑",
        ha="center", va="bottom", fontsize=10.5, color=MUTED,
    )
    fig.subplots_adjust(left=0.03, right=0.97, top=0.90, bottom=0.07, wspace=0.04)
    out = RENDERS / "orbit5_assembly_steps.png"
    fig.savefig(out, facecolor=BG, bbox_inches="tight", pad_inches=0.18)
    plt.close(fig)
    return out


def render_dimensions():
    """A one-page specification card with dimensions and gear counts."""
    fig, ax = plt.subplots(figsize=(11.5, 11.5), dpi=220)
    fig.patch.set_facecolor(BG)
    ax.set_facecolor(BG)
    _draw_assembly(ax)
    ax.set_xlim(-63, 63)
    ax.set_ylim(-58, 60)
    ax.set_aspect("equal")
    ax.axis("off")

    def dim_line(x0, y0, x1, y1, label, *, text_xy=None, color=INK, fs=12, rotation=0):
        ax.annotate(
            "", xy=(x1, y1), xytext=(x0, y0),
            arrowprops=dict(arrowstyle="<|-|>", color=color, lw=1.5, shrinkA=0, shrinkB=0),
            zorder=20,
        )
        tx, ty = text_xy if text_xy else ((x0 + x1) / 2, (y0 + y1) / 2)
        ax.text(
            tx, ty, label, ha="center", va="center", fontsize=fs, color=color,
            rotation=rotation, zorder=21,
            bbox=dict(boxstyle="round,pad=0.25", fc=BG, ec="none", alpha=0.96),
        )

    # Outer diameter across the two horizontal lobe tips.
    for sx in (-37.5, 37.5):
        ax.plot([sx, sx], [-38.4, -48.5], color=MUTED, lw=0.9, zorder=19)
    dim_line(-37.5, -46.5, 37.5, -46.5, "Ø 75 mm", text_xy=(0, -46.5), fs=12.5)
    for sx in (-30.0, 30.0):
        ax.plot([sx, sx], [35.8, 49.0], color=MUTED, lw=0.9, zorder=19)
    dim_line(-30.0, 47.2, 30.0, 47.2, "内齿圈节圆 Ø 60 mm", text_xy=(0, 47.2), fs=10.5, color=MUTED)

    ax.annotate(
        "日轮  Z = 20\n模数 1.5 · 压力角 20°",
        xy=(8.0, 10.5), xytext=(48, 8),
        fontsize=10.5, color=INK, ha="left", va="center", zorder=22,
        arrowprops=dict(arrowstyle="-|>", color=INK, lw=1.3, shrinkA=3, shrinkB=2,
                        connectionstyle="arc3,rad=-0.15"),
        bbox=dict(boxstyle="round,pad=0.35", fc=BG, ec="#d6d0c4", lw=0.8, alpha=0.97),
    )
    ax.annotate(
        "行星轮  5×  Z = 10\n均布 72° · 相邻顶隙 8.45 mm",
        xy=(-20.0, -18.0), xytext=(-62, -35),
        fontsize=10.5, color=INK, ha="left", va="center", zorder=22,
        arrowprops=dict(arrowstyle="-|>", color=INK, lw=1.3, shrinkA=3, shrinkB=2,
                        connectionstyle="arc3,rad=0.16"),
        bbox=dict(boxstyle="round,pad=0.35", fc=BG, ec="#d6d0c4", lw=0.8, alpha=0.97),
    )
    ax.annotate(
        "环座 1 件\n12 个握持齿 · 底面平放",
        xy=(32.5, 18.75), xytext=(42, 39),
        fontsize=10.5, color=INK, ha="left", va="center", zorder=22,
        arrowprops=dict(arrowstyle="-|>", color=INK, lw=1.3, shrinkA=3, shrinkB=2,
                        connectionstyle="arc3,rad=-0.12"),
        bbox=dict(boxstyle="round,pad=0.35", fc=BG, ec="#d6d0c4", lw=0.8, alpha=0.97),
    )

    ax.text(0, 57.2, "Orbit-5  五行星齿轮解压玩具", ha="center", va="center",
            fontsize=19, color=INK, fontweight="bold")
    ax.text(0, 52.6, "参数化复刻  ·  外形 75 × 75 × 10 mm  ·  7 件  ·  无需支撑",
            ha="center", va="center", fontsize=11, color=MUTED)
    ax.text(0, -55.5,
            "侧隙 0.20 mm  ·  齿顶/齿根径向间隙 0.375 mm  ·  轴向间隙 0.15 mm  ·  材料 PLA",
            ha="center", va="center", fontsize=10.5, color=MUTED)

    fig.subplots_adjust(0, 0, 1, 1)
    out = RENDERS / "orbit5_dimensions.png"
    fig.savefig(out, facecolor=BG, bbox_inches="tight", pad_inches=0.15)
    plt.close(fig)
    return out


def main():
    RENDERS.mkdir(parents=True, exist_ok=True)
    outputs = [render_top(), render_hero(), render_exploded(), render_dimensions(), render_assembly_steps()]
    for path in outputs:
        with Image.open(path) as im:
            print(f"wrote {path.relative_to(ROOT)}  {im.size[0]}x{im.size[1]}")


if __name__ == "__main__":
    main()
