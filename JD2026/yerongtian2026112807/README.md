# 从代码到实物 · HTMLLog

叶荣添（2026112807）在「从代码到实物：DIY半导体设备」（JD2026）课程中的个人日志网站。

课程框架：<https://swjtufablab.github.io/codes2things-people/>

## 在线地址

仓库：<https://gitee.com/loveandhurt/codes2things-yerongtian2026112807>

Gitee Pages 部署后访问：

```
https://loveandhurt.gitee.io/codes2things-yerongtian2026112807/
```

## 内容

| 章节 | 标题 | 主要素材 |
|---|---|---|
| 00 | 个人简介 | — |
| 01 | 什么是创客 | Fab Lab 与个人制造 |
| 02 | Git 项目管理 | 本仓库结构、命令记录、Pages 部署 |
| 03 | 3D 设计 | 参数化脚本建模、四个结构件、公差 |
| 04 | 3D 打印 | PETG 切片参数、翘边处理、装配 |
| 05 | 电子焊接 | 直插件与 0805、虚焊与连锡 |
| 06 | C 语言入门 | 一行函数编译成 Xtensa 汇编 |
| 07 | 嵌入式计算 | ESP32-S3、圆屏、状态机、缓动 |
| 08 | 电机项目 | SG90 舵机、PWM、供电与抖动 |
| 09 | **中期创客项目** | 智能桌宠 PET-C：BOM、制作、故障、演示 |
| 10 | PCB 设计 | 45×45 电子徽章、DXF 板框与丝印 |
| 11 | 半导体工艺讲座与企业参观 | 光刻流程、洁净室、与 DIY 制板对比 |
| 12 | 激光切割 | 亚克力铭牌、图层、焦点与试切 |
| 13 | 期末创新项目 | PET-C v2 计划：俯仰轴、双麦、联网 |

## 本地查看

纯静态页面，不需要任何构建工具：

- 直接双击 `index.html`；或
- 起一个本地服务（推荐，路径解析更接近线上）：

```bash
python -m http.server 8000
# 浏览器打开 http://localhost:8000
```

## 目录结构

```
.
├── index.html            封面与章节目录
├── 0.html … 13.html      十四周，一页一章
├── assets/
│   ├── style.css         全站样式（单文件、无外部依赖）
│   ├── site.js           图片放大 + 阅读进度
│   ├── favicon.svg
│   └── img/              所有图片（小写英文名）
├── .nojekyll             静态站标记（Gitee 会忽略，留着无妨）
└── README.md
```

## 部署到 Gitee Pages

1. 在 Gitee 新建仓库 `codes2things-yerongtian2026112807`，设为**公开**（不要勾选“使用 Readme 文件初始化”，否则上传时会提示冲突）。
2. 上传本目录全部文件（仓库页 → 文件 → 上传文件，可一次多选；`.nojekyll` 是隐藏文件，拖不进去可跳过）。
3. 仓库页 → **服务** → **Gitee Pages**（需先完成实名认证）。
4. 部署分支选 `master`，部署目录留空（根目录），点**部署**。
5. 之后每次更新推送完，都要回到这个页面再点一次**更新**——Gitee Pages 不会自动重新部署。

若用 Git 命令行：

```bash
git init -b master
git add .
git commit -m "init: HTMLLog 2026 秋"
git remote add origin https://gitee.com/loveandhurt/codes2things-yerongtian2026112807.git
git push -u origin master
```

> 如果 Pages 暂时用不了（实名审核、服务调整），不影响交作业：通知要求的是一条用户仓库链接，
> 仓库地址 `https://gitee.com/loveandhurt/codes2things-yerongtian2026112807` 就是可提交的链接。

## 待补清单

- 各章实拍照片：第一层打印、焊完的板子、整机演示、切完的亚克力（页面中虚线框位置）。
- 第 11 章：讲座日期、主讲人、企业名称与参观细节。
- 第 13 章：随每周进度更新里程碑状态。

## 更新记录

- 2026-12-14 建站并提交：0–13 章正文与图片素材。
- 2026-12-15 部署平台由 GitHub 改为 Gitee（仓库地址、Pages 步骤同步更新）。

## 许可

课程作业，文字与图片版权归作者所有；引用的课程素材（模板结构、示例链接）归原作者。
