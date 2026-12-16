# 3D 打印小物件实验室

> Git 日志仓库作业 1 · 可参数化的桌面实用物件

## 第 1 项：Gitee 仓库地址

> 本项目的公开仓库地址：
>
> `https://gitee.com/ytx2525/3d-printing-git-homework`

## 第 2 项：项目内容

### 我是谁

我是 **软件工程专业 · 于天翔**。

联系邮箱：`2706651736@qq.com`

### 为什么选择这门课

我希望把课堂上的数字建模、版本管理和制造实践连接起来。Git 能记录每一次尺寸调整和设计取舍，3D 打印则能把文件中的几何形状快速验证成实物。两者结合后，我可以用可追溯的方式反复迭代，而不是只保留一个最终文件。

### 这学期想造什么

本学期计划完成一组 **可直接打印的桌面实用物件**：

1. **线缆夹（Cable Clip）**：整理 USB 和耳机线，底部预留双面胶粘贴面。
2. **手机支架（Phone Stand）**：适配横竖屏，前沿挡板防止手机滑落，并留出充电线通道。
3. **桌面挂钩（Desk Hook）**：用两个螺丝孔固定在桌边或置物板下方，承挂耳机、钥匙等轻物。

每个模型都用 OpenSCAD 参数化，修改尺寸后即可重新导出 STL。首轮打印会优先验证装配间隙、支撑需求和受力位置，再根据实物反馈更新参数。

### 打印计划

| 项目 | 材料 | 层高 | 填充 | 预期时间 | 验证重点 |
| --- | --- | --- | --- | --- | --- |
| 线缆夹 | PLA | 0.20 mm | 20% | 约 25 分钟 | 夹口弹性、粘贴面平整度 |
| 手机支架 | PLA/PETG | 0.20 mm | 25% | 约 2 小时 | 倾角稳定性、充电口间隙 |
| 桌面挂钩 | PETG | 0.20 mm | 35% | 约 1 小时 | 螺丝孔尺寸、悬挂强度 |

模型源文件位于 [`models/`](models/)；可以在 OpenSCAD 中打开对应 `.scad` 文件，按 **F6** 渲染后导出 STL。

关键尺寸与修改入口见 [`docs/尺寸参数.md`](docs/尺寸参数.md)。

## 第 3 项：Git log 截图

本仓库至少包含以下个人提交记录。提交作业时，在终端运行：

```bash
git log --oneline --decorate --graph
```

截取能看到多条提交记录的终端画面，并与本页一起提交。

## 第 4 项：一句话踩坑记录

**最卡的地方是第一次推送时远程仓库地址和本地分支名称不一致，最后通过先执行 `git branch -M main`，再用 `git remote set-url origin <你的 Gitee 地址>` 并重新推送解决。**

## 本地运行与提交

```bash
git clone <你的 Gitee 地址>
cd 3d-printing-git-homework
start index.html
```

首次创建 Gitee 仓库后，可以执行：

```bash
git remote add origin https://gitee.com/ytx2525/3d-printing-git-homework.git
git branch -M main
git push -u origin main
```

## 许可证

本项目使用 MIT License，允许在注明来源的情况下学习、修改和打印。
