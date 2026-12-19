# Git 仓库提交与课程链接指引

> 目标：把固件、3D 打印说明、HTML 日志页面一起放进一个 Git 仓库，再把仓库链接提交到课程表单。截止 **2026-12-14**，之后仍可继续更新。
> 本项目采用 **Gitee 网页上传** 方式：网页每次保存都会生成一次 Git 提交，满足课程「代码与文档用 Git 管理」的要求，无需在本机安装 Git。

## 一、提交前先补全页面

打开仓库根目录的 `index.html`，确认：

| 项目 | 状态 |
|---|---|
| 姓名 / 学号 | 已填：王玮瑄 / 2025114497 |
| 仓库链接 | 已填：`https://gitee.com/wwxwwwwwww/ghost-lamp` |
| 过程照片 | 放入 `assets/photos/`，命名见目录内 README（暂时没有可后补） |
| Reflections 个人思考 | 黄色占位框可再补一段自己的反思 |

## 二、Gitee 网页上传步骤

1. 登录 Gitee，打开仓库：`https://gitee.com/wwxwwwwwww/ghost-lamp`
2. 进入 **「文件」** 选项卡 → **「上传文件」**；
3. 按下面的目录分批上传。网页上传时，先在目录框填入目标文件夹（如 `docs`），再拖入该目录的文件；没有的文件夹先通过 **「文件 → 新建文件夹」** 建好；
4. 每批填提交信息（如 `docs: 接线与打印说明`）→ 点 **提交**；
5. 全部传完后，在仓库首页核对目录结构与下表一致。

### 上传清单（仓库根目录）

| 本地文件 | 仓库路径 |
|---|---|
| `index.html` | `index.html` |
| `README.md` | `README.md` |
| `docs/wiring.md` | `docs/wiring.md` |
| `docs/how_to_print.md` | `docs/how_to_print.md` |
| `docs/printing_notes.md` | `docs/printing_notes.md` |
| `docs/git-submission-guide.md` | `docs/git-submission-guide.md` |
| `firmware/house_night_light/house_night_light.ino` | `firmware/house_night_light/house_night_light.ino` |
| `assets/photos/README.md` | `assets/photos/README.md` |

> `hardware/` 下早期小房子草图零件未采用，本次上传可跳过。

## 三、（可选）命令行方式

若以后安装了 Git，也可在工程目录执行：

```bash
git init
git add .
git commit -m "feat: ESP32-S2 ghost lamp firmware, docs and HTML log"
git remote add origin https://gitee.com/wwxwwwwwww/ghost-lamp.git
git branch -M main
git push -u origin main
```

## 四、提交到课程表单

- 表单「2026秋从代码到实物 Git 仓库链接」填：`https://gitee.com/wwxwwwwwww/ghost-lamp`
- 截至提交时，仓库里应已包含中期创客项目的制作过程；后续补拍照片、更新固件，重新上传对应文件即可，表单取仓库最新内容。

## 五、仓库目录结构（对照检查）

```
ghost-lamp/
├── index.html                      # ★ 课程个人 HTMLLog 页面（仓库首页）
├── README.md
├── assets/photos/                  # 过程照片
├── docs/                           # 接线、打印、本指引
├── firmware/house_night_light/     # Arduino 主固件
└── hardware/                        # （可选）壳体说明
```
