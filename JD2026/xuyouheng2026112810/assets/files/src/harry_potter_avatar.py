# -*- coding: utf-8 -*-
"""
Create a 45 x 45 mm cartoon Harry Potter avatar as a color DXF.

The artwork is a flat, badge-style vector portrait drawn with closed
polylines/hatches, so it stays clean at small sizes and is easy to recolor
layer by layer in any CAD application.
"""

from __future__ import annotations

import math
from pathlib import Path

import ezdxf
from ezdxf import colors
from ezdxf.addons.drawing import Frontend, RenderContext
from ezdxf.addons.drawing.config import BackgroundPolicy, Configuration, LineweightPolicy
from ezdxf.addons.drawing.layout import Page, Settings, Units
from ezdxf.addons.drawing.svg import SVGBackend
from ezdxf import units

HERE = Path(__file__).resolve().parent
OUT_DIR = HERE / "harry_potter_avatar_45x45"
DXF_PATH = OUT_DIR / "harry_potter_avatar_45x45.dxf"
SVG_PATH = OUT_DIR / "harry_potter_avatar_45x45_preview.svg"
HTML_PATH = OUT_DIR / "preview.html"

# ---------------------------------------------------------------------------
# Palette
# ---------------------------------------------------------------------------
PARCHMENT = (0xF5, 0xE5, 0xC7)
PARCHMENT_DARK = (0xDF, 0xC7, 0x9C)
BURGUNDY = (0x6E, 0x1B, 0x2A)
BURGUNDY_DARK = (0x49, 0x0E, 0x1A)
GOLD = (0xD6, 0xA4, 0x4C)
GOLD_DARK = (0xA9, 0x76, 0x24)
SKIN = (0xF2, 0xC3, 0x9E)
SKIN_SHADOW = (0xDE, 0x9E, 0x77)
BLUSH = (0xE8, 0xA6, 0x84)
HAIR = (0x27, 0x1D, 0x1A)
HAIR_HIGHLIGHT = (0x4E, 0x3A, 0x31)
ROBE = (0x2E, 0x2A, 0x33)
ROBE_HIGHLIGHT = (0x4B, 0x45, 0x55)
SCARF_RED = (0x8D, 0x21, 0x33)
SCARF_DARK = (0x5E, 0x12, 0x21)
SCARF_GOLD = (0xE0, 0xAD, 0x4B)
GLASSES = (0x2B, 0x22, 0x1F)
LENS = (0xF7, 0xF1, 0xE1)
EYE_WHITE = (0xFF, 0xFC, 0xF4)
EYE_GREEN = (0x3F, 0x79, 0x4C)
EYE_DARK = (0x18, 0x2B, 0x1E)
SCAR = (0xB4, 0x57, 0x49)
SCAR_DARK = (0x7E, 0x31, 0x29)
MOUTH = (0x7A, 0x2D, 0x2B)
WHITE = (0xFF, 0xFF, 0xFF)

# ---------------------------------------------------------------------------
# Geometry helpers
# ---------------------------------------------------------------------------


def cubic(p0, p1, p2, p3, t):
    mt = 1.0 - t
    x = (
        mt * mt * mt * p0[0]
        + 3 * mt * mt * t * p1[0]
        + 3 * mt * t * t * p2[0]
        + t * t * t * p3[0]
    )
    y = (
        mt * mt * mt * p0[1]
        + 3 * mt * mt * t * p1[1]
        + 3 * mt * t * t * p2[1]
        + t * t * t * p3[1]
    )
    return (x, y)


def flatten(commands, steps=24, closed=True):
    """Flatten a small path language (M/L/C/Z) to a list of 2D points."""
    pts = []
    current = None
    for cmd in commands:
        kind = cmd[0]
        if kind == "M":
            current = (cmd[1], cmd[2])
            pts.append(current)
        elif kind == "L":
            current = (cmd[1], cmd[2])
            pts.append(current)
        elif kind == "C":
            p0 = current
            p1 = (cmd[1], cmd[2])
            p2 = (cmd[3], cmd[4])
            p3 = (cmd[5], cmd[6])
            for i in range(1, steps + 1):
                pts.append(cubic(p0, p1, p2, p3, i / steps))
            current = p3
        elif kind == "Z":
            pass
        else:
            raise ValueError(f"Unknown path command: {kind}")
    if closed and len(pts) > 1:
        if math.dist(pts[0], pts[-1]) < 1e-7:
            pts.pop()
    return pts


