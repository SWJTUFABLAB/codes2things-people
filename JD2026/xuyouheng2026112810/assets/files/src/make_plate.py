#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Generate a 90 x 90 mm mounting plate DXF (mm units) and a dimensioned preview."""
import os, math
os.environ['EZDXF_DISABLE_C_EXT'] = '1'
import ezdxf
from ezdxf import units
from PIL import Image, ImageDraw, ImageFont

OUT_DIR = r'C:\deepseek\sw_2d_dxf'
DXF_PATH = os.path.join(OUT_DIR, '90x90_mounting_plate.dxf')
PNG_PATH = os.path.join(OUT_DIR, '90x90_mounting_plate_preview.png')

# ---------------- geometry (mm) ----------------
HALF = 45.0
R = 10.0
BORE_D = 30.0
HOLE_D = 6.5
HOLE_PITCH = 60.0
HOLE_XY = HOLE_PITCH / 2.0

BULGE = math.tan(math.radians(90.0) / 4.0)
holes = [(HOLE_XY, HOLE_XY), (HOLE_XY, -HOLE_XY),
         (-HOLE_XY, -HOLE_XY), (-HOLE_XY, HOLE_XY)]

# ---------------- DXF ----------------
doc = ezdxf.new('R2013', setup=True)
doc.units = units.MM
doc.header['$INSUNITS'] = 4
doc.header['$MEASUREMENT'] = 1
doc.header['$LUNITS'] = 2
doc.header['$LUPREC'] = 3

if 'CUT' not in doc.layers:
    doc.layers.add('CUT', color=7, linetype='CONTINUOUS', lineweight=25)
msp = doc.modelspace()

verts = [
    (-HALF + R, -HALF, 0.0),
    (HALF - R, -HALF, BULGE),
    (HALF, -HALF + R, 0.0),
    (HALF, HALF - R, BULGE),
    (HALF - R, HALF, 0.0),
    (-HALF + R, HALF, BULGE),
    (-HALF, HALF - R, 0.0),
    (-HALF, -HALF + R, BULGE),
]
msp.add_lwpolyline(verts, format='xyb', close=True, dxfattribs={'layer': 'CUT'})
msp.add_circle((0, 0), BORE_D / 2.0, dxfattribs={'layer': 'CUT'})
for x, y in holes:
    msp.add_circle((x, y), HOLE_D / 2.0, dxfattribs={'layer': 'CUT'})

doc.header['$EXTMIN'] = (-HALF, -HALF, 0.0)
doc.header['$EXTMAX'] = (HALF, HALF, 0.0)
doc.saveas(DXF_PATH)

# ---------------- validation ----------------
from ezdxf import recover
doc2, auditor = recover.readfile(DXF_PATH)
print('DXF version:', doc2.dxfversion)
print('units:', doc2.units)
print('audit errors:', len(auditor.errors), 'fixes:', len(auditor.fixes))
for e in auditor.errors[:10]:
    print('  ERROR:', e)
for f in auditor.fixes[:10]:
    print('  FIX:', f)
ents = list(doc2.modelspace())
print('entities:', len(ents), [e.dxftype() for e in ents])
from ezdxf import bbox
bb = bbox.extents(ents)
print('extents:', tuple(round(v, 3) for v in bb.extmin), tuple(round(v, 3) for v in bb.extmax),
      'size:', round(bb.size.x, 3), 'x', round(bb.size.y, 3))

# ---------------- preview ----------------
W, H = 1600, 1260
SCALE = 8.5
CX, CY = 700, 620
img = Image.new('RGB', (W, H), 'white')
d = ImageDraw.Draw(img)

FONT_REG = r'C:\Windows\Fonts\msyh.ttc'
FONT_BOLD = r'C:\Windows\Fonts\msyhbd.ttc'
if not os.path.exists(FONT_BOLD):
    FONT_BOLD = FONT_REG
f_title = ImageFont.truetype(FONT_BOLD, 38)
f_sub = ImageFont.truetype(FONT_REG, 20)
f_dim = ImageFont.truetype(FONT_REG, 22)
f_note = ImageFont.truetype(FONT_REG, 19)
f_small = ImageFont.truetype(FONT_REG, 17)
f_bore = ImageFont.truetype(FONT_REG, 19)

