# -*- coding: utf-8 -*-
"""
PCB-ready monochrome line-art version of the 45 x 45 mm Harry Potter avatar.

No solid fills: this is intended for a single physical PCB layer such as
Top Silkscreen or Top Copper. Import it at 1:1 in millimetres, then assign the
desired line width (0.20-0.25 mm is a good starting point).
"""

from __future__ import annotations

import math
from pathlib import Path

import ezdxf
from ezdxf import colors, units
from ezdxf.addons.drawing import Frontend, RenderContext
from ezdxf.addons.drawing.config import BackgroundPolicy, Configuration, LineweightPolicy
from ezdxf.addons.drawing.layout import Page, Settings, Units
from ezdxf.addons.drawing.svg import SVGBackend

from harry_potter_avatar import Avatar, ellipse_points

HERE = Path(__file__).resolve().parent
OUT_DIR = HERE / "harry_potter_avatar_45x45"
DXF_PATH = OUT_DIR / "harry_potter_avatar_45x45_pcb_lineart.dxf"
SVG_PATH = OUT_DIR / "harry_potter_avatar_45x45_pcb_lineart.svg"
HTML_PATH = OUT_DIR / "pcb_lineart_preview.html"


def arc_points(cx, cy, rx, ry, start_deg, end_deg, count=36):
    pts = []
    for i in range(count + 1):
        a = math.radians(start_deg + (end_deg - start_deg) * i / count)
        pts.append((cx + rx * math.cos(a), cy + ry * math.sin(a)))
    return pts


