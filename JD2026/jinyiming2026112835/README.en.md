# From Code to Things · Jin Yiming's Maker Log

> Final project: SpinLin desktop spin-coating line. Mid-term project: DeskPet. Build logs, photos and reviews live in this repository.

Maker practice course, Fall 2026.

- Project site: **<https://gitee.com/Jinark/jym1006/blob/master/html/index.html>**
- Preview locally: run `python -m http.server 8000` at the repository root and open <http://localhost:8000/html/>.

## Pages

| Page | Content |
| --- | --- |
| [Home](html/index.html) | SpinLin overview, my work, site photos, DeskPet entry |
| [Final project: SpinLin](html/pages/final.html) | Design card, plan and parts, structure, my work (3D printing support / laser cutting / assembly), team, photos, review and to-dos |
| [Mid-term project: DeskPet](html/pages/midterm.html) | Concept, system design, wiring table, firmware parameters, debugging, review |
| [About](html/pages/about.html) | Who I am, what I did in both projects |
| [DeskPet hardware notes](projects/deskpet/README.md) | Standalone wiring and flashing notes |

## Final project: SpinLin desktop spin-coating line (in progress)

Team "春日部防卫队" (5 members), design card JF-10.

- **Users & scenarios**: teachers and students of micro/nano processing courses, lab beginners; class process demos, lab spin-coating preparation, small-batch coating demos
- **MCU**: ESP32-C3 MINI + expansion board
- **Motor**: N20 30:1 geared motor + AT8236 driver, soft-start PWM, three gears, 15 s each
- **Tachometer**: slotted photointerrupter + blade, RPM from pulse period
- **Display & UI**: 0.96" OLED / phone web dashboard; 6×6 tactile button, lid micro switch, 5 V active buzzer
- **Structure**: 3D-printed PLA parts, 6 types / 12 pieces (base, turntable, hub, 4 corner posts, photointerrupter bracket, 4 feet) + 3 mm clear acrylic (base plate, 4 side panels, top plate, 3 × Ø70 substrates); hot glue / double-sided tape, no soldering
- **MVP**: single spin-coating station, three gears of 15 s, live RPM display, immediate stop when the lid opens, no auto-start after power cycle
- **Roles**: Zeng Dijie (software, purchasing, integration), Xiong Ling'ao (3D modelling and printing), Jin Yiming (laser cutting, mechanical assembly, 3D printing support), Tian Ye (material pickup, wiring), Zhang Zikuan (photos, HTML log)
- **Status (2026-12-19)**: modelling/printing done (after two failed prints with corner warping, AI-assisted review traced it to the model and the model was revised); acrylic laser cutting done (our own parts plus three classmates' parts); assembly and debugging in progress, motor not yet spinning
- **Debugging log (2026-12-19, compiled by Zeng Dijie)** — full record on the [final project page](html/pages/final.html):
  - **MCU / upload**: switched to a dual-USB-C ESP32-C3 DevKit (no expansion board needed), OLED on SDA=GPIO8 / SCL=GPIO9. Saw `Wrong boot mode detected (0x0)` and COM10 busy. With the OLED unplugged, upload succeeded (`Hash of data verified`) and the board boots to `# SpinLab ready`; with the OLED attached it tends to enter USB_BOOT, so the OLED wiring is pulling GPIO9 (BOOT/SCL) low. **Unresolved**
  - **OLED**: old panel flickers; a ZAVE 0.96" IIC OLED (ribbon NFP1315-157B) shows a dense row of dots / a line scrolling vertically. 100 kHz, 0x3C/0x3D probing, and 200→500 ms refresh did not help; currently 400 kHz / 500 ms on GPIO8/9. **Unresolved**
  - **Lid micro switch**: must be held by hand to show "lid closed" (INPUT_PULLUP, GPIO6=LOW = closed); COM+NO needs a mechanical actuator, the lid geometry is not adjusted yet. **Unresolved**
  - **Motor / driver / power**: N20 30:1, 6 V, 3 mm D shaft, PIN_MOTOR=GPIO3 (IN1 PWM), PIN_DIR=GPIO4 (IN2 low); 12 V 2 A → XL1509 buck → ~6 V VM, ESP32 stays on USB 5 V with common ground. AT8236 VREF is a current-limit reference, not a supply (needs 3.3 V); measured 0 V → no output. Moved to L298N: 12 V terminal carries 6 V VMS, 5 V terminal is logic fed from ESP32 5Vout, ENA high (jumper moved from ENB), IN1→GPIO3, IN2→GPIO4, N20→OUT1/OUT2; OUT1/OUT2 still only 0.064 V. Next: measure ENA≈5 V, IN1≈3.3 V at LV3, IN2≈0 V, logic≈5 V; if inputs are alive while outputs stay 0, suspect the module or wiring. **Unresolved**
  - **False RPM pulses**: RPM comes from GPIO5 photointerrupter pulses, not from motor feedback. RPM with a stopped motor suggests false pulses or miswiring; unplug the opto OUT to see if RPM drops to zero. LV1 is only ~37 % duty; try LV2/LV3 first. **To verify**
  - **All three gears above 5 V**: L298N + 6 V drops 2–3 V, so the motor sees only ~3–4 V at full duty; either go back to AT8236 + 6 V (duty 900/960/1023 ≈ 5.3/5.6/6.0 V) or use L298N at ~8 V VM while keeping motor terminals ≤6 V. **Not implemented**
  - **Confirmed working**: with the OLED unplugged the board boots to `# SpinLab ready` and upload succeeded once (`Hash of data verified`). OLED, micro switch, motor and RPM issues remain open.
- **Future work**: 12 V hot plate + DS18B20 + relay for PID control, UV curing, automatic dispensing or robotic arm, encoder closed loop, phone app and data logging, multi-station modularity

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
- The final project is still in progress; status and photos on the site will be updated.

## Changelog

- **2026-12-08**: site narrowed to the DeskPet project (home, full log, about, hardware notes).
- **2026-12-15**: corrected the audio claims — no amplifier or speaker fitted, silent build, screen expressions only.
- **2026-12-19**: added the final project SpinLin; site renamed "From Code to Things", with a final project page, project photos and the mid-term card; added the full debugging log (MCU upload, OLED, micro switch, motor/L298N power, false RPM pulses, >5 V gears).

## License

Code and styles: [MIT](LICENSE).
