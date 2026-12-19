#!/usr/bin/env python3
"""Orbit-5: parametric print-and-place planetary gear fidget.

This is an original, from-scratch CAD re-creation of the mechanism popularised
by TroutThing's "Planetary Gear Fidget *UPDATED*" (Printables model 1279733,
CC BY 4.0).  No third-party STL or source code is embedded in this project.

Outputs:
  stl/orbit5_ring_base.stl
  stl/orbit5_sun.stl
  stl/orbit5_planet.stl
  docs/validation.json

Run from the project root:
  python src/orbit5.py all
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import platform
import struct
import sys
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
from pathlib import Path

import numpy as np

try:
    import manifold3d as mf
except ImportError as exc:  # pragma: no cover - friendly setup error
    raise SystemExit(
        "Missing dependency: manifold3d. Run `python -m pip install -r src/requirements.txt`."
    ) from exc

try:
    import trimesh
except ImportError:  # validation still works, STL round-trip checks are skipped
    trimesh = None


PROJECT_ROOT = Path(__file__).resolve().parents[1]
STL_DIR = PROJECT_ROOT / "stl"
DOCS_DIR = PROJECT_ROOT / "docs"


# ---------------------------------------------------------------------------
# Design parameters (millimetres / degrees)
# ---------------------------------------------------------------------------


@dataclass(frozen=True)
class Params:
    name: str = "Orbit-5"
    version: str = "1.0.0"
    module: float = 1.5
    pressure_angle_deg: float = 20.0
    sun_teeth: int = 20
    planet_teeth: int = 10
    ring_teeth: int = 40
    planet_count: int = 5
    outside_diameter: float = 75.0
    height: float = 10.0
    base_thickness: float = 1.2
    axial_clearance: float = 0.15
    backlash: float = 0.20
    addendum_factor: float = 1.0
    dedendum_factor: float = 1.25
    ring_addendum_factor: float = 1.25  # internal root: outward from pitch circle
    ring_dedendum_factor: float = 1.0  # internal tip: inward from pitch circle
    outer_lobes: int = 12
    outer_root_radius: float = 34.0
    outer_tip_radius: float = 37.5
    base_radius: float = 36.0
    flank_samples: int = 14
    tip_samples: int = 7
    root_samples: int = 6
    circle_segments: int = 192

    @property
    def sun_pitch_radius(self) -> float:
        return self.module * self.sun_teeth / 2.0

    @property
    def planet_pitch_radius(self) -> float:
        return self.module * self.planet_teeth / 2.0

    @property
    def ring_pitch_radius(self) -> float:
        return self.module * self.ring_teeth / 2.0

    @property
    def orbit_radius(self) -> float:
        return self.sun_pitch_radius + self.planet_pitch_radius

    @property
    def gear_thickness(self) -> float:
        return self.height - self.base_thickness - self.axial_clearance

    @property
    def gear_bottom_z(self) -> float:
        return self.base_thickness + self.axial_clearance


P = Params()


# ---------------------------------------------------------------------------
# 2D involute gear generation
# ---------------------------------------------------------------------------


def _polar(radius: float, angle: float) -> tuple[float, float]:
    return (radius * math.cos(angle), radius * math.sin(angle))


def _inv(alpha: float) -> float:
    return math.tan(alpha) - alpha


def _shoelace(points: np.ndarray) -> float:
    x = points[:, 0]
    y = points[:, 1]
    return 0.5 * float(np.dot(x, np.roll(y, -1)) - np.dot(y, np.roll(x, -1)))


def involute_gear_contour(
    teeth: int,
    module: float,
    pressure_angle_deg: float,
    *,
    addendum: float,
    dedendum: float,
    thickness_delta: float = 0.0,
    flank_samples: int = 14,
    tip_samples: int = 7,
    root_samples: int = 6,
) -> np.ndarray:
    """Return a CCW involute gear outline with one tooth centred on +X.

    `thickness_delta` changes tooth thickness at the pitch circle: negative for
    external gears (backlash), positive for the internal-gear cutter.
    The implementation keeps the involute flanks and lets the root arc join the
    base circle for low tooth counts, which avoids fragile undercut geometry.
    """
    if teeth < 5:
        raise ValueError("teeth must be >= 5")
    pa = math.radians(pressure_angle_deg)
    r_pitch = module * teeth / 2.0
    r_base = r_pitch * math.cos(pa)
    r_root = r_pitch - dedendum
    r_tip = r_pitch + addendum
    if r_root <= 0 or r_tip <= r_base:
        raise ValueError("invalid addendum/dedendum for this module and tooth count")

    inv_pa = _inv(pa)
    half_at_pitch = math.pi / (2.0 * teeth) + thickness_delta / (2.0 * r_pitch)
    if half_at_pitch <= 0:
        raise ValueError("tooth thickness delta consumed the whole tooth")

    def half_angle(radius: float) -> float:
        if radius <= r_base:
            return half_at_pitch + inv_pa
        alpha = math.acos(max(-1.0, min(1.0, r_base / radius)))
        return half_at_pitch + inv_pa - _inv(alpha)

    r_start = max(r_root, r_base)
    ha_base = half_angle(r_base)
    ha_root = half_angle(r_start)
    ha_tip = half_angle(r_tip)
    if ha_tip <= 0:
        raise ValueError("gear is pointed; reduce addendum or tooth count")

    right_radii = np.linspace(r_start, r_tip, flank_samples + 1)
    left_radii = np.linspace(r_tip, r_start, flank_samples + 1)[1:]
    pitch = 2.0 * math.pi / teeth
    points: list[tuple[float, float]] = []

    for k in range(teeth):
        centre = k * pitch
        if r_root < r_base:
            points.append(_polar(r_root, centre - ha_base))
        for radius in right_radii:
            points.append(_polar(float(radius), centre - half_angle(float(radius))))
        for j in range(1, tip_samples):
            angle = centre - ha_tip + 2.0 * ha_tip * j / tip_samples
            points.append(_polar(r_tip, angle))
        for radius in left_radii:
            points.append(_polar(float(radius), centre + half_angle(float(radius))))
        if r_root < r_base:
            points.append(_polar(r_root, centre + ha_base))

        a0 = centre + (ha_base if r_root < r_base else ha_root)
        a1 = centre + pitch - (ha_base if r_root < r_base else ha_root)
        for j in range(1, root_samples):
            points.append(_polar(r_root, a0 + (a1 - a0) * j / root_samples))

    contour = np.asarray(points, dtype=np.float64)
    if _shoelace(contour) < 0:
        contour = contour[::-1].copy()
    return contour


def outer_lobed_contour(
    lobes: int,
    root_radius: float,
    tip_radius: float,
    *,
    root_half_angle_deg: float = 12.0,
    shoulder_angle_deg: float = 9.8,
    shoulder_radius: float = 36.0,
    tip_half_angle_deg: float = 6.6,
    tip_arc_samples: int = 14,
    root_arc_samples: int = 10,
) -> np.ndarray:
    """Twelve rounded-trapezoid lobes, used for the outer hand grip."""
    pitch = 2.0 * math.pi / lobes
    r_half = math.radians(root_half_angle_deg)
    s_half = math.radians(shoulder_angle_deg)
    t_half = math.radians(tip_half_angle_deg)
    points: list[tuple[float, float]] = []

    for k in range(lobes):
        c = k * pitch
        points.append(_polar(root_radius, c - r_half))
        points.append(_polar(shoulder_radius, c - s_half))
        points.append(_polar(tip_radius, c - t_half))
        for j in range(1, tip_arc_samples):
            points.append(
                _polar(tip_radius, c - t_half + 2.0 * t_half * j / tip_arc_samples)
            )
        points.append(_polar(tip_radius, c + t_half))
        points.append(_polar(shoulder_radius, c + s_half))
        points.append(_polar(root_radius, c + r_half))
        for j in range(1, root_arc_samples):
            a0 = c + r_half
            a1 = c + pitch - r_half
            points.append(_polar(root_radius, a0 + (a1 - a0) * j / root_arc_samples))

    contour = np.asarray(points, dtype=np.float64)
    if _shoelace(contour) < 0:
        contour = contour[::-1].copy()
    return contour


def cross_section(points: np.ndarray) -> mf.CrossSection:
    return mf.CrossSection([points.tolist()])


def rotate_degrees(contour: np.ndarray, degrees: float) -> np.ndarray:
    a = math.radians(degrees)
    c, s = math.cos(a), math.sin(a)
    out = contour.copy()
    out[:, 0] = contour[:, 0] * c - contour[:, 1] * s
    out[:, 1] = contour[:, 0] * s + contour[:, 1] * c
    return out


# ---------------------------------------------------------------------------
# Geometry
# ---------------------------------------------------------------------------


def gear_specs() -> dict[str, dict]:
    half_pitch_sun = 180.0 / P.sun_teeth
    half_pitch_planet = 180.0 / P.planet_teeth
    half_pitch_ring_cutter = 180.0 / P.ring_teeth
    return {
        "sun": {
            "contour": involute_gear_contour(
                P.sun_teeth,
                P.module,
                P.pressure_angle_deg,
                addendum=P.addendum_factor * P.module,
                dedendum=P.dedendum_factor * P.module,
                thickness_delta=-P.backlash / 2.0,
                flank_samples=P.flank_samples,
                tip_samples=P.tip_samples,
                root_samples=P.root_samples,
            ),
            "phase_deg": 0.0,
            "half_pitch_deg": half_pitch_sun,
        },
        "planet": {
            "contour": involute_gear_contour(
                P.planet_teeth,
                P.module,
                P.pressure_angle_deg,
                addendum=P.addendum_factor * P.module,
                dedendum=P.dedendum_factor * P.module,
                thickness_delta=-P.backlash / 2.0,
                flank_samples=P.flank_samples,
                tip_samples=P.tip_samples,
                root_samples=P.root_samples,
            ),
            "phase_deg": half_pitch_planet,
            "half_pitch_deg": half_pitch_planet,
        },
        "ring_cutter": {
            "contour": involute_gear_contour(
                P.ring_teeth,
                P.module,
                P.pressure_angle_deg,
                addendum=P.ring_addendum_factor * P.module,
                dedendum=P.ring_dedendum_factor * P.module,
                thickness_delta=+P.backlash / 2.0,
                flank_samples=P.flank_samples,
                tip_samples=P.tip_samples,
                root_samples=P.root_samples,
            ),
            # A cutter tooth is a ring void.  Half a pitch puts a ring tooth at +X.
            "phase_deg": half_pitch_ring_cutter,
            "half_pitch_deg": half_pitch_ring_cutter,
        },
    }


def build_ring_section() -> mf.CrossSection:
    specs = gear_specs()
    cutter = cross_section(
        rotate_degrees(specs["ring_cutter"]["contour"], specs["ring_cutter"]["phase_deg"])
    )
    outer = cross_section(
        outer_lobed_contour(
            P.outer_lobes,
            P.outer_root_radius,
            P.outer_tip_radius,
        )
    )
    return outer - cutter


def build_geometry() -> dict[str, mf.Manifold]:
    specs = gear_specs()
    ring_section = build_ring_section()
    ring_toothed = mf.Manifold.extrude(ring_section, P.height)
    base = mf.Manifold.extrude(mf.CrossSection.circle(P.base_radius, P.circle_segments), P.base_thickness)
    ring_base = ring_toothed + base

    sun_cs = cross_section(rotate_degrees(specs["sun"]["contour"], specs["sun"]["phase_deg"]))
    sun = mf.Manifold.extrude(sun_cs, P.gear_thickness).translate((0.0, 0.0, P.gear_bottom_z))

    planet_cs = cross_section(
        rotate_degrees(specs["planet"]["contour"], specs["planet"]["phase_deg"])
    )
    planet = mf.Manifold.extrude(planet_cs, P.gear_thickness).translate(
        (0.0, 0.0, P.gear_bottom_z)
    )

    return {"ring_base": ring_base, "sun": sun, "planet": planet}


# ---------------------------------------------------------------------------
# STL I/O and mesh checks
# ---------------------------------------------------------------------------


def manifold_arrays(man: mf.Manifold) -> tuple[np.ndarray, np.ndarray]:
    mesh = man.to_mesh()
    vertices = np.asarray(mesh.vert_properties, dtype=np.float64)[:, :3]
    faces = np.asarray(mesh.tri_verts, dtype=np.int64).reshape(-1, 3)
    return vertices, faces


def write_binary_stl(path: Path, vertices: np.ndarray, faces: np.ndarray, title: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tri = vertices[faces]
    normals = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    lengths = np.linalg.norm(normals, axis=1, keepdims=True)
    lengths[lengths == 0.0] = 1.0
    normals = normals / lengths

    dtype = np.dtype(
        [
            ("normal", "<f4", (3,)),
            ("v0", "<f4", (3,)),
            ("v1", "<f4", (3,)),
            ("v2", "<f4", (3,)),
            ("attr", "<u2"),
        ]
    )
    records = np.zeros(len(faces), dtype=dtype)
    records["normal"] = normals.astype("<f4")
    records["v0"] = tri[:, 0].astype("<f4")
    records["v1"] = tri[:, 1].astype("<f4")
    records["v2"] = tri[:, 2].astype("<f4")
    records["attr"] = 0

    header = f"Orbit-5 | {title} | original CAD re-creation | units=mm".encode("ascii", "replace")[:80]
    header = header.ljust(80, b" ")
    with path.open("wb") as fh:
        fh.write(header)
        fh.write(struct.pack("<I", len(faces)))
        fh.write(records.tobytes())


def inspect_stl(path: Path) -> dict:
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
        "area_mm2": round(float(mesh.area), 3),
        "bounds_mm": np.round(mesh.bounds, 3).tolist(),
        "euler_number": int(mesh.euler_number),
        "bodies": int(len(mesh.split(only_watertight=False))),
    }


def export_stls(geometry: dict[str, mf.Manifold]) -> dict[str, dict]:
    STL_DIR.mkdir(parents=True, exist_ok=True)
    names = {
        "ring_base": "orbit5_ring_base.stl",
        "sun": "orbit5_sun.stl",
        "planet": "orbit5_planet.stl",
    }
    result: dict[str, dict] = {}
    for key, filename in names.items():
        vertices, faces = manifold_arrays(geometry[key])
        # Print-ready: every part sits on Z=0 even though the assembly model
        # keeps the gears at their working height above the base plate.
        vertices[:, 2] -= vertices[:, 2].min()
        path = STL_DIR / filename
        write_binary_stl(path, vertices, faces, key)
        result[key] = {
            "file": filename,
            "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
            "bytes": path.stat().st_size,
            "manifold_status": str(geometry[key].status()),
            "genus": int(geometry[key].genus()),
            **inspect_stl(path),
        }
    return result


def export_print_plate_3mf(geometry: dict[str, mf.Manifold]) -> dict:
    """Write a 200 x 200 mm layout as a multi-object 3MF (also keeps names)."""
    if trimesh is None:
        return {"available": False, "reason": "trimesh is not installed"}
    try:
        import trimesh as tm
    except ImportError:
        return {"available": False, "reason": "trimesh is not installed"}

    scene = tm.Scene()
    meshes: list[tuple[str, np.ndarray, np.ndarray, tuple[float, float, float], tuple[float, float, float]]] = []
    ring_v, ring_f = manifold_arrays(geometry["ring_base"])
    meshes.append(("ring_base", ring_v, ring_f, (-37.0, 6.0, 0.0), (0.23, 0.25, 0.28)))
    sun_v, sun_f = manifold_arrays(geometry["sun"])
    meshes.append(
        ("sun", sun_v, sun_f, (58.0, 58.0, -P.gear_bottom_z), (0.93, 0.70, 0.05))
    )
    planet_v, planet_f = manifold_arrays(geometry["planet"])
    for i in range(P.planet_count):
        meshes.append(
            (
                f"planet_{i + 1}",
                planet_v,
                planet_f,
                (58.0, 28.0 - 24.0 * i, -P.gear_bottom_z),
                (0.15, 0.36, 0.88),
            )
        )

    for name, verts, faces, offset, color in meshes:
        mesh = tm.Trimesh(vertices=verts.copy(), faces=faces.copy(), process=False)
        mesh.apply_translation(offset)
        mesh.visual.vertex_colors = np.tile(
            np.array([*(int(c * 255) for c in color), 255], dtype=np.uint8), (len(mesh.vertices), 1)
        )
        scene.add_geometry(mesh, geom_name=name, node_name=name)

    path = STL_DIR / "orbit5_print_plate.3mf"
    path.write_bytes(scene.export(file_type="3mf"))
    info = {"file": path.name, "bytes": path.stat().st_size, "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
    try:
        loaded = tm.load(path, process=False)
        if isinstance(loaded, tm.Scene):
            info["objects"] = len(loaded.geometry)
            info["geometry_names"] = sorted(loaded.geometry.keys())
            info["bounds_mm"] = np.round(loaded.bounds, 3).tolist() if loaded.bounds is not None else None
            info["available"] = True
            info["fits_200x200_bed"] = bool(
                loaded.bounds is not None
                and loaded.bounds[0][0] >= -100.0
                and loaded.bounds[0][1] >= -100.0
                and loaded.bounds[1][0] <= 100.0
                and loaded.bounds[1][1] <= 100.0
            )
        else:
            info.update({"available": False, "reason": "3MF did not reload as a Scene"})
    except Exception as exc:  # pragma: no cover - exporter/runtime specific
        info.update({"available": False, "reason": f"{type(exc).__name__}: {exc}"})
    return info


# ---------------------------------------------------------------------------
# Kinematic / collision validation
# ---------------------------------------------------------------------------


def _overlap_area(a: mf.CrossSection, b: mf.CrossSection) -> float:
    merged = a + b
    return max(0.0, float(merged.area() - a.area() - b.area()))


def _point_on_contour(contour: np.ndarray, angle: float, radius: float) -> tuple[float, float]:
    return (radius * math.cos(angle), radius * math.sin(angle))


def _planet_abs_spin_per_sun() -> float:
    """Absolute planet spin (turns per sun turn) with the ring fixed."""
    carrier = 1.0 / (1.0 + P.ring_teeth / P.sun_teeth)
    return carrier - (P.sun_teeth / P.planet_teeth) * (1.0 - carrier)


def _planet_at(planet_base: mf.CrossSection, phi_deg: float, theta_deg: float) -> mf.CrossSection:
    """Place one planet for a sun rotation `theta_deg` (ring fixed)."""
    carrier_deg = theta_deg / (1.0 + P.ring_teeth / P.sun_teeth)
    carrier = math.radians(carrier_deg)
    spin = _planet_abs_spin_per_sun()
    angle = math.radians(phi_deg + carrier_deg)
    return (
        planet_base.rotate(phi_deg + spin * theta_deg)
        .translate((P.orbit_radius * math.cos(angle), P.orbit_radius * math.sin(angle)))
    )


def validate_kinematics(step_deg: float = 0.25) -> dict:
    specs = gear_specs()
    sun_cs = cross_section(rotate_degrees(specs["sun"]["contour"], specs["sun"]["phase_deg"]))
    planet_base = cross_section(
        rotate_degrees(specs["planet"]["contour"], specs["planet"]["phase_deg"])
    )
    ring_cs = build_ring_section()
    orbit = P.orbit_radius

    max_sun_overlap = 0.0
    max_ring_overlap = 0.0
    worst_sun_angle = 0.0
    worst_ring_angle = 0.0
    samples = int(round(360.0 / step_deg)) + 1

    spin = _planet_abs_spin_per_sun()
    for index in range(samples):
        theta_deg = 360.0 * index / (samples - 1)
        theta = math.radians(theta_deg)
        carrier = theta / (1.0 + P.ring_teeth / P.sun_teeth)

        sun_now = sun_cs.rotate(theta_deg)
        planet_now = (
            planet_base.rotate(spin * theta_deg)
            .translate((orbit * math.cos(carrier), orbit * math.sin(carrier)))
        )

        sun_overlap = _overlap_area(sun_now, planet_now)
        if sun_overlap > max(max_sun_overlap, 1e-8):
            max_sun_overlap = sun_overlap
            worst_sun_angle = theta_deg
        ring_overlap = _overlap_area(ring_cs, planet_now)
        if ring_overlap > max(max_ring_overlap, 1e-8):
            max_ring_overlap = ring_overlap
            worst_ring_angle = theta_deg

    # Full five-planet train at 1-degree resolution over one sun turn.
    five_planet_samples = 361
    max_sun_dynamic = 0.0
    max_ring_dynamic = 0.0
    max_neighbor_dynamic = 0.0
    worst_dynamic = {"sun_planet_deg": 0.0, "planet_ring_deg": 0.0, "neighbor_deg": 0.0}
    for index in range(five_planet_samples):
        theta_deg = float(index)
        sun_now = sun_cs.rotate(theta_deg)
        planets_now = []
        for i in range(P.planet_count):
            phi = 360.0 * i / P.planet_count
            planet_now = _planet_at(planet_base, phi, theta_deg)
            planets_now.append(planet_now)
            sun_overlap = _overlap_area(sun_now, planet_now)
            if sun_overlap > max(max_sun_dynamic, 1e-8):
                max_sun_dynamic = sun_overlap
                worst_dynamic["sun_planet_deg"] = theta_deg
            ring_overlap = _overlap_area(ring_cs, planet_now)
            if ring_overlap > max(max_ring_dynamic, 1e-8):
                max_ring_dynamic = ring_overlap
                worst_dynamic["planet_ring_deg"] = theta_deg
        for i in range(P.planet_count):
            j = (i + 1) % P.planet_count
            neighbor_overlap = _overlap_area(planets_now[i], planets_now[j])
            if neighbor_overlap > max(max_neighbor_dynamic, 1e-8):
                max_neighbor_dynamic = neighbor_overlap
                worst_dynamic["neighbor_deg"] = theta_deg

    # Five planets at the initial phase: check they do not touch one another.
    planets = []
    for i in range(P.planet_count):
        phi = 2.0 * math.pi * i / P.planet_count
        planets.append(
            planet_base.rotate(math.degrees(phi)).translate(
                (orbit * math.cos(phi), orbit * math.sin(phi))
            )
        )
    max_neighbor_overlap = max_neighbor_dynamic
    for i in range(P.planet_count):
        j = (i + 1) % P.planet_count
        max_neighbor_overlap = max(max_neighbor_overlap, _overlap_area(planets[i], planets[j]))

    # Static assembly meshing pairs, including every planet.
    assembly_pairs = []
    sun_static = sun_cs
    for i, planet in enumerate(planets):
        assembly_pairs.append(
            {
                "planet": i,
                "sun_overlap_mm2": round(_overlap_area(sun_static, planet), 9),
                "ring_overlap_mm2": round(_overlap_area(ring_cs, planet), 9),
            }
        )

    # Assembly condition for equally spaced planets.
    zs, zp, zr, n = P.sun_teeth, P.planet_teeth, P.ring_teeth, P.planet_count
    equally_spaced_ok = (zs + zr) % n == 0 and (zr - zs) % (2 * n) == 0
    adjacency_clearance = 2.0 * orbit * math.sin(math.pi / n) - (
        2.0 * (P.planet_pitch_radius + P.addendum_factor * P.module)
    )

    return {
        "method": "2D manifold overlap area: one planet over a full 360 deg sun turn at 0.25 deg, then all five planets at 1 deg with adjacent-pair checks",
        "step_deg": step_deg,
        "samples": samples,
        "five_planet_samples": five_planet_samples,
        "max_sun_planet_overlap_mm2": round(max_sun_overlap, 9),
        "worst_sun_angle_deg": round(worst_sun_angle, 3),
        "max_planet_ring_overlap_mm2": round(max_ring_overlap, 9),
        "worst_ring_angle_deg": round(worst_ring_angle, 3),
        "max_five_planet_sun_overlap_mm2": round(max_sun_dynamic, 9),
        "max_five_planet_ring_overlap_mm2": round(max_ring_dynamic, 9),
        "max_neighbor_planet_overlap_mm2": round(max_neighbor_overlap, 9),
        "worst_dynamic_angles_deg": worst_dynamic,
        "assembly_pairs": assembly_pairs,
        "equally_spaced_planets_ok": bool(equally_spaced_ok),
        "spacing_condition": f"(Zs+Zr)/N = {(zs + zr) / n:g}; (Zr-Zs)/(2N) = {(zr - zs) / (2 * n):g}",
        "adjacent_planet_tip_clearance_mm": round(adjacency_clearance, 3),
        "passed": bool(
            max_sun_overlap <= 1e-6
            and max_ring_overlap <= 1e-6
            and max_neighbor_overlap <= 1e-6
            and max_sun_dynamic <= 1e-6
            and max_ring_dynamic <= 1e-6
            and equally_spaced_ok
            and adjacency_clearance > 0
        ),
    }


def _overlap_volume(a: mf.Manifold, b: mf.Manifold) -> float:
    merged = a + b
    return max(0.0, float(merged.volume() - a.volume() - b.volume()))


def validate_assembled_3d(geometry: dict[str, mf.Manifold]) -> dict:
    """Boolean-volume smoke test of the full 3D assembly at phase zero."""
    ring = geometry["ring_base"]
    sun = geometry["sun"]
    planet = geometry["planet"]
    sun_ring = _overlap_volume(ring, sun)
    p_sun = []
    p_ring = []
    p_pair = []
    placed = []
    for i in range(P.planet_count):
        phi = 2.0 * math.pi * i / P.planet_count
        p = planet.rotate((0.0, 0.0, math.degrees(phi))).translate(
            (P.orbit_radius * math.cos(phi), P.orbit_radius * math.sin(phi), 0.0)
        )
        placed.append(p)
        p_sun.append(_overlap_volume(p, sun))
        p_ring.append(_overlap_volume(p, ring))
    for i in range(P.planet_count):
        p_pair.append(_overlap_volume(placed[i], placed[(i + 1) % P.planet_count]))
    max_volume = max([sun_ring, *p_sun, *p_ring, *p_pair])
    return {
        "ring_sun_overlap_mm3": round(sun_ring, 9),
        "planet_sun_overlaps_mm3": [round(v, 9) for v in p_sun],
        "planet_ring_overlaps_mm3": [round(v, 9) for v in p_ring],
        "neighbor_planet_overlaps_mm3": [round(v, 9) for v in p_pair],
        "max_overlap_mm3": round(max_volume, 9),
        "passed": bool(max_volume <= 1e-6),
    }


def gear_metrics() -> dict:
    zs, zp, zr = P.sun_teeth, P.planet_teeth, P.ring_teeth
    r_s = P.sun_pitch_radius
    r_p = P.planet_pitch_radius
    r_r = P.ring_pitch_radius
    sun_tip = r_s + P.addendum_factor * P.module
    sun_root = r_s - P.dedendum_factor * P.module
    planet_tip = r_p + P.addendum_factor * P.module
    planet_root = r_p - P.dedendum_factor * P.module
    ring_tip = r_r - P.ring_dedendum_factor * P.module
    ring_root = r_r + P.ring_addendum_factor * P.module
    ratio = 1.0 + zr / zs
    carrier_per_sun = 1.0 / ratio
    # Absolute planet speed for a fixed ring: w_p = w_c - (Zs/Zp)(w_s - w_c)
    planet_abs_per_sun = carrier_per_sun - (zs / zp) * (1.0 - carrier_per_sun)
    return {
        "teeth": {"sun": zs, "planet": zp, "ring": zr, "planet_count": P.planet_count},
        "gear_ratio_ring_to_sun": ratio,
        "carrier_turns_per_sun_turn": carrier_per_sun,
        "planet_absolute_turns_per_sun_turn": round(planet_abs_per_sun, 9),
        "kinematic_note": "Ring fixed; sun is the input; the free planet set acts as the carrier. One sun turn = 1/3 carrier turn = -1 planet absolute turn.",
        "radii_mm": {
            "sun_pitch": r_s,
            "planet_pitch": r_p,
            "ring_pitch": r_r,
            "orbit": P.orbit_radius,
            "sun_tip": sun_tip,
            "sun_root": sun_root,
            "planet_tip": planet_tip,
            "planet_root": planet_root,
            "ring_internal_tip": ring_tip,
            "ring_internal_root": ring_root,
            "outer_lobe_tip": P.outer_tip_radius,
            "outer_lobe_root": P.outer_root_radius,
        },
        "clearances_mm": {
            "radial_sun_tip_to_planet_root": round((P.orbit_radius - planet_root) - sun_tip, 3),
            "radial_planet_tip_to_ring_root": round(ring_root - (P.orbit_radius + planet_tip), 3),
            "circumferential_backlash": P.backlash,
            "axial_gear_to_base": P.axial_clearance,
            "outer_body_min_wall": round(P.outer_root_radius - ring_root, 3),
            "ring_tip_land": round(
                2.0 * math.pi * ring_tip / zr
                - 2.0
                * ring_tip
                * (
                    math.pi / (2.0 * zr)
                    + (P.backlash / 2.0) / (2.0 * r_r)
                    + _inv(math.radians(P.pressure_angle_deg))
                    - _inv(
                        math.acos(
                            (r_r * math.cos(math.radians(P.pressure_angle_deg))) / ring_tip
                        )
                    )
                ),
                3,
            ),
        },
        "envelope_mm": {
            "outside_diameter": P.outside_diameter,
            "height": P.height,
            "base_diameter": round(2.0 * P.base_radius, 3),
            "base_thickness": P.base_thickness,
            "gear_thickness": round(P.gear_thickness, 3),
            "gear_bottom_z": round(P.gear_bottom_z, 3),
            "axial_stack": f"{P.base_thickness:g} base + {P.axial_clearance:g} clearance + {P.gear_thickness:g} gear = {P.height:g} mm",
        },
    }


def validate(
    geometry: dict[str, mf.Manifold],
    stl_info: dict | None = None,
    plate_info: dict | None = None,
) -> dict:
    kinematics = validate_kinematics()
    assembled_3d = validate_assembled_3d(geometry)
    metrics = gear_metrics()
    parts = {}
    density_pla = 1.24  # g/cm^3
    for name, man in geometry.items():
        vol = float(man.volume())
        parts[name] = {
            "manifold_status": str(man.status()),
            "genus": int(man.genus()),
            "volume_mm3": round(vol, 3),
            "mass_pla_100pct_g": round(vol / 1000.0 * density_pla, 2),
            "surface_area_mm2": round(float(man.surface_area()), 3),
        }
    quantities = {"ring_base": 1, "sun": 1, "planet": P.planet_count}
    total_volume = sum(parts[k]["volume_mm3"] * q for k, q in quantities.items())
    total_mass = total_volume / 1000.0 * density_pla

    checks = {
        "kinematics_clear": kinematics["passed"],
        "assembled_3d_no_overlap": assembled_3d["passed"],
        "all_parts_valid_manifold": all(v["manifold_status"] == "No error" for v in parts.values()),
        "sun_planet_teeth_relation": P.ring_teeth == P.sun_teeth + 2 * P.planet_teeth,
        "outside_diameter_matches": abs(2.0 * P.outer_tip_radius - P.outside_diameter) < 1e-9,
        "minimum_nominal_clearance_ge_0_15": min(
            P.axial_clearance,
            metrics["clearances_mm"]["radial_sun_tip_to_planet_root"],
            metrics["clearances_mm"]["radial_planet_tip_to_ring_root"],
        )
        >= 0.15,
        "backlash_ge_0_18": P.backlash >= 0.18,
        "outer_wall_ge_2mm": metrics["clearances_mm"]["outer_body_min_wall"] >= 2.0,
        "five_planet_assembly_condition": kinematics["equally_spaced_planets_ok"],
    }
    if stl_info:
        checks["stl_roundtrip_watertight"] = all(
            v.get("watertight", False) and v.get("winding_consistent", False)
            for v in stl_info.values()
        )
        checks["stl_single_body_per_part"] = all(v.get("bodies", 0) == 1 for v in stl_info.values())
        checks["stl_parts_are_bed_ready"] = all(
            abs(v["bounds_mm"][0][2]) < 1e-4 for v in stl_info.values()
        )
        checks["stl_volume_matches_manifold"] = all(
            abs(stl_info[k]["volume_mm3"] - parts[k]["volume_mm3"]) < 0.1
            for k in ("ring_base", "sun", "planet")
        )
    if plate_info and plate_info.get("available"):
        checks["print_plate_3mf_has_7_objects"] = plate_info.get("objects") == 7
        checks["print_plate_3mf_fits_200_bed"] = bool(plate_info.get("fits_200x200_bed"))

    return {
        "schema": "orbit5.validation.v1",
        "generated_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "project": {"name": P.name, "version": P.version},
        "environment": {
            "python": platform.python_version(),
            "platform": platform.platform(),
            "manifold3d": getattr(mf, "__version__", "unknown"),
            "trimesh": getattr(trimesh, "__version__", "unavailable") if trimesh else None,
        },
        "parameters": asdict(P),
        "metrics": metrics,
        "parts": parts,
        "stl": stl_info or {},
        "print_plate_3mf": plate_info or {},
        "kinematics": kinematics,
        "assembled_3d": assembled_3d,
        "consumption": {
            "quantities": quantities,
            "total_volume_cm3": round(total_volume / 1000.0, 2),
            "estimated_mass_pla_100pct_g": round(total_mass, 1),
            "note": "Mass assumes solid PLA at 1.24 g/cm3 before purge/skirt/waste.",
        },
        "checks": checks,
        "all_checks_passed": bool(all(checks.values())),
    }


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------


def command_build(export: bool = True) -> tuple[dict[str, mf.Manifold], dict | None, dict | None]:
    geometry = build_geometry()
    stl_info = export_stls(geometry) if export else None
    plate_info = export_print_plate_3mf(geometry) if export else None
    return geometry, stl_info, plate_info


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("build", help="generate the three STL files")
    sub.add_parser("validate", help="run geometry and kinematics checks and write validation.json")
    sub.add_parser("all", help="build STL files, validate, and write validation.json")
    args = parser.parse_args(argv)

    started = datetime.now(timezone.utc)
    geometry, stl_info, plate_info = command_build(export=args.command in ("build", "all"))
    if args.command in ("validate", "all"):
        report = validate(geometry, stl_info, plate_info)
        DOCS_DIR.mkdir(parents=True, exist_ok=True)
        report_path = DOCS_DIR / "validation.json"
        report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"wrote {report_path.relative_to(PROJECT_ROOT)}")
        print(json.dumps({"all_checks_passed": report["all_checks_passed"], "checks": report["checks"]}, indent=2))
        if not report["all_checks_passed"]:
            return 2
    if args.command in ("build", "all"):
        for key, info in (stl_info or {}).items():
            print(f"{key:10s} {info['file']:24s} {info['bytes']:>9,d} bytes  {info['triangles']:>6,d} tris")
        if plate_info:
            print(
                f"plate      {plate_info.get('file', 'orbit5_print_plate.3mf'):24s} "
                f"{plate_info.get('bytes', 0):>9,d} bytes  {plate_info.get('objects', '?')} objects"
            )
    elapsed = (datetime.now(timezone.utc) - started).total_seconds()
    print(f"done in {elapsed:.1f} s")
    return 0


if __name__ == "__main__":
    sys.exit(main())