def build():
    doc = ezdxf.new("R2013", setup=True)
    doc.units = units.MM
    doc.header["$INSUNITS"] = 4
    doc.header["$MEASUREMENT"] = 1
    doc.header["$LUNITS"] = 2
    doc.header["$LUPREC"] = 2
    doc.header["$PROJECTNAME"] = "Harry Potter avatar 45x45 mm - PCB line art"
    doc.header["$LIMMIN"] = (0, 0)
    doc.header["$LIMMAX"] = (45, 45)
    doc.layers.add(
        "PCB_ART",
        color=7,
        true_color=colors.rgb2int((0, 0, 0)),
        lineweight=25,
    )
    a = Avatar(doc)

    def stroke(cmds, lw=25):
        a.stroke(cmds, "PCB_ART", lw=lw, steps=24)

    def closed(cmds, lw=25):
        a.path(cmds, "PCB_ART", lw=lw, steps=28, fill=False)

    # ------------------------------------------------------------------
    # Badge rings
    # ------------------------------------------------------------------
    a.circle_outline(22.5, 22.5, 22.5, "PCB_ART", lw=30)
    a.circle_outline(22.5, 22.5, 21.55, "PCB_ART", lw=18)
    a.circle_outline(22.5, 22.5, 20.90, "PCB_ART", lw=25)

    # ------------------------------------------------------------------
    # Visible hair silhouette: outer contour + fringe hairline
    # ------------------------------------------------------------------
    hair = [
        ("M", 12.3, 33.8),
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
        ("C", 33.8, 25.2, 33.4, 26.2, 32.6, 26.7),
        ("C", 32.3, 28.8, 31.9, 30.6, 31.2, 32.2),
        ("C", 30.4, 33.2, 29.2, 33.7, 28.0, 33.7),
        ("C", 27.3, 33.0, 26.8, 32.4, 25.9, 32.1),
        ("C", 25.6, 31.2, 25.1, 30.7, 24.4, 30.9),
        ("C", 24.0, 31.9, 23.4, 32.5, 22.6, 32.7),
        ("C", 22.1, 31.7, 21.4, 31.1, 20.5, 31.3),
        ("C", 19.9, 32.4, 19.1, 33.0, 18.1, 33.2),
        ("C", 17.5, 32.1, 16.7, 31.5, 15.9, 31.8),
        ("C", 15.0, 33.0, 14.1, 33.5, 13.0, 33.5),
        ("C", 12.6, 33.6, 12.4, 33.7, 12.3, 33.8),
        ("Z",),
    ]
    closed(hair, lw=28)

    # A few internal hair strands
    stroke([("M", 14.2, 34.5), ("C", 14.5, 36.5, 15.5, 38.0, 17.0, 38.8)], lw=16)
    stroke([("M", 19.8, 33.5), ("C", 20.4, 35.2, 21.4, 36.5, 22.8, 37.2)], lw=16)
    stroke([("M", 25.0, 33.3), ("C", 26.0, 35.0, 27.0, 36.0, 28.4, 36.5)], lw=16)
    stroke([("M", 29.8, 33.2), ("C", 30.4, 34.5, 31.1, 35.4, 32.0, 36.0)], lw=16)
    stroke([("M", 21.5, 38.4), ("C", 22.5, 39.4, 23.7, 39.6, 24.8, 39.1)], lw=14)

    # ------------------------------------------------------------------
    # Face contour (only the part not hidden by hair)
    # ------------------------------------------------------------------
    face = [
        ("M", 32.0, 26.2),
        ("C", 32.4, 22.8, 31.4, 18.5, 28.8, 16.2),
        ("C", 26.8, 14.4, 24.8, 13.8, 22.5, 13.8),
        ("C", 20.2, 13.8, 18.2, 14.4, 16.2, 16.2),
        ("C", 13.6, 18.5, 12.6, 22.8, 13.0, 26.0),
        ("C", 13.1, 28.2, 13.5, 30.8, 13.9, 33.4),
    ]
    stroke(face, lw=25)

    # Ears: visible outer arcs only
    a.outline(arc_points(12.65, 24.45, 1.55, 2.0, 90, 270, 36), "PCB_ART", lw=22, closed=False)
    a.outline(arc_points(32.35, 24.45, 1.55, 2.0, -90, 90, 36), "PCB_ART", lw=22, closed=False)
    stroke([("M", 12.2, 23.3), ("C", 12.6, 24.1, 12.6, 24.9, 12.1, 25.7)], lw=16)
    stroke([("M", 32.8, 23.3), ("C", 32.4, 24.1, 32.4, 24.9, 32.9, 25.7)], lw=16)

    # ------------------------------------------------------------------
    # Glasses and eyes
    # ------------------------------------------------------------------
    for cx in (17.85, 27.15):
        a.circle_outline(cx, 24.25, 4.35, "PCB_ART", lw=26)
        a.circle_outline(cx, 24.25, 3.52, "PCB_ART", lw=22)

    # Bridge
    stroke([("M", 21.05, 25.35), ("C", 21.65, 24.85, 23.35, 24.85, 23.95, 25.35)], lw=25)
    stroke([("M", 21.05, 24.60), ("C", 21.70, 24.10, 23.30, 24.10, 23.95, 24.60)], lw=25)
    stroke([("M", 21.05, 25.35), ("L", 21.05, 24.60)], lw=22)
    stroke([("M", 23.95, 25.35), ("L", 23.95, 24.60)], lw=22)

    # Temple arms
    stroke([("M", 13.55, 25.45), ("C", 13.05, 25.75, 12.55, 25.75, 12.15, 25.50)], lw=30)
    stroke([("M", 31.45, 25.45), ("C", 31.95, 25.75, 32.45, 25.75, 32.85, 25.50)], lw=30)

    for cx in (17.85, 27.15):
        a.outline(ellipse_points(cx, 24.20, 2.15, 2.00, 72), "PCB_ART", lw=20)
        a.circle_outline(cx, 24.15, 1.32, "PCB_ART", lw=20)
        a.circle_outline(cx, 24.12, 0.63, "PCB_ART", lw=20)
        stroke(
            [("M", cx - 2.05, 25.15), ("C", cx - 1.15, 26.05, cx + 1.35, 26.05, cx + 2.05, 25.05)],
            lw=18,
        )

    # Eyebrows (outlines of the filled shapes)
    left_brow = [
        ("M", 14.75, 29.05),
        ("C", 16.15, 30.10, 18.25, 30.40, 20.00, 29.55),
        ("L", 19.80, 28.90),
        ("C", 18.15, 29.60, 16.50, 29.35, 15.10, 28.45),
        ("Z",),
    ]
    right_brow = [
        ("M", 25.00, 29.55),
        ("C", 26.65, 30.40, 28.80, 30.10, 30.20, 29.05),
        ("L", 29.90, 28.45),
        ("C", 28.55, 29.35, 26.85, 29.60, 25.20, 28.90),
        ("Z",),
    ]
    closed(left_brow, lw=20)
    closed(right_brow, lw=20)

    # Nose and smile
    stroke(
        [("M", 21.55, 21.75), ("C", 21.80, 21.00, 22.18, 20.72, 22.50, 20.78),
         ("C", 22.84, 20.84, 23.12, 21.12, 23.28, 21.68)],
        lw=24,
    )
    stroke(
        [("M", 19.55, 18.25), ("C", 20.90, 16.95, 24.15, 16.95, 25.45, 18.35)],
        lw=26,
    )
    stroke([("M", 25.45, 18.35), ("C", 25.55, 18.10, 25.55, 17.95, 25.50, 17.80)], lw=16)

    # Lightning scar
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
    closed(scar, lw=22)

    # ------------------------------------------------------------------
    # Scarf
    # ------------------------------------------------------------------
    # Tails first: open at the top where they disappear under the wrap
    left_tail = [
        ("M", 16.0, 11.6),
        ("L", 13.2, 5.0),
        ("L", 16.8, 4.2),
        ("L", 19.1, 11.2),
    ]
    stroke(left_tail, lw=25)

    L0, L1 = (17.2, 12.4), (13.2, 5.0)
    R0, R1 = (19.8, 11.8), (16.8, 4.2)
    for t0, t1 in ((0.17, 0.28), (0.45, 0.56), (0.72, 0.83)):
        for t in (t0, t1):
            stroke(
                [("M", L0[0] + (L1[0] - L0[0]) * t, L0[1] + (L1[1] - L0[1]) * t),
                 ("L", R0[0] + (R1[0] - R0[0]) * t, R0[1] + (R1[1] - R0[1]) * t)],
                lw=17,
            )
    for t in (0.18, 0.50, 0.82):
        x0 = L1[0] + (R1[0] - L1[0]) * t
        y0 = L1[1] + (R1[1] - L1[1]) * t
        stroke([("M", x0, y0), ("L", x0 - 0.15, y0 - 0.62)], lw=30)

    right_tail = [
        ("M", 27.2, 11.5),
        ("L", 30.7, 6.2),
        ("L", 33.3, 7.8),
        ("L", 29.3, 11.1),
    ]
    stroke(right_tail, lw=25)
    L0, L1 = (27.2, 11.5), (30.7, 6.2)
    R0, R1 = (29.3, 11.1), (33.3, 7.8)
    for t0, t1 in ((0.24, 0.35), (0.62, 0.73)):
        for t in (t0, t1):
            stroke(
                [("M", L0[0] + (L1[0] - L0[0]) * t, L0[1] + (L1[1] - L0[1]) * t),
                 ("L", R0[0] + (R1[0] - R0[0]) * t, R0[1] + (R1[1] - R0[1]) * t)],
                lw=17,
            )
    for t in (0.28, 0.72):
        x0 = 30.7 + (33.3 - 30.7) * t
        y0 = 6.2 + (7.8 - 6.2) * t
        stroke([("M", x0, y0), ("L", x0 + 0.15, y0 - 0.52)], lw=28)

    # Neck wrap
    wrap = [
        ("M", 15.6, 15.2),
        ("C", 18.2, 14.2, 20.2, 13.9, 22.5, 13.9),
        ("C", 24.8, 13.9, 26.8, 14.2, 29.4, 15.2),
        ("L", 29.8, 11.6),
        ("C", 27.0, 12.4, 24.8, 12.1, 22.5, 12.1),
        ("C", 20.2, 12.1, 18.0, 12.4, 15.2, 11.6),
        ("Z",),
    ]
    closed(wrap, lw=25)
    stroke(
        [("M", 16.0, 12.15), ("C", 19.8, 12.85, 25.2, 12.85, 28.9, 12.15)],
        lw=15,
    )

    # ------------------------------------------------------------------
    # Robe / shoulders, open at the neck where the scarf covers it
    # ------------------------------------------------------------------
    stroke([("M", 9.0, 7.4), ("C", 11.0, 11.2, 14.2, 13.0, 18.3, 13.5)], lw=25)
    stroke([("M", 26.7, 13.5), ("C", 30.8, 13.0, 34.0, 11.2, 36.0, 7.4)], lw=25)
    stroke(
        [("M", 36.0, 7.4), ("C", 33.0, 4.6, 28.0, 2.7, 22.5, 2.7),
         ("C", 17.0, 2.7, 12.0, 4.6, 9.0, 7.4)],
        lw=25,
    )
    stroke([("M", 11.2, 6.9), ("C", 12.2, 9.4, 13.6, 11.2, 15.5, 12.4)], lw=16)
    stroke([("M", 33.8, 6.9), ("C", 32.8, 9.4, 31.4, 11.2, 29.5, 12.4)], lw=16)

    return doc


