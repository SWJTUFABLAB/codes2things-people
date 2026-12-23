# codes2thingstext

“从代码到实物：造你所想”课程个人日志网站（HTMLLog）——集成电路 黄铭轩，COM2026。

> 在线预览：**https://extraordinary-zabaione-211144.netlify.app**（Netlify 静态托管，全站可点、图片与 docx 正常加载）。Gitee Pages 已于 2024 年下线，本仓库只作源码托管；下载到本地双击 `index.html` 也能直接看，效果一致。

#### 软件架构

纯静态 HTML 网站，无框架、无构建依赖：

```
codes2thingstext/
├─ index.html        首页：11 条日志的目录
├─ 0.html … 9.html   10 个日志页面
├─ style.css         全部样式（只负责配色与版式）
├─ build_site.py     页面生成脚本（可选，批量改文字更方便）
└─ assets/           图片与附件
   ├─ hero.jpg              第 7 章：整机外观
   ├─ fig_pcb.png           第 7 章：电路板双面布局
   ├─ weld_board.jpg        第 5 章：贴片练习板（空白板）
   ├─ weld_lit.jpg          第 5 章：练习板通电点亮
   ├─ print_phonebox.jpg    第 4 章：3D 打印手机存放盒
   ├─ pcb_sketch.jpg        第 8 章：PCB 手绘草图
   ├─ pcb_schem.jpg         第 8 章：EDA 原理图
   ├─ pcb_render.jpg        第 8 章：PCB 3D 预览
   ├─ mcu_wiring.jpg        第 6 章：面包板最小系统
   ├─ mcu_button.jpg        第 6 章：按键串口实验
   ├─ mcu_motor.jpg         第 6 章：步进电机接线
   └─ 菜鱼狗项目日志_V1.2.docx  第 7 章附带的完整文档
```

#### 安装教程

1. 克隆到本地：`git clone https://gitee.com/hmxkkk/codes2thingstext.git`
2. 在仓库目录双击 `index.html` 浏览；或起本地服务 `python -m http.server 8000`，访问 `http://127.0.0.1:8000/`
3. 改文字：编辑 `build_site.py` 里的 `PAGES`，运行 `python build_site.py` 重新生成 `index.html`、`0.html…9.html`、`style.css`

#### 使用说明

1. 在线访问：课程汇总站点 `https://swjtufablab.github.io/codes2things-people/COM2026/` 下自己的目录（见「发布」）
2. 首页列出 11 条日志，点标题进对应页面；页底「上一条 / 下一条」顺序翻页
3. 第 7 章「中期创客项目」附带完整项目日志 docx（物料、引脚表、逐日台账与排查表）
4. 第 7 章是菜鱼狗（Caiyu Dog）桌面四足机器人复刻，第 10 章是期末 Hackathon 项目「匀膜台 SpinCoat Mini」（我负责电控），其余各章按课程主题独立记录

| 页面 | 课程主题 | 页面里放了什么 |
| --- | --- | --- |
| 0 | 个人简介 | 我是谁、为什么选这门课、日志怎么写 |
| 1 | 什么是创客 | 开放 / 分享 / 迭代，三次小迭代的例子 |
| 2 | Git 项目管理 | 仓库三步习惯、常用命令、首次推送连不上的排查 |
| 3 | 3D 设计 | 手机存放盒：拉伸—抽壳—圆角—卡槽，凸耳间隙 |
| 4 | 3D 打印 | 参数表（层高/壁厚/填充/支撑）、翘边与公差处理 |
| 5 | 电子焊接 | 贴片练习板实拍（空白板 / 通电点亮）、焊接顺序与返修 |
| 6 | 嵌入式计算 | 面包板最小系统、按键串口实验、步进电机接线 |
| **7** | **中期创客项目** | **菜狗复刻：验收表、选题对比、BOM、引脚表、关键决策、里程碑、固件结构** |
| 8 | PCB 设计 | CR2032 双 LED 小板：草图、原理图、布局与 DRC |
| 9 | 激光切割 | 亚克力试切参数表、切缝补偿 |
| **10** | **期末创新项目** | **匀膜台 SpinCoat Mini（ESP32-S2 Mini）：设计卡、五人分工、电控实现（XL1509 供电 / 五参数软件 SPI 点屏 / 1 kHz 跳启动 / 霍尔测速 / 急停 A 案）、15 条问题清单、排障口诀、演示视频** |

#### 参与贡献

1. Fork 本仓库
2. 新建 `Feat_xxx` 分支
3. 提交代码
4. 新建 Pull Request

#### 发布

**站点地址**：https://extraordinary-zabaione-211144.netlify.app

**更新方式**：改完本地文件后，在 [Netlify Drop](https://app.netlify.com/drop) 重新拖入整个 `codes2thingstext/` 目录（或打包的 zip），Netlify 会生成新的部署；登录并认领站点后，后续可原地覆盖，地址保持不变。

**打包注意**：zip 里的路径分隔符必须是正斜杠。用 PowerShell 的 `Compress-Archive` 会写成反斜杠，Netlify 会拒绝部署并提示「此 zip 文件用反斜线分隔文件夹」；用 7-Zip、Bandizip 或 `python -m zipfile -c site.zip codes2thingstext/*` 打包即可。

**本地预览**（可选）：

```bash
cd codes2thingstext
python -m http.server 8000
# 浏览器打开 http://127.0.0.1:8000
```

#### 版权

站点文字为本人所写；`assets/` 下的整机图与结构图来自上游公开仓库，版权归原作者所有，仅作学习记录使用，不用于商业用途。
上游固件：[Zohlz/xiaozhi-esp32-caiyudog](https://github.com/Zohlz/xiaozhi-esp32-caiyudog)；
上游教程：[zth464204365/caiyu-dog-tutorial](https://github.com/zth464204365/caiyu-dog-tutorial)。
