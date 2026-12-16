# 从代码到实物 · 个人 HTMLLog

《从代码到实物：造你所想》课程个人学习与创客实践日志。

| 项目 | 内容 |
| --- | --- |
| 学生 | 金裕涵 |
| 学号 | 2026112796 |
| 班级 | 大功率半导体 4 班 |
| 课程 | 从代码到实物：造你所想（2026 秋） |
| 仓库地址 | https://gitee.com/jin-yuhuan/gitee-log.git |
| 日志页面 | [COM2026/jinyuhan2026112796/index.html](COM2026/jinyuhan2026112796/index.html) |

## 目录结构

课程要求的目录格式为「课程代码 / 姓名拼音 + 学号 / index.html」：

```text
gitee-log/
├── index.html                              # 根目录跳转页
├── COM2026/
│   └── jinyuhan2026112796/
│       ├── index.html                      # 个人 HTMLLog 正式页面
│       ├── assets/images/profile.jpg       # 个人照片
│       ├── assets/media/                   # 中期项目照片与视频
│       ├── assets/files/laser-cutting.dxf  # 激光切割图纸
│       ├── assets/files/feeder.ino         # 自动投喂器源码（WiFi 信息已脱敏）
│       ├── assets/files/embedded/          # 嵌入式练习程序（闪烁、输入输出、舵机、步进、WiFi）
│       ├── assets/files/phone-stand.f3d    # 手机支架 Fusion 360 源文件
│       ├── assets/files/phone-stand.stl    # 手机支架 STL 模型
│       └── assets/files/phone-stand.3mf    # 手机支架 3MF 切片工程
├── 第一节课.html.txt
├── 个人日志.md
└── README.md
```

访问路径：

```text
https://gitee.com/jin-yuhuan/gitee-log/blob/master/COM2026/jinyuhan2026112796/index.html
```

## 页面内容

| 编号 | 主题 | 状态 |
| --- | --- | --- |
| 00 | 个人简介 | 已完成 |
| 01 | 什么是创客 | 已完成 |
| 02 | Git 项目管理 | 已完成（含提交历史） |
| 03 | 3D 设计（手机支架） | 已上传模型文件 |
| 04 | 3D 打印 | 已收录成品照片 |
| 05 | 电子焊接（LED 电路板） | 已收录成品照片 |
| 06 | 嵌入式计算（ESP32-S2） | 已完成，待补接线照片 |
| 07 | 中期创客项目：自动投喂机 | 已完成主要过程 |
| 08 | PCB 设计（立创EDA） | 已收录设计截图 |
| 09 | 激光切割 | 已上传 DXF 图纸 |
| 10 | 设计思维 | 后续更新 |
| 11 | 期末创新项目 | 后续更新 |

## 中期创客项目

- **项目名称**：自动投喂机
- **团队成员**：金裕涵、曾若冬
- **个人分工**：代码编写与调试、电路搭建和组装
- **主要问题**：舵机抖动、动作后不回位
- **解决方法**：舵机使用独立 5V 供电并与控制器共地；在程序中限制舵机转动角度

## 本地预览

直接双击 `COM2026/jinyuhan2026112796/index.html`；或在仓库根目录执行：

```bash
python -m http.server 8000
```

然后访问 `http://localhost:8000/COM2026/jinyuhan2026112796/index.html`。

## 更新记录

- 第一讲：建立仓库，完成个人介绍
- 3D 设计：上传手机支架 Fusion 360 源文件与 STL 模型
- 中期创客项目：完成自动投喂机的代码调试、电路搭建、组装与演示记录
- 2026 年 12 月：按课程目录格式整理为 `COM2026/jinyuhan2026112796/`
- 激光切割：上传 DXF 切割图纸（约 51.5 × 99.9 mm），补充切割章节

## 许可

本项目采用仓库内的 MIT License。
