# -*- coding: utf-8 -*-
"""把单件 STL 画成等轴测预览 PNG（numpy z-buffer，无穿插条纹）。"""
import struct, math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

D = Path(__file__).resolve().parent
OUT = Path(r"C:\Users\27696\WorkBuddy\2026-09-23-14-26-46\final-project-pomodoro-flag\images\3d-print-preview.png")
FONT = r"C:\Windows\Fonts\msyh.ttc"
FONT_B = r"C:\Windows\Fonts\msyhbd.ttc"

def load(p):
    d = Path(p).read_bytes(); n = struct.unpack_from("<I", d, 80)[0]
    out=[]
    for i in range(n):
        v=struct.unpack_from("<12f", d, 84+50*i)
        out.append((v[0:3], v[3:6], v[6:9], v[9:12]))
    return out

COS30 = math.cos(math.radians(30)); SIN30 = math.sin(math.radians(30))

def iso3(pt):
    # 从 (-1,-1,+1) 方向看：可见左面(-X)、前面(-Y，走线孔在此)、顶面(+Z)
    x,y,z = pt[0], pt[1], pt[2]
    u = (y - x) * COS30
    v = -(x + y) * SIN30 - z
    dep = z - x - y          # 越大越近（观察者在 -X,-Y,+Z 方向）
    return u, v, dep

def shade(n):
    L=(-0.38,-0.60,0.70)
    d=max(0.0, n[0]*L[0]+n[1]*L[1]+n[2]*L[2])
    return 0.50+0.50*d

def render_zbuf(tris, W, H, light=(150,188,238), bg=(244,247,251), margin=24):
    allpts=[q for _,a,b,c in tris for q in (a,b,c)]
    projs=[iso3(q) for q in allpts]
    us0=[p[0] for p in projs]; vs0=[p[1] for p in projs]
    umin,umax=min(us0),max(us0); vmin,vmax=min(vs0),max(vs0)
    scale=min((W-2*margin)/(umax-umin), (H-2*margin)/(vmax-vmin))
    cx=(W/2) - (umin+umax)/2*scale
    cy=(H/2) - (vmin+vmax)/2*scale
    img = np.zeros((H, W, 3), dtype=np.float32)
    img[:,:] = np.array(bg,dtype=np.float32)
    zbuf = np.full((H, W), -1e9, dtype=np.float32)
    proj=[]
    for nrm,a,b,c in tris:
        p=[iso3(q) for q in (a,b,c)]
        us=[cx+pp[0]*scale for pp in p]; vs=[cy+pp[1]*scale for pp in p]
        ds=[pp[2] for pp in p]
        s=shade(nrm); col=np.array(light,dtype=np.float32)*s
        proj.append((us,vs,ds,col))
    for us,vs,ds,col in proj:
        xmin=max(0,int(math.floor(min(us)))); xmax=min(W-1,int(math.ceil(max(us))))
        ymin=max(0,int(math.floor(min(vs)))); ymax=min(H-1,int(math.ceil(max(vs))))
        if xmin>xmax or ymin>ymax: continue
        area=(vs[1]-vs[2])*(us[0]-us[2])+(us[2]-us[1])*(vs[0]-vs[2])
        if abs(area)<1e-9: continue
        xs=np.arange(xmin,xmax+1); ys=np.arange(ymin,ymax+1)
        gx,gy=np.meshgrid(xs,ys)
        w0=((vs[1]-vs[2])*(gx-us[2])+(us[2]-us[1])*(gy-vs[2]))/area
        w1=((vs[2]-vs[0])*(gx-us[2])+(us[0]-us[2])*(gy-vs[2]))/area
        w2=1-w0-w1
        mask=(w0>=-1e-6)&(w1>=-1e-6)&(w2>=-1e-6)
        if not mask.any(): continue
        dinterp = w0*ds[0]+w1*ds[1]+w2*ds[2]
        subz = dinterp
        region = zbuf[ymin:ymax+1, xmin:xmax+1]
        upd = mask & (subz > region)
        region[upd] = subz[upd]
        imgreg = img[ymin:ymax+1, xmin:xmax+1]
        imgreg[upd] = col
    print("  zbuf filled px:", int((img.sum(axis=2)>0).sum()))
    return Image.fromarray(np.clip(img,0,255).astype(np.uint8), "RGB"), scale, cx, cy

