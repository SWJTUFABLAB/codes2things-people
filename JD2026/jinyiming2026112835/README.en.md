# DeskPet · Mid-term Maker Project

> A 0.96-inch OLED, two blinking eyes and a 6-axis sensor. Pick it up, shake it or tilt it, and it answers with expressions on the screen.

This is the mid-term project of the maker course, built by Jin Yiming and Zeng Dijie. The repository doubles as the project site and the build log.

- Project site: **<https://gitee.com/Jinark/jym1006/blob/master/html/index.html>**
- Preview locally: run `python -m http.server 8000` at the repository root and open <http://localhost:8000/html/>.

## Pages

| Page | Content |
| --- | --- |
| [Home](html/index.html) | What it is, what it does, wiring overview, demo link |
| [Full build log](html/pages/midterm.html) | Concept, system design, wiring table, firmware parameters, debugging, review |
| [About](html/pages/about.html) | Who I am, what I did in the project |
| [Hardware notes](projects/deskpet/README.md) | Standalone wiring and flashing notes |

## Overview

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
- The physical build is ESP32-C3 + OLED + MPU6050 + TTP223 without an audio module; run an I2C scan and check each input before trusting the demo.

## License

Code and styles: [MIT](LICENSE).
