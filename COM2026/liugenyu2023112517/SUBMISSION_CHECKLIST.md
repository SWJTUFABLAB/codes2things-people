# 2026 秋 · 从代码到实物 · 当前状态与验证

> 更新时间：2026-12-18。逐项待你办理的事项已单独整理在 [`TODO_FOR_USER.md`](TODO_FOR_USER.md)。

## 一、已经办妥

| 项目 | 状态 |
|---|---|
| Gitee 仓库 | 已推送到 <https://gitee.com/genyu77/genyu>（`master`），原 `girdemo01` 项目保留 |
| 仓库链接 | 官方表填写的是 `https://gitee.com/genyu77/genyu`（此前 `genyub` 为误写，已纠正） |
| 课程总站 | 已出现 `[2023112517]刘根雨`，并链接到本仓库的 HTMLLog |
| HTMLLog | 17 个页面；根目录 [`index.html`](index.html) 自动跳转；站点内“待填/待补”已清零 |
| 本地检查 | `python tools/check_htmlog.py`：`links/structure: OK`，0 个 TODO 标记，237 个本地链接/资源全部存在 |
| 期中项目 | 小星球小夜灯：方案、2 个 STL、电路原理图、BOM、12 项数字检查、展示顺序和口播稿完成 |
| 期末项目 | Orbit-5 五行星齿轮解压玩具：参数化源码、3 个 STL、7 对象 3MF、渲染、15 项检查、文档与许可完成 |
| 学号 / 班级 / 形式 | 刘根雨 / 2023112517 / 软件班 / 个人项目 / 中期组名“小星球组”已写入页面 |

## 二、待你办理的（详情见 TODO_FOR_USER.md）

1. 在飞书表确认中期组名“小星球组”；如实际为团队项目，再补成员、分工和团队合影。
2. 如果飞书“软件班”表第 29 行还空着，按下面填；如果已填，无需重复：

```text
29	2023112517	刘根雨	软件班	https://gitee.com/genyu77/genyu	五行星齿轮解压玩具
```

3. 等课程方再次同步最新仓库；总站当前显示的是较早版本。若长时间未更新，把仓库最新提交发给助教。
4. 可选/以后做：1–10 周真实课堂照片与日期、小夜灯实体打印/焊接、Orbit-5 实体首件、同学试玩反馈。

## 三、期中展示口径（已就绪）

- 展示内容：小夜灯方案、2 个 STL、电路原理图、爆炸图、BOM、12 项数字检查。
- 口播与顺序：直接打开 [`7.html`](COM2026/liugenyu2023112517/7.html) 与 [`midterm.html`](COM2026/liugenyu2023112517/midterm.html) 即可，无需再改文案。
- 统一进度口径：**方案、STL、原理图已完成；实物进度：待打印 / 待焊接；渲染图不是实物照片。**

## 四、验证命令

```powershell
python tools\check_htmlog.py
git status
git log --oneline --graph -10

# 本地打开 HTMLLog
start "E:\3d打印\index.html"
```

站点在 `COM2026/liugenyu2023112517/`，纯静态 HTML + CSS，无框架、无 CDN、无外部字体，断网也能完整浏览。
