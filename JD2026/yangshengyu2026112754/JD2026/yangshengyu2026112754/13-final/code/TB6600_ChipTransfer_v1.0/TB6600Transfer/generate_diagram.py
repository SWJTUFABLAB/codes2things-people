from pathlib import Path
from math import atan2, cos, sin, pi
from PIL import Image, ImageDraw, ImageFont

# ---------------------------------------------------------------------------
# TB6600 chip-transfer wiring diagram (PNG generator)
# Coordinates are in the final image's pixels. Everything is drawn at 2x and
# reduced with Lanczos for smooth text and rounded lines.
# ---------------------------------------------------------------------------
W, H = 3200, 2800
S = 2

BG = "#F5F8FC"
INK = "#17263C"
MUTED = "#52657E"
BORDER = "#1D3049"
SHADOW = "#DDE5EF"

BLUE = "#2563EB"
VIOLET = "#7C3AED"
AMBER = "#B45309"
TEAL = "#0F8F83"
ORANGE = "#D9570B"
GREEN = "#078759"
DGREEN = "#116149"
GRAY = "#4B5E75"
RED = "#D83737"
PINK = "#BE2D75"
CYAN = "#0786A5"

FONT_REG = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"

img = Image.new("RGB", (W * S, H * S), BG)
d = ImageDraw.Draw(img)
_fonts = {}


def font(size, bold=False):
    key = (size, bold)
    if key not in _fonts:
        _fonts[key] = ImageFont.truetype(FONT_BOLD if bold else FONT_REG, size * S)
    return _fonts[key]


def sc(v):
    return int(round(v * S))


def box(x0, y0, x1, y1, fill, outline=BORDER, width=5, radius=32, shadow=True):
    if shadow:
        d.rounded_rectangle(
            (sc(x0 + 5), sc(y0 + 9), sc(x1 + 5), sc(y1 + 9)),
            radius=sc(radius),
            fill=SHADOW,
        )
    d.rounded_rectangle(
        (sc(x0), sc(y0), sc(x1), sc(y1)),
        radius=sc(radius),
        fill=fill,
        outline=outline if outline else None,
        width=sc(width) if width else 0,
    )


def rr(x0, y0, x1, y1, radius, fill, outline=None, width=1):
    d.rounded_rectangle(
        (sc(x0), sc(y0), sc(x1), sc(y1)),
        radius=sc(radius),
        fill=fill,
        outline=outline,
        width=sc(width) if outline else 0,
    )


def text(x, y, s, size=32, color=INK, bold=False, anchor="la"):
    d.text(
        (sc(x), sc(y)),
        s,
        font=font(size, bold),
        fill=color,
        anchor=anchor,
        spacing=sc(8),
    )


def tw(s, size, bold=False):
    return d.textlength(s, font=font(size, bold)) / S


def wire(points, color, width=8, arrow=False, head=19):
    pts = [(sc(x), sc(y)) for x, y in points]
    if len(pts) >= 2:
        d.line(pts, fill=color, width=sc(width), joint="curve")
    for x, y in ((points[0], points[-1]) if len(points) > 1 else []):
        r = width / 2
        d.ellipse((sc(x - r), sc(y - r), sc(x + r), sc(y + r)), fill=color)
    if arrow and len(points) >= 2:
        x0, y0 = points[-2]
        x1, y1 = points[-1]
        a = atan2(y1 - y0, x1 - x0)
        bx = x1 - head * cos(a)
        by = y1 - head * sin(a)
        px = -sin(a) * head * 0.56
        py = cos(a) * head * 0.56
        d.polygon(
            [(sc(x1), sc(y1)), (sc(bx + px), sc(by + py)), (sc(bx - px), sc(by - py))],
            fill=color,
        )


def dot(x, y, color, r=10):
    d.ellipse((sc(x - r), sc(y - r), sc(x + r), sc(y + r)), fill=color)


