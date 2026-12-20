# 从代码到实物：DIY 半导体设备 · 课程日志

**陈东 / 2026112766 / 大功率半导体科学与工程 / 2026 秋**

**队友：王振宇**

课程提交入口：

> [`html/index.html`](html/index.html)

根目录的 [`index.html`](index.html) 只负责跳转到 `html/index.html`。按老师课件要求，正式入口是 `/html/index.html`。

![期末结果展示现场](html/images/final-result-workbench.jpg)

## 页面结构

页面按课程日志的 8 篇来排，正文里保留了日期、照片、代码、测试和 Bug 记录：

0. 个人与课程简介（09.29—09.30）
1. Git 项目管理（10.07）
2. 3D 设计与打印（10.14—10.21 / 11.18—11.21）
3. 电子焊接（11.19）
4. C 语言与嵌入式（10.28 起）
5. 电机与中期项目（10.28—11.07 课堂练习 / 12.18 中期最终版）
6. PCB 与讲座参观（11.25 / 11.26）
7. 激光切割与期末项目（12.19—12.20）

页面底部标注：**课程日志，共 8 篇，最后更新 2026.12.20**。

## 内容说明

- 课件要求的个人简介、创客、Git、3D 设计/打印、电子焊接、嵌入式计算、中期项目、PCB、设计思维、期末项目都放在这 8 篇里。
- 中期项目写的是 12 月 18 日的 STM32 小车最终版；11 月 7 日视频是学校带着做的课堂练习，不是中期项目。
- 期末项目写的是 STM32F103 + TB6612FNG + 2×M03 的液位联锁原型；队友王振宇，12.20 实验室合作照、3 张结果展示图和抽水演示视频都在“激光切割与期末项目”一节。
- 展示的现场图片和代码都放在 `html/images/`、`html/media/`、`html/code/`。
- 演示只用清水和食用色素，不接触真实化学品。

## 目录结构

```text
cd1-htmllog/
├─ index.html                 # 根目录跳转页
├─ README.md
├─ html/
│  ├─ index.html              # 课程要求的正式入口
│  ├─ styles.css
│  ├─ main.js                 # 导航高亮、图片灯箱、代码复制
│  ├─ images/                 # 38 张图片 + 1 张系统连接图
│  ├─ media/
│  │  ├─ car-practice.mp4     # 11.07 学校课堂练习视频
│  │  └─ final-result-pump.mp4 # 12.20 期末抽水演示（约 6 MB）
│  └─ code/
│     ├─ car/                 # 中期小车 HAL 与自检代码
│     └─ final/               # 期末 STM32 工程与 HEX
└─ asset-manifest.json        # 图片文件名、原始来源与输出尺寸记录
```

## 本地预览

直接双击 `html/index.html` 即可离线打开；页面不依赖外部字体、CDN 或网络服务。

## 推送到 Gitee

现有仓库：<https://gitee.com/went-down/cd1>

将本目录中的内容复制到仓库根目录后：

```bash
git status
git add html README.md index.html asset-manifest.json
git commit -m "docs: 完成 2026 秋课程日志与期末项目"
git push origin master
```

如果 Gitee Pages 从仓库根目录发布，打开 `/html/index.html` 就是正式入口；根目录的跳转页可作为方便访问的入口。Gitee Pages 若尚未开启，可在仓库的“服务 → Gitee Pages”中选择 `master` 分支、根目录部署（具体入口以 Gitee 当前页面为准）。
