#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成嘉立创标准版可导入的 KiCad 原理图 + 打包 zip（原理图 + PCB 一起）
导入路径：标准版网页端 -> 文件 -> 打开 -> KiCad -> 选择 zip -> "导入文件"

原理图内容（状态灯板）：
  回路A: BT1(CR2032) -> SW1 -> R1 330R -> LED1(红) -> GND
  回路B: J1-1(3V3) -> R2 330R -> LED2(绿) -> J1-2(SIG)，J1-3 -> GND
"""
import uuid as _uuid

def uid():
    return str(_uuid.uuid4())

root_uuid = uid()

def prop(name, value, x, y, hide=False):
    h = " (hide yes)" if hide else ""
    return (f'    (property "{name}" "{value}" (at {x} {y} 0)\n'
            f'      (effects (font (size 1.27 1.27)){h}))\n')

def wire(pts):
    p = "".join(f'(xy {x} {y}) ' for x, y in pts)
    return f'  (wire (pts {p.strip()}) (stroke (width 0) (type default)) (uuid "{uid()}"))\n'

def sym(lib_id, ref, value, fp, x, y, pins, ref_x=2.5, ref_y=-3.5, power_ref=None):
    """图纸上的元件实例。pins: 该符号的 pin 编号列表"""
    s = f'  (symbol\n    (lib_id "{lib_id}")\n    (at {x} {y} 0)\n    (unit 1)\n'
    s += '    (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no)\n'
    s += f'    (uuid "{uid()}")\n'
    r = power_ref if power_ref else ref
    s += prop("Reference", r, x + ref_x, y + ref_y)
    s += prop("Value", value, x + ref_x, y + 3.5)
    s += prop("Footprint", fp, x, y, hide=True)
    for p in pins:
        s += f'    (pin "{p}"\n      (uuid "{uid()}")\n    )\n'
    s += ('    (instances\n      (project "status_led"\n'
          f'        (path "/{root_uuid}" (reference "{r}") (unit 1))\n      )\n    )\n')
    s += '  )\n'
    return s

# ---------------- 符号库定义 ----------------
LIB = []

def lib_sym(name, pin_defs, shapes, power=False):
    s = f'    (symbol "{name}"'
    if power:
        s += ' (power)'
    s += ' (in_bom yes) (on_board yes)\n'
    s += prop("Reference", "#PWR" if power else name.split(":")[1][:1], 0, 0)
    # 简化属性（导入器主要需要 lib_id 匹配与 pin 连接）
    s += '    (pin_names (offset 0.254))\n    (pin_numbers hide)\n' if not power else ''
    s += '    (symbols\n'
    s += f'      (symbol "{name.split(":")[1]}_0_1"\n'
    for sh in shapes:
        s += sh
    s += '      )\n'
    s += f'      (symbol "{name.split(":")[1]}_1_1"\n'
    for pd in pin_defs:
        s += pd
    s += '      )\n'
    s += '    )\n  )\n'
    LIB.append(s)

def kline(pts, width=0.254):
    p = "".join(f'(xy {x} {y}) ' for x, y in pts)
    return (f'        (polyline (pts {p.strip()})\n'
            f'          (stroke (width {width}) (type default)) (fill (type none)))\n')

def krect(x1, y1, x2, y2, width=0.254):
    return (f'        (rectangle (start {x1} {y1}) (end {x2} {y2})\n'
            f'          (stroke (width {width}) (type default)) (fill (type none)))\n')

def kcircle(cx, cy, r, width=0.254):
    return (f'        (circle (center {cx} {cy}) (radius {r})\n'
            f'          (stroke (width {width}) (type default)) (fill (type none)))\n')

def kpin(num, name, x, y, rot, length=2.54):
    return (f'        (pin passive line (at {x} {y} {rot}) (length {length})\n'
            f'          (name "{name}" (effects (font (size 1.27 1.27))))\n'
            f'          (number "{num}" (effects (font (size 1.27 1.27)))))\n')

def kpin_pwr(num, x, y):
    return (f'        (pin power_in line (at {x} {y} 90) (length 0)\n'
            f'          (name "~" (effects (font (size 1.27 1.27))))\n'
            f'          (number "{num}" (effects (font (size 1.27 1.27)))))\n')

# 电池（+上 / -下）
lib_sym("jlc:Battery_Cell",
        [kpin("1", "+", 0, -3.81, 270), kpin("2", "-", 0, 3.81, 90)],
        [kline([(-3, -1.27), (3, -1.27)]),
         kline([(-1.5, 0.25), (1.5, 0.25)]),
         kline([(-3, 1.27), (3, 1.27)])])
# 拨动开关（com 左，两掷右上下）
lib_sym("jlc:SW_SPDT",
        [kpin("1", "com", -5.08, 0, 0),
         kpin("2", "a", 2.54, 2.54, 180),
         kpin("3", "b", 2.54, -2.54, 180)],
        [kcircle(-2.54, 0, 0.508),
         kline([(-2.03, 0), (1.02, 2.03)]),
         kcircle(2.03, 2.54, 0.508),
         kcircle(2.03, -2.54, 0.508)])
# 电阻
lib_sym("jlc:R",
        [kpin("1", "~", 0, -3.81, 270), kpin("2", "~", 0, 3.81, 90)],
        [krect(-1.016, -2.54, 1.016, 2.54)])
# LED（A 上 / K 下）
lib_sym("jlc:LED",
        [kpin("1", "A", 0, -3.81, 270), kpin("2", "K", 0, 3.81, 90)],
        [kline([(-1.016, -1.27), (-1.016, 1.27), (1.016, 0), (-1.016, -1.27)]),
         kline([(1.016, -1.27), (1.016, 1.27)]),
         kline([(1.7, -0.6), (2.7, -1.6)]),
         kline([(1.0, -1.3), (2.0, -2.3)])])
# 3 针排针（横排 1/2/3）
lib_sym("jlc:Conn_01x03",
        [kpin("1", "3V3", -2.54, 0, 0),
         kpin("2", "SIG", 0, 0, 180),
         kpin("3", "GND", 2.54, 0, 180)],
        [krect(-3.81, -1.27, 3.81, 1.27)])
# GND 电源符号
lib_sym("power:GND",
        [kpin_pwr("1", 0, 0)],
        [kline([(-1.905, 0), (1.905, 0)]),
         kline([(-0.635, -0.635), (0.635, -0.635)]),
         kline([(-0.127, -1.27), (0.127, -1.27)])],
        power=True)

# ---------------- 原理图内容 ----------------
body = ""

# 回路 A
body += wire([(100, 56.19), (100, 50), (114.92, 50), (114.92, 60)])
body += wire([(122.54, 62.54), (122.54, 52), (132, 52), (132, 56.19)])
body += wire([(132, 63.81), (132, 74.19)])
body += wire([(132, 81.81), (132, 86)])
body += wire([(100, 63.81), (100, 70), (110, 70)])

body += sym("jlc:Battery_Cell", "BT1", "CR2032", "jlc:CR2032_holder", 100, 60, ["1", "2"])
body += sym("jlc:SW_SPDT", "SW1", "SW_SPDT", "jlc:SW_SPDT_SS12D00", 120, 60, ["1", "2", "3"])
body += sym("jlc:R", "R1", "330R", "jlc:R_0805", 132, 60, ["1", "2"])
body += sym("jlc:LED", "LED1", "RED", "jlc:LED_0805_red", 132, 78, ["1", "2"], ref_x=3, ref_y=0)
body += sym("power:GND", "", "GND", "", 110, 70, ["1"], power_ref="#PWR01")
body += sym("power:GND", "", "GND", "", 132, 86, ["1"], power_ref="#PWR02")

# 回路 B
body += wire([(157.46, 100), (157.46, 90), (172, 90), (172, 86.19)])
body += wire([(172, 93.81), (178.5, 93.81), (178.5, 86.19), (185, 86.19)])
body += wire([(185, 93.81), (185, 104), (160, 104), (160, 100)])
body += wire([(162.54, 100), (162.54, 96), (165, 96)])

body += sym("jlc:Conn_01x03", "J1", "HDR_1x3", "jlc:PinHeader_1x03_2.54mm", 160, 100,
            ["1", "2", "3"])
body += sym("jlc:R", "R2", "330R", "jlc:R_0805", 172, 90, ["1", "2"])
body += sym("jlc:LED", "LED2", "GREEN", "jlc:LED_0805_green", 185, 90, ["1", "2"], ref_x=3, ref_y=0)
body += sym("power:GND", "", "GND", "", 165, 96, ["1"], power_ref="#PWR03")

# 标注
body += ('  (text "回路A: 纽扣电池独立演示路  回路B: ESP32 GPIO 控制的状态灯(微反馈)"\n'
         f'    (exclude_from_sim no) (at 100 42 0) (effects (font (size 2 2))) (uuid "{uid()}"))\n')

out = f'''(kicad_sch (version 20230121) (generator "eeschema")
  (uuid "{root_uuid}")
  (paper "A4")
  (title_block (title "PAN-TILT STATUS LED") (date "2026-11-11") (rev "A"))
  (lib_symbols
{''.join(LIB)}  )
{body}  (sheet_instances
    (path "/" (page "1"))
  )
)
'''

with open("docs/status_led_schematic.kicad_sch", "w", encoding="utf-8") as f:
    f.write(out)
print("saved sch:", len(out), "chars")

# ---------------- 打包 zip ----------------
import zipfile
with zipfile.ZipFile("docs/status_led_jlc.zip", "w", zipfile.ZIP_DEFLATED) as z:
    z.write("docs/status_led_schematic.kicad_sch", "status_led/status_led_schematic.kicad_sch")
    z.write("docs/status_led_pcb.kicad_pcb", "status_led/status_led_pcb.kicad_pcb")
print("saved zip: docs/status_led_jlc.zip")