def gnd_symbol(x, y, color=GRAY, w1=46, w2=32, w3=18, gap=12):
    for i, w in enumerate((w1, w2, w3)):
        yy = y + i * gap
        d.line([(sc(x - w / 2), sc(yy)), (sc(x + w / 2), sc(yy))], fill=color, width=sc(5))


# ---------------------------------------------------------------------------
# Header
# ---------------------------------------------------------------------------
text(W / 2, 92, "芯片搬运机构接线示意图", 70, INK, True, "mm")
text(
    W / 2,
    172,
    "保留现有 TB6600（GPIO3 STEP / GPIO2 DIR） · 新增 OLED、红外、SG90、继电器与气泵",
    32,
    MUTED,
    False,
    "mm",
)
# Small colored accent beneath the title
d.rounded_rectangle((sc(1450), sc(211), sc(1630), sc(217)), radius=sc(3), fill=BLUE)
d.rounded_rectangle((sc(1640), sc(211), sc(1750), sc(217)), radius=sc(3), fill=GREEN)

# ---------------------------------------------------------------------------
# Outer module boxes
# ---------------------------------------------------------------------------
box(120, 240, 1050, 620, "#EAF3FF")              # OLED
box(120, 690, 1050, 1210, "#E7F8F3")             # infrared
box(120, 1280, 1050, 1590, "#FFF2E3")            # servo
box(1280, 240, 1960, 1710, "#FFF7D9")            # S2 Mini
box(2190, 240, 3080, 1050, "#EAF2FF")            # TB6600
box(2250, 1120, 3080, 1360, "#F1EBFF")           # motor
box(2190, 1430, 3080, 2525, "#E9F8EE")           # relay + pump
box(120, 1740, 1960, 2170, "#FFF1F1")            # power distribution

# ---------------------------------------------------------------------------
# OLED
# ---------------------------------------------------------------------------
text(585, 302, "0.96 寸 OLED（I²C，地址 0x3C）", 40, INK, True, "mm")
for yy, s in [
    (382, "VCC → S2 的 3V3（只接逻辑电源）"),
    (438, "GND → 公共地"),
    (494, "SDA → GPIO33"),
    (554, "SCL → GPIO35"),
]:
    text(170, yy, s, 34, INK)

# ---------------------------------------------------------------------------
# GP2Y0A41 + divider
# ---------------------------------------------------------------------------
text(585, 752, "夏普 GP2Y0A41 红外测距（4～30 cm）", 40, INK, True, "mm")
text(165, 810, "VCC → 外部 5 V        GND → 公共地", 32, INK)
text(165, 862, "感应面朝上，对准取料台小孔，距目标约 48 mm", 32, INK)
text(165, 914, "只作有/无芯片判断；不能用 GP2Y0A21", 32, INK)

# Sensor output terminal and series resistor
text(172, 1035, "Vo", 32, DGREEN, True, "mm")
dot(222, 1035, TEAL, 9)
wire([(222, 1035), (270, 1035)], TEAL, 8)
rr(270, 1013, 430, 1057, 12, "#FFFFFF", TEAL, 4)
text(350, 992, "10 kΩ", 30, DGREEN, True, "mm")
wire([(430, 1035), (700, 1035)], TEAL, 8)
dot(700, 1035, TEAL, 11)

# Shunt resistor to ground
wire([(700, 1035), (700, 1080)], TEAL, 8)
rr(678, 1080, 722, 1150, 12, "#FFFFFF", TEAL, 4)
text(748, 1115, "20 kΩ", 30, DGREEN, True, "lm")
wire([(700, 1150), (700, 1180)], TEAL, 8)
gnd_symbol(700, 1182, GRAY)
text(760, 1190, "GND", 27, GRAY, True, "lm")

# Divider midpoint to GPIO4
wire([(700, 1035), (1280, 1035)], TEAL, 9, True)
dot(700, 1035, TEAL, 11)
text(1165, 1001, "分压中点", 28, DGREEN, True, "mm")