def render(doc):
    backend = SVGBackend()
    ctx = RenderContext(doc)
    config = Configuration(
        background_policy=BackgroundPolicy.WHITE,
        lineweight_policy=LineweightPolicy.ABSOLUTE,
        lineweight_scaling=1.0,
        min_lineweight=0.12,
    )
    Frontend(ctx, backend, config=config).draw_layout(doc.modelspace())
    page = Page(45.0, 45.0, units=Units.mm)
    settings = Settings(fit_page=True, max_stroke_width=1.0, min_stroke_width=0.12)
    SVG_PATH.write_text(backend.get_string(page, settings=settings), encoding="utf-8")
    HTML_PATH.write_text(
        """<!doctype html>
<html><head><meta charset="utf-8"><style>
html,body{margin:0;width:1200px;height:1200px;background:#fff;overflow:hidden}
img{display:block;width:1200px;height:1200px}
</style></head><body><img src="harry_potter_avatar_45x45_pcb_lineart.svg"></body></html>""",
        encoding="utf-8",
    )


def main():
    OUT_DIR.mkdir(exist_ok=True)
    doc = build()
    msp = doc.modelspace()
    msp.dxf.extmin = (0.0, 0.0, 0.0)
    msp.dxf.extmax = (45.0, 45.0, 0.0)
    doc.update_extents()
    audit = doc.audit()
    if audit.has_errors:
        for error in audit.errors:
            print(error)
        raise SystemExit(1)
    doc.saveas(DXF_PATH)
    render(doc)
    print(f"DXF: {DXF_PATH}")
    print(f"SVG: {SVG_PATH}")
    print(f"HTML: {HTML_PATH}")
    print(f"Entities: {len(msp)}")


if __name__ == "__main__":
    main()
