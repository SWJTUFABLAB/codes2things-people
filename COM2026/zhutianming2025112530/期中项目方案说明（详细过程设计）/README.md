# 三角洲小保险箱 · ESP32-S2 Mini 密码锁

一套可以直接烧录的 Arduino 工程：用 4×4 薄膜矩阵键盘输入密码，一盏绿色 LED 用不同闪烁频率指示状态，有源蜂鸣器做声音反馈；密码存在 ESP32 的 NVS 中，断电不会丢失。可选配 SG90 舵机真正带动锁舌。（红灯已从方案中去掉，GPIO18 空出不用。）


---

## 1. 材料核对

| 照片中的材料 | 用途 | 备注 |
|---|---|---|
| 4×4 薄膜矩阵键盘 | 输入 0–9 与功能键 | 8 根引出线（4 行 + 4 列） |
| 220Ω 金属膜电阻（1/4W，200 只装） | LED 限流 | 绿灯串 1 只即可 |
| 5mm 高亮绿 LED | 状态指示（上锁/开锁/报警靠闪烁频率区分） | 长脚为正极 |
| TMB12A05 有源蜂鸣器（5V） | 按键音、成功音、报警 | 工作电压 3–7V，≤30mA；长脚为"+" |
| ESP32-S2 Mini | 主控 | 你已有 |
| 3D 打印三角洲小保险箱 | 外壳 | 已打印完成 |

**还需要准备（照片里没看到）**：杜邦线若干、面包板或焊锡；如果想让箱子真正"弹开"，需要再加一个 **SG90 微舵机** 和固定胶/小连杆。没有舵机时，本方案先做成"电子密码验证 + 声光提示"，验证通过后手动开箱。

---

## 2. 功能与按键

| 按键 | 功能 |
|---|---|
| `0`–`9` | 输入密码（4–8 位） |
| `A` 或 `#` | 确认 / 开锁 |
| `B` | 退格删除一位 |
| `D` 或 `*` | 清空输入；解锁状态下按 = 立即上锁 |
| `C` | 修改密码（**仅在解锁状态下有效**） |

行为规则：

- 首次使用默认密码 **1234**，Serial 监视器也会打印。解锁后按 `C` → 输入当前密码 → 输入新密码 → 再输入一次新密码，成功即写入 NVS。
- 连续输错 **3 次**，锁定 **30 秒**，绿灯快闪 + 蜂鸣器间歇报警，期间按键无效。
- 解锁后 **20 秒**自动上锁；最后 5 秒绿灯快闪提醒。
- 密码正确：绿灯常亮 + 三声"滴"；密码错误：绿灯闪烁 + 长鸣。
- **单绿灯状态约定**：上锁待机=每 1s 慢闪一下；已开锁=常亮；改密码中=每 400ms 中速闪；锁定报警=每 150ms 快闪。原来红灯的三种提示已并入绿灯的不同闪烁频率。
- 想恢复默认密码：把代码里的 `FORCE_DEFAULT_PASSWORD` 改成 `1` 烧录一次，再改回 `0` 烧录一次。

---

## 3. 接线表

### 引脚分配

| 模块 | 模块引脚 | ESP32-S2 Mini GPIO | 说明 |
|---|---|---|---|
| 矩阵键盘 | R1 / R2 / R3 / R4 | **1 / 2 / 3 / 4** | 行，程序输出 |
| 矩阵键盘 | C1 / C2 / C3 / C4 | **5 / 6 / 7 / 8** | 列，程序用内部上拉，**不需要外接电阻** |
| 绿灯 | 正极（长脚） | **17** → 220Ω → LED+ | LED− 接 GND |
| 蜂鸣器 | `−`（短脚） | **21** | 低电平响 |
| 蜂鸣器 | `+`（长脚） | **3V3** | 直接取板子 3.3V |
| 舵机（可选） | 信号线（黄/橙） | **33** | 需把 `USE_SERVO` 改为 1 |
| 舵机（可选） | 5V（红） | **VBUS** | 板子直供，需 5V/2A 充电头 + 470–1000µF 电容，不接 3V3 |
| 全部模块 | GND | **GND** | 必须共地 |

