# 从代码到实物 · HTMLLog

汪鑫的个人课程日志网站，包含：

- `profile.html`：个人简介与学习目标
- `maker.html`：什么是创客
- `git.html`：Git 项目管理
- `design.html`：3D 设计
- `printing.html`：3D 打印
- `soldering.html`：电子焊接
- `embedded.html`：嵌入式计算
- `project.html`：中期项目“复刻 AI 小智机器人”

## 本次补充

- 3D 设计页加入电子设计软件中的元件位置与结构轮廓照片。
- 嵌入式计算页加入固件编译、代码与开发板联合调试现场。
- 3D 打印页加入 Bambu Lab A1 mini 实体打印过程。
- 电子焊接页加入元件准备、焊接工位和焊后电路板三类现场证据。
- 上述后补照片属于课程实践记录，不归入中期项目制作记录。

## 本地预览

在此目录运行：

```bash
python3 -m http.server 8000
```

然后打开 <http://localhost:8000/>。

## 发布到 GitHub Pages

1. 将本目录中的文件放到用来提交 HTMLLog 的 Git 仓库根目录。
2. 提交并推送到 GitHub。
3. 在仓库 `Settings → Pages` 中选择从默认分支根目录发布。
4. 发布后，把 Pages 地址或 Git 仓库最新链接提交到课程通知中的表单。

## 内容更新建议

- `project.html` 的“验收清单”里，把配网、语音输入、语音输出和多轮稳定性测试补成截图或视频链接。
- 补充实际使用的开发板 Flash/PSRAM、显示屏型号、固件版本和源码 Commit。
- 如团队其他成员有明确分工，可在“分工与复盘”部分继续补充姓名与负责内容。
- 图片位于 `assets/images/`，替换时保留原文件名即可同步更新页面。
- 现场照片统一缩放至长边 1600 像素并压缩，以兼顾清晰度与页面加载速度。

## 图片与资料说明

- 项目实物、建模和打印照片由汪鑫提供。
- EDA、固件调试、Bambu Lab 打印、焊接工位和 PCB 组装照片由汪鑫提供。
- ESP32-S3 接线示意来自 XiaoZhi documentation contributors，原文采用 CC BY 4.0，页面中保留了来源链接。
- 文字内容根据课程要求、项目过程和小智官方文档重新整理。