# ---------------------------------------------------------------------------
# SG90
# ---------------------------------------------------------------------------
text(585, 1338, "SG90 升降舵机", 40, INK, True, "mm")
for yy, s in [
    (1395, "信号（橙/黄/白） → GPIO18"),
    (1449, "电源（红） → 外部 5 V ≥2 A，不能接 S2 的 3V3"),
    (1503, "地（棕/黑） → 公共地"),
    (1549, "50 Hz PWM；先用小角度试转，防止机械顶死"),
]:
    text(165, yy, s, 31, INK)

# ---------------------------------------------------------------------------
# MCU block: header, pins, notes
# ---------------------------------------------------------------------------
text(1620, 292, "LOLIN S2 Mini", 49, INK, True, "mm")
text(1620, 350, "ESP32-S2 控制板 · 仅电脑 USB 供电", 29, MUTED, False, "mm")

pin_h = 50
pins_left = [
    (485, BLUE if False else AMBER, "GPIO33  →  SDA（OLED）"),
    (590, AMBER, "GPIO35  →  SCL（OLED）"),
    (1035, TEAL, "GPIO4  →  ADC1（红外分压）"),
    (1400, ORANGE, "GPIO18  →  SG90 PWM"),
]
pins_right = [
    (425, BLUE, "GPIO3  →  STEP 脉冲"),
    (535, VIOLET, "GPIO2  →  DIR 方向"),
    (645, GRAY, "GND  →  PUL− / DIR− 信号地"),
    (1625, GREEN, "GPIO21  →  经 S8050 驱动继电器"),
]
for y, c, s in pins_left + pins_right:
    rr(1305, y - pin_h / 2, 1935, y + pin_h / 2, 15, "#FFFFFF", c, 3)
    dot(1331, y, c, 8)
    text(1620, y, s, 30, INK, True, "mm")

# Key settings card (fills the gap between GND and IR pins)
rr(1325, 694, 1915, 958, 22, "#FFFDF2", "#D8C98F", 2)
text(1620, 727, "固件关键参数", 30, INK, True, "mm")
for yy, s in [
    (770, "TB6600：400 脉冲/圈（1.8° 电机，2 细分）"),
    (811, "180° = 200 个 STEP 脉冲"),
    (852, "启动 80 Hz → 巡航 400 Hz（约 60 rpm）"),
    (893, "梯形加减速：加速/减速各 60 个脉冲"),
]:
    text(1350, yy, s, 26, INK)

# Safety card (fills the gap between IR and servo pins)
rr(1325, 1112, 1915, 1330, 22, "#FFFDF2", "#D8C98F", 2)
text(1620, 1144, "供电与安全提醒", 30, INK, True, "mm")
for yy, s in [
    (1184, "仅电脑 USB 供电，S2 绝不接 12 V"),
    (1219, "板载 3V3 不带舵机、继电器线圈或气泵"),
    (1254, "TB6600 的 ENABLE 不接，停脉冲仍锁轴"),
    (1289, "急停后需复位并手动放回取料位 0°"),
]:
    text(1346, yy, s, 25, INK)

# ---------------------------------------------------------------------------
# Wires between modules
# ---------------------------------------------------------------------------
# OLED: MCU outputs -> OLED
wire([(1280, 485), (1050, 485)], AMBER, 9, True)
text(1165, 454, "SDA", 28, AMBER, True, "mm")
wire([(1280, 590), (1050, 590)], AMBER, 9, True)
text(1165, 559, "SCL", 28, AMBER, True, "mm")

# SG90 PWM: MCU -> servo signal
wire([(1280, 1400), (1050, 1400)], ORANGE, 9, True)
text(1165, 1368, "PWM 信号", 28, ORANGE, True, "mm")

