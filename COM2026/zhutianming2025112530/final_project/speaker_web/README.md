# EOUS 音箱网页控制 + OLED 颜文字（ESP32-S2 Mini + MAX98357A + SSD1306）

## 控制网址

烧录完成后，用手机或电脑连接 ESP32 热点：

- WiFi 名称：`EOUS_Music`
- WiFi 密码：`12345678`
- 控制网址：**http://192.168.4.1**

开发板串口波特率为 `115200`，启动后也会打印当前控制地址。

## 操作方式

打开网页后可以：

- 点击 **上一首 / 播放 / 暂停 / 继续 / 下一首**；
- 使用音量滑条，或点击 **− / ＋** 调节音量；
- 点击下方曲目列表中的任意歌曲直接播放；
- 网页每秒自动刷新当前曲目、播放状态和播放时间。

曲目播放完会自动进入下一首，列表循环。

## 烧录设置（重要）

用 Arduino IDE 打开：

```text
speaker_web/speaker_web.ino
```

开发板选择：

```text
LOLIN S2 Mini
```

必须修改分区方案，否则会出现 `Sketch too big` 或 `text section exceeds available space in board`：

```text
工具(Tools) → Partition Scheme → No OTA (2MB APP/2MB SPIFFS)
```

然后在 **工具 → 端口** 选择实际的 COM 口并点击上传。

如果上传时一直连接失败：按住开发板的 **BOOT** 键，点一下 **RST** 键，再松开 **BOOT** 键，让开发板进入下载模式，然后重新上传。

当前 6 首曲目版本固件约 `1.85 MB`，默认的 `1.2 MB APP` 分区放不下；选择 `No OTA (2MB APP/2MB SPIFFS)` 后，Arduino CLI 编译占用为 88%（程序空间上限 2 MB）。

## 硬件接线

| MAX98357A 功放 | ESP32-S2 Mini |
|---|---|
| BCLK | GPIO5 |
| LRC / WS | GPIO6 |
| DIN | GPIO7 |
| VIN | 5V |
| GND | GND |
| SD | 悬空或接高电平 |

喇叭接功放模块的 `+ / −` 输出端。ESP32、功放和电源需要共地。

### OLED 接线（0.96 寸、128×64、四针 I2C）

| OLED 屏幕 | ESP32-S2 Mini |
|---|---|
| GND | GND |
| VCC / VDD | 3.3V（若模块标注支持 5V 也可接 5V） |
| SCL / SCK | GPIO9 |
| SDA | GPIO8 |

程序会自动探测 `0x3C` 和 `0x3D` 两个常见 I2C 地址。屏幕使用独立的 OLED 显示任务，不阻塞音乐解码和网页服务。

### OLED 显示逻辑

| 状态 | 显示 |
|---|---|
| 待机 | `(・ω・)` |
| 开心 | `^_^` |
| 播放音乐 | `♪(๑ᴖ◡ᴖ๑)♪` |
| 惊讶 | `(⊙o⊙)` |
| 困倦 | `(-_-) zZ` |
| 生气 | `(눈_눈)` |

- 开机先显示待机表情；
- 非播放状态下，待机、开心、惊讶、困倦、生气每隔 **5–10 秒随机切换**，不会连续重复同一个；
- 音乐真正处于播放状态时，固定显示音乐颜文字；
- 暂停、停止或切歌间隙后，会恢复随机表情轮换。

## 网页接口

网页根地址：

```text
http://192.168.4.1/
```

状态接口：

```text
GET http://192.168.4.1/api/status
```

播放控制：

```text
GET http://192.168.4.1/api/control?cmd=play
GET http://192.168.4.1/api/control?cmd=pause
GET http://192.168.4.1/api/control?cmd=toggle
GET http://192.168.4.1/api/control?cmd=next
GET http://192.168.4.1/api/control?cmd=prev
```

播放指定曲目（`index` 从 `0` 开始）：

```text
GET http://192.168.4.1/api/control?cmd=play&index=0
```

音量设置为 `0–100`：

```text
GET http://192.168.4.1/api/volume?value=70
```

## 当前曲目

音频已经转换为 `44.1kHz / 单声道 / 64kbps MP3`，并通过 `track1_data.h` 至 `track6_data.h` 内嵌到固件中。因此不需要额外上传文件系统镜像。网页曲目列表由 `/api/status` 动态生成，新增曲目后会自动显示。

| 序号 | 网页名称 | 时长 | 提取后的音频文件 |
|---|---|---:|---|
| 1 | 视频音频 1 | 00:04 | [`../audio/20e87e08c825eff653c240582681d546.mp3`](../audio/20e87e08c825eff653c240582681d546.mp3) |
| 2 | 视频音频 2 | 00:06 | [`../audio/21e0eebba00f5437fd2ef7e581d261c8.mp3`](../audio/21e0eebba00f5437fd2ef7e581d261c8.mp3) |
| 3 | 视频音频 3 | 00:10 | [`../audio/48251dc33fc95aaf4b5954d4dff464e2.mp3`](../audio/48251dc33fc95aaf4b5954d4dff464e2.mp3) |
| 4 | 兰花草 | 01:09 | [`../audio/lanhuacao.mp3`](../audio/lanhuacao.mp3) |
| 5 | 视频音频 4 | 00:07 | [`../audio/054de0eecd92baf50e643e46f6db8418.mp3`](../audio/054de0eecd92baf50e643e46f6db8418.mp3) |
| 6 | 视频音频 5 | 00:08 | [`../audio/919d51985cf75076d46838b15aab2883.mp3`](../audio/919d51985cf75076d46838b15aab2883.mp3) |

## 常见问题

1. **编译提示程序太大**：分区方案没有改成 `No OTA (2MB APP/2MB SPIFFS)`。
2. **打不开控制网页**：确认连接的是 `EOUS_Music` 热点，浏览器地址是 `192.168.4.1`；手机若提示该热点无法上网，选择继续连接。
3. **网页能打开但没有声音**：检查 BCLK/LRC/DIN 引脚、5V 供电、共地、喇叭接线，以及功放 `SD` 引脚没有被接到 GND。
4. **OLED 不显示**：检查 SDA/SCL 是否接到 GPIO8/GPIO9、VCC/GND 是否正确；串口若持续没有 `[OLED] SSD1306 found`，可交换 SDA/SCL 再试，并确认屏幕是 SSD1306 而不是 SH1106。
5. **上传时端口被占用**：关闭 Arduino 串口监视器或其他占用 COM 口的软件后重试。