def ellipse_points(cx, cy, rx, ry, count=72):
    return [
        (cx + rx * math.cos(2 * math.pi * i / count),
         cy + ry * math.sin(2 * math.pi * i / count))
        for i in range(count)
    ]


# ---------------------------------------------------------------------------
# DXF drawing helpers
# ---------------------------------------------------------------------------

LAYERS = [
    # name, RGB, ACI fallback, default lineweight
    ("FRAME_RING", BURGUNDY, 1, 35),
    ("FRAME_EDGE", BURGUNDY_DARK, 1, 50),
    ("FRAME_GOLD", GOLD, 2, 35),
    ("BACKGROUND", PARCHMENT, 2, 20),
    ("ROBE", ROBE, 8, 30),
    ("ROBE_DETAIL", ROBE_HIGHLIGHT, 8, 18),
    ("SKIN", SKIN, 30, 25),
    ("SKIN_DETAIL", SKIN_SHADOW, 30, 18),
    ("HAIR", HAIR, 8, 30),
    ("HAIR_HIGHLIGHT", HAIR_HIGHLIGHT, 8, 18),
    ("SCARF_RED", SCARF_RED, 1, 28),
    ("SCARF_DARK", SCARF_DARK, 1, 25),
    ("SCARF_GOLD", SCARF_GOLD, 2, 18),
    ("GLASSES", GLASSES, 8, 25),
    ("LENS", LENS, 9, 15),
    ("EYE_WHITE", EYE_WHITE, 7, 15),
    ("EYE_GREEN", EYE_GREEN, 3, 15),
    ("EYE_DARK", EYE_DARK, 8, 15),
    ("BLUSH", BLUSH, 30, 15),
    ("SCAR", SCAR, 1, 18),
    ("SCAR_DARK", SCAR_DARK, 1, 15),
    ("MOUTH", MOUTH, 1, 25),
    ("HIGHLIGHT", WHITE, 7, 15),
]


VALID_LINEWEIGHTS = (0, 5, 9, 13, 15, 18, 20, 25, 30, 35, 40, 50, 53, 60, 70, 80, 90, 100, 106, 120, 140, 158, 200, 211)


def snap_lw(value):
    """Snap a lineweight in 1/100 mm to the nearest value DXF accepts."""
    return min(VALID_LINEWEIGHTS, key=lambda candidate: abs(candidate - value))


class Avatar:
    def __init__(self, doc):
        self.doc = doc
        self.msp = doc.modelspace()
        self.order = []

    def layer(self, name):
        return name

    def _register(self, entity):
        self.order.append(entity)
        return entity

    def hatch(self, points, layer):
        h = self.msp.add_hatch(dxfattribs={"layer": layer})
        h.set_solid_fill(color=7, rgb=dict((n, rgb) for n, rgb, _a, _l in LAYERS)[layer])
        if len(points) < 3:
            raise ValueError("Hatch needs at least 3 points")
        h.paths.add_polyline_path(points, is_closed=True)
        return self._register(h)

    def circle_fill(self, cx, cy, r, layer, count=120):
        return self.hatch(ellipse_points(cx, cy, r, r, count), layer)

    def ellipse_fill(self, cx, cy, rx, ry, layer, count=72):
        return self.hatch(ellipse_points(cx, cy, rx, ry, count), layer)

    def outline(self, points, layer, lw=25, closed=True):
        e = self.msp.add_lwpolyline(
            points,
            close=closed,
            dxfattribs={"layer": layer, "lineweight": snap_lw(lw), "color": 256},
        )
        return self._register(e)

    def path(self, commands, layer, lw=25, steps=24, closed=True, fill=False):
        points = flatten(commands, steps=steps, closed=closed)
        if fill:
            self.hatch(points, layer)
        return self.outline(points, layer, lw=lw, closed=closed)

    def circle_outline(self, cx, cy, r, layer, lw=25):
        e = self.msp.add_circle(
            (cx, cy), r,
            dxfattribs={"layer": layer, "lineweight": snap_lw(lw), "color": 256},
        )
        return self._register(e)

    def stroke(self, commands, layer, lw=18, steps=20):
        return self.path(commands, layer, lw=lw, steps=steps, closed=False)


