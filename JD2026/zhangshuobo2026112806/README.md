# Zh王仓库 · 创客课程

本仓库包含两个部分：

| 内容 | 入口 |
|---|---|
| 学习日志网站 | [html/index.html](html/index.html) |
| 中期项目代码 | [desktop_companion/](desktop_companion/) |

## 1. 学习日志网站 `html/`

创客课程的学习记录网站。按课程总仓库的要求，个人网站放在：

```
JD2026/zhangshuobo2026112806/index.html
```

- 共 14 个页面：[0 个人简介](JD2026/zhangshuobo2026112806/0.html) · [1 什么是创客](JD2026/zhangshuobo2026112806/1.html) · [2 Git项目管理](JD2026/zhangshuobo2026112806/2.html) · [3 3D设计](JD2026/zhangshuobo2026112806/3.html) · [4 3D打印](JD2026/zhangshuobo2026112806/4.html) · [5 电子焊接](JD2026/zhangshuobo2026112806/5.html) · [6 C语言入门](JD2026/zhangshuobo2026112806/6.html) · [7 嵌入式计算](JD2026/zhangshuobo2026112806/7.html) · [8 电机项目](JD2026/zhangshuobo2026112806/8.html) · [9 中期创客项目](JD2026/zhangshuobo2026112806/9.html) · [10 PCB设计](JD2026/zhangshuobo2026112806/10.html) · [11 半导体制造工艺讲座和企业参观](JD2026/zhangshuobo2026112806/11.html) · [12 激光切割](JD2026/zhangshuobo2026112806/12.html) · [13 期末创新项目](JD2026/zhangshuobo2026112806/13.html)
- **全部 14 个页面均已完成**：[9：中期创客项目](JD2026/zhangshuobo2026112806/9.html)（ESP32-S2 桌面伴侣）、[13：期末创新项目](JD2026/zhangshuobo2026112806/13.html)（微型真空贴片机）
- 样式：`style.css`，图片：`img/` 都在同一目录下

为兼容课程要求，`/html/index.html` 保留为跳转入口，会自动跳到上面的页面。

本地预览：直接用浏览器打开 [html/index.html](html/index.html) 或 [JD2026/zhangshuobo2026112806/index.html](JD2026/zhangshuobo2026112806/index.html)。

## 2. 中期项目代码 `desktop_companion/`

**DeskMate —— ESP32-S2 桌面伴侣**：240×240 的桌面小屏，显示时间、日期、天气与室内温湿度；有人靠近自动亮起，人离开逐级降低背光。

| 文件 | 说明 |
|---|---|
| [desktop_companion/README.md](desktop_companion/README.md) | 硬件、接线、编译烧录说明 |
| [desktop_companion/HARDWARE_NOTES.md](desktop_companion/HARDWARE_NOTES.md) | 详细踩坑记录与调试笔记 |
| [desktop_companion/companion_v4/](desktop_companion/companion_v4/) | 当前版本固件源码 |
| [desktop_companion/companion_v1~v3/](desktop_companion/) | 历史版本（界面迭代过程） |

### 硬件

- 主控：WEMOS LOLIN S2 Mini（ESP32-S2FN4R2）
- 屏幕：1.5" IPS ST7789 240×240（SPI）
- 传感器：DHT11（温湿度）、AM312（人体感应）
- 电源：103450 锂电池 + 5V 充放电模块

### 功能

- NTP 自动对时，手机热点配网（无需写死 WiFi 密码）
- Open-Meteo 天气（30 分钟刷新，失败自动重试）
- DHT11 温湿度采样
- PIR 三级状态机：有人全亮 / 无人 10 秒 45% / 无人 5 分钟 12%
- PWM 背光渐变

## 许可

见 `LICENSE`。
