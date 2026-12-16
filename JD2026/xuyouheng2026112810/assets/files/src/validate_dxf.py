#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Independent validation of the generated DXF: audit, closure, area, entities, render."""
import os, math
os.environ['EZDXF_DISABLE_C_EXT'] = '1'
import ezdxf
from ezdxf import recover, path as ezpath
from PIL import Image, ImageDraw

DXF = r'C:\deepseek\sw_2d_dxf\90x90_mounting_plate.dxf'
OUT = r'C:\deepseek\sw_2d_dxf\dxf_geometry_check.png'

doc, auditor = recover.readfile(DXF)
print('version      :', doc.dxfversion)
print('units        :', doc.units, '(4 = mm)')
print('INSUNITS     :', doc.header.get('$INSUNITS'))
print('MEASUREMENT  :', doc.header.get('$MEASUREMENT'))
print('audit errors :', len(auditor.errors))
print('audit fixes  :', len(auditor.fixes))

msp = doc.modelspace()
plines = list(msp.query('LWPOLYLINE'))
circles = list(msp.query('CIRCLE'))
print('lwpolylines  :', len(plines))
print('circles      :', len(circles))

for i, pl in enumerate(plines):
    pts = list(pl.get_points('xyb'))
    print(f'  polyline {i}: closed={pl.closed} vertices={len(pts)} bulges={[round(v[2],6) for v in pts]}')
for c in circles:
    print(f'  circle: center=({c.dxf.center.x:.3f},{c.dxf.center.y:.3f}) r={c.dxf.radius:.3f} d={2*c.dxf.radius:.3f} layer={c.dxf.layer}')

# flatten and area/perimeter
def flat_points(entity, sag=0.02):
    p = ezpath.make_path(entity)
    return [(v.x, v.y) for v in p.flattening(sag)]

area = 0.0
perim = 0.0
for pl in plines:
    pts = flat_points(pl)
    if pts[0] != pts[-1]:
        pts.append(pts[0])
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        area += x1 * y2 - x2 * y1
        perim += math.hypot(x2 - x1, y2 - y1)
area = abs(area) / 2.0
print(f'outer area   : {area:.3f} mm^2 (expected {7700 + 100*math.pi:.3f})')
print(f'outer perim  : {perim:.3f} mm (expected {280 + 20*math.pi:.3f})')

hole_area = sum(math.pi * c.dxf.radius**2 for c in circles)
hole_perim = sum(2 * math.pi * c.dxf.radius for c in circles)
print(f'holes area   : {hole_area:.3f} mm^2')
print(f'holes perim  : {hole_perim:.3f} mm')
print(f'net area     : {area - hole_area:.3f} mm^2')
print(f'cut length   : {perim + hole_perim:.3f} mm')

# render from DXF only
W = H = 700
S = 6.6
CX = CY = 350
img = Image.new('RGB', (W, H), 'white')
d = ImageDraw.Draw(img)

def px(x, y):
    return (CX + x * S, CY - y * S)

for pl in plines:
    pts = [px(x, y) for x, y in flat_points(pl, 0.05)]
    d.line(pts, fill='black', width=3, joint='curve')
for c in circles:
    cx, cy, r = c.dxf.center.x, c.dxf.center.y, c.dxf.radius
    box = [px(cx - r, cy + r), px(cx + r, cy - r)]
    d.ellipse([box[0][0], box[0][1], box[1][0], box[1][1]], outline='black', width=3)

d.text((20, 20), 'Rendered directly from 90x90_mounting_plate.dxf', fill='#334155')
d.text((20, 44), 'All dimensions in mm; outer extents 90.000 x 90.000', fill='#334155')
img.save(OUT, 'PNG')
print('rendered     :', OUT)
