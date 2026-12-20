# 从代码到实物：造你所想 · 个人日志

张鸿宇 · 大功率半导体科学与工程专业

《从代码到实物：造你所想》课程的个人日志网站。记录这一学期的实践过程：从个人简介、什么是创客、Git 项目管理，到 3D 设计与 3D 打印、电子焊接、嵌入式计算、PCB 设计、设计思维，以及中期创客项目和期末创新项目。

- 仓库地址：[https://gitee.com/zhanghongyudegit/zhys-warehouse-1](https://gitee.com/zhanghongyudegit/zhys-warehouse-1)
- 网站入口：[index.html](index.html)

---

## 页面一览

| 序 | 内容 | 页面 |
|:--:|------|------|
| 0 | 个人简介 | [0.html](0.html) |
| 1 | 什么是创客 | [1.html](1.html) |
| 2 | Git 项目管理 | [2.html](2.html) |
| 3 | 3D 设计与 3D 打印 | [3.html](3.html) |
| 4 | 电子焊接 | [4.html](4.html) |
| 5 | 嵌入式计算 | [5.html](5.html) |
| 6 | 中期创客项目 | [6.html](6.html) |
| 7 | PCB 设计 | [7.html](7.html) |
| 8 | 设计思维 | [8.html](8.html) |
| 9 | 期末创新项目 | [9.html](9.html) |

---

## 做出来的东西

| 作品 | 类型 | 记录页面 |
|------|------|----------|
| 手机支架 | 3D 建模 + 3D 打印（PLA，黄色） | [3.html](3.html) |
| 方形收纳盒 | 3D 打印（PLA，黄色，两侧椭圆提手孔） | [3.html](3.html) |
| LED 灯板 | 电子焊接（加热台焊贴片 + 烙铁焊直插，15 颗 LED 全亮） | [4.html](4.html) |
| ESP32 开发板 | 嵌入式计算（ESP32-WROOM-32 开发板 + 杜邦线接线 + 程序烧录） | [5.html](5.html) |
| 循迹小车（进行中） | 中期创客项目（3D 打印底盘 + STM32F407VET6 主控 + 12 路灰度传感器，程序编写调试中） | [6.html](6.html) |
| 芯片料盘方向智能防错检测台 | 期末创新项目（PLA 3D 打印底座与模拟料盘 + 电感探头 + 微动开关 + OLED 显示 PASS / STOP） | [9.html](9.html) |
| 龙形 LED 板 | PCB 设计（EDA 原理图 + 布局布线 + 3D 预览，双 LED + 限流电阻 + 纽扣电池座） | [7.html](7.html) |

---

## 技术说明

- **纯静态站点**：HTML + CSS + 少量原生 JavaScript，无框架、无构建步骤，可直接双击打开或托管在静态页面上。
- **页面样式**：蓝色主调，卡片与时间线布局，顶部吸附导航；小屏幕自动折叠为菜单按钮。
- **页面结构**：每个板块一个独立 HTML 页面，共用同一份 `assets/style.css`；页面之间用「上一板块 / 下一板块」串联。
- **资源引用**：全部使用相对路径（`assets/...`），不依赖外部 CDN 或外链资源。

---

## 本地查看

直接双击 `index.html` 即可打开。

如果想用本地服务器：

```bash
python -m http.server 8000
# 然后访问 http://localhost:8000/
```

---

## 目录结构

```
.
├── index.html                  # 首页：个人横幅 + 10 个板块入口
├── 0.html ~ 9.html             # 各板块日志页面
├── assets/
│   ├── style.css               # 全站样式
│   ├── avatar.svg              # 头像
│   └── favicon.svg             # 站点图标
├── html/
│   └── index.html              # 兼容入口：跳转到 ../index.html
├── .gitignore
└── README.md
```

---

## 说明

- `index.html`、`0.html`–`9.html` 与 `assets/` 需保持在同一目录，子页面的样式与图标都使用相对路径引用。
- 早期用于生成页面的 Markdown 内容源与构建脚本已移除，现在内容直接写在各个 HTML 页面里，在 Gitee 网页上点「编辑」即可修改。
- `html/index.html` 是为了兼容课程要求中「入口文件为 `/html/index.html`」的访问路径而保留的跳转页，打开后会进入根目录的 `index.html`。
- 各板块的页面内容（作品、图片、参数、体会等）仍在持续补充中。
