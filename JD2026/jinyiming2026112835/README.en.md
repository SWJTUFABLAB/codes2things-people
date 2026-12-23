# From Code to Things · Jin Yiming's Maker Log

> Final project: SpinLine desktop coating line (2026-12-20 demo build). Mid-term project: DeskPet. Build logs, photos and reviews live in this repository.

Maker practice course, Fall 2026.

- Project site: **<https://gitee.com/Jinark/jym1006/blob/master/html/index.html>**
- Preview locally: run `python -m http.server 8000` at the repository root and open <http://localhost:8000/html/>.

## Pages

| Page | Content |
| --- | --- |
| [Home](html/index.html) | SpinLine three-station overview, my work, two days of photos, DeskPet entry |
| [Final project: SpinLine](html/pages/final.html) | Design card, three stations, plan and wiring, structure, my work (3D printing support / laser cutting / assembly & debugging), debugging log, team, photos, review and demo boundaries |
| [Mid-term project: DeskPet](html/pages/midterm.html) | Concept, system design, wiring table, firmware parameters, debugging, review |
| [About](html/pages/about.html) | Who I am, what I did in both projects |
| [SpinLine introduction PDF](projects/spinlin/SpinLine_作品介绍_2026-12-20.pdf) | Course submission document (2026-12-20 share edition) |
| [DeskPet hardware notes](projects/deskpet/README.md) | Standalone wiring and flashing notes |

## Final project: SpinLine desktop coating line (2026-12-20 demo)

Team "春日部防卫队" (5 members), design card JF-10. Full write-up: [SpinLine_作品介绍_2026-12-20.pdf](projects/spinlin/SpinLine_作品介绍_2026-12-20.pdf).

A desktop coating line for class demos and rapid prototyping: three adjacent stations in process order — **spin coating → pre-bake (showcase) → UV curing**:

- **① Spin coating**: N20 geared motor + L298N driving a 3D-printed turntable; clear cover, button, buzzer, photointerrupter and micro switch retained; started from web page / button. **Runs**; displayed RPM is a **DEMO preset (350 / 600 / 900), not measured**
- **② Pre-bake (showcase)**: wooden mock-up — 90×90 and 80×80 solid boards stand in for ceramic tile / aluminium plate, 60×60 heater-pad slot left empty; not powered; web page simulates 90 °C / 300 s
- **③ UV curing**: UV lamp fixed at the top, an inverted cup raises the sample 5–8 cm inside the box; removable front door with black-tape hinge; external HX711 weighing tray; USB power + manual switch; web page provides a 60 s manual timer

**Design & wiring**

- **Spin control**: ESP32-C3 "SpinLab" — motor PWM, button, lid micro switch, buzzer, OLED and embedded web page (bake simulation)
- **UV control**: ESP32-S2 Mini "UVLab" — 60 s manual UV timer, temperature/humidity setpoints, external HX711 weight/calibration
- **Driver & power**: N20 driven by L298N; 12 V through XL1509 to L298N; ESP32 on USB, common ground
- **Key wiring**: L298N IN1→GPIO3 (PWM), IN2→GPIO4, ENA 5 V jumper, OUT1/OUT2→N20; HX711 DT→GPIO5, SCK→GPIO6 (3.3 V); OLED SDA→GPIO8, SCL→GPIO9
- **Two embedded web pages**: ESP32-C3 AP `SpinLab` / `spinlab1` / `http://192.168.4.1` (spin start, countdown, bake simulation); ESP32-S2 Mini AP `UVLab` / `uvlab1234` / `http://192.168.4.1` (UV 60 s manual timer, temp/humidity setpoints, HX711 weight/calibration). The UV lamp remains on its own manual switch; the web timer is only a reminder
- **Structure**: 3D-printed PLA, 6 types / 12 pieces (base, turntable, hub, 4 corner posts, photointerrupter bracket, 4 feet) + 3 mm clear acrylic (base plate, 4 side panels, top plate, 3 × Ø70 substrates); UV box and bake mock-up laser-cut from wood / acrylic; hot glue / double-sided tape, no soldering
- **Roles**: Zeng Dijie (software, purchasing, integration), Xiong Ling'ao (3D modelling and printing), Jin Yiming (laser cutting, mechanical assembly, 3D printing support), Tian Ye (material pickup, wiring), Zhang Zikuan (photos, HTML log)

