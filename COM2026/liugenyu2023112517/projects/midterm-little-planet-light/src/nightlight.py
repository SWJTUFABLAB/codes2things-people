#!/usr/bin/env python3
"""Little Planet night light — simple midterm project (circuit + 3D printing).

Generates:
  stl/nightlight_base.stl   (print-ready, flipped so the top plate is on the bed)
  stl/nightlight_shade.stl  (print-ready, open bottom / open top)
  renders/hero.png          (assembled render)
  renders/exploded.png      (base + lifted shade, with a conceptual LED)
  docs/validation.json

Run from the project root:
  python src/nightlight.py
"""

from __future__ import annotations

import json
import math
import struct
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path

import numpy as np

try:
    import manifold3d as mf
except ImportError as exc:  # pragma: no cover
    raise SystemExit("Install manifold3d: python -m pip install -r src/requirements.txt") from exc

import raster_render as rr

try:
    import trimesh
except ImportError:
    trimesh = None


ROOT = Path(__file__).resolve().parents[1]
STL_DIR = ROOT / "stl"
RENDER_DIR = ROOT / "renders"
DOCS_DIR = ROOT / "docs"


@dataclass(frozen=True)
class Params:
    name: str = "Little Planet Night Light"
    version: str = "1.0.0"

    # Base / battery tray (prints open-top, no supports)
    base_radius: float = 38.0
    base_height: float = 20.0
    base_wall: float = 3.0
    base_plate: float = 3.0
    led_hole_radius: float = 2.7
    led_boss_radius: float = 5.0
    led_boss_y: float = -27.0
    switch_z: float = 11.5
    switch_window: tuple[float, float, float] = (14.0, 13.8, 7.4)  # x depth, y length, z height

    # Shade (sits on the base rim)
    shade_outer: float = 38.0
    shade_wall: float = 2.0
    shade_height: float = 50.0
    window_radius: float = 5.2
    window_rows: tuple[float, float] = (12.0, 30.0)
    window_count: int = 8
    window_cut_length: float = 11.0

    # Circuit (single series loop)
    battery: str = "3×AAA battery holder, 4.5 V"
    resistor_ohm: int = 150
    led: str = "5 mm warm-white LED, ~3.0 V"
    switch: str = "SS-12D00G3 slide switch (or any 12×6 mm slide switch)"

    @property
    def shade_inner(self) -> float:
        return self.shade_outer - self.shade_wall

    @property
    def assembled_height(self) -> float:
        return self.base_height + self.shade_height


P = Params()


def cylinder(height: float, radius: float, *, center: bool = False, quality: int = 192) -> mf.Manifold:
    return mf.Manifold.cylinder(height, radius, quality=quality, center=center)


def build_base() -> mf.Manifold:
    outer = cylinder(P.base_height, P.base_radius, quality=256)
    cavity = cylinder(P.base_height - P.base_plate + 1.0, P.base_radius - P.base_wall, quality=256).translate(
        (0, 0, P.base_plate)
    )
    base = outer - cavity

    # Side opening for a 12×6 mm slide switch (body sits inside; actuator faces +X).
    sx, sy, sz = P.switch_window
    switch_cut = mf.Manifold.cube((sx, sy, sz), center=True).translate(
        (P.base_radius - 1.0, 0.0, P.switch_z)
    )
    base = base - switch_cut

    # Off-centre LED boss rising from the floor, with a vertical 5.4 mm hole.
    boss = cylinder(P.base_height - P.base_plate, P.led_boss_radius, quality=96).translate(
        (0.0, P.led_boss_y, P.base_plate)
    )
    led_cut = cylinder(P.base_height, P.led_hole_radius, quality=64).translate(
        (0.0, P.led_boss_y, P.base_plate)
    )
    base = base + boss - led_cut
    return base


def build_shade() -> mf.Manifold:
    outer = cylinder(P.shade_height, P.shade_outer, quality=256)
    inner = cylinder(P.shade_height + 2.0, P.shade_inner, quality=256).translate((0, 0, -1.0))
    shade = (outer - inner).translate((0, 0, P.base_height))

    # Two rows of round "crater" windows, cut radially through the 2 mm wall.
    for z_rel in P.window_rows:
        for k in range(P.window_count):
            theta = 2.0 * math.pi * k / P.window_count
            cutter = (
                cylinder(P.window_cut_length, P.window_radius, center=True, quality=64)
                .rotate((0.0, 90.0, 0.0))
                .translate(((P.shade_outer + P.shade_inner) / 2.0, 0.0, 0.0))
                .rotate((0.0, 0.0, math.degrees(theta)))
                .translate((0.0, 0.0, P.base_height + z_rel))
            )
            shade = shade - cutter
    return shade


