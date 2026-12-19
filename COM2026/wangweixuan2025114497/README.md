# ESP32-S2 触控幽灵氛围灯（Ghost Night Light）

一个融合 **3D 打印结构、电子焊接、嵌入式计算** 的可演示实物装置：
触摸外壳铝箔即可在「全亮 / 呼吸 / 全灭」三种模式间循环切换，外壳为 3D 打印幽灵造型。

> 课程个人日志页面见仓库根目录 `index.html`；仓库提交步骤见 `docs/git-submission-guide.md`。

## 1. 作品功能

- **模式一 · 全亮**：左中右三颗 LED 同时点亮；
- **模式二 · 呼吸**：中间灯由暗到亮、再由亮到暗缓慢呼吸，两侧灯以 1/4 亮度跟随；
- **模式三 · 全灭**：三颗灯熄灭；
- **交互方式**：无需实体按键，手指触摸外壳内侧铝箔（ESP32 TouchPad 电容触摸）切换模式。

## 2. 技术点对照（课程要求）

| 课程要求 | 本作品实现 |
|---|---|
| 嵌入式计算 | ESP32-S2（LOLIN S2 Mini）、GPIO 输出、LEDC PWM 调光、TouchPad 电容触摸、状态机 |
| 电子焊接 | LED + 限流电阻焊至焊板 / 排针，焊点可拆装维护 |
| 3D 打印结构 | Bambu Lab A1 mini 打印幽灵外壳，壳体承载全部电子件 |
| 可演示实物装置 | USB 供电即可现场演示三种模式切换 |
| 开源二次创作 | 外壳基于开源幽灵灯模型缩放修改；固件基于 Arduino ESP32 官方 API |
| Git 管理 | 固件、文档、模型分目录管理 |

## 3. 物料清单（使用现有器材，零额外采购）

| 物料 | 数量 | 备注 |
|---|---|---|
| LOLIN S2 Mini 开发板（ESP32-S2，Type-C） | 1 | 主控 |
| LED（红 / 绿 / 蓝） | 3 | 左 / 中 / 右三路 |
| 限流电阻 220Ω–1kΩ | 1–2 | 详见 `docs/wiring.md` |
| 面包板 + 杜邦线 | 1 套 | 调试搭线 |
| 铝箔 / 锡纸 | 一小片 | 触摸电极 |
| PLA 耗材 | 约 20g | Bambu A1 mini 打印外壳 |

## 4. 引脚定义（S2 Mini 背面丝印，斜杠左为 GPIO）

| 用途 | GPIO | 板上丝印 |
|---|---|---|
| 左 LED（红） | 4 | 4/5 |
| 中 LED（绿，呼吸主灯） | 6 | 6/7 |
| 右 LED（蓝） | 10 | 10/11 |
| 触摸电极 | 13 | 13/12 |
| 电源地 | GND | GND/GND |

## 5. 目录结构

```
ghost-lamp/
├── index.html                      # ★ 课程个人 HTMLLog 页面（仓库首页）
├── README.md
├── assets/photos/                  # 过程照片（命名见目录内 README）
├── docs/
│   ├─── wiring.md                   # 接线、焊接、烧录、调试清单
│   ├── how_to_print.md             # Bambu A1 打印教程
│   ├── printing_notes.md           # 切片参数与常见问题
│   └── git-submission-guide.md      # 仓库提交与课程链接指引
├── firmware/
│   └── house_night_light/
│       └── house_night_light.ino  # Arduino 主固件
└── hardware/
    └── design_notes.md             # 壳体尺寸与拼装说明
```

## 6. 快速制作流程

1. **固件验证**：按 `docs/wiring.md` 在面包板接好 LED 与触摸铝箔，烧录 `house_night_light.ino`，串口监视器确认灯光与触摸数值；
2. **3D 打印**：按 `docs/printing_notes.md` 切片，打印幽灵外壳；
3. **焊接与总装**：LED、电阻焊到焊板，装入壳体，固定开发板，贴好触摸铝箔；
4. **文档与演示**：补拍接线、打印、总装过程照，提交到仓库，录一段演示视频。

### 烧录一句话步骤

Arduino IDE 安装 ESP32 支持包 → 开发板选 **ESP32S2 Dev Module**（或 LOLIN S2 Mini）→ 打开 `firmware/house_night_light/house_night_light.ino` → 上传。

## 7. 已知边界

- 以「低成本、短周期、可稳定演示」为目标，未使用外接显示屏与复杂传感器；
- 触摸阈值 `TOUCH_THRESHOLD` 需按实际铝箔面积实测微调，方法见 `docs/wiring.md`；
- 电阻数量有限时为共用接法，适合短时演示，长期使用建议补足每路一个。