**引脚避让说明（重要）**：S2 Mini 上 GPIO19/20 是 USB D−/D+，GPIO15/16 被板载 LED/32kHz 晶振占用，GPIO26–32 接 Flash，GPIO0 是下载启动脚。本方案选用的 1–8、17、21、33 全部是安全 GPIO（GPIO18 原为红灯，现已空出不用）。

**蜂鸣器极性**：TMB12A05 有源蜂鸣器有极性，长脚是 `+`。接反不会响但一般不会损坏，调换即可。3.3V 直驱音量比 5V 略小但足够；若觉得声音小，可用一个 NPN 三极管（S8050）由 5V 驱动：GPIO21 → 220Ω → 三极管 B，蜂鸣器 `+` 接 5V、`−` 接三极管 C，E 接 GND。

详细接线图见同目录 `wiring.svg`；标准电路原理图见 `schematic.svg`（都可用浏览器打开，可缩放/打印）。

---

## ★ 终版：SG90 舵机旋转门闩（推荐）

如果你有 SG90 舵机，用终版方案：密码通过后舵机转动门闩片，真正锁住箱盖。
**完整说明见 `servo_final_guide.md`，接线图 `servo_wiring.svg`，机构示意 `rotary_bolt.svg`。**

- 主程序：`sketches/safe_password_lock_servo/`（自带 PWM 驱动舵机，无需第三方库）
- 校准工具：`sketches/servo_calibrate/`（实测你机构的上锁角/开锁角）
- 舵机接法（板子直供）：信号 GPIO33，V+ 接板子 **VBUS**，GND 接板子 GND；需 5V/2A 充电头 + 470–1000µF 电容跨 VBUS/GND；**绝不接板子 3V3**

---

## 4. 编译与烧录

> ⚠️ **重要：三个程序必须分开放在不同文件夹，否则编译报 `redefinition of ROW_PINS` 错误。**
> Arduino IDE 会把同一文件夹中的所有 `.ino` 合并编译。本项目已按此规则拆分：
> ```
> safe_password_lock/
> ├── sketches/
> │   ├── safe_password_lock/safe_password_lock.ino   ← 正式密码锁
> │   ├── full_test/full_test.ino                     ← 一键全量自检
> │   └── breadboard_test/breadboard_test.ino         ← 分段测试（备用）
> └── README.md、*.svg、*.md                          ← 文档与图纸
> ```
> 在 Arduino IDE 里要用 `文件 → 打开`，**打开上面某一个 `sketches/` 子文件夹**（不是外层 `safe_password_lock/` 文件夹），每次只打开一个工程。

1. 安装 **Arduino IDE 2.x**。
2. 菜单 `工具 → 开发板 → 开发板管理器`，搜索 `esp32`，安装 **Espressif Systems** 的 `esp32` 核心（建议 2.0.17 或 3.x 均可）。
3. 打开 `sketches/safe_password_lock/safe_password_lock.ino`（用"打开"选中这个子文件夹）。
4. 板卡设置：
   - 开发板：`ESP32S2 Dev Module`
   - `USB CDC On Boot`: `Enabled`
   - `Upload Speed`: `921600`
   - 其余保持默认
5. 选择端口后点上传。如果端口列表里看不到板子，按住板上 **BOOT** 键再插 USB，选端口后松开。
6. 打开串口监视器，波特率设为 **115200**，应看到 `=== 保险箱密码锁启动 ===`。

> 代码只依赖 Arduino 核心自带的 `Preferences`。如果启用了舵机（`USE_SERVO 1`），需要额外在库管理器安装 **ESP32Servo**。

---

## 5. 装进 3D 打印件