# STEP / DIR to TB6600
wire([(1960, 425), (2190, 425)], BLUE, 10, True)
text(2075, 393, "STEP 脉冲", 28, "#1D4ED8", True, "mm")
wire([(1960, 535), (2190, 535)], VIOLET, 10, True)
text(2075, 503, "DIR 方向", 28, "#6D28D9", True, "mm")

# PUL- and DIR- both return to an S2 GND pin.
wire([(1960, 645), (2080, 645)], GRAY, 8)
wire([(2080, 610), (2190, 610)], GRAY, 8)
wire([(2080, 675), (2190, 675)], GRAY, 8)
wire([(2080, 610), (2080, 675)], GRAY, 8)
dot(2080, 645, GRAY, 10)
text(2072, 690, "两根信号负端", 23, GRAY, True, "mm")

# GPIO21 to the relay driver
wire([(1960, 1625), (2285, 1625)], GREEN, 9)
text(2075, 1593, "泵控制", 28, DGREEN, True, "mm")

# ---------------------------------------------------------------------------
# TB6600 box interior
# ---------------------------------------------------------------------------
text(2635, 300, "TB6600 步进驱动器（保持原接线）", 42, INK, True, "mm")
text(2635, 354, "拨码保持 400 脉冲/圈（1.8° 电机，2 细分）", 29, MUTED, False, "mm")

for y, c, s in [
    (425, BLUE, "PUL+  ←  GPIO3"),
    (535, VIOLET, "DIR+  ←  GPIO2"),
    (610, GRAY, "PUL−  →  S2 GND"),
    (675, GRAY, "DIR−  →  S2 GND"),
]:
    rr(2232, y - 24, 2587, y + 24, 14, "#FFFFFF", c, 3)
    text(2253, y, s, 29, INK, True, "lm")

# ENABLE terminals are intentionally left open.
for y, s in [(748, "ENA+   不接（保持悬空）"), (800, "ENA−   不接（保持悬空）")]:
    rr(2232, y - 22, 2587, y + 22, 14, "#F2F6FB", "#8A9AAF", 2)
    text(2253, y, s, 27, MUTED, False, "lm")

# Power/settings notes on the right side of TB6600
rr(2620, 414, 3035, 766, 20, "#F8FBFF", "#C8D6E8", 2)
text(2650, 448, "功率与设定（不变）", 30, INK, True)
for yy, s, c, b in [
    (502, "VCC / V+ → 12 V 正极", RED, True),
    (544, "经原有保护、断电开关", MUTED, False),
    (598, "GND / V− → 12 V 负极", GRAY, True),
    (654, "保持原电流拨码", INK, False),
    (696, "无需 ENABLE 使能控制", INK, False),
    (738, "直接由 STEP / DIR 控制", INK, False),
]:
    text(2650, yy, s, 27, c, b)

# Motor phase outputs at the bottom of TB6600
text(2635, 923, "线圈输出（沿用原四根电机线）", 30, INK, True, "mm")
coil_x = [(2410, "A+", PINK), (2535, "A−", PINK), (2750, "B+", CYAN), (2875, "B−", CYAN)]
for x, label, c in coil_x:
    rr(x - 55, 954, x + 55, 1002, 16, "#FFFFFF", c, 4)
    text(x, 978, label, 30, c, True, "mm")
    wire([(x, 1002), (x, 1120)], c, 9)

# ---------------------------------------------------------------------------
# Motor
# ---------------------------------------------------------------------------
text(2665, 1176, "42 步进电机（NEMA17，两相四线）", 38, INK, True, "mm")
text(2665, 1234, "A+、A− = 第一组线圈     B+、B− = 第二组线圈", 30, INK, False, "mm")
text(2665, 1290, "保持原测量分组；不要按导线颜色猜线圈", 29, MUTED, False, "mm")

# ---------------------------------------------------------------------------
# Relay / S8050 / pump
# ---------------------------------------------------------------------------
text(2635, 1490, "HW-803 继电器 + S8050 + 气泵", 41, DGREEN, True, "mm")
text(
    2635,
    1542,
    "GPIO21 高 → S8050 导通 → IN 被拉低 → 继电器吸合",
    28,
    DGREEN,
    False,
    "mm",
)