def build_document():
    doc = ezdxf.new("R2013", setup=True)
    doc.units = units.MM
    doc.header["$INSUNITS"] = 4  # millimeters
    doc.header["$MEASUREMENT"] = 1
    doc.header["$LUNITS"] = 2
    doc.header["$LUPREC"] = 2
    doc.header["$SORTENTS"] = 127
    doc.header["$PROJECTNAME"] = "Harry Potter cartoon avatar 45x45 mm"
    doc.header["$LIMMIN"] = (0, 0)
    doc.header["$LIMMAX"] = (45, 45)
    doc.header["$EXTMIN"] = (0, 0, 0)
    doc.header["$EXTMAX"] = (45, 45, 0)

    for name, rgb, aci, lw in LAYERS:
        doc.layers.add(
            name,
            color=aci,
            true_color=colors.rgb2int(rgb),
            lineweight=snap_lw(lw),
        )
    doc.layers.get("0").dxf.color = 7

    a = Avatar(doc)

    # ------------------------------------------------------------------
    # Badge frame: 45 mm outer diameter, centered on a 45 x 45 canvas
    # ------------------------------------------------------------------
    a.circle_fill(22.5, 22.5, 22.5, "FRAME_RING")
    a.circle_fill(22.5, 22.5, 20.9, "BACKGROUND")
    a.circle_outline(22.5, 22.5, 22.5, "FRAME_EDGE", lw=50)
    a.circle_outline(22.5, 22.5, 21.55, "FRAME_GOLD", lw=35)
    a.circle_outline(22.5, 22.5, 20.90, "FRAME_GOLD", lw=25)

    # ------------------------------------------------------------------
    # Robe / shoulders
    # ------------------------------------------------------------------
    robe = [
        ("M", 9.0, 7.4),
        ("C", 11.0, 11.2, 14.2, 13.0, 18.3, 13.5),
        ("L", 26.7, 13.5),
        ("C", 30.8, 13.0, 34.0, 11.2, 36.0, 7.4),
        ("C", 33.0, 4.6, 28.0, 2.7, 22.5, 2.7),
        ("C", 17.0, 2.7, 12.0, 4.6, 9.0, 7.4),
        ("Z",),
    ]
    a.path(robe, "ROBE", lw=30, steps=32, fill=True)

    a.stroke(
        [("M", 11.2, 6.9), ("C", 12.2, 9.4, 13.6, 11.2, 15.5, 12.4)],
        "ROBE_DETAIL", lw=18,
    )
    a.stroke(
        [("M", 33.8, 6.9), ("C", 32.8, 9.4, 31.4, 11.2, 29.5, 12.4)],
        "ROBE_DETAIL", lw=18,
    )
    a.stroke(
        [("M", 18.4, 13.4), ("C", 18.8, 12.6, 19.2, 12.2, 19.7, 12.0)],
        "ROBE_DETAIL", lw=18,
    )
    a.stroke(
        [("M", 26.6, 13.4), ("C", 26.2, 12.6, 25.8, 12.2, 25.3, 12.0)],
        "ROBE_DETAIL", lw=18,
    )

    # ------------------------------------------------------------------
    # Neck (mostly hidden by the scarf and jaw)
    # ------------------------------------------------------------------
    neck = [
        ("M", 19.2, 14.8),
        ("L", 19.2, 12.7),
        ("C", 19.2, 12.3, 19.8, 12.1, 20.4, 12.1),
        ("L", 24.6, 12.1),
        ("C", 25.2, 12.1, 25.8, 12.3, 25.8, 12.7),
        ("L", 25.8, 14.8),
        ("Z",),
    ]
    a.path(neck, "SKIN", lw=25, steps=16, fill=True)

    # ------------------------------------------------------------------
    # Scarf tails, wrap and knot
    # ------------------------------------------------------------------
    right_tail = [
        ("M", 27.0, 12.2),
        ("L", 30.7, 6.2),
        ("L", 33.3, 7.8),
        ("L", 29.4, 12.7),
        ("Z",),
    ]
    a.path(right_tail, "SCARF_RED", lw=26, steps=8, fill=True)

    # Two gold bands across the right tail
    L0, L1 = (27.0, 12.2), (30.7, 6.2)
    R0, R1 = (29.4, 12.7), (33.3, 7.8)
    for t0, t1 in ((0.24, 0.35), (0.62, 0.73)):
        band = [
            (L0[0] + (L1[0] - L0[0]) * t0, L0[1] + (L1[1] - L0[1]) * t0),
            (L0[0] + (L1[0] - L0[0]) * t1, L0[1] + (L1[1] - L0[1]) * t1),
            (R0[0] + (R1[0] - R0[0]) * t1, R0[1] + (R1[1] - R0[1]) * t1),
            (R0[0] + (R1[0] - R0[0]) * t0, R0[1] + (R1[1] - R0[1]) * t0),
        ]
        a.hatch(band, "SCARF_GOLD")

    left_tail = [
        ("M", 17.2, 12.4),
        ("L", 13.2, 5.0),
        ("L", 16.8, 4.2),
        ("L", 19.8, 11.8),
        ("Z",),
    ]
    a.path(left_tail, "SCARF_RED", lw=26, steps=8, fill=True)

    L0, L1 = (17.2, 12.4), (13.2, 5.0)
    R0, R1 = (19.8, 11.8), (16.8, 4.2)
    for t0, t1 in ((0.17, 0.28), (0.45, 0.56), (0.72, 0.83)):
        band = [
            (L0[0] + (L1[0] - L0[0]) * t0, L0[1] + (L1[1] - L0[1]) * t0),
            (L0[0] + (L1[0] - L0[0]) * t1, L0[1] + (L1[1] - L0[1]) * t1),
            (R0[0] + (R1[0] - R0[0]) * t1, R0[1] + (R1[1] - R0[1]) * t1),
            (R0[0] + (R1[0] - R0[0]) * t0, R0[1] + (R1[1] - R0[1]) * t0),
        ]
        a.hatch(band, "SCARF_GOLD")

    # Tassels on the left tail
    for t in (0.18, 0.50, 0.82):
        x0 = L1[0] + (R1[0] - L1[0]) * t
        y0 = L1[1] + (R1[1] - L1[1]) * t
        a.stroke([("M", x0, y0), ("L", x0 - 0.15, y0 - 0.62)], "SCARF_RED", lw=35, steps=1)
    # Tassels on the right tail
    for t in (0.28, 0.72):
        x0 = 30.7 + (33.3 - 30.7) * t
        y0 = 6.2 + (7.8 - 6.2) * t
        a.stroke([("M", x0, y0), ("L", x0 + 0.15, y0 - 0.52)], "SCARF_RED", lw=32, steps=1)

    # Neck wrap: a compact band under the jaw, with the ends tucked behind it
    wrap = [
        ("M", 15.6, 15.2),
        ("C", 18.2, 14.2, 20.2, 13.9, 22.5, 13.9),
        ("C", 24.8, 13.9, 26.8, 14.2, 29.4, 15.2),
        ("L", 29.8, 11.6),
        ("C", 27.0, 12.4, 24.8, 12.1, 22.5, 12.1),
        ("C", 20.2, 12.1, 18.0, 12.4, 15.2, 11.6),
        ("Z",),
    ]
    a.path(wrap, "SCARF_RED", lw=28, steps=28, fill=True)

    a.stroke(
        [("M", 16.0, 12.15), ("C", 19.8, 12.85, 25.2, 12.85, 28.9, 12.15)],
        "SCARF_DARK", lw=16, steps=24,
    )

    # ------------------------------------------------------------------
    # Back hair silhouette
    # ------------------------------------------------------------------
    hair_back = [
        ("M", 11.9, 24.0),
        ("C", 11.0, 27.0, 11.1, 30.8, 12.3, 33.8),
        ("C", 12.1, 37.2, 14.2, 39.7, 16.8, 40.2),
        ("L", 15.9, 41.0),
        ("L", 17.2, 40.2),
        ("L", 18.1, 40.7),
        ("C", 18.8, 42.0, 20.5, 42.7, 22.2, 42.4),
        ("C", 24.1, 42.9, 26.1, 42.2, 26.7, 40.7),
        ("L", 28.2, 41.8),
        ("L", 27.5, 40.2),
        ("L", 28.7, 40.4),
        ("C", 31.1, 40.8, 33.2, 38.6, 33.4, 35.3),
        ("C", 34.8, 32.1, 34.9, 27.5, 34.0, 24.0),
        ("C", 33.3, 21.6, 32.1, 20.2, 30.4, 19.6),
        ("C", 25.0, 18.4, 20.0, 18.4, 16.8, 19.7),
        ("C", 14.8, 20.2, 12.8, 21.4, 11.9, 24.0),
        ("Z",),
    ]
    a.path(hair_back, "HAIR", lw=30, steps=32, fill=True)

    # ------------------------------------------------------------------
    # Ears (behind the face)
    # ------------------------------------------------------------------
    a.ellipse_fill(12.65, 24.45, 1.55, 2.0, "SKIN", count=64)
    a.outline(ellipse_points(12.65, 24.45, 1.55, 2.0, 64), "SKIN_DETAIL", lw=22)
    a.ellipse_fill(32.35, 24.45, 1.55, 2.0, "SKIN", count=64)
    a.outline(ellipse_points(32.35, 24.45, 1.55, 2.0, 64), "SKIN_DETAIL", lw=22)

    # ------------------------------------------------------------------
    # Face
    # ------------------------------------------------------------------
    face = [
        ("M", 22.5, 34.2),
        ("C", 27.8, 34.2, 31.4, 31.0, 32.0, 26.0),
        ("C", 32.4, 22.8, 31.4, 18.5, 28.8, 16.2),
        ("C", 26.8, 14.4, 24.8, 13.8, 22.5, 13.8),
        ("C", 20.2, 13.8, 18.2, 14.4, 16.2, 16.2),
        ("C", 13.6, 18.5, 12.6, 22.8, 13.0, 26.0),
        ("C", 13.6, 31.0, 17.2, 34.2, 22.5, 34.2),
        ("Z",),
    ]
    a.path(face, "SKIN", lw=28, steps=36, fill=True)

    # Inner-ear curves
    a.stroke(
        [("M", 12.0, 23.4), ("C", 12.4, 24.1, 12.4, 24.9, 11.9, 25.6)],
        "SKIN_DETAIL", lw=16, steps=14,
    )
    a.stroke(
        [("M", 33.0, 23.4), ("C", 32.6, 24.1, 32.6, 24.9, 33.1, 25.6)],
        "SKIN_DETAIL", lw=16, steps=14,
    )

    # Blush
    a.ellipse_fill(16.35, 20.55, 1.65, 0.85, "BLUSH", count=48)
    a.ellipse_fill(28.65, 20.55, 1.65, 0.85, "BLUSH", count=48)

    # Nose: a simple button nose just below the bridge
    a.stroke(
        [("M", 21.55, 21.75), ("C", 21.80, 21.00, 22.18, 20.72, 22.50, 20.78),
         ("C", 22.84, 20.84, 23.12, 21.12, 23.28, 21.68)],
        "SKIN_DETAIL", lw=30, steps=20,
    )

    # Mouth: a small, friendly half-smile
    a.stroke(
        [("M", 19.55, 18.25), ("C", 20.9, 16.95, 24.15, 16.95, 25.45, 18.35)],
        "MOUTH", lw=28, steps=24,
    )
    a.stroke(
        [("M", 25.45, 18.35), ("C", 25.55, 18.1, 25.55, 17.95, 25.5, 17.8)],
        "MOUTH", lw=18, steps=8,
    )

    # Lightning scar on the exposed right forehead
    scar = [
        ("M", 28.95, 33.45),
        ("L", 27.85, 31.85),
        ("L", 28.85, 31.68),
        ("L", 28.20, 30.65),
        ("L", 30.10, 32.15),
        ("L", 29.08, 32.32),
        ("L", 29.82, 33.40),
        ("Z",),
    ]
    a.hatch(flatten(scar, steps=4, closed=True), "SCAR")
    a.outline(flatten(scar, steps=4, closed=True), "SCAR_DARK", lw=15)

    # Eyebrows
    left_brow = [
        ("M", 14.75, 29.05),
        ("C", 16.15, 30.10, 18.25, 30.40, 20.00, 29.55),
        ("L", 19.80, 28.90),
        ("C", 18.15, 29.60, 16.50, 29.35, 15.10, 28.45),
        ("Z",),
    ]
    a.path(left_brow, "HAIR", lw=12, steps=20, fill=True)
    right_brow = [
        ("M", 25.00, 29.55),
        ("C", 26.65, 30.40, 28.80, 30.10, 30.20, 29.05),
        ("L", 29.90, 28.45),
        ("C", 28.55, 29.35, 26.85, 29.60, 25.20, 28.90),
        ("Z",),
    ]
    a.path(right_brow, "HAIR", lw=12, steps=20, fill=True)

    # ------------------------------------------------------------------
    # Fringe and hair highlights (over the forehead)
    # ------------------------------------------------------------------
    fringe = [
        ("M", 12.8, 33.4),
        ("C", 13.0, 35.8, 14.8, 37.5, 17.2, 37.9),
        ("C", 20.4, 38.5, 24.0, 37.5, 26.4, 35.5),
        ("C", 28.2, 36.9, 30.8, 36.3, 32.0, 34.3),
        ("C", 33.2, 32.3, 33.4, 29.3, 32.6, 26.7),
        ("C", 32.3, 28.8, 31.9, 30.6, 31.2, 32.2),
        ("C", 30.4, 33.2, 29.2, 33.7, 28.0, 33.7),
        ("C", 27.3, 33.0, 26.8, 32.4, 25.9, 32.1),
        ("C", 25.6, 31.2, 25.1, 30.7, 24.4, 30.9),
        ("C", 24.0, 31.9, 23.4, 32.5, 22.6, 32.7),
        ("C", 22.1, 31.7, 21.4, 31.1, 20.5, 31.3),
        ("C", 19.9, 32.4, 19.1, 33.0, 18.1, 33.2),
        ("C", 17.5, 32.1, 16.7, 31.5, 15.9, 31.8),
        ("C", 15.0, 33.0, 14.1, 33.5, 13.0, 33.5),
        ("Z",),
    ]
    a.path(fringe, "HAIR", lw=26, steps=28, fill=True)

    # Hair shine
    a.stroke(
        [("M", 14.9, 36.0), ("C", 16.2, 37.8, 18.5, 38.8, 20.8, 38.6)],
        "HAIR_HIGHLIGHT", lw=20, steps=24,
    )
    a.stroke(
        [("M", 24.2, 39.4), ("C", 26.4, 39.4, 28.5, 38.1, 29.7, 36.4)],
        "HAIR_HIGHLIGHT", lw=18, steps=24,
    )
    a.stroke(
        [("M", 12.9, 28.4), ("C", 13.0, 30.4, 13.7, 32.2, 15.0, 33.6)],
        "HAIR_HIGHLIGHT", lw=16, steps=20,
    )
    a.stroke(
        [("M", 32.8, 30.2), ("C", 32.6, 32.1, 31.8, 33.6, 30.6, 34.8)],
        "HAIR_HIGHLIGHT", lw=16, steps=20,
    )
    a.stroke(
        [("M", 21.0, 39.4), ("C", 21.8, 40.1, 22.8, 40.2, 23.7, 39.7)],
        "HAIR_HIGHLIGHT", lw=14, steps=14,
    )

    # ------------------------------------------------------------------
    # Glasses
    # ------------------------------------------------------------------
    # Temple arms first, so the rims sit on top
    a.stroke(
        [("M", 13.65, 25.45), ("C", 13.15, 25.75, 12.55, 25.75, 12.05, 25.50)],
        "GLASSES", lw=45, steps=12,
    )
    a.stroke(
        [("M", 31.35, 25.45), ("C", 31.85, 25.75, 32.45, 25.75, 32.95, 25.50)],
        "GLASSES", lw=45, steps=12,
    )
    # Bridge
    bridge = [
        ("M", 21.05, 25.35),
        ("C", 21.65, 24.85, 23.35, 24.85, 23.95, 25.35),
        ("L", 23.95, 24.60),
        ("C", 23.30, 24.10, 21.70, 24.10, 21.05, 24.60),
        ("Z",),
    ]
    a.path(bridge, "GLASSES", lw=12, steps=16, fill=True)

    # Outer dark rims and pale lenses
    for cx in (17.85, 27.15):
        a.circle_fill(cx, 24.25, 4.35, "GLASSES", count=160)
        a.circle_fill(cx, 24.25, 3.52, "LENS", count=140)
        a.circle_outline(cx, 24.25, 4.35, "GLASSES", lw=16)

    # Eye whites
    a.ellipse_fill(17.85, 24.20, 2.15, 2.00, "EYE_WHITE", count=72)
    a.ellipse_fill(27.15, 24.20, 2.15, 2.00, "EYE_WHITE", count=72)

    # Irises and pupils
    for cx in (17.85, 27.15):
        a.ellipse_fill(cx, 24.15, 1.32, 1.42, "EYE_GREEN", count=64)
        a.ellipse_fill(cx, 24.12, 0.63, 0.72, "EYE_DARK", count=48)
        a.ellipse_fill(cx - 0.40, 24.72, 0.26, 0.30, "HIGHLIGHT", count=24)
        a.ellipse_fill(cx + 0.42, 23.65, 0.14, 0.16, "HIGHLIGHT", count=18)
        # Upper lid line
        a.stroke(
            [("M", cx - 2.05, 25.15), ("C", cx - 1.15, 26.05, cx + 1.35, 26.05, cx + 2.05, 25.05)],
            "EYE_DARK", lw=18, steps=20,
        )

    # Lens glints
    a.stroke(
        [("M", 14.75, 26.55), ("C", 15.05, 27.45, 15.75, 28.05, 16.65, 28.30)],
        "HIGHLIGHT", lw=30, steps=16,
    )
    a.stroke(
        [("M", 24.05, 26.55), ("C", 24.35, 27.45, 25.05, 28.05, 25.95, 28.30)],
        "HIGHLIGHT", lw=30, steps=16,
    )

    return doc, a


