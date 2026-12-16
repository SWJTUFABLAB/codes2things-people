个人信息：我是2026级集成电路科学与工程02班的李福星
选课理由：将书上学到的各种理论知识转化为实际技能，提高动手能力
本学期目标：自己可以独立设计项目，例如网页

---

## 从代码到实物 · 个人学习日志（HTMLLog）

西南交通大学「从代码到实物」课程的个人学习日志站点。
所有页面均为手写 HTML / CSS，通过 Git 持续更新。

- **姓名**：李福星
- **班级**：2026 级 集成电路科学与工程 02 班
- **入口文件**：`html/index.html`

### 日志板块

| 板块 | 文件 |
| --- | --- |
| 首页 / 目录 | `html/index.html` |
| 个人简介、团队 | `html/about.html` |
| 什么是创客 | `html/maker.html` |
| Git 与版本管理 | `html/git.html` |
| 3D 设计、3D 打印 | `html/cad.html` |
| 电子焊接 | `html/solder.html` |
| 嵌入式计算 | `html/embedded.html` |
| 中期创客项目（团队 / 过程 / 演示） | `html/midterm.html` |
| PCB 设计 | `html/pcb.html` |
| 设计思维 | `html/design.html` |
| 期末创新项目（团队 / 过程 / 演示） | `html/final.html` |
| 资料与命令速查 | `html/resources.html` |

### 目录结构

```
.
├── README.md          仓库说明（本文件）
├── index.html         根目录跳转页 → html/index.html
└── html/
    ├── index.html     站点首页
    ├── *.html         各次课的日志页面
    └── assets/
        ├── style.css  全站样式
        ├── main.js    滚动显现、代码复制等小交互
        └── *.jpg/png  作品照片、截图（自行添加）
```

### 更新方式

```bash
git clone https://gitee.com/libujin/homework.git
cd homework

## 修改或新增日志页面后
git status
git add -A
git commit -m "日志：补充 3D 打印参数与作品照片"
git push
```

图片统一放在 `html/assets/` 下，页面中用相对路径引用，例如
`<img src="assets/print-01.jpg" alt="3D 打印作品">`。

### 待补充清单

- [ ] `about.html`：替换真实队员姓名与分工、个人照片
- [ ] `cad.html`、`solder.html`、`pcb.html`、`embedded.html`：替换作品照片
- [ ] `midterm.html`、`final.html`：替换项目名称、成员、测试数据与演示视频（B 站）链接
- [ ] 如需在线预览，可在 Gitee 仓库「服务 → Gitee Pages」中开启，部署目录选 `html`