# 1 kOhm series base resistor
rr(2285, 1603, 2440, 1647, 12, "#FFFFFF", GREEN, 4)
text(2362, 1580, "1 kΩ", 29, DGREEN, True, "mm")
wire([(2440, 1625), (2495, 1625)], GREEN, 9)
dot(2495, 1625, GREEN, 11)
wire([(2495, 1625), (2560, 1625)], GREEN, 9)

# S8050 as a labelled functional block (verify the real part's B/C/E pins).
rr(2560, 1580, 2770, 1705, 20, "#FFF9E8", GREEN, 4)
text(2665, 1620, "S8050", 35, INK, True, "mm")
text(2665, 1660, "NPN 三极管", 24, MUTED, False, "mm")
text(2574, 1625, "B", 24, DGREEN, True, "lm")
text(2752, 1625, "C", 24, DGREEN, True, "rm")
text(2665, 1689, "E", 23, DGREEN, True, "mm")

# Collector -> relay IN
wire([(2770, 1615), (2800, 1615), (2800, 1695), (2825, 1695)], GREEN, 9)

# Emitter -> ground
wire([(2665, 1705), (2665, 1760)], GREEN, 9)
gnd_symbol(2665, 1762, GRAY, 44, 30, 18, 12)
text(2665, 1815, "GND", 24, GRAY, True, "mm")

# Suggested base-to-ground pull-down
wire([(2495, 1625), (2495, 1725)], "#36A27B", 5)
rr(2477, 1725, 2513, 1800, 10, "#FFFFFF", "#36A27B", 3)
wire([(2495, 1800), (2495, 1828)], "#36A27B", 5)
gnd_symbol(2495, 1830, GRAY, 40, 28, 16, 11)
text(2458, 1745, "建议", 25, DGREEN, True, "rm")
text(2458, 1779, "10 kΩ 下拉", 25, DGREEN, True, "rm")

# HW-803 module functional box
rr(2825, 1565, 3055, 2035, 22, "#FFFFFF", GREEN, 4)
text(2940, 1608, "HW-803", 32, INK, True, "mm")
text(2940, 1646, "继电器模块", 25, MUTED, False, "mm")
for yy, s, c, b in [
    (1695, "IN（低触发）", DGREEN, True),
    (1742, "VCC → 外部 5V", RED, False),
    (1788, "GND → 公共地", GRAY, False),
]:
    text(2844, yy, s, 26, c, b, "lm")
d.line([(sc(2848), sc(1823)), (sc(3032), sc(1823))], fill="#A7D7C3", width=sc(2))
text(2940, 1862, "触点输出", 27, DGREEN, True, "mm")
text(2844, 1910, "COM ← 泵电源 +", 25, RED, False, "lm")
text(2844, 1958, "NO → 气泵 +", 25, DGREEN, True, "lm")
text(2940, 2000, "（常开触点）", 23, MUTED, False, "mm")

# Pump section divider and header
d.line([(sc(2235), sc(2060)), (sc(3035), sc(2060))], fill="#8DC9B2", width=sc(2))
text(2235, 2082, "气泵回路（泵电源按铭牌选 5 V 或 12 V）", 30, DGREEN, True)

# Relay contact -> pump motor, with flyback diode across the pump only
PY = 2265
dot(2250, PY, RED, 11)
wire([(2250, PY), (2305, PY)], RED, 9)
# COM/NO contact block
rr(2305, PY - 42, 2550, PY + 42, 18, "#FFFFFF", GREEN, 4)
text(2427.5, PY - 10, "COM ─ / ─ NO", 25, INK, True, "mm")
text(2427.5, PY + 22, "继电器常开触点", 21, MUTED, False, "mm")
wire([(2550, PY), (2779, PY)], RED, 9)
dot(2620, PY, DGREEN, 11)