def label(dr, x, y, s, font, fill, anchor="mt", pad=8):
    box=dr.textbbox((x,y), s, font=font, anchor=anchor)
    dr.rounded_rectangle((box[0]-pad,box[1]-4,box[2]+pad,box[3]+4),radius=6,
                         fill=(255,255,255,235), outline="#D8DDE5", width=1)
    dr.text((x,y), s, font=font, fill=fill, anchor=anchor)

W,H=1500,960
MW,MH=700,690                      # 主渲染区尺寸
PX0,PY0 = 30,128                   # 主图贴在画布上的位置
main, SC, MCX, MCY = render_zbuf(load(D/"pomodoro-box.stl"), MW, MH)

def to_img(pt):
    u,v,_ = iso3(pt)
    return PX0+MCX+u*SC, PY0+MCY+v*SC

img=Image.new("RGB",(W,H),"#F4F7FB")
img.paste(main,(PX0,PY0))
dr=ImageDraw.Draw(img)
dr.rectangle((0,0,W,110),fill="#12233F")
dr.text((50,20),"番茄专注旗 · 单件 3D 打印结构件（按实物试装放大版）",font=ImageFont.truetype(FONT_B,34),fill="white")
dr.text((50,70),"走线孔已从后壁 → 移到正对面的前壁 · 出轴孔仍在右面 · 出轴面与底座右缘齐平",font=ImageFont.truetype(FONT,17),fill="#BFD0EA")

# --- 主图上：两个可见面直接贴字 + 走线孔引线 ---
label(dr, *to_img((13.0, 4.6, 67.0)), "前壁", ImageFont.truetype(FONT_B,13), "#8E44AD", anchor="mm", pad=7)
label(dr, *to_img((0.0, 25.0, 22.0)), "左壁（完整无孔）", ImageFont.truetype(FONT_B,13), "#12233F", anchor="mm", pad=7)
hx, hy = to_img((28.6, 4.6, 55.0))
tx, ty = 700, 306
dr.line([(hx+26, hy-4), (tx-14, ty)], fill="#A569C4", width=2)
dr.rounded_rectangle((hx-28, hy-14, hx+28, hy+14), radius=5, outline="#8E44AD", width=2)
dr.text((tx, ty-13), "走线孔 8×3（前壁）", font=ImageFont.truetype(FONT_B,13), fill="#8E44AD", anchor="lm")
dr.text((tx, ty+10), "正中、离盒底 5mm", font=ImageFont.truetype(FONT,12), fill="#8E44AD", anchor="lm")

label(dr, 450, 866, "整体单件（左前上方视角）· 台上是舵机盒，顶部开口放舵机", ImageFont.truetype(FONT_B,19), "#12233F", anchor="mm")
label(dr, 450, 902, "内腔 38×36×20 · 前壁走线孔 8×3 · 右面出轴孔 26×16 · 总高 71 · PLA 层高0.2 填充15%", ImageFont.truetype(FONT,14), "#3A4352", anchor="mm")

# ============ 右上：俯视方位图（本次改动核心）============
px, py, pw, ph = 900, 120, 560, 400
dr.rounded_rectangle((px,py,px+pw,py+ph),radius=10,fill="#FFFFFF",outline="#D8DDE5",width=2)
dr.text((px+pw/2,py+28),"俯视（从上往下看）",font=ImageFont.truetype(FONT_B,18),fill="#12233F",anchor="mm")
dr.text((px+pw/2,py+54),"走线孔：从后壁移到正对面 → 前面",font=ImageFont.truetype(FONT,14),fill="#5A6472",anchor="mm")