def px(x, y):
    return (CX + x * SCALE, CY - y * SCALE)

def line(x1, y1, x2, y2, fill='black', width=3):
    d.line([px(x1, y1), px(x2, y2)], fill=fill, width=width)

def text_center(x, y, s, font, fill='black'):
    d.text(px(x, y), s, font=font, fill=fill, anchor='mm')

def text_rot(x, y, s, font, fill='black'):
    box = d.textbbox((0, 0), s, font=font)
    tw, th = box[2] - box[0], box[3] - box[1]
    tmp = Image.new('RGBA', (tw + 8, th + 8), (255, 255, 255, 0))
    td = ImageDraw.Draw(tmp)
    td.text((4 - box[0], 4 - box[1]), s, font=font, fill=fill)
    tmp = tmp.rotate(90, expand=True)
    p = px(x, y)
    img.paste(tmp, (int(p[0] - tmp.width / 2), int(p[1] - tmp.height / 2)), tmp)

def arc_pts(cx, cy, r, a1, a2, n=80):
    return [(cx + r * math.cos(math.radians(a1 + (a2 - a1) * i / n)),
             cy + r * math.sin(math.radians(a1 + (a2 - a1) * i / n))) for i in range(n + 1)]

def arrow(x, y, ang, size=10, fill='#1d4ed8'):
    a = math.radians(ang)
    p1 = (x + size * math.cos(a + math.radians(150)) / SCALE,
          y + size * math.sin(a + math.radians(150)) / SCALE)
    p2 = (x + size * math.cos(a - math.radians(150)) / SCALE,
          y + size * math.sin(a - math.radians(150)) / SCALE)
    d.polygon([px(x, y), px(*p1), px(*p2)], fill=fill)

def dash_line(x1, y1, x2, y2, fill='#93c5fd', width=1, dash=3.5, gap=2.5):
    L = math.hypot(x2 - x1, y2 - y1)
    if L == 0:
        return
    ux, uy = (x2 - x1) / L, (y2 - y1) / L
    s = 0.0
    while s < L:
        e = min(s + dash, L)
        line(x1 + ux * s, y1 + uy * s, x1 + ux * e, y1 + uy * e, fill=fill, width=width)
        s = e + gap

# centerlines
for x, y in [(0, 0)] + holes:
    dash_line(x - 7, y, x + 7, y)
    dash_line(x, y - 7, x, y + 7)

# outer contour
path = [px(-HALF + R, -HALF)]
path += [px(x, y) for x, y in arc_pts(HALF - R, -HALF + R, R, 270, 360)[1:]]
path += [px(HALF, HALF - R)]
path += [px(x, y) for x, y in arc_pts(HALF - R, HALF - R, R, 0, 90)[1:]]
path += [px(-HALF + R, HALF)]
path += [px(x, y) for x, y in arc_pts(-HALF + R, HALF - R, R, 90, 180)[1:]]
path += [px(-HALF, -HALF + R)]
path += [px(x, y) for x, y in arc_pts(-HALF + R, -HALF + R, R, 180, 270)[1:]]
d.line(path, fill='black', width=4, joint='curve')

# holes
for x, y in [(0, 0)] + holes:
    r = BORE_D / 2 if (x, y) == (0, 0) else HOLE_D / 2
    c = px(x, y)
    rr = r * SCALE
    d.ellipse([c[0] - rr, c[1] - rr, c[0] + rr, c[1] + rr], outline='black', width=4)

# dimension: overall width 90 (bottom)
y_dim = -58
line(-HALF, -HALF, -HALF, y_dim, fill='#1d4ed8', width=1)
line(HALF, -HALF, HALF, y_dim, fill='#1d4ed8', width=1)
line(-HALF, y_dim, HALF, y_dim, fill='#1d4ed8', width=1)
arrow(-HALF, y_dim, 180, 12)
arrow(HALF, y_dim, 0, 12)
text_center(0, y_dim + 6.5, '90', f_dim, '#1d4ed8')