# Pump symbol
d.ellipse((sc(2779), sc(PY - 56), sc(2891), sc(PY + 56)), fill="#FFFFFF", outline=DGREEN, width=sc(5))
text(2835, PY, "M", 43, DGREEN, True, "mm")
wire([(2891, PY), (3020, PY)], GRAY, 9)
dot(2950, PY, DGREEN, 11)
dot(3020, PY, GRAY, 11)

# Flyback diode branch, cathode band toward pump+
wire([(2620, PY), (2620, 2170), (2700, 2170)], DGREEN, 6)
rr(2700, 2150, 2840, 2190, 9, "#FFF7ED", "#9A4A0A", 4)
rr(2708, 2154, 2724, 2186, 3, "#F59E0B")
text(2766, 2166, "1N4007", 23, "#8A3E06", True, "mm")
wire([(2840, 2170), (2950, 2170), (2950, PY)], DGREEN, 6)

# Pump rail labels and notes
text(2245, 2334, "泵电源 +", 28, RED, True, "lm")
text(3020, 2334, "泵电源 −", 28, GRAY, True, "rm")
text(2835, 2334, "气泵 M", 28, DGREEN, True, "mm")
text(2235, 2373, "· 继电器只切泵电源正极：泵电源 + → COM → NO → 泵 +。", 26, DGREEN, False)
text(2235, 2409, "· 泵负极回泵电源负极；1N4007 反并联在气泵两端。", 26, DGREEN, False)
text(2235, 2445, "· 1N4007 有色环/阴极的一端朝泵 +，另一端朝泵 −。", 26, DGREEN, False)
text(2235, 2481, "· 所有电源负极与 S2 GND 共地；气泵不得接 S2 的 3V3。", 26, DGREEN, False)

# ---------------------------------------------------------------------------
# Power distribution cards
# ---------------------------------------------------------------------------
text(165, 1780, "供电与公共地（所有电源负极必须连在一起）", 38, "#7F1D1D", True)

cards = [
    ("电脑 USB 5 V", BLUE, "#EFF6FF", ["仅给 S2 Mini 供电", "S2 绝不接 12 V"]),
    ("S2 板载 3V3", ORANGE, "#FFF8F0", ["仅给 OLED 的 VCC", "舵机 / 继电器不能接"]),
    ("外部 5 V ≥2 A", RED, "#FFF7F7", ["SG90 红线（舵机电源）", "GP2Y0A41 VCC（红外）", "HW-803 VCC（继电器）"]),
    ("12 V 驱动电源", VIOLET, "#F8F5FF", ["经原保护、断电开关", "TB6600 VCC/V+ 接正极", "TB6600 GND/V− 接负极"]),
    ("气泵电源 5/12 V", GREEN, "#F2FBF6", ["按气泵铭牌选电压", "电源 + → COM；NO → 泵 +", "泵负极回泵电源负极"]),
]
card_y0, card_y1 = 1840, 2045
cw, cgap = 340, 15
for i, (title, c, fill, lines) in enumerate(cards):
    x0 = 160 + i * (cw + cgap)
    x1 = x0 + cw
    rr(x0, card_y0, x1, card_y1, 20, fill, c, 3)
    text((x0 + x1) / 2, card_y0 + 34, title, 30, c, True, "mm")
    d.line([(sc(x0 + 20), sc(card_y0 + 59)), (sc(x1 - 20), sc(card_y0 + 59))], fill=c, width=sc(2))
    for j, line in enumerate(lines):
        size = 26
        while size > 21 and tw(line, size) > cw - 32:
            size -= 1
        text(x0 + 18, card_y0 + 79 + j * 38, line, size, INK)

