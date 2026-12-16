# 学习日志（GIT + HTML 日志网站）

本目录是一份可直接推送到 Gitee 的静态学习日志网站，入口文件为：

```
html/index.html
```

## 目录结构

```
learning-log/
├── README.md
├── html/
│   ├── index.html          # 入口首页
│   ├── about.html          # 个人简介
│   ├── maker.html          # 什么是创客
│   ├── git.html            # Git
│   ├── 3d-print.html       # 3D 设计、3D 打印
│   ├── soldering.html      # 电子焊接
│   ├── embedded.html       # 嵌入式计算
│   ├── midterm.html        # 中期创客项目（ESP32 驱动 OLED）
│   ├── final-project.html  # 期末创新项目
│   └── other.html          # 其它
└── assets/
    └── css/style.css
```

## 如何使用

1. 在 Gitee 新建仓库并初始化 README。
2. 把本目录所有文件提交并推送到仓库。
3. 在 Gitee 仓库设置中开启 Pages，选择 `master` 分支根目录（保证 `html/index.html` 可访问）。
4. 提交本地仓库链接与 Gitee Pages 访问地址。

## 待补充内容（重要）

页面中标记了 `待填写` / `待补充`，请按实际情况替换：

- [ ] 专业、团队信息

## 继续更新

```bash
git add .
git commit -m "更新学习日志"
git push
```