1. **开孔**：薄膜键盘通常约 75×75mm（请以手头实物为准），在箱盖或前面板开方形孔；绿灯开 1 个 φ5mm 孔；蜂鸣器开 φ12mm 孔并在正面留出声孔；USB-C 口位置保持可插拔。
2. **固定**：薄膜键盘用双面胶贴平；绿灯从内侧穿出，脚弯折固定；蜂鸣器用热熔胶固定，注意不要把发声孔堵死。
3. **走线**：键盘 8 根线较宽，建议在盒内留出走线槽；所有 GND 共地。
4. **舵机版（可选）**：舵机固定在箱体内部，输出轴通过小连杆连接到锁舌/卡扣；`SERVO_LOCK_ANGLE`（0°）和 `SERVO_UNLOCK_ANGLE`（90°）可按你的机构实际角度修改。
5. **供电**：整套系统只有板子一个电源——USB-C 5V/2A 充电头，舵机从板子 VBUS 取电（详见门搭指南 7.5 节，务必并 470–1000µF 电容）；不要再单独接舵机电源，也不要用电脑 USB 口。若改电池供电，注意 5V 舵机需要足够电流，且电池地与板子地必须相连。

---

## 6. 调试与常见问题

| 现象 | 排查 |
|---|---|
| 按键完全没反应 | 检查键盘 8 根线是否按 R1–R4 / C1–C4 顺序接；用万用表量按键按下时行列是否导通 |
| 按键乱跳/一次按出多个字符 | 检查虚焊、面包板接触不良；代码已带 50ms 消抖 |
| 蜂鸣器不响 | 确认长脚接 3V3、短脚接 GPIO21；有源蜂鸣器不需要 PWM |
| LED 不亮 | LED 极性接反，或忘记串 220Ω 电阻 |
| 下载失败 | 按住 BOOT 再上电；检查 USB 线是数据线 |
| 串口乱码 | 波特率设为 115200 |

串口会实时打印 `[KEY] x`、`[ERR]`、`[OPEN]`、`[LOCK]`、`[PWD]` 等日志，方便验证逻辑。

---

## 7. 文件清单