dot(177, 2104, "#B91C1C", 7)
text(
    197,
    2104,
    "公共地：S2 GND、OLED、红外、舵机、继电器、TB6600 的 GND/V−、气泵及各电源负极全部共地；大电流不经过 S2 细地线。",
    28,
    "#7F1D1D",
    True,
    "lm",
)

# ---------------------------------------------------------------------------
# Bottom process strip
# ---------------------------------------------------------------------------
TOPB, BOTB = 2580, 2735
rr(120, TOPB, 3080, BOTB, 30, "#10233C")
text(170, (TOPB + BOTB) / 2, "搬运流程", 35, "#FDE68A", True, "lm")

steps = [
    "① 0°抬起、泵关",
    "② 正转180°到芯片位",
    "③ 开泵 → 降下吸片",
    "④ 芯片位保持约20 s",
    "⑤ 抬起吸片 → 反转180°",
    "⑥ 到0°放料位降下",
    "⑦ 关泵泄气1.5 s",
    "⑧ 抬起，结束于0°",
]
size = 27
gaps = 34
widths = [tw(s, size, True) + 42 for s in steps]
total = sum(widths) + gaps * (len(steps) - 1)
start_x = 170 + tw("搬运流程", 35, True) + 46
# Center the flow in the remaining dark strip.
avail_left = start_x
avail_right = 3060
start_x = avail_left + max(0, ((avail_right - avail_left) - total) / 2)
cursor = start_x
cy = (TOPB + BOTB) / 2
for i, (s, w) in enumerate(zip(steps, widths)):
    rr(cursor, cy - 31, cursor + w, cy + 31, 20, "#1E3A5A", "#365B84", 2)
    text(cursor + w / 2, cy, s, size, "#F8FAFC", True, "mm")
    cursor += w
    if i < len(steps) - 1:
        ax = cursor + gaps / 2
        d.polygon(
            [(sc(ax - 9), sc(cy - 10)), (sc(ax + 10), sc(cy)), (sc(ax - 9), sc(cy + 10))],
            fill="#FBBF24",
        )
        cursor += gaps

# ---------------------------------------------------------------------------
# Save
# ---------------------------------------------------------------------------
out = Path(__file__).resolve().parent / "TB6600芯片搬运接线示意图.png"
final = img.resize((W, H), Image.Resampling.LANCZOS)
final.save(out, "PNG", optimize=True)
print(f"saved {out} ({final.width}x{final.height})")

# Width checks for the densest text blocks
checks = [
    ("OLED title", "0.96 寸 OLED（I²C，地址 0x3C）", 40, True, 890),
    ("IR title", "夏普 GP2Y0A41 红外测距（4～30 cm）", 40, True, 890),
    ("TB title", "TB6600 步进驱动器（保持原接线）", 42, True, 860),
    ("Motor title", "42 步进电机（NEMA17，两相四线）", 38, True, 800),
    ("Relay title", "HW-803 继电器 + S8050 + 气泵", 41, True, 860),
    ("Relay subtitle", "GPIO21 高 → S8050 导通 → IN 被拉低 → 继电器吸合", 28, False, 850),
    ("Pump header", "气泵回路（泵电源按铭牌选 5 V 或 12 V）", 30, True, 850),
    ("Relay note 1", "· 继电器只切泵电源正极：泵电源 + → COM → NO → 泵 +。", 26, False, 845),
    ("Relay note 2", "· 泵负极回泵电源负极；1N4007 反并联在气泵两端。", 26, False, 845),
    ("Relay note 3", "· 1N4007 有色环/阴极的一端朝泵 +，另一端朝泵 −。", 26, False, 845),
    ("Relay note 4", "· 所有电源负极与 S2 GND 共地；气泵不得接 S2 的 3V3。", 26, False, 845),
    ("Contact main", "COM ─ / ─ NO", 25, True, 225),
    ("Contact sub", "继电器常开触点", 21, False, 225),
]
for name, s, fs, b, limit in checks:
    print(f"{name}: {tw(s, fs, b):.0f}px / {limit}px")
