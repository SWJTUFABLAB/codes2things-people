# 自动循环舵机夹持器（Auto Cyclic Servo Gripper）

从代码到实物（COM2026）中期创客项目。作者：邵巧琳；小组名：不死鸟（组内只有我一人，独立完成）。

按现成模型复刻的夹持器：LoLin S2 Mini 输出信号，SG90 舵机带动连杆和夹爪，上电后夹紧 5 秒、松开，再夹紧，循环往复。

开发日志：[docs/log.html](docs/log.html)

完成时间：2026 年 11 月 8 日。

## 硬件清单

| 名称 | 数量 | 说明 |
| --- | --- | --- |
| LoLin S2 Mini | 1 | 主控，USB 数据线连电脑供电并烧程序 |
| SG90 舵机 | 1 | 信号线接 18 脚，脉宽 500–2400 µs |
| 3D 打印件 | 6 个 STL | 安装仓、夹子（两个版本各两个）、传动指针 |
| 螺丝、螺母 | 若干 | 固定舵机臂和夹爪 |
| 螺丝刀、小钳子 | 各 1 | 组装和修孔位，为这个项目买的 |
| USB 数据线 | 1 | 供电与上传 |

打印设备是 Bambu Lab A1，灰色耗材。打印参数没有逐项记录。

## 软件

- Arduino IDE（板子选 LOLIN S2 Mini）
- ESP32Servo 3.2.1，已放在 `firmware/libraries/ESP32Servo`
- Bambu Studio（切片）

## 目录结构

```
auto-servo-gripper/
├── README.md
├── hardware/
│   ├── 3D/          # 6 个 STL
│   └── 2D/          # 没有 2D 图纸，见目录内说明
├── firmware/
│   ├── src/catch/catch.ino
│   ├── libraries/ESP32Servo/
│   └── README.md
├── docs/
│   └── log.html     # 开发日志（时间线、照片、视频）
└── images/          # 过程照片、视频与截帧
```

## 怎么复现

1. 打印 `hardware/3D/` 下的 6 个 STL。夹子有两个版本，先打一版试装，尺寸不合适再换另一版。
2. 把 SG90 装进舵机安装仓，夹子两半合上，用螺丝固定舵机臂和夹爪。个别位置螺丝规格对不上，换了几种才找到能拧进去的，装完夹爪能正常开合。
3. 舵机信号线接 S2 Mini 的 18 脚，电源和地按线序接；板子用数据线连电脑。
4. 把 `firmware/libraries/ESP32Servo` 复制到 Arduino 的 libraries 目录（或直接用这里的副本）。
5. 打开 `firmware/src/catch/catch.ino`，板子选 LOLIN S2 Mini，端口选对后上传。
6. 上电后夹爪先夹紧，保持 5 秒松开，随后再次夹紧，循环执行。

要改夹紧/松开的角度，改程序开头的 `GRIP_CLOSE`、`GRIP_OPEN`；要改保持时间，改循环里的 `5000`（毫秒）。

## 文件对应

原始模型文件是中文名，放进仓库时改成了英文短名：

| 仓库内文件 | 原始文件 |
| --- | --- |
| `hardware/3D/sg90-mount-housing.stl` | 9g小舵机安装仓（兼容乐高孔）.stl |
| `hardware/3D/sg90-clamp-1.stl` | 9g舵机夹子1（兼容乐高框架）.stl |
| `hardware/3D/sg90-clamp-1-v2.stl` | 9g舵机夹子1（兼容乐高框架）（1）.stl |
| `hardware/3D/sg90-clamp-2.stl` | 9g舵机夹子2（兼容乐高框架）.stl |
| `hardware/3D/sg90-clamp-2-v2.stl` | 9g舵机夹子（兼容乐高框架）(2).stl |
| `hardware/3D/drive-pointer.stl` | 传动指针.stl |

## 记录与限制

- 没有单独画设计草图，方案直接对着现成模型定；改动都是改模型重新打印。
- 打印参数（层高、填充等）没有逐项记录，日志里不写具体数值。
- 过程照片 5 张：2 张打印照片，3 张从组装/演示视频里截的帧。原始视频在 `images/`，已转成 H.264，浏览器可以直接播放。
