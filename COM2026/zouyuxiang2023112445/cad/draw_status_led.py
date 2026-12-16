#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 SchemDraw 画状态灯板原理图（真实图片，替代 ASCII 图）"""
import schemdraw
import schemdraw.elements as elm

with schemdraw.Drawing(file='../docs/status_led_schematic.png', dpi=160) as d:
    d.config(unit=2.2, fontsize=13)

    # 电池（左，竖放）：BatteryCell 的长线(正极)默认在 start 端，
    # .up() 的 start 在下 → 必须 .reverse() 让正极朝上接开关（否则 LED 反偏）
    bat = d.add(elm.BatteryCell().up().reverse().label('BT1\nCR2032', loc='bot'))
    d.add(elm.Label().at(bat.end).label('+', fontsize=14))
    d.add(elm.Label().at(bat.start).label('-', fontsize=14))

    # 从电池正极向右接开关（SPDT：in=公共端2，a/b=掷位1/3）
    d.add(elm.Line().right().at(bat.end))
    sw = d.add(elm.SwitchSpdt().right().label('SW1\nSK-12D02', loc='top'))

    # 从掷位 a 继续向右：电阻 → LED
    d.add(elm.Line().right().at(sw.a).label('throw A', fontsize=9))
    d.add(elm.Resistor().right().label('R1\n330', loc='top'))
    led = d.add(elm.LED().right().label('LED1\nRED', loc='top'))

    # LED 负极向下、向左回到电池负极，闭环
    d.add(elm.Line().down().at(led.end).toy(bat.start))
    d.add(elm.Line().left().tox(bat.start))

    # 标注未使用的掷位 b
    d.add(elm.Line().right().at(sw.b).length(0.5).label('N.C.', fontsize=9))