def add_redraw_order(doc, avatar):
    ordered = [e for e in avatar.order if e.is_alive]
    doc.modelspace().set_redraw_order(
        {e.dxf.handle: f"{0x1000 + i:X}" for i, e in enumerate(ordered)}
    )


def render_preview(doc):
    msp = doc.modelspace()
    backend = SVGBackend()
    ctx = RenderContext(doc)
    config = Configuration(
        background_policy=BackgroundPolicy.WHITE,
        lineweight_policy=LineweightPolicy.ABSOLUTE,
        lineweight_scaling=1.0,
        min_lineweight=0.12,
    )
    frontend = Frontend(ctx, backend, config=config)
    frontend.draw_layout(msp)
    page = Page(45.0, 45.0, units=Units.mm)
    settings = Settings(fit_page=True, max_stroke_width=1.2, min_stroke_width=0.12)
    svg = backend.get_string(page, settings=settings)
    SVG_PATH.write_text(svg, encoding="utf-8")

    HTML_PATH.write_text(
        """<!doctype html>
<html><head><meta charset="utf-8"><style>
html,body{margin:0;width:1200px;height:1200px;background:#ffffff;overflow:hidden}
img{display:block;width:1200px;height:1200px}
</style></head><body><img src="harry_potter_avatar_45x45_preview.svg"></body></html>""",
        encoding="utf-8",
    )


def main():
    OUT_DIR.mkdir(exist_ok=True)
    doc, avatar = build_document()
    add_redraw_order(doc, avatar)

    auditor = doc.audit()
    if auditor.has_errors:
        print("AUDIT ERRORS:")
        for error in auditor.errors:
            print(" ", error)
        raise SystemExit(1)
    if auditor.has_fixes:
        print(f"Audit fixes applied: {len(auditor.fixes)}")

    msp = doc.modelspace()
    msp.dxf.extmin = (0.0, 0.0, 0.0)
    msp.dxf.extmax = (45.0, 45.0, 0.0)
    doc.update_extents()

    doc.saveas(DXF_PATH)
    render_preview(doc)
    print(f"DXF : {DXF_PATH}")
    print(f"SVG : {SVG_PATH}")
    print(f"HTML: {HTML_PATH}")
    print(f"Entities: {len(doc.modelspace())}")


if __name__ == "__main__":
    main()