def write_stl(path: Path, vertices: np.ndarray, faces: np.ndarray, title: str) -> None:
    tri = vertices[faces]
    normals = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    lengths = np.linalg.norm(normals, axis=1, keepdims=True)
    lengths[lengths == 0] = 1.0
    normals = normals / lengths
    dt = np.dtype(
        [("n", "<f4", (3,)), ("a", "<f4", (3,)), ("b", "<f4", (3,)), ("c", "<f4", (3,)), ("attr", "<u2")]
    )
    rec = np.zeros(len(faces), dtype=dt)
    rec["n"] = normals
    rec["a"], rec["b"], rec["c"] = tri[:, 0], tri[:, 1], tri[:, 2]
    header = f"Little Planet Night Light | {title} | mm".encode("ascii", "replace")[:80].ljust(80, b" ")
    with path.open("wb") as fh:
        fh.write(header)
        fh.write(struct.pack("<I", len(faces)))
        fh.write(rec.tobytes())


def arrays(man: mf.Manifold):
    mesh = man.to_mesh()
    return (
        np.asarray(mesh.vert_properties, dtype=np.float64)[:, :3],
        np.asarray(mesh.tri_verts, dtype=np.int64).reshape(-1, 3),
    )


def inspect(path: Path) -> dict:
    if trimesh is None:
        return {"available": False}
    mesh = trimesh.load_mesh(path, process=True)
    return {
        "available": True,
        "triangles": int(len(mesh.faces)),
        "vertices": int(len(mesh.vertices)),
        "watertight": bool(mesh.is_watertight),
        "winding_consistent": bool(mesh.is_winding_consistent),
        "volume_mm3": round(float(mesh.volume), 3),
        "bounds_mm": np.round(mesh.bounds, 3).tolist(),
        "bodies": int(len(mesh.split(only_watertight=False))),
    }


def export_stls(base: mf.Manifold, shade: mf.Manifold) -> dict:
    STL_DIR.mkdir(parents=True, exist_ok=True)

    # Base prints upright: floor on the bed, walls/boss grow upward. No supports.
    bv, bf = arrays(base)
    bv[:, 2] -= bv[:, 2].min()
    write_stl(STL_DIR / "nightlight_base.stl", bv, bf, "base")

    # Shade is modelled in assembly position; shift it down for printing.
    sv, sf = arrays(shade)
    sv[:, 2] -= P.base_height
    sv[:, 2] -= sv[:, 2].min()
    write_stl(STL_DIR / "nightlight_shade.stl", sv, sf, "shade")

    return {
        "base": {
            "file": "nightlight_base.stl",
            "bytes": (STL_DIR / "nightlight_base.stl").stat().st_size,
            "manifold_status": str(base.status()),
            **inspect(STL_DIR / "nightlight_base.stl"),
        },
        "shade": {
            "file": "nightlight_shade.stl",
            "bytes": (STL_DIR / "nightlight_shade.stl").stat().st_size,
            "manifold_status": str(shade.status()),
            **inspect(STL_DIR / "nightlight_shade.stl"),
        },
    }


def render(base: mf.Manifold, shade: mf.Manifold) -> None:
    RENDER_DIR.mkdir(parents=True, exist_ok=True)
    bv, bf = arrays(base)
    sv, sf = arrays(shade)

    base_col = (0.12, 0.23, 0.43)      # deep blue base
    shade_col = (0.97, 0.88, 0.70)     # warm cream shade
    led_col = (1.0, 0.72, 0.18)
    switch_col = (0.18, 0.19, 0.21)

    def led_disc():
        # conceptual LED dome, not part of the printed STL
        dome = cylinder(5.5, 2.5, quality=64).translate((0.0, P.led_boss_y, P.base_height + 0.2))
        return arrays(dome)

    lv, lf = led_disc()

    def switch_block():
        # conceptual slide switch, not part of the printed STL
        block = mf.Manifold.cube((5.0, 8.5, 3.8), center=True).translate(
            (P.base_radius + 0.4, 0.0, P.switch_z)
        )
        return arrays(block)

    kv, kf = switch_block()
    objects_hero = [
        {"vertices": bv, "faces": bf, "color": base_col},
        {"vertices": sv, "faces": sf, "color": shade_col},
        {"vertices": lv, "faces": lf, "color": led_col},
        {"vertices": kv, "faces": kf, "color": switch_col},
    ]
    rr.rasterize(
        objects_hero,
        size=(2200, 1900),
        elev=22.0,
        azim=-48.0,
        supersample=2,
        margin=0.06,
        bottom_reserve=0.02,
    ).save(RENDER_DIR / "hero.png", optimize=True)

    sv2 = sv.copy()
    sv2[:, 2] += 34.0
    objects_exploded = [
        {"vertices": bv, "faces": bf, "color": base_col},
        {"vertices": sv2, "faces": sf, "color": shade_col},
        {"vertices": lv, "faces": lf, "color": led_col},
        {"vertices": kv, "faces": kf, "color": switch_col},
    ]
    rr.rasterize(
        objects_exploded,
        size=(2200, 2100),
        elev=24.0,
        azim=-48.0,
        supersample=2,
        margin=0.06,
        bottom_reserve=0.015,
    ).save(RENDER_DIR / "exploded.png", optimize=True)


