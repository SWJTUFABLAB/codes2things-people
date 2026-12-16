#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""H5 收尾接线图（SchemDraw）
ESP32-S3 走 USB（供电+串口+画面），直流稳压电源独立 5V 只供双舵机，
两路共地（信号参考）；电流三数直接读稳压电源屏幕。"""
import schemdraw
import schemdraw.elements as elm

RED = '#c0392b'
BRN = '#8d6e63'
ORG = '#e67e22'

with schemdraw.Drawing(file='../docs/h5_servo_wiring.png', dpi=160) as d:
    d.config(unit=2.0, fontsize=12)

    def box(x1, y1, x2, y2, text):
        d.add(elm.Line().at((x1, y1)).to((x2, y1)))
        d.add(elm.Line().at((x2, y1)).to((x2, y2)))
        d.add(elm.Line().at((x2, y2)).to((x1, y2)))
        d.add(elm.Line().at((x1, y2)).to((x1, y1)))
        d.add(elm.Label().at(((x1 + x2) / 2, (y1 + y2) / 2)).label(text, fontsize=11))

    def pin(x, y, text, dx=0.0, dy=0.3):
        d.add(elm.Dot().at((x, y)))
        d.add(elm.Label().at((x + dx, y + dy)).label(text, fontsize=9))

    def wire(pts, color='black', lw=1.8):
        for a, b in zip(pts, pts[1:]):
            d.add(elm.Line().at(a).to(b).color(color).linewidth(lw))

    # ---- ESP32-S3（USB 供电 + 串口）----
    # 框左缘 0.9，与 +5V 竖线 x=0.4 错开，避免误读为红线接了 ESP32
    box(0.9, 4.0, 3.9, 5.6, 'ESP32-S3\nUSB->PC powered\nserial: a / s / d')
    pin(3.9, 5.2, 'GPIO40', dx=0.75)
    pin(3.9, 4.6, 'GPIO41', dx=0.75)
    pin(3.9, 4.2, 'GND', dx=0.55, dy=-0.3)

    # ---- 直流稳压电源 ----
    box(0.8, 0.8, 3.2, 2.6, 'DC PSU\n5.00V / IL 1A')
    pin(0.8, 2.2, '+', dx=-0.3)
    pin(0.8, 1.2, '-', dx=-0.3, dy=-0.3)
    d.add(elm.Label().at((2.0, 3.3)).label('current readout\non PSU screen', fontsize=9))

    # ---- pan 舵机 ----
    box(6.0, 3.6, 8.6, 5.2, 'pan servo\nSG90/MG90S')
    pin(6.0, 5.0, 'V+', dx=-0.4)
    pin(6.0, 4.4, 'SIG', dx=-0.45)
    pin(6.0, 3.8, 'GND', dx=-0.55, dy=-0.3)

    # ---- tilt 舵机 ----
    box(6.0, 0.6, 8.6, 2.2, 'tilt servo\nSG90/MG90S')
    pin(6.0, 2.0, 'V+', dx=-0.4)
    pin(6.0, 1.4, 'SIG', dx=-0.45)
    pin(6.0, 0.8, 'GND', dx=-0.55, dy=-0.3)

    # ---- +5V 母线（红）：PS+ -> pan V+ / tilt V+ ----
    wire([(0.8, 2.2), (0.4, 2.2), (0.4, 5.8), (10.2, 5.8)], RED)
    wire([(6.4, 5.8), (6.4, 5.0), (6.0, 5.0)], RED)
    wire([(10.2, 5.8), (10.2, 2.0), (6.0, 2.0)], RED)
    d.add(elm.Dot().at((6.4, 5.8)))
    d.add(elm.Dot().at((10.2, 5.8)))
    d.add(elm.Label().at((4.6, 6.05)).label('+5V (red)', fontsize=10, color=RED))

    # ---- GND 母线（棕）：PS- -> 舵机 GND + ESP32 GND（共地！）----
    wire([(0.8, 1.2), (0.4, 1.2), (0.4, -0.2), (10.4, -0.2)], BRN)
    wire([(5.4, -0.2), (5.4, 3.8), (6.0, 3.8)], BRN)
    wire([(5.7, -0.2), (5.7, 0.8), (6.0, 0.8)], BRN)
    wire([(3.9, 4.2), (3.9, -0.2)], BRN)
    d.add(elm.Dot().at((5.4, -0.2)))
    d.add(elm.Dot().at((5.7, -0.2)))
    d.add(elm.Dot().at((3.9, -0.2)))
    d.add(elm.Ground().at((1.5, -0.2)))
    d.add(elm.Label().at((7.5, -0.55)).label('GND (brown) - COMMON GROUND with ESP32!',
                                             fontsize=10, color=BRN))

    # ---- 信号线（橙）：GPIO40 -> pan SIG，GPIO41 -> tilt SIG ----
    wire([(3.9, 5.2), (5.0, 5.2), (5.0, 4.4), (6.0, 4.4)], ORG)
    wire([(3.9, 4.6), (4.2, 4.6), (4.2, 1.4), (6.0, 1.4)], ORG)

    d.add(elm.Label().at((8.0, 6.6)).label(
        'H5 wiring: USB powers ESP32; PSU 5V powers servos ONLY', fontsize=11))
