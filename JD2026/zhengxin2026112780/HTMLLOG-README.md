# HTMLLOG · 郑鑫 · 从代码到实物：造你所想

一份单页式课程个人实践日志（HTML + 外置 CSS + 原生 JS）。记录人：郑鑫（大功率半导体专业）。

中期项目「空气时间」由郑鑫与沈中源共同完成：郑鑫负责 ESP32 代码编写，沈中源负责 3D 建模。

## 直接查看

直接打开 `index.html` 即可在浏览器中查看，无需构建工具或联网。

- 点击任意照片可放大查看；按 `Esc` 或点击“关闭”退出。
- 第 5 条日志记录中期项目「空气时间」，内嵌 12.57 秒演示视频，并提供原视频下载。
- 手机、平板与桌面端自适应；支持键盘操作与 `prefers-reduced-motion`。

> 如果所用浏览器对 `file://` 本地媒体加载有限制，可点击视频下方“单独打开网页版”，或在站点所在目录执行
> `python -m http.server 8000` 后访问 `http://localhost:8000/`。上传到 Gitee Pages、GitHub Pages 或课程站点后不受此限制。

## 目录结构

```text
站点目录（本站点位于仓库根目录）
├─ index.html                     页面正文
├─ style.css                      明亮扁平风格样式（含响应式、打印与减弱动效）
├─ script.js                      图片放大层 + 顶栏导航高亮
├─ README.md / HTMLLOG-README.md  说明文档
└─ assets/
   ├─ images/                     页面展示用裁切图
   │  ├─ full/                    点击放大时使用的高清图
   │  ├─ printer.jpg / ring.jpg / perfboard.jpg / led-board.jpg
   │  ├─ schematic.jpg / pcb-layout.jpg / pcb-3d.jpg
   │  ├─ modules.jpg
   │  ├─ air-time-device.jpg      「空气时间」成品特写（4:3 展示裁切）
   │  ├─ air-time-team.jpg        「空气时间」团队合照
   │  └─ screen-network.jpg / screen-system.jpg / screen-clock.jpg
   └─ video/
      ├─ oled-demo.mp4            网页播放版：720×1280，H.264，约 3.1 MB
      ├─ demo-poster.jpg          视频封面
      └─ oled-demo-original.mp4   原始视频：1080×1920，HEVC，12.57 s，约 17.3 MB
```

## 素材与内容的对应关系

素材日期取自文件名，视频时长、分辨率与创建时间取自 MP4 元数据；更新于 2026.12.18。

| 日志条目 | 原始素材 | 页面中使用的文件 |
| --- | --- | --- |
| 01 3D 打印 · 粉色镂空字环 | `IMG_20261020_202649.jpg`（打印中）<br>`IMG_20261020_204823.jpg`（成品） | `images/printer.jpg`、`images/ring.jpg` |
| 02 电子焊接 · 洞洞板电阻练习 | `IMG_20261105_211143.jpg` | `images/perfboard.jpg` |
| 03 套件实战 · 22 路 LED 流水灯 | `IMG_20261119_213752.jpg`（旋转校正后使用） | `images/led-board.jpg` |
| 04 PCB 设计 · 双 LED 指示板 | `IMG_20261125_175617.jpg`（3D 预览）<br>`IMG_20261125_175957.jpg`（2D 布局）<br>`IMG_20261125_175920.jpg`（原理图） | `images/pcb-3d.jpg`、`images/pcb-layout.jpg`、`images/schematic.jpg` |
| 05 空气时间 · 备料合照 | `deepseek_20261205_b49175.png` | `images/modules.jpg` |
| 05 空气时间 · 成品特写 | `D6A6FFE8A2CBED13CBB5B29B95AF0D04.jpg` | `images/air-time-device.jpg`、`images/full/air-time-device.jpg` |
| 05 空气时间 · 团队合照 | `D7E0A6B484A0129B27F5E446B656F3BF.jpg` | `images/air-time-team.jpg`、`images/full/air-time-team.jpg` |
| 05 空气时间 · 演示视频 | `video_20261213_184630.mp4` | `video/oled-demo.mp4`、三张 `images/screen-*.jpg` |

展示图只做了裁切、旋转与压缩，未改动画面内容。成品特写用 4:3 横向裁切展示外壳与接线，点击放大可见完整的竖幅原图。

## 中期项目「空气时间」

- **团队分工**：郑鑫负责 ESP32 代码编写；沈中源负责 3D 建模。
- **装置组成**：ESP32 主控开发板、0.96 英寸 I²C OLED 显示模块、DHT11 温湿度模块、Buzzer 低电压蜂鸣器模块，以及橙绿配色的 3D 打印外壳。外壳正面为橙色面板，嵌有方形 OLED 窗口，背面/侧面为绿色外壳，由螺丝固定。
- **三屏演示**：OLED 轮播网络状态、系统状态、日期时间与环境温湿度三页：
  - NETWORK：`SSID 1000AA`、`IP Disconnected`、`RSSI -40 dBm`
  - SYSTEM：`Uptime 38 s`、`Chip Temp 39.6 C`、`Free RAM 99 KB`
  - CLOCK：`2026-12-13`、`10:46:39`、`Temp 14.2 C`、`Humi 61 %`