**Status & issues (2026-12-19 → 12-20)**

- **Resolved**
  - Print corner warping in two consecutive prints → traced to the model with AI assistance, model revised and reprinted
  - Acrylic laser cutting → learned on site with a senior's help; cut our parts and three classmates' parts
  - Motor not spinning → traced to **a broken IN2 wire on the L298N**; also found that **connecting the screen made the motor's potential wrong and it would not turn**; motor spins after fixing
  - Motor output shaft too short → home-made extension shaft using jumper wires
- **Open / demo boundaries**
  - Turntable centre hole too large; filled with hot glue but the **turntable is still unbalanced** (it flew off once; reinforced several times, motor replaced)
  - OLED still under investigation (old panel flickers, new panel scans lines; swapping panel/frequency/refresh did not help); attaching OLED pulls GPIO9 low and forces USB_BOOT; current interaction is via the two ESP32 web pages
  - Lid micro switch mechanical actuation not adjusted; must still be pressed by hand
  - All three gears >5 V not achieved (L298N + 6 V drops 2–3 V)
  - RPM display is a DEMO preset (350 / 600 / 900), not closed-loop
  - Bake station is a mock-up + web simulation only: no heating, no temperature reading
  - HX711 needs tare + calibration with known weights; UV box still needs black light shielding (check for leaks from outside before use)

See the [final project page](html/pages/final.html) for the full log and photos.

## Mid-term project: DeskPet

Built by Jin Yiming and Zeng Dijie (team lead).

- **MCU**: ESP32-C3-DevKitM-1 (4 MB flash, RISC-V)
- **Display**: SSD1306 OLED 128×64, I2C `0x3C`, SDA→GPIO5 / SCL→GPIO6
- **Motion**: MPU6050, I2C `0x68`, shares the bus at 400 kHz
- **Touch**: TTP223, OUT→GPIO7
- **Audio**: not fitted (the original design used MAX98357A + 8 Ω speaker on I2S GPIO0/1/3; this build is silent)
- **Reactions**: pick-up, put-down, shake, tilt, touch — screen expressions only

Firmware is Arduino-based (PlatformIO, `platform_espressif32 @ 2.0.17`): read sensors → decide event → update expression, with tunable thresholds.

## Notes

- Static site, no build step, no third-party dependencies.
- The 17 sound clips are not licensed for redistribution, so no audio files or audio-embedded firmware images are included; the physical build also has no audio module.
- The physical DeskPet build is ESP32-C3 + OLED + MPU6050 + TTP223 without an audio module; run an I2C scan and check each input before trusting the demo.
- The final project 2026-12-20 is a three-station demo build; turntable balance, OLED and other issues are still being iterated, and the site will be updated.

## Changelog

- **2026-12-08**: site narrowed to the DeskPet project (home, full log, about, hardware notes).
- **2026-12-15**: corrected the audio claims — no amplifier or speaker fitted, silent build, screen expressions only.
- **2026-12-19**: added the final project SpinLin; site renamed "From Code to Things", with a final project page, project photos and the mid-term card; added the full debugging log (MCU upload, OLED, micro switch, motor/L298N power, false RPM pulses, >5 V gears).
- **2026-12-20**: updated to the three-station demo (spin / bake showcase / UV curing, ESP32-C3 + ESP32-S2 Mini with two embedded web pages); motor fixed (broken IN2 wire + screen connection affecting potential), shaft extended with jumper wires; turntable hole filled with hot glue but still unbalanced, OLED still open; added 12-20 photos and the SpinLine introduction PDF; project name unified as SpinLine.

## License

Code and styles: [MIT](LICENSE).
