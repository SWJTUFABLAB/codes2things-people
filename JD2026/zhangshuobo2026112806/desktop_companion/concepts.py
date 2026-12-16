from PIL import Image, ImageDraw, ImageFont
import os

W = 240
FONT_DIR = r"C:\Windows\Fonts"

def f(name, size):
    p = os.path.join(FONT_DIR, name)
    return ImageFont.truetype(p, size) if os.path.exists(p) else ImageFont.load_default()

msyh = "msyh.ttc" if os.path.exists(os.path.join(FONT_DIR, "msyh.ttc")) else "simhei.ttf"
consola = "consolab.ttf"

def center(d, box, text, font, fill, anchor="mm"):
    d.text((box[0], box[1]), text, font=font, fill=fill, anchor=anchor)

# ---------------- A. 信息卡 ----------------
a = Image.new("RGB", (W, W), (11, 18, 32))
da = ImageDraw.Draw(a)
# 顶部细线
da.rectangle([0, 0, W, 3], fill=(64, 156, 255))
# 时间
center(da, (120, 92), "14:32", f(consola, 66), (245, 248, 255))
# 日期
center(da, (120, 140), "12月13日  周六", f(msyh, 17), (150, 165, 190))
# 分隔线
da.line([60, 162, 180, 162], fill=(45, 60, 85), width=1)
# 温湿度
center(da, (84, 190), "23.4°C", f(consola, 24), (255, 190, 120))
center(da, (168, 190), "45%", f(consola, 24), (120, 200, 255))
center(da, (84, 214), "室内", f(msyh, 11), (110, 125, 150))
center(da, (168, 214), "湿度", f(msyh, 11), (110, 125, 150))
# 电量
da.rectangle([196, 14, 226, 26], outline=(120, 140, 170))
da.rectangle([198, 16, 218, 24], fill=(90, 220, 140))
da.rectangle([226, 18, 228, 22], fill=(120, 140, 170))

# ---------------- B. 表情角色 ----------------
b = Image.new("RGB", (W, W), (14, 14, 20))
db = ImageDraw.Draw(b)
# 光晕
for r in range(70, 10, -6):
    c = int(12 + (70 - r) * 0.9)
    db.ellipse([120 - r, 108 - r, 120 + r, 108 + r], fill=(c, c + 4, c + 12))
# 身体
db.ellipse([52, 40, 188, 176], fill=(250, 214, 165), outline=(255, 236, 205), width=3)
# 眼睛
db.ellipse([82, 88, 108, 118], fill=(255, 255, 255))
db.ellipse([132, 88, 158, 118], fill=(255, 255, 255))
db.ellipse([91, 97, 101, 110], fill=(35, 35, 45))
db.ellipse([141, 97, 151, 110], fill=(35, 35, 45))
# 腮红
db.ellipse([72, 128, 90, 140], fill=(255, 170, 170))
db.ellipse([150, 128, 168, 140], fill=(255, 170, 170))
# 微笑
db.arc([96, 122, 144, 156], start=15, end=165, fill=(120, 70, 50), width=4)
# 状态点
db.ellipse([16, 16, 28, 28], fill=(90, 220, 140))
center(db, (170, 24), "有人", f(msyh, 13), (140, 220, 170))
# 底部温度
center(db, (120, 208), "23.4°C   45%", f(consola, 18), (170, 185, 210))

# ---------------- C. 混合 ----------------
c = Image.new("RGB", (W, W), (10, 16, 26))
dc = ImageDraw.Draw(c)
for y in range(W):
    t = y / W
    dc.line([0, y, W, y], fill=(int(10 + t * 12), int(16 + t * 8), int(26 + t * 16)))
# 顶部时间
center(dc, (68, 30), "14:32", f(consola, 30), (235, 242, 255))
center(dc, (178, 28), "周六 12.13", f(msyh, 13), (140, 160, 190))
dc.line([0, 48, W, 48], fill=(40, 60, 90), width=1)
# 小角色
dc.ellipse([68, 62, 172, 166], fill=(250, 214, 165), outline=(255, 236, 205), width=3)
dc.ellipse([92, 100, 112, 122], fill=(255, 255, 255))
dc.ellipse([128, 100, 148, 122], fill=(255, 255, 255))
dc.ellipse([99, 107, 107, 117], fill=(35, 35, 45))
dc.ellipse([135, 107, 143, 117], fill=(35, 35, 45))
dc.arc([104, 128, 136, 152], start=15, end=165, fill=(120, 70, 50), width=3)
# 底部信息
dc.rectangle([0, 180, W, W], fill=(16, 24, 38))
center(dc, (58, 200), "23.4°C", f(consola, 22), (255, 190, 120))
center(dc, (66, 224), "温度", f(msyh, 11), (110, 125, 150))
dc.line([120, 190, 120, 232], fill=(45, 60, 85), width=1)
center(dc, (178, 200), "45%", f(consola, 22), (120, 200, 255))
center(dc, (178, 224), "湿度", f(msyh, 11), (110, 125, 150))

# ---------------- 拼图 ----------------
gap = 14
label_h = 34
canvas = Image.new("RGB", (W * 3 + gap * 4, W + label_h + gap * 2), (24, 24, 28))
d = ImageDraw.Draw(canvas)
titles = ["A  信息卡", "B  表情角色", "C  混合"]
imgs = [a, b, c]
for i, (img, t) in enumerate(zip(imgs, titles)):
    x = gap + i * (W + gap)
    y = gap + label_h
    canvas.paste(img, (x, y))
    d.rectangle([x - 1, y - 1, x + W, y + W], outline=(70, 70, 80))
    d.text((x + W // 2, gap + 4), t, font=f(msyh, 18), fill=(230, 230, 235), anchor="ma")

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "concepts.png")
canvas.save(out)
print(out, canvas.size)