- `sketches/safe_password_lock/safe_password_lock.ino` —— 主程序（独立工程文件夹）
- `wiring.svg` —— 接线示意图
- `schematic.svg` —— 电路原理图（按键矩阵、限流电阻、LED、蜂鸣器、舵机接口）
- `pinout_guide.md` —— ESP32-S2 Mini 引脚详解（27 个 GPIO 的能力表、启动模式、避让规则）
- `pinout.svg` —— S2 Mini 引脚位置示意图（彩色标注推荐/受限/禁用脚）
- `breadboard_test_plan.md` —— 面包板分段测试方案（阶段 0–6、安全规则、故障速查）
- `sketches/breadboard_test/breadboard_test.ino` —— 面包板测试程序（串口命令 1/2/3 测 LED、蜂鸣器、键盘）
- `breadboard_layout.svg` —— 面包板接线位置示意图（分段测试用）
- `full_test_plan.md` —— **一次性全量测试方案**（一次接好、烧一次、上电自动全测，推荐）
- `sketches/full_test/full_test.ino` —— 一键全量自检程序（LED/蜂鸣器自动跑，键盘按提示逐键核对）
- `full_wiring.svg` —— **一次性全量接线图**（孔位级：哪只脚插哪个孔、每根线两端）
- `servo_final_guide.md` —— **终版：SG90 舵机旋转门闩**（接线、装配、角度校准、排错）
- `servo_wiring.svg` —— 终版点对点硬接线图（不用面包板）
- `rotary_bolt.svg` —— 旋转门闩机构示意图（上锁/开锁两态）
- `sketches/safe_password_lock_servo/safe_password_lock_servo.ino` —— 终版主程序（舵机门闩，无第三方库）
- `sketches/servo_calibrate/servo_calibrate.ino` —— 舵机角度校准工具
- **`thin_lock_solidworks_guide.md`** —— **超薄凸轮锁（≤5mm）SolidWorks 建模与装配指南**（配你的 SolidWorks 用）
- `cam_part_drawing.svg` —— 凸轮拨片零件工程图（厚 2.5mm，含尺寸）
- `keeper_part_drawing.svg` —— 罩式挡块零件工程图（总高 4.8mm，含尺寸）
- `thin_lock_assembly.svg` —— 超薄锁装配示意（上锁/开锁两态 + 高度配合剖面）
- **`3D/CAM-01_cam_lever.3mf`** —— 凸轮拨片 3D 模型（SolidWorks 可直接打开，厚 2.5mm）
- **`3D/STP-01_keeper_block.3mf`** —— 罩式挡块 3D 模型（总高 4.8mm）
- `3D/thin_lock_assembly.3mf` —— 两件装配模型（含两个实体）
- `3D/*.stl` —— 同两件 STL 备份；`3D/build_models.py` —— 建模源码（尺寸可改后重新生成）
- **`bayonet_lock_guide.md`** —— ★ 最新方案：90° 旋转卡口锁（卡扣卡槽式，舵机只转 90°）建模与装配指南
- `bayonet_latch_drawing.svg` —— 旋转卡扣盘零件图（22×12×2.5，含尺寸）
- `bayonet_socket_drawing.svg` —— 卡槽座零件图（Ø26×4.8，挡檐/缺口角度）
- `bayonet_lock_assembly.svg` —— 卡口锁两态装配示意（开锁 0° / 上锁 90° + 高度剖面）
- **`3D/BAY-01_rotary_latch.3mf`** —— 旋转卡扣盘 3D 模型（厚 2.5mm，2 锁爪）
- **`3D/BAY-02_socket_block.3mf`** —— 卡槽座 3D 模型（总高 4.8mm，挡檐+缺口）
- `3D/bayonet_lock_assembly.3mf` —— 两件装配模型（卡扣盘处上锁位）
- `3D/build_bayonet_lock.py` / `3D/draw_bayonet_drawings.py` —— 卡口锁建模 / 工程图源码

- **`handle_latch_guide.md`** —— ★★ 当前最终方案：门把手式搭扣锁（门搭，舵机横装摆 90°，整锁 ≤5mm）建模与装配指南
- `handle_lever_drawing.svg` —— 门搭把手零件图（48.5×14×2.4，含尺寸）
- `handle_keeper_drawing.svg` —— 扣座零件图（22×20×4.2，挡檐钩住结构）
- `handle_latch_assembly.svg` —— 门搭锁两态装配（0° 锁 / 90° 开 + 侧视钩住示意）
- **`handle_latch_wiring.svg`** —— ★ 当前最终方案接线图：门搭锁点对点硬接线（不用面包板，引脚与烧录程序一致）
- **`3D/HDL-01_handle_lever.3mf`** —— 门搭把手 3D 模型（厚 2.4mm）
- **`3D/HDL-02_keeper_PRINT_READY.3mf`** —— ★ 扣座打印版（翻转 180° 免支撑，打印用这个）；装配用 `HDL-02_keeper_bridge.3mf`
- `3D/handle_latch_assembly.3mf` —— 门搭锁装配（上锁位）
- `3D/build_handle_latch.py` / `3D/draw_handle_latch.py` —— 门搭锁建模 / 工程图源码（0~90° 零干涉验证）

> **当前最终方案 = 门把手式搭扣锁（`handle_latch_*` / `HDL-*` 系列）**：像图片里的门搭，舵机横装带动薄把手摆 90°。上面的 `bayonet_*`（旋转卡口）、`thin_lock_*` / `CAM-01` / `STP-01`（拨片）方案均保留作备份，不再使用。
- `README.md` —— 本说明

---

## 8. 安全提醒

默认密码 1234 。