# --- 俯视方位方块 ---
cx0,cy0,cx1,cy1 = px+205, py+96, px+375, py+266     # 170×170 代表盒子俯视
dr.rectangle((cx0,cy0,cx1,cy1),fill="#EEF3FA",outline="#43618F",width=3)
mx,my = (cx0+cx1)/2,(cy0+cy1)/2
# 四个面方位标注：上=后(+Y)，下=前(-Y)，左=左(-X)，右=右(+X)
dr.text((mx+76,cy0-12),"后 +Y",font=ImageFont.truetype(FONT,14),fill="#5A6472",anchor="mm")
dr.text((mx-108,cy1+16),"前 -Y",font=ImageFont.truetype(FONT,14),fill="#5A6472",anchor="mm")
dr.text((cx0-40,my),"左\n-X",font=ImageFont.truetype(FONT,13),fill="#5A6472",anchor="mm")
dr.text((cx1+38,my-26),"右 +X",font=ImageFont.truetype(FONT,13),fill="#5A6472",anchor="mm")
# 原位置（后壁/上边）——灰色框
dr.rectangle((mx-22,cy0-4,mx+22,cy0+8),outline="#9AA6B6",width=2)
dr.text((mx+54,cy0+2),"原(后壁)",font=ImageFont.truetype(FONT,11),fill="#9AA6B6",anchor="lm")
# 新位置（前壁/下边）——紫色块
dr.rectangle((mx-22,cy1-8,mx+22,cy1+4),fill="#8E44AD")
dr.text((mx+52,cy1+30),"走线孔 8×3（前壁）",font=ImageFont.truetype(FONT_B,12),fill="#8E44AD",anchor="lm")
# 出轴孔（右面）——红色块
dr.rectangle((cx1-8,my-22,cx1+4,my+22),fill="#C0392B")
dr.text((cx1+44,my+30),"出轴孔(右)",font=ImageFont.truetype(FONT,11),fill="#C0392B",anchor="mm")
# 正对面平移：后 -> 前，虚线穿过方块
for yy in range(int(cy0+12), int(cy1-6), 9):
    dr.line([(mx,yy),(mx,min(yy+5,cy1-6))],fill="#C9A3DB",width=2)
dr.polygon([(mx,cy1-6),(mx-6,cy1-16),(mx+6,cy1-16)],fill="#8E44AD")
dr.text((mx+34,my-58),"正对面",font=ImageFont.truetype(FONT_B,11),fill="#8E44AD",anchor="lm")
dr.text((px+pw/2,py+336),"「前」= 正对使用者的那一面，走线孔就开在这面正中",font=ImageFont.truetype(FONT,13),fill="#3A4352",anchor="mm")
dr.text((px+pw/2,py+366),"插线时手在盒子前面，3 根线直接落到台座顶上再垂下",font=ImageFont.truetype(FONT,13),fill="#5A6472",anchor="mm")

# ============ 右下：后壁正视图（一眼确认孔在哪）============
qx, qy, qw, qh = 900, 540, 560, 300
dr.rounded_rectangle((qx,qy,qx+qw,qy+qh),radius=10,fill="#FFFFFF",outline="#D8DDE5",width=2)
dr.text((qx+qw/2,qy+28),"前壁正视图（站到盒子前面看它）",font=ImageFont.truetype(FONT_B,16),fill="#12233F",anchor="mm")
bw = 280; bh = bw*21/42.8
bx, by = qx+120, qy+56
dr.rectangle((bx,by,bx+bw,by+bh),fill="#DCE7F4",outline="#43618F",width=2)
hw, hh = bw*8/42.8, bh*3/21.0
hb = by+bh-bh*3.5/21.0
dr.rectangle((bx+bw/2-hw/2, hb-hh, bx+bw/2+hw/2, hb),fill="#8E44AD")
dr.line([(bx+bw/2+hw/2+4, hb-hh/2),(bx+bw+26,hb-hh/2-18)],fill="#8E44AD",width=2)
dr.text((bx+bw+30,hb-hh/2-22),"8×3 走线孔",font=ImageFont.truetype(FONT_B,12),fill="#8E44AD",anchor="lm")
dr.text((qx+qw/2,qy+qh-58),"42.8 宽 × 21 高 · 孔在正中、离盒底 5mm（后壁是实心）",font=ImageFont.truetype(FONT,13),fill="#5A6472",anchor="mm")
dr.text((qx+qw/2,qy+qh-30),"3 根线（橙/红/棕）从这里平着穿出，不会卡到舵机",font=ImageFont.truetype(FONT,13),fill="#5A6472",anchor="mm")

img.save(OUT)
print("saved", OUT, img.size)
