# 2023112531-jiangke

《从代码到实物：造你所想》课程的个人日志网站和项目文件。

- 姜科 / 2023112531 / 2023 级软件工程 1 班
- Gitee：<https://gitee.com/battle-ready/2023112531-jiangke>

## 课程日志

入口是 `index.html`，一共 12 页：

| 页面 | 内容 |
|---|---|
| `index.html` | 首页目录、中期项目速览 |
| `个人简介.html` | 个人简介 |
| `什么是创客.html` | 什么是创客 |
| `Git项目管理.html` | Git 项目管理 |
| `3D设计.html` | 3D 设计 |
| `3D打印.html` | 3D 打印 |
| `电子焊接.html` | 电子焊接 |
| `嵌入式计算.html` | 嵌入式计算 |
| `桌面气象站.html` | 中期项目：桌面气象站 |
| `PCB设计.html` | PCB 设计 |
| `激光切割.html` | 激光切割 |
| `设计思维.html` | 设计思维 |
| `期末创新项目.html` | 期末创新项目（还没开始） |

直接双击 `index.html` 就能在浏览器里看。也可以在仓库根目录运行：

```bash
python -m http.server 8000
# 浏览器打开 http://localhost:8000
```

## 中期项目：桌面气象站

基于 ESP32 的桌面气象站：0.96 寸双色 OLED 显示时间、日期、成都天气、室内外温湿度；室内温湿度由 DHT11 实测，室外天气由 open-meteo 免费接口获取，时间由 DS3231 + NTP 双重保障。

- 完整过程、接线表、固件、界面与踩坑复盘：[`桌面气象站.html`](桌面气象站.html)
- 固件源码：[`firmware/weather_station/weather_station.ino`](firmware/weather_station/weather_station.ino)
- 硬件接线：[`hardware/wiring.md`](hardware/wiring.md)
- 物料清单：[`hardware/bom.md`](hardware/bom.md)
- 学习过程与总结：[`docs/学习过程.md`](docs/学习过程.md)

> 固件中的 `WIFI_SSID` / `WIFI_PASS` 是占位符，真实 Wi-Fi 账号密码没有提交到仓库；`secrets.h`、`config_local.h` 和 Arduino 构建产物都在 `.gitignore` 里。

网页里的实物照片、截图和演示视频还没整理，后面拍好再补。

## 仓库结构

```text
.
├── index.html                     # 日志网站首页
├── style.css                      # 网站样式
├── 个人简介.html ~ 期末创新项目.html  # 12 页课程日志（桌面气象站.html 为中期项目）
├── firmware/
│   └── weather_station/
│       └── weather_station.ino    # 桌面气象站固件
├── hardware/
│   ├── wiring.md                  # 接线表与引脚分配
│   └── bom.md                     # 物料清单
├── docs/
│   └── 学习过程.md                 # 中期项目学习过程与总结
├── README.md
├── README.en.md
└── .gitignore
```

## 期末创新项目

期末项目还没开始，等课程安排到了再更新 `期末创新项目.html`。

---

作者：姜科（2023112531，2023 级软件工程 1 班）
