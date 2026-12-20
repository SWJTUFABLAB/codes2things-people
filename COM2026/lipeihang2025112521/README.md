# 2025112521 李沛航 - 《从代码到实物：造你所想》实践仓库

![ESP32-S2](https://img.shields.io/badge/MCU-ESP32--S2-2563eb?style=flat-square)
![Arduino](https://img.shields.io/badge/Firmware-Arduino-00979D?style=flat-square)
![SolidWorks](https://img.shields.io/badge/CAD-SolidWorks-e11d48?style=flat-square)
![3D Printing](https://img.shields.io/badge/Fab-3D%20Printing-0f766e?style=flat-square)

本仓库存放个人课程日志网站（HTMLLog）、SolidWorks 三维建模、3D 打印、PCB 设计以及 ESP32 嵌入式软硬件项目。

> 提示：将仓库下载到本地后，直接用浏览器打开根目录的 [index.html](./index.html) 即可浏览完整课程日志网站。

---

## 一、仓库目录导航

| 模块 | 文件 / 目录 | 说明 |
| :--- | :--- | :--- |
| **HTMLLog 课程日志** | [index.html](./index.html) | 个人主页与全部作品导航入口 |
| **中期创客项目** | [midterm.html](./midterm.html) / [pan_tilt_esp32s2/](./pan_tilt_esp32s2/) | ESP32-S2 双轴智能云台代码与日志 |
| **期末黑客松项目** | [final.html](./final.html) / [sunflower_esp32s2/](./sunflower_esp32s2/) / [speaker_web/](./speaker_web/) / [hack/](./hack/) | TF-4 环境感知云台摆件（追光向日葵 + 网页音箱 + OLED 颜文字）源码、照片与视频 |
| **平时实践汇总** | [works.html](./works.html) | 平时课程作业统一展示页 |
| **3D 建模** | [Sliding_Box/](./Sliding_Box/)、[零件5.SLDPRT](./零件5.SLDPRT) | SolidWorks 滑盖盒及零件源文件 |
| **3D 打印** | [B币.jpg](./B币.jpg) | 3D 打印 B 币成品照片 |
| **电子焊接 & 实拍图** | [images/](./images/) | 中期云台组装调试与电子焊接实拍照片 |
| **嵌入式基础** | [呼吸灯.cpp](./呼吸灯.cpp) | PWM 呼吸灯练习代码 |
| **PCB 设计** | [PCB设计/](./PCB设计/) | PCB 版图（SVG）与 3D 模型（OBJ/MTL） |

---

## 二、中期创客项目：ESP32-S2 双轴智能云台

- **主控平台**：LOLIN S2 mini (ESP32-S2)
- **执行机构**：SG90 双舵机（水平 0°~180° + 垂直 30°~150°）
- **控制方式**：板载独立 Wi-Fi AP 热点，手机浏览器免装 App 直连控制，内置非阻塞平滑步进算法与前端节流。

| 舵机 | 信号线 (橙) | 供电 (红) | 接地 (棕/黑) |
| :--- | :--- | :--- | :--- |
| **水平舵机 (Pan)** | GPIO 18 | VBUS (5V) | GND |
| **垂直舵机 (Tilt)** | GPIO 16 | VBUS (5V) | GND |

**使用方式**：用 Arduino IDE 烧录 `pan_tilt_esp32s2/pan_tilt_esp32s2.ino` → 手机连接 Wi-Fi `ESP32_PanTilt`（密码 `12345678`）→ 浏览器打开 `http://192.168.4.1`。

---

## 三、期末黑客松项目：TF-4 环境感知云台摆件（智能追光向日葵）

小组 **TF-4（康神开播了）** 在双轴云台基础上结合毛线向日葵结构，通过 4 路光敏电阻（1kΩ 独立分压，接 `GPIO 1~4`）实现自动追光转向与暗光 LED 提醒（`GPIO 12`），并扩展了 MAX98357A 功放喇叭与 0.96 寸 SSD1306 OLED 屏，实现手机网页语音/音乐播放与颜文字表情交互。项目设计卡、现场照片与实测视频见 [final.html](./final.html) 与 [hack/](./hack/)，源码见 [sunflower_esp32s2.ino](./sunflower_esp32s2/sunflower_esp32s2.ino) 和 [speaker_web.ino](./speaker_web/speaker_web.ino)。
