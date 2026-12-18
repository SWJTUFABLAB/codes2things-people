# 桌面气象站 · 硬件接线

> 对应日志：<a href="../桌面气象站.html">7：中期创客项目 · 桌面气象站</a>

## ESP32 引脚分配

| 功能 | ESP32 引脚 | 备注 |
|---|---|---|
| I2C SDA | **GPIO21** | 经典 ESP32 默认 SDA |
| I2C SCL | **GPIO22** | 经典 ESP32 默认 SCL |
| DHT11 DATA | **GPIO4** | 单总线 |
| 3V3 / GND | 电源排针 | 所有模块统一 3.3V 供电 |

## 各模块接线

| 模块 | 模块引脚 | 接到 |
|---|---|---|
| OLED | GND | GND |
| OLED | VDD | 3V3 |
| OLED | SCK | GPIO22（SCL） |
| OLED | SDA | GPIO21（SDA） |
| DS3231 | GND | GND |
| DS3231 | VCC | 3V3 |
| DS3231 | SCL | GPIO22（SCL） |
| DS3231 | SDA | GPIO21（SDA） |
| DS3231 | SQW / 32K | 悬空不接 |
| DHT11 | GND（-） | GND |
| DHT11 | VCC（+） | **3V3（不可接 5V）** |
| DHT11 | DATA（OUT） | GPIO4 |

## 接线示意

```
ESP32 开发板（插在面包板上）
  GPIO21 ──┬── OLED SDA
           └── DS3231 SDA
  GPIO22 ──┬── OLED SCK
           └── DS3231 SCL
  3V3    ──┬── OLED VDD
           ├── DS3231 VCC
           └── DHT11 VCC
  GND    ──┴── OLED GND / DS3231 GND / DHT11 GND
  GPIO4  ───── DHT11 DATA
```

## 接线要点

- 所有模块 **3.3V 供电**，DHT11 的 VCC 千万别接 5V（DATA 高电平会跟随 VCC，5V 可能损伤 ESP32 IO）。
- OLED 与 DS3231 **共用同一条 I2C 总线**，地址分别为 `0x3C`、`0x68`，不冲突；DS3231 的 SQW、32K 引脚不接。
- 面包板**同列竖向连通**、不同列不连通，中间凹槽两侧不连通；公头与模块的针必须插在同一列。
- 面包板电源轨整条横向连通，可当 3V3 / GND 分配点。

## 系统框图

```
                 ┌─────────────────────────┐
  OLED 0x3C ─────┤                         ├───── Open-Meteo API（HTTPS/JSON）
  DS3231 0x68 ───┤          ESP32          ├───── NTP 校时
  DHT11 GPIO4 ───┤   Wi-Fi 2.4GHz · 3.3V   │
                 └─────────────────────────┘
```