# dimension: overall height 90 (left)
x_dim = -58
line(-HALF, -HALF, x_dim, -HALF, fill='#1d4ed8', width=1)
line(-HALF, HALF, x_dim, HALF, fill='#1d4ed8', width=1)
line(x_dim, -HALF, x_dim, HALF, fill='#1d4ed8', width=1)
arrow(x_dim, -HALF, 270, 12)
arrow(x_dim, HALF, 90, 12)
text_rot(x_dim - 10, 0, '90', f_dim, '#1d4ed8')

# dimension: hole pitch 60 (top)
y_top = 55
line(-HOLE_XY, HOLE_XY, -HOLE_XY, y_top, fill='#1d4ed8', width=1)
line(HOLE_XY, HOLE_XY, HOLE_XY, y_top, fill='#1d4ed8', width=1)
line(-HOLE_XY, y_top, HOLE_XY, y_top, fill='#1d4ed8', width=1)
arrow(-HOLE_XY, y_top, 180, 12)
arrow(HOLE_XY, y_top, 0, 12)
text_center(0, y_top - 5.5, '60', f_dim, '#1d4ed8')

# dimension: hole pitch 60 (right, vertical)
x_right = 57
line(HOLE_XY, HOLE_XY, x_right, HOLE_XY, fill='#1d4ed8', width=1)
line(HOLE_XY, -HOLE_XY, x_right, -HOLE_XY, fill='#1d4ed8', width=1)
line(x_right, -HOLE_XY, x_right, HOLE_XY, fill='#1d4ed8', width=1)
arrow(x_right, -HOLE_XY, 270, 12)
arrow(x_right, HOLE_XY, 90, 12)
text_rot(x_right + 10, 0, '60', f_dim, '#1d4ed8')

# diameter dimension inside the bore
line(-BORE_D / 2, 4, BORE_D / 2, 4, fill='#1d4ed8', width=1)
arrow(-BORE_D / 2, 4, 180, 9)
arrow(BORE_D / 2, 4, 0, 9)
text_center(0, 8.5, 'Ø30', f_bore, '#1d4ed8')

# leader: 4 x 6.5 (top right)
line(HOLE_XY, HOLE_XY, 43, 50, fill='#1d4ed8', width=1)
line(43, 50, 59, 50, fill='#1d4ed8', width=1)
arrow(HOLE_XY, HOLE_XY, 48, 9)
d.text(px(61, 50), '4 × Ø6.5', font=f_dim, fill='#1d4ed8', anchor='lm')

# leader: R10 (top left)
mx, my = -HALF + R + R * math.cos(math.radians(135)), HALF - R + R * math.sin(math.radians(135))
line(mx, my, -51, 49, fill='#1d4ed8', width=1)
line(-51, 49, -60, 49, fill='#1d4ed8', width=1)
arrow(mx, my, 135, 9)
d.text(px(-62, 49), 'R10', font=f_dim, fill='#1d4ed8', anchor='rm')

# title / notes
d.text((52, 36), '90 × 90 安装板 · 2D 平面图', font=f_title, fill='#0f172a')
d.text((54, 86), '外形 90 × 90 mm  |  圆角 R10  |  中心孔 Ø30  |  4 × Ø6.5 安装孔，孔距 60 × 60', font=f_sub, fill='#334155')
d.text((54, 114), '最大外形尺寸 90 × 90 mm（≤ 100 × 100 mm）  ·  所有尺寸单位：mm  ·  DXF 图层：CUT', font=f_small, fill='#64748b')

# note block bottom
ny = 1170
d.rectangle([52, ny, 1548, ny + 62], outline='#cbd5e1', width=2)
d.text((70, ny + 9), '加工说明', font=ImageFont.truetype(FONT_BOLD, 20), fill='#0f172a')
d.text((70, ny + 37), '外轮廓与 5 个孔均在 CUT 层，可直接用于激光切割 / 水刀 / CNC；中心线仅为预览参考，未写入 DXF。', font=f_note, fill='#334155')

img.save(PNG_PATH, 'PNG')
print('saved:', DXF_PATH)
print('saved:', PNG_PATH)
