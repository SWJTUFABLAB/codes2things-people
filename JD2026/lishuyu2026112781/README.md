# 创客课程个人仓库（2026）

> 姓名：李舒钰　学号：2026112781
>
> 课程：创客基础与项目实践
>
> 这个仓库按课程章节整理了我的学习记录、3D 打印模型、代码和项目资料。
> 中期项目做的是 **ESP32 + DRV8825 + 步进电机驱动的 3D 打印轴流风扇**。
>
> 仓库原有的个人介绍页已备份为 [README-personal.html](README-personal.html)。

## 一、快速预览

![中期项目实物](midterm/media/中期风扇实物.jpg)

中期项目演示视频：

- [中期风扇演示视频 1](midterm/media/中期风扇演示1.mp4)
- [中期风扇演示视频 2](midterm/media/中期风扇演示2.mp4)

## 二、课程章节导航

| 序号 | 章节 | 文档 |
|---|---|---|
| 01 | 什么是创客 | [docs/01-什么是创客.md](docs/01-什么是创客.md) |
| 02 | Git 项目管理 | [docs/02-git项目管理.md](docs/02-git项目管理.md) |
| 03 | 3D 设计和打印 | [docs/03-3D设计和打印.md](docs/03-3D设计和打印.md) |
| 04 | 电子焊接 | [docs/04-电子焊接.md](docs/04-电子焊接.md) |
| 05 | C 语言入门 | [docs/05-C语言入门.md](docs/05-C语言入门.md) |
| 06 | 嵌入式计算 | [docs/06-嵌入式计算.md](docs/06-嵌入式计算.md) |
| 07 | 中期创客项目 | [docs/07-中期创客项目.md](docs/07-中期创客项目.md) |
| 08 | 期末项目设计 | [docs/08-期末项目设计.md](docs/08-期末项目设计.md) |

## 三、仓库结构

```text
maker-course-2026/
├─ README.md
├─ .gitignore
├─ docs/
│  ├─ 01-什么是创客.md
│  ├─ 02-git项目管理.md
│  ├─ 03-3D设计和打印.md
│  ├─ 04-电子焊接.md
│  ├─ 05-C语言入门.md
│  ├─ 06-嵌入式计算.md
│  ├─ 07-中期创客项目.md
│  └─ 08-期末项目设计.md
├─ midterm/
│  ├─ README.md
│  ├─ 中期项目报告.md
│  ├─ code/
│  │  └─ fan_controller.ino
│  └─ media/
│     ├─ 中期风扇实物.jpg
│     ├─ 中期风扇演示1.mp4
│     └─ 中期风扇演示2.mp4
└─ assets/
   └─ 3d/
      ├─ 扇叶_打印版.stl
      ├─ 风扇外框_140_带侧孔.stl
      ├─ 风扇前护网_130.stl
      ├─ 方柱_43.8x8x30.stl
      └─ previews/
         ├─ preview_print_ready.png
         ├─ preview_side_iso.png
         ├─ preview_guard.png
         └─ preview_rod_43.8x8x30.png
```

## 四、中期项目一句话说明

用 ESP32 产生 STEP/DIR 脉冲，经 DRV8825 驱动两相步进电机，带动 3D 打印的 7 叶轴流扇叶旋转；
外壳、扇叶、前护网和辅助方柱均为本仓库中的 STL 模型。

硬件：ESP32 DevKit、DRV8825、NEMA17 两相步进电机、12V 电源、100µF 电解电容、3D 打印件。

详细说明见 [midterm/README.md](midterm/README.md) 和 [midterm/中期项目报告.md](midterm/中期项目报告.md)。


