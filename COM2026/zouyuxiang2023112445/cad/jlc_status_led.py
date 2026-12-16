#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成嘉立创标准版可导入的 KiCad PCB：状态指示灯板（双面板）
用途：人工智能课设 · 云台项目"微反馈灯" + 课程 PCB 实验验收
导入：嘉立创EDA标准版(网页) -> 新建工程 -> 文件 -> 导入 -> KiCad -> 选择本文件

板 36 x 24 mm，双面板：
  回路A(验收演示路): CR2032 -> SS12D00开关 -> R1 330R -> LED1(红) -> 电池负
  回路B(项目结合路): 排针 3V3 -> R2 330R -> LED2(绿) -> SIG -> GPIO(高电平点亮)
  GND 在底层布线（B.Cu 两条长线 + 2 个过孔），体现双面板
"""
HEAD = """(kicad_pcb (version 20221018) (generator "pan_tilt_status_led")
  (general (thickness 1.6))
  (paper "A4")
  (layers
    (0 "F.Cu" signal)
    (31 "B.Cu" signal)
    (34 "B.Paste" user)
    (35 "F.Paste" user)
    (36 "B.SilkS" user "B.Silkscreen")
    (37 "F.SilkS" user "F.Silkscreen")
    (38 "B.Mask" user "B.Mask")
    (39 "F.Mask" user "F.Mask")
    (44 "Edge.Cuts" user "Edge.Cuts")
  )
  (setup (pad_to_mask_clearance 0))
  (net 0 "")
  (net 1 "BAT+")
  (net 2 "SW_R1")
  (net 3 "R1_LED1")
  (net 4 "GND")
  (net 5 "3V3")
  (net 6 "R2_LED2")
  (net 7 "LED2_SIG")
"""

def fp_text(kind, s, x, y, size=0.9):
    return (f'    (fp_text {kind} "{s}" (at {x} {y}) (layer "F.SilkS")\n'
            f'      (effects (font (size {size} {size}) (thickness 0.15))))\n')

def pad(num, kind, x, y, w, h, drill, net, netname):
    # 层名显式展开（不用通配符 *.Cu，嘉立创导入器兼容性更好）
    layers = ('"F.Cu" "B.Cu" "F.Mask" "B.Mask"' if kind == "thru_hole"
              else '"F.Cu" "F.Paste" "F.Mask"')
    s = f'    (pad "{num}" {kind} rect (at {x} {y}) (size {w} {h})'
    if drill:
        s += f' (drill {drill})'
    s += f' (layers {layers})'
    if net:  # 悬空焊盘不写 net 字段
        s += f' (net {net} "{netname}")'
    s += ')\n'
    return s

def footprint(name, ref, at_x, at_y, pads, texts, rot=None, attr="through_hole"):
    rot_s = f" {rot}" if rot else ""
    s = f'  (footprint "jlc:{name}" (layer "F.Cu")\n    (at {at_x} {at_y}{rot_s})\n'
    s += f'    (attr {attr})\n'
    s += fp_text("reference", ref, 0, -2.2)
    for t in texts:
        s += fp_text("user", t[0], t[1], t[2], t[3] if len(t) > 3 else 0.8)
    for p in pads:
        s += pad(*p)
    s += "  )\n"
    return s

# ---------------- 元件 ----------------
body = ""

# BT1: CR2032 卧式电池座（座体圆心 -10,0，两片簧片焊盘在下方）
body += footprint(
    "CR2032_holder", "BT1", -10, 0,
    [
        ("1", "thru_hole", 5, -8, 2.5, 3, 1.2, 1, "BAT+"),
        ("2", "thru_hole", -5, -8, 2.5, 3, 1.2, 4, "GND"),
    ],
    [("CR2032", 0, 0.5, 1.6)],
)
body += '  (gr_circle (center -8 0) (end -17 0) (layer "F.SilkS") (width 0.2))\n'

# SW1: SS12D00 拨动开关（3 脚，间距 2mm）
body += footprint(
    "SW_SPDT_SS12D00", "SW1", 8, 5,
    [
        ("1", "thru_hole", -2, 0, 1.8, 1.8, 1.0, 1, "BAT+"),
        ("2", "thru_hole", 0, 0, 1.8, 1.8, 1.0, 0, ""),
        ("3", "thru_hole", 2, 0, 1.8, 1.8, 1.0, 2, "SW_R1"),
    ],
    [("SS12D00", 0, -2.2)],
)

# R1: 0805 330R（回路A限流）
body += footprint(
    "R_0805", "R1", 13, 5,
    [
        ("1", "smd", -1.35, 0, 1.3, 1.6, None, 2, "SW_R1"),
        ("2", "smd", 1.35, 0, 1.3, 1.6, None, 3, "R1_LED1"),
    ],
    [("330R", 0, 2.0)],
    attr="smd",
)

# LED1: 红 0805（A=pad1 接 R1，K=pad2 接 GND）
body += footprint(
    "LED_0805_red", "LED1", 15, 9.5,
    [
        ("1", "smd", -1.35, 0, 1.3, 1.6, None, 3, "R1_LED1"),
        ("2", "smd", 1.35, 0, 1.3, 1.6, None, 4, "GND"),
    ],
    [("A", -1.35, 1.8, 0.7), ("K", 1.35, 1.8, 0.7)],
    attr="smd",
)

# J1: 1x3 排针 2.54（3V3 / SIG / GND）
body += footprint(
    "PinHeader_1x03_2.54mm", "J1", 8, -7,
    [
        ("1", "thru_hole", -2.54, 0, 1.7, 1.7, 1.0, 5, "3V3"),
        ("2", "thru_hole", 0, 0, 1.7, 1.7, 1.0, 7, "LED2_SIG"),
        ("3", "thru_hole", 2.54, 0, 1.7, 1.7, 1.0, 4, "GND"),
    ],
    [("3V3", -2.54, 1.8, 0.7), ("SIG", 0, 1.8, 0.7), ("GND", 2.54, 1.8, 0.7)],
)

# R2: 0805 330R（回路B限流，竖放）
body += footprint(
    "R_0805", "R2", 5.46, -3.5,
    [
        ("1", "smd", -1.35, 0, 1.3, 1.6, None, 5, "3V3"),
        ("2", "smd", 1.35, 0, 1.3, 1.6, None, 6, "R2_LED2"),
    ],
    [("330R", -1.35, -1.8, 0.7)],
    attr="smd",
)

# LED2: 绿 0805（A=pad1 接 R2，K=pad2 接 SIG；GPIO 高电平点亮）
body += footprint(
    "LED_0805_green", "LED2", 9, -2.15,
    [
        ("1", "smd", -1.35, 0, 1.3, 1.6, None, 6, "R2_LED2"),
        ("2", "smd", 1.35, 0, 1.3, 1.6, None, 7, "LED2_SIG"),
    ],
    [("A", -1.35, 1.8, 0.7), ("K", 1.35, 1.8, 0.7)],
    attr="smd",
)

# ---------------- 走线 ----------------
def seg(x1, y1, x2, y2, w, layer, net, netname):
    return (f'  (segment (start {x1} {y1}) (end {x2} {y2}) (width {w}) '
            f'(layer "{layer}") (net {net} "{netname}"))\n')

body += seg(-5, -8, -5, -11, 0.8, "F.Cu", 1, "BAT+")
body += seg(-5, -11, 3, -11, 0.8, "F.Cu", 1, "BAT+")
body += seg(3, -11, 3, 5, 0.8, "F.Cu", 1, "BAT+")
body += seg(3, 5, 6, 5, 0.8, "F.Cu", 1, "BAT+")

body += seg(10, 5, 11.65, 5, 0.8, "F.Cu", 2, "SW_R1")
body += seg(14.35, 5, 13.65, 5, 0.8, "F.Cu", 3, "R1_LED1")
body += seg(13.65, 5, 13.65, 9.5, 0.8, "F.Cu", 3, "R1_LED1")

body += seg(5.46, -7, 5.46, -4.85, 0.8, "F.Cu", 5, "3V3")
body += seg(5.46, -2.15, 7.65, -2.15, 0.8, "F.Cu", 6, "R2_LED2")
body += seg(10.35, -2.15, 10.35, -7, 0.8, "F.Cu", 7, "LED2_SIG")
body += seg(10.35, -7, 8, -7, 0.8, "F.Cu", 7, "LED2_SIG")
body += seg(10.54, -7, 10.54, -9, 0.8, "F.Cu", 4, "GND")

body += seg(16.35, 9.5, 16.35, 11, 0.8, "F.Cu", 4, "GND")

# 底层 GND 母线（双面板体现）
body += seg(16.35, 11, -15, -9, 1.0, "B.Cu", 4, "GND")
body += seg(10.54, -9, 10.54, -10.8, 1.0, "B.Cu", 4, "GND")
body += seg(10.54, -10.8, -17, -10.8, 1.0, "B.Cu", 4, "GND")
body += seg(-17, -10.8, -17, -9, 1.0, "B.Cu", 4, "GND")
body += seg(-17, -9, -15, -9, 1.0, "B.Cu", 4, "GND")

# 过孔
body += '  (via (at 16.35 11) (size 0.9) (drill 0.45) (layers "F.Cu" "B.Cu") (net 4 "GND"))\n'
body += '  (via (at 10.54 -9) (size 0.9) (drill 0.45) (layers "F.Cu" "B.Cu") (net 4 "GND"))\n'

# 板框
body += '  (gr_line (start -18 -12) (end 18 -12) (layer "Edge.Cuts") (width 0.1))\n'
body += '  (gr_line (start 18 -12) (end 18 12) (layer "Edge.Cuts") (width 0.1))\n'
body += '  (gr_line (start 18 12) (end -18 12) (layer "Edge.Cuts") (width 0.1))\n'
body += '  (gr_line (start -18 12) (end -18 -12) (layer "Edge.Cuts") (width 0.1))\n'

# 板名丝印
body += ('  (gr_text "PAN-TILT STATUS LED REV.A" (at 0 11) (layer "F.SilkS")\n'
         '    (effects (font (size 1.4 1.4) (thickness 0.25))))\n')

TAIL = ")\n"

out = HEAD + body + TAIL
path = "docs/status_led_pcb.kicad_pcb"
with open(path, "w", encoding="utf-8") as f:
    f.write(out)
print("saved:", path, len(out), "chars")
