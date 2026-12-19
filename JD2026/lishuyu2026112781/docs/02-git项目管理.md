# 02 Git 项目管理

## 1. Git 是什么

Git 是一个**分布式版本控制系统**：每次修改都可以记录成一个快照（commit），可以回退、对比、分支和合并。
Gitee 是国内代码托管平台，用来把本地仓库同步到云端，方便提交作业和展示。

## 2. 三个区域

```text
工作区（Working Directory）
   │  git add
   ▼
暂存区（Staging Area）
   │  git commit
   ▼
本地仓库（Local Repository）
   │  git push
   ▼
远程仓库（Gitee）
```

## 3. 常用命令

```bash
git init                         # 初始化仓库
git status                       # 查看状态
git add .                        # 添加所有修改
git commit -m "docs: 更新说明"    # 提交
git log --oneline                # 查看提交历史
git branch                       # 查看分支
git switch -c feature/fan        # 新建并切换分支
git switch main                  # 切回主分支
git merge feature/fan            # 合并分支
git pull                         # 拉取远程更新
git push                         # 推送到远程
git remote -v                    # 查看远程地址
```

## 4. 远程仓库操作

```bash
git remote add origin https://gitee.com/你的用户名/maker-course-2026.git
git branch -M main
git push -u origin main
```

第一次推送可能需要输入 Gitee 用户名和密码/私人令牌。建议使用私人令牌（Personal Access Token），不要把密码写进代码。

## 5. 提交信息规范

推荐使用“类型: 说明”的格式：

| 类型 | 含义 | 例子 |
|---|---|---|
| feat | 新功能/新文件 | `feat: 完成中期风扇项目` |
| fix | 修复错误 | `fix: 修正电机引脚定义` |
| docs | 文档 | `docs: 补充电子焊接笔记` |
| style | 格式/排版 | `style: 统一 README 标题层级` |
| refactor | 重构 | `refactor: 整理中期项目目录` |

一次提交只做一件事，说明写清楚“改了什么、为什么改”。

## 6. 分支策略

- `main`：稳定版本，只放可以展示/提交的内容。
- 功能分支：`feature/fan-code`、`feature/3d-model`，完成后再合并到 `main`。
- 实验分支：`experiment/xxx`，失败可以直接删除。

## 7. 这个仓库的目录规范

- `docs/`：按章节放学习文档。
- `midterm/`：中期项目报告、代码、照片、视频。
- `assets/3d/`：3D 模型和预览图。

## 8. .gitignore

仓库内已有 `.gitignore`，默认忽略编译产物、IDE 配置和系统临时文件。大型视频如果超过 Gitee 单文件限制，再考虑 Git LFS。

## 9. 提交前自检

```bash
git status
git diff --stat
```

确认没有把临时文件、密码、超大文件提交进去。
