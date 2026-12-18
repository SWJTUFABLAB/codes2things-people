# 2023112531-jiangke

Course log website and project files for "From Code to Things" (从代码到实物：造你所想).

- Jiang Ke (姜科) / 2023112531 / Software Engineering Class 1, Grade 2023
- Gitee: <https://gitee.com/battle-ready/2023112531-jiangke>

## Course Log

The website starts at `index.html`:

| Page | Content |
|---|---|
| `index.html` | Index and midterm project overview |
| `个人简介.html` | Personal profile |
| `什么是创客.html` | What is a maker |
| `Git项目管理.html` | Git project management |
| `3D设计.html` | 3D design |
| `3D打印.html` | 3D printing |
| `电子焊接.html` | Soldering |
| `嵌入式计算.html` | Embedded computing |
| `桌面气象站.html` | Midterm project: Desktop Weather Station |
| `PCB设计.html` | PCB design |
| `激光切割.html` | Laser cutting |
| `设计思维.html` | Design thinking |
| `期末创新项目.html` | Final project (not started yet) |

Open `index.html` directly in a browser, or run:

```bash
python -m http.server 8000
# http://localhost:8000
```

## Midterm Project: Desktop Weather Station

An ESP32-based desktop weather station. A 0.96" dual-color OLED shows time, date, Chengdu weather, and indoor/outdoor temperature and humidity. Indoor data comes from a DHT11 sensor; outdoor data is fetched from the free open-meteo API over HTTPS; time is provided by a DS3231 RTC and calibrated via NTP.

- Full log (Chinese): [`桌面气象站.html`](桌面气象站.html)
- Firmware: [`firmware/weather_station/weather_station.ino`](firmware/weather_station/weather_station.ino)
- Wiring: [`hardware/wiring.md`](hardware/wiring.md)
- BOM: [`hardware/bom.md`](hardware/bom.md)
- Learning summary (Chinese): [`docs/学习过程.md`](docs/学习过程.md)

> `WIFI_SSID` and `WIFI_PASS` in the firmware are placeholders. Real credentials are not committed; `secrets.h`, `config_local.h` and Arduino build artifacts are ignored by `.gitignore`.

Photos and demo videos for the website still need to be added.

## Repository Layout

```text
.
├── index.html                     # Website index
├── style.css                      # Shared stylesheet
├── 个人简介.html ~ 期末创新项目.html  # 12 Chinese-named course log pages (see table above)
├── firmware/weather_station/      # Arduino firmware
├── hardware/                      # Wiring table and BOM
├── docs/                          # Learning summary
├── README.md
├── README.en.md
└── .gitignore
```

## Final Project

The final project has not started yet. `期末创新项目.html` will be updated later.