def validate(base: mf.Manifold, shade: mf.Manifold, stl_info: dict) -> dict:
    base_vol = float(base.volume())
    shade_vol = float(shade.volume())
    density = 1.24
    checks = {
        "both_parts_manifold": str(base.status()) == "No error" and str(shade.status()) == "No error",
        "stl_watertight": all(v.get("watertight", False) and v.get("winding_consistent", False) for v in stl_info.values()),
        "stl_single_body": all(v.get("bodies", 0) == 1 for v in stl_info.values()),
        "stl_bed_ready": all(abs(v["bounds_mm"][0][2]) < 1e-4 for v in stl_info.values()),
        "led_hole_5mm": P.led_hole_radius * 2 >= 5.0,
        "shade_seat_ring_ge_2_5mm": P.base_wall >= 2.5,
        "led_boss_inside_cavity": abs(P.led_boss_y) + P.led_boss_radius <= (P.base_radius - P.base_wall) - 1.0,
        "battery_holder_clears_boss": abs(P.led_boss_y) - P.led_boss_radius >= 17.5,
        "battery_cavity_diameter_70": round((P.base_radius - P.base_wall) * 2, 1) >= 68.0,
        "battery_holder_58x36_fits": math.hypot(58.0, 36.0) <= (P.base_radius - P.base_wall) * 2 - 1.0,
        "switch_window_fits_12x6": P.switch_window[1] >= 12.0 and P.switch_window[2] >= 6.0,
        "resistor_current_ma_8_to_20": 8.0 <= (4.5 - 3.0) / P.resistor_ohm * 1000.0 <= 20.0,
    }
    return {
        "schema": "little-planet-light.validation.v1",
        "generated_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "project": {"name": P.name, "version": P.version},
        "parameters": asdict(P),
        "parts": {
            "base": {"volume_mm3": round(base_vol, 3), "mass_pla_100pct_g": round(base_vol / 1000 * density, 2)},
            "shade": {"volume_mm3": round(shade_vol, 3), "mass_pla_100pct_g": round(shade_vol / 1000 * density, 2)},
        },
        "stl": stl_info,
        "circuit": {
            "topology": "series loop: battery + -> slide switch -> 150 ohm resistor -> LED -> battery -",
            "battery": P.battery,
            "resistor_ohm": P.resistor_ohm,
            "led": P.led,
            "estimated_current_ma": round((4.5 - 3.0) / P.resistor_ohm * 1000.0, 1),
            "note": "For a 3.0 V white LED and fresh 4.5 V AAA pack, current is about 10 mA.",
        },
        "checks": checks,
        "all_checks_passed": all(checks.values()),
    }


def main() -> int:
    base = build_base()
    shade = build_shade()
    stl_info = export_stls(base, shade)
    render(base, shade)
    report = validate(base, shade, stl_info)
    DOCS_DIR.mkdir(parents=True, exist_ok=True)
    (DOCS_DIR / "validation.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    print(json.dumps({"all_checks_passed": report["all_checks_passed"], "checks": report["checks"]}, indent=2))
    print("mass total (100% PLA):", round(
        report["parts"]["base"]["mass_pla_100pct_g"] + report["parts"]["shade"]["mass_pla_100pct_g"], 1
    ), "g")
    print("bounds base:", stl_info["base"]["bounds_mm"], "shade:", stl_info["shade"]["bounds_mm"])
    return 0 if report["all_checks_passed"] else 2


if __name__ == "__main__":
    raise SystemExit(main())
