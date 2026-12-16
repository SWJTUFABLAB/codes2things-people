# firmware/ — ESP32 固件（Arduino）

这门课设里"从代码到实物"的部分都放在这里。每个子目录是一个独立的 Arduino 工程（**目录名必须和 .ino 文件名一致**，否则 Arduino IDE 不认）。

## 烧录前的通用设置

| 项目 | 值 |
|---|---|
| Board | `ESP32S3 Dev Module` |
| Port | `COM9`（插 UART 口时） |
| USB CDC On Boot | **Disabled**（插 UART 口）/ **Enabled**（插 OTG 口） |
| CPU Frequency | `240MHz (WiFi)` |
| Flash Size | `16MB (128Mb)` |
| **PSRAM** | **`OPI PSRAM`**（不开摄像头帧缓冲分配必失败） |
| Partition Scheme | `16M Flash (3MB APP/9.9MB FATFS)`（默认 1.2MB APP 会装不下） |
| Upload Speed | `921600` |

## 工程列表

| 目录 | 作用 | 状态 |
|---|---|---|
| `cam_scan/` | 自动扫描摄像头引脚映射 | ✅ 已确认：ESP32S3_EYE，OV2640 |
| `cam_server/` | 浏览器实时画面（`/`）+ 单帧抓拍（`/capture`） | 🟡 待实测 |
| `mic_i2s/` | INMP441 I2S 麦克风采声 | ⬜ 待建 |

摄像头引脚已写死在各工程里，不再依赖 Arduino 示例的 `camera_pins.h`。

## 烧录步骤

1. Arduino IDE → `File` → `Open`，选中某个工程目录里的 `.ino`
2. Tools 菜单按上表设置
3. 点左上角 → 上传（或 `Ctrl+U`）
4. 状态栏出现 `Hard resetting via RTS pin...` 即烧录完成
5. 打开串口监视器（右上角放大镜，波特率 **115200**）

## 踩过的坑

- **串口有 boot log 但没自己的打印**：`USB CDC On Boot` 设置和实际插的口不匹配。插 UART 口必须 Disabled。
- **ESP32 只支持 2.4GHz WiFi**：手机热点要开 2.4G 频段，校园网 802.1X 认证连不上。
- **`Camera probe failed`**：先查 `PSRAM = OPI PSRAM`，再查排线和供电。
