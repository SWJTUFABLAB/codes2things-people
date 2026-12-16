#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""电池链调压阶段电路图（SchemDraw，替代 ASCII 图）
上母线 y=2 = 正极链，下母线 y=0 = 负极/GND 链。
V1 = TP4056 OUT 电压测量点（≈3.6V），V2 = 升压 OUT 调压测量点（目标 5.00V）。
"""
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file='../docs/battery_chain_calibration.png', dpi=160) as d:
    d.config(unit=2.0, fontsize=12)

    def box(x1, y1, x2, y2, text):
        """用四条线画模块框 + 中心文字"""
        d.add(elm.Line().at((x1, y1)).to((x2, y1)))
        d.add(elm.Line().at((x2, y1)).to((x2, y2)))
        d.add(elm.Line().at((x2, y2)).to((x1, y2)))
        d.add(elm.Line().at((x1, y2)).to((x1, y1)))
        d.add(elm.Label().at(((x1 + x2) / 2, (y1 + y2) / 2)).label(text, fontsize=11))

    def pin_label(x, y, text, dx=0.0, dy=0.32):
        d.add(elm.Dot().at((x, y)))
        d.add(elm.Label().at((x + dx, y + dy)).label(text, fontsize=10))

    # ---- BT1: 18650（BatteryCell 长线=正极在 start 端，reverse 让 + 朝上）----
    bat = d.add(elm.BatteryCell().up().reverse().label('BT1\n18650\n3.64V', loc='bot'))
    d.add(elm.Label().at(bat.end).label('+', fontsize=13))
    d.add(elm.Label().at(bat.start).label('-', fontsize=13))

    # B+ / B- 连到 TP4056 左缘两个引脚
    box(2.6, -0.4, 5.4, 2.4, 'TP4056\nType-C\ncharge+protect')
    pin_label(2.6, 2.0, 'B+', dx=0.55)
    pin_label(2.6, 0.0, 'B-', dx=0.55, dy=-0.42)
    pin_label(5.4, 2.0, 'OUT+', dx=-0.55)
    pin_label(5.4, 0.0, 'OUT-', dx=-0.55, dy=-0.42)
    d.add(elm.Line().at(bat.end).to((2.6, 2.0)))
    d.add(elm.Line().at(bat.start).to((2.6, 0.0)))

    # ---- SW1: SS12D00（COM-a 闭合，b 空置）----
    d.add(elm.Line().at((5.4, 2.0)).to((6.3, 2.0)))
    d.add(elm.Dot().at((6.3, 2.0)))                       # COM
    d.add(elm.Line().at((6.3, 2.0)).to((7.5, 2.35)))      # 闸刀
    d.add(elm.Dot().at((7.5, 2.0)))                       # 掷位 a
    d.add(elm.Line().at((7.5, 2.0)).to((7.5, 2.35)))
    d.add(elm.Label().at((6.9, 2.9)).label('SW1 SS12D00\nCOM - a (ON)', fontsize=10))
    d.add(elm.Label().at((6.1, 1.5)).label('COM', fontsize=9))
    d.add(elm.Dot().at((7.5, 1.3)))                       # 掷位 b（空）
    d.add(elm.Label().at((7.9, 1.25)).label('b: N.C.', fontsize=9))

    # ---- 升压板 SX1308 ----
    box(9.2, -0.4, 12.2, 2.4, 'SX1308 boost\n(potentiometer)')
    pin_label(9.2, 2.0, 'VIN', dx=0.5)
    pin_label(9.2, 0.0, 'GND', dx=0.5, dy=-0.42)
    pin_label(12.2, 2.0, 'OUT', dx=-0.5)
    d.add(elm.Line().at((7.5, 2.0)).to((9.2, 2.0)))     # a → VIN
    d.add(elm.Line().at((5.4, 0.0)).to((9.2, 0.0)))     # OUT- → GND（负极母线）

    # ---- 输出端子（先不接整机）----
    d.add(elm.Line().at((12.2, 2.0)).to((14.6, 2.0)))
    d.add(elm.Label().at((14.7, 2.0)).label('+5.00V\n-> S3\n(NOT connected)', fontsize=10))

    # ---- V1: TP4056 OUT 电压（开关 ON 后应 ≈3.6V）----
    m1 = d.add(elm.MeterV().down().at((7.9, 2.0)).label('V1 ~3.6V', loc='bot'))
    d.add(elm.Line().down().at(m1.end).toy(0.0))
    d.add(elm.Line().at((7.9, 2.0)).to((7.9, 2.0)))

    # ---- V2: 升压 OUT 对 GND 调压到 5.00V ----
    m2 = d.add(elm.MeterV().down().at((13.6, 2.0)).label('V2 target\n5.00V +/-0.05', loc='bot'))
    d.add(elm.Line().down().at(m2.end).toy(0.0))
    d.add(elm.Line().at((12.2, 0.0)).to((13.6, 0.0)))   # 升压 GND → 负极母线

    # ---- GND 符号与母线标注 ----
    g = d.add(elm.Ground().at((10.7, 0.0)))
    d.add(elm.Label().at((10.7, -1.15)).label('GND bus = battery (-)', fontsize=10))