### WiFi 问题：原因与改进

- **现象**：调试时 OLED 网络页一直拿不到 IP，停在 `IP: Disconnected`；屏幕上能看到 SSID 与 RSSI，但 ESP32 始终没有真正入网。
- **原因**：手机热点当时只开放了 **1 台设备**的连接名额，而电脑已经先连上热点并占用了这个唯一名额，ESP32 被挡在热点之外。
- **改进**：
  1. **热点侧**：把手机热点的设备上限调到 2 台以上，或关闭单设备限制；调试时先断开电脑，或让电脑改连有线／其他网络，把接入名额留给 ESP32。
  2. **代码与界面**：上电后连接指定 SSID，等待 `WL_CONNECTED` 并做超时重试；拿到有效 IP 后再显示“已联网”，网络页同时展示连接状态、失败原因与 IP。
  3. **验证记录**：按新配置重连，重新录一段网络页出现有效 IP 的演示，把“扫描到 SSID / RSSI”升级为“已连接并取得 IP”的闭环证据。
- **当前状态**：演示视频中的网络页仍是 `Disconnected`，因此页面把该问题记为“已定位、待复测”，没有写成已经修复；后续需要补录有效 IP 的演示。

## 内容边界（未补写的信息）

页面只记录素材中可见、可读或由团队确认的信息：

- 主控开发板写为“ESP32 开发板”：团队已确认使用 ESP32 并负责其代码，但备料照片中的具体芯片型号字样不够清晰，未进一步写成 ESP32-S3 等具体型号。
- 成品特写里 OLED 处于未通电状态，照片只用于展示外壳、装配与接线，不当作运行画面。
- 成品特写中能辨认出蓝色模块丝印“Buzzer / Low voltage”，因此 BOM 记入 Buzzer 低电压蜂鸣器模块；它在成品中已经接线，但触发逻辑没有出现在演示视频里，页面未推断其报警条件。
- 团队合照没有标注左右两人的姓名对应关系，页面只写“郑鑫与沈中源”，未推断哪位在左、哪位在右。
- 视频三屏读数取自截帧：NETWORK 为 `SSID 1000AA / IP Disconnected / RSSI -40 dBm`；SYSTEM 为 `Uptime 38 s / Chip Temp 39.6 C / Free RAM 99 KB`；CLOCK 为 `2026-12-13 / 10:46:39 / Temp 14.2 C / Humi 61 %`。其中 SSID 字符受屏幕像素与拍摄清晰度影响，如有原始固件，建议按源码再核对一次。
- 视频背景中能看到 OLED 与紫色主控，DHT11 与蜂鸣器的具体接线、GPIO 引脚未入镜；系统连接示意按备料照片、成品特写、模块丝印与屏幕温湿度读数整理。
- 蓝色 22 路 LED 板与双 LED 指示板是两块不同的板：前者是 11 月 19 日的套件实战，后者是 11 月 25 日的自定义 PCB 设计，素材中没有后者的成品实拍。

## 仓库与课程提交

本站点已提交到 [zheng-xin1900/my-projet](https://gitee.com/zheng-xin1900/my-projet) 仓库根目录，`index.html` 可直接作为站点入口。若课程仓库 [SWJTUFABLAB/codes2things-people](https://swjtufablab.github.io/codes2things-people/) 需要按人员目录提交，可将以下文件整体复制为：

```text
COM2026/<姓名><学号>/index.html
COM2026/<姓名><学号>/style.css
COM2026/<姓名><学号>/script.js
COM2026/<姓名><学号>/assets/...
```

后续可继续补充：

1. 学号与班级；
2. 「空气时间」的 ESP32 源码／固件、接线引脚表、具体开发板型号、三页刷新间隔与蜂鸣器触发逻辑；
3. 按改进方案重新联网后的有效 IP 演示视频或截图；
4. 空气时间外壳与粉色字环的 3D 打印参数（层高、温度、速度、耗材型号）；
5. 洞洞板 6 只电阻的实测阻值；
6. LED 套件型号、供电参数与一段流水演示；
7. 双 LED 板打样后的成品与测试数据。

## 设计说明

- 风格：明亮扁平（prismframe）——浅色网格纸底、白色实心模块、细彩边与扁平偏移底面，不使用毛玻璃与透明叠层。
- 色彩按实践领域区分：3D 打印（粉）、电子焊接（青绿）、套件实战（琥珀）、PCB 设计（蓝）、中期项目「空气时间」（紫）；WiFi 排障卡使用琥珀色强调。
- 版式参考了课程示例站点的“个人日志 + 外置 CSS”约定与 Fab Academy 学生日志的图文叙事方式，但未复制其源码或图片。
