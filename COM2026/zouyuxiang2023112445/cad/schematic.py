# Wiring schematic (schemdraw) -> docs/wiring_schematic.svg/.png
# Firmware: firmware/pan_tilt_cam
#   INMP441: BCLK=GPIO14, WS=GPIO21, SD=GPIO38, VDD=3V3, GND & L/R -> GND
#   Servos : pan SIG=GPIO40, tilt SIG=GPIO41, V+ = external 5V bus, GND common
#   Ground is mandatory common: PSU(-) / ESP32 GND / servo brown / mic GND
# NOTE: labels in English on purpose (matplotlib CJK font hassle); 中文接线表见台账/对话。

import schemdraw
import schemdraw.elements as elm
from schemdraw.elements import Ic, IcPin

d = schemdraw.Drawing(unit=2.0)
d.config(fontsize=11)

# ---------------- parts ----------------
esp = Ic(pins=[
    IcPin(name='GND',  side='left',  slot='1/8', anchorname='GNDL'),
    IcPin(name='3V3',  side='left',  slot='7/8', anchorname='V33'),
    IcPin(name='GPIO14', side='right', slot='7/8', anchorname='P14'),
    IcPin(name='GPIO21', side='right', slot='6/8', anchorname='P21'),
    IcPin(name='GPIO38', side='right', slot='5/8', anchorname='P38'),
    IcPin(name='GPIO40', side='right', slot='3/8', anchorname='P40'),
    IcPin(name='GPIO41', side='right', slot='2/8', anchorname='P41'),
    IcPin(name='GND', side='right', slot='1/8', anchorname='GNDR'),
], edgepadW=2.4, edgepadH=0.7, pinspacing=1.2,
   mainlabel='ESP32-S3-CAM\nN16R8')

mic = Ic(pins=[
    IcPin(name='VDD', side='right', slot='6/6', anchorname='VDD'),
    IcPin(name='GND', side='right', slot='5/6', anchorname='GND'),
    IcPin(name='L/R', side='right', slot='4/6', anchorname='LR'),
    IcPin(name='SCK', side='right', slot='3/6', anchorname='SCK'),
    IcPin(name='WS',  side='right', slot='2/6', anchorname='WS'),
    IcPin(name='SD',  side='right', slot='1/6', anchorname='SD'),
], edgepadW=1.8, pinspacing=1.2,
   mainlabel='INMP441\nmic')

pan = Ic(pins=[
    IcPin(name='SIG', side='left', slot='3/3', anchorname='SIG'),
    IcPin(name='V+',  side='left', slot='2/3', anchorname='V5'),
    IcPin(name='GND', side='left', slot='1/3', anchorname='GND'),
], edgepadW=2.0, pinspacing=1.2,
   mainlabel='SG90 pan\n(yaw, base)')

tilt = Ic(pins=[
    IcPin(name='SIG', side='left', slot='3/3', anchorname='SIG'),
    IcPin(name='V+',  side='left', slot='2/3', anchorname='V5'),
    IcPin(name='GND', side='left', slot='1/3', anchorname='GND'),
], edgepadW=2.0, pinspacing=1.2,
   mainlabel='SG90 tilt\n(pitch, top)')

psu = Ic(pins=[
    IcPin(name='5V+', side='right', slot='2/2', anchorname='V5P'),
    IcPin(name='GND', side='right', slot='1/2', anchorname='GND'),
], edgepadW=2.2, pinspacing=1.3,
   mainlabel='5V PSU\n(lab PSU today;\nbattery+TP4056\n+boost later)')

# ---------------- placement ----------------
d += esp.at((0, 0))
d += mic.at((esp.P38.x - 10.5, esp.P38.y - 1.5))
d += pan.at((esp.P40.x + 9.5, esp.P40.y + 2.5))
d += tilt.at((esp.P41.x + 9.5, esp.P41.y - 3.0))
d += psu.at((pan.V5.x - 8.5, tilt.V5.y - 1.3))

# ---------------- mic signals ----------------
d += elm.Line().at(mic.SD).to(esp.P38).label('SD',  loc='top', ofst=0.25)
d += elm.Line().at(mic.WS).to(esp.P21).label('WS',  loc='top', ofst=0.25)
d += elm.Line().at(mic.SCK).to(esp.P14).label('SCK', loc='top', ofst=0.25)

d += (vdd_line := elm.Line().at(mic.VDD).up().length(1.0))
d += elm.Tag().at(vdd_line.end).label('3V3')
d += elm.Ground().at(mic.GND)
d += (lr := elm.Line().at(mic.LR).right().length(0.7))
d += elm.Ground().at(lr.end)
d += elm.Label().at((mic.LR.x + 1.0, mic.LR.y + 0.35)).label('L/R = GND (left ch)')

# ---------------- servo signals ----------------
d += elm.Line().at(esp.P40).to(pan.SIG).label('pan SIG',  loc='top', ofst=0.25)
d += elm.Line().at(esp.P41).to(tilt.SIG).label('tilt SIG', loc='top', ofst=0.25)

# ---------------- 5V bus (servo power, separate branch) ----------------
bus_y = pan.V5.y + 1.8
d += elm.Line().at(pan.V5).up().length(bus_y - pan.V5.y)
d += elm.Line().at(tilt.V5).up().length(bus_y - tilt.V5.y)
d += elm.Line().at((pan.V5.x, bus_y)).to((tilt.V5.x, bus_y))
d += elm.Tag().at((pan.V5.x, bus_y)).label('5V BUS (external)', ofst=(0.2, 0.4))

d += elm.Ground().at(pan.GND)
d += elm.Ground().at(tilt.GND)
d += elm.Ground().at(esp.GNDR)
d += elm.Ground().at(esp.GNDL)

# ---------------- PSU -> 5V bus ----------------
# psu 5V+ feeds the bus line right at tilt.V5 pin height (no wire crossings)
d += elm.Line().at(psu.V5P).right().length(pan.V5.x - psu.V5P.x)
d += elm.Dot().at((pan.V5.x, tilt.V5.y))
d += elm.Label().at((pan.V5.x - 0.3, tilt.V5.y - 0.9)).label(
    'ammeter (DC 10A)\nin series here', loc='left')

d += (gl := elm.Line().at(psu.GND).down().length(1.0))
d += elm.Ground().at(gl.end)

d.save('docs/wiring_schematic.svg')
d.save('docs/wiring_schematic.png', transparent=False, dpi=200)
print('saved: docs/wiring_schematic.svg / .png')
