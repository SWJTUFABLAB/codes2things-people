# 从代码到实物

我是邵巧琳，计算机科学与技术专业大二。这门课想把脑子里的东西真正做出来：建模、打印、焊板子、写程序，最后能拿在手里用。中期做的是自动循环舵机夹持器（小组名「不死鸟」），用 SG90 舵机和 LoLin S2 Mini，程序用 Arduino 写。

## 目录说明

- `html/`：完整的课程日志站，入口是 [html/index.html](html/index.html)，12 个板块都在里面。
- `auto-servo-gripper/`：中期项目按课程规范整理的仓库，包含 `hardware/3D`、`hardware/2D`、`firmware/src`、`docs/log.html` 和 `images/`。
- `mid/`：老师给的示例工程，只作参考，不是我做的。

## 12 个板块

- [00 个人简介](html/profile.html)：我是谁、这学期想做什么
- [01 什么是创客](html/maker.html)：课堂笔记与我的理解
- [02 Git项目管理](html/git.html)：建仓、常用命令、踩坑
- [03 3D设计](html/3d-design.html)：SolidWorks 建模与盒子尺寸
- [04 3D打印](html/3d-printing.html)：切片参数与打印实物
- [05 电子焊接](html/soldering.html)：S2 Mini 焊排针与焊点检查
- [06 嵌入式计算](html/embedded.html)：点灯、OLED、舵机实验与代码
- [07 中期创客项目](html/midterm.html)：自动循环舵机夹持器
- [08 PCB设计](html/pcb.html)：原理图、布局与打样
- [09 激光切割](html/laser.html)：课堂要点与演示视频
- [10 设计思维](html/design-thinking.html)：五步法与案例
- [11 期末创新项目](html/final.html)：从需求到成品（待补）

## 本地预览

直接双击 `html/index.html` 就能看。想更接近线上效果，在仓库根目录执行：

```bash
npx serve .
# 或 python -m http.server 8000
```

然后打开 `http://localhost:3000/html/index.html`（或 `http://localhost:8000/html/index.html`）。



中期项目的开发日志：[auto-servo-gripper/docs/log.html](auto-servo-gripper/docs/log.html)。
