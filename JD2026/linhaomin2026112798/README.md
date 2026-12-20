# 林昊旻的 HTMLLog · 从代码到实物（JD2026）

课程《从代码到实物》的个人日志网站。记录从 Git、3D 打印、电子焊接、嵌入式计算，到 PCB、智能桌面伴侣与 MSL 暴露计时保管箱项目的完整过程。

> **入口文件：`html/index.html`**（课程要求）
>
> 仓库地址：<https://gitee.com/linhaomindezhuanshukongjian/linhaomindezhuanshucangkuya>

## 关于预览

Gitee Pages 服务已于 2024 年下线，仓库里不再有 `*.gitee.io` 的在线地址，这是平台调整，不是配置问题。按课程要求提交 **Gitee 仓库链接** 即可。需要网页预览时，任选一种：

| 方式 | 做法 | 地址示例 |
| --- | --- | --- |
| 本地打开 | 克隆仓库，双击 `html/index.html` | `file:///.../html/index.html` |
| 本地服务器 | 在仓库根目录运行 `python -m http.server 8000` | `http://localhost:8000/html/` |
| GitHub Pages | 镜像到 GitHub，Settings → Pages → 分支根目录 | `https://用户名.github.io/仓库名/html/` |
| GitCode Pages | 导入仓库，发布目录填 `html` | `https://用户名.gitcode.io/仓库名/` |

仓库根目录的 `index.html` 会自动跳转到 `html/index.html`，所以部署到任意静态托管平台时，直接访问域名根路径也能进入。

## 十个板块

| # | 页面 | 内容 |
| --- | --- | --- |
| 01 | [个人简介](html/01-profile.html) | 我是谁、为什么选这门课、这学期的目标 |
| 02 | [什么是创客](html/02-maker.html) | FabLab、开源硬件、创客循环 |
| 03 | [Git 与版本控制](html/03-git.html) | 三区模型、命令、提交规范、Gitee |
| 04 | [3D 设计与 3D 打印](html/04-3d.html) | 参数化建模、切片、公差、缺陷排查 |
| 05 | [电子焊接](html/05-soldering.html) | 五步法、焊点判读、通断测试 |
| 06 | [嵌入式计算](html/06-embedded.html) | ESP32-S2、ST7789、DHT11、非阻塞程序 |
| 07 | [中期创客项目](html/07-midterm.html) | 智能桌面伴侣：需求、BOM、点屏、天气页面、外壳 |
| 08 | [PCB 设计](html/08-pcb.html) | 原理图、布局、布线、打样、上电 |
| 09 | [设计思维](html/09-design-thinking.html) | 双钻模型、访谈、原型、测试 |
| 10 | [期末创新项目](html/10-final.html) | 半导体封装件 MSL 暴露计时保管箱（5 人小组，已完成 · 可演示） |

## 目录结构

```text
.
├── index.html                 # 根路径跳转页（方便静态托管）
├── html/
│   ├── index.html             # ★ 课程要求的入口页
│   ├── 01-profile.html
│   ├── 02-maker.html
│   ├── 03-git.html
│   ├── 04-3d.html
│   ├── 05-soldering.html
│   ├── 06-embedded.html
│   ├── 07-midterm.html
│   ├── 08-pcb.html
│   ├── 09-design-thinking.html
│   ├── 10-final.html
│   └── assets/
│       ├── css/style.css
│       ├── js/main.js
│       └── img/               # 头像、封面、PCB 布局等 SVG
├── README.md
├── 使用说明.md                # 替换内容 / 提交 / 部署的详细步骤
└── .gitignore
```

## 本地查看

不需要安装任何依赖，直接双击 `html/index.html` 即可。所有链接都是相对路径，移动文件夹也不会失效。

如果浏览器限制本地文件读取（个别情况下 JS 或字体表现异常），在仓库根目录启动一个静态服务器：

```bash
python -m http.server 8000
# 打开 http://localhost:8000/html/
```

## 提交到 Gitee

仓库已经配置好 `origin`。改完内容后：

```bash
git status
git add .
git commit -m "week15: 更新期末项目制作过程"
git push
```

如果提示没有权限，请用 Gitee 私人令牌代替密码，或改用 SSH：

```bash
git remote set-url origin git@gitee.com:linhaomindezhuanshukongjian/linhaomindezhuanshucangkuya.git
```

## 需要替换的内容

站点是按“完整示例”搭的，结构、排版和大部分知识性内容可以直接用，但下面这些**必须换成你的真实信息**：

- [x] 学号 `2026112798`、班级“集成电路 1 班”、队友“张硕博”已填入。
- [ ] 照片与视频：已放入中期 7 张、期末 17 张（设计卡、建模、3D 打印、钻孔、焊接、接线、组装、热熔胶、讨论、合影、补给）和完整演示视频；中期还缺“天气页面”和演示视频。
- [ ] 中期项目细节：BOM、测试数据、日期、引脚分配请按你的实际记录核对一遍，不要照抄示例数值。
- [ ] 期末项目已完成 · 可演示：精度、门开边界和断电恢复测试还没系统做，10 页已如实写明；最终分工与测试数据请按小组记录核对。

详细替换清单见 [使用说明.md](使用说明.md)。

## 设计说明

- 纯手写 HTML / CSS / JavaScript，无框架、无构建步骤、无外部 CDN，断网也能正常显示。
- 响应式布局，支持手机、平板、桌面。
- 浅色 / 深色模式（跟随系统，可手动切换，记忆在 `localStorage`）。
- 文章页带目录、阅读进度、代码复制、上一页 / 下一页。
- 支持打印（自动隐藏导航与目录）。
- 无障碍：跳过导航链接、语义化标签、键盘焦点样式、`prefers-reduced-motion` 适配。

## 许可证

MIT License，见 [LICENSE](LICENSE)。
