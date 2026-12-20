# 2026 秋 · 从代码到实物 · 提交检查清单

> 核查时间：2026-12-18（周五）。通知要求今天确认中期组名；软件班表的第 29 行也需要补上。

## 一、当前核查结果

| 检查项 | 结果 |
|---|---|
| 姓名 / 学号 / 班级 | **刘根雨 / 2023112517 / 软件班**（来自截图行 235） |
| 官方表填写的仓库 | **<https://gitee.com/genyu77/genyu>**（公开可访问；旧仓库 `genyub` 是误写） |
| 仓库原有内容 | `girdemo01` C# 练习项目、`girdemo01.sln`、`.gitattributes` 等，**已保留** |
| 本地 Git 合并 | 已 fetch 官方 `master` 并合并；合并提交 `4da95c5`，无 force push |
| HTMLLog | 已完成：根目录跳转 + `COM2026/liugenyu2023112517/` 下 17 个页面 |
| 课程总站是否出现“刘根雨” | **没有出现**（已打开 <https://swjtufablab.github.io/codes2things-people/> 检索） |
| Gitee push | **已成功**：`62ed64a..32244b6  master -> master`，使用 Gitee 用户名 + 私人令牌认证 |
| 飞书“软件班”表第 29 行 | **尚未添加**；表格需要你本人登录飞书编辑（或给我可用的登录会话/导出文件） |
| 中期组名 | 工作名 **小星球组**；今天必须在飞书表格确认 |
| 中期项目/团队材料 | 小夜灯方案、STL、原理图已完成，12 项数字检查通过；本次展示按数字设计讲，**实物如实标注待打印/待焊接**；组名与团队成员信息待确认 |
| Orbit-5 实体打印 | **尚未进行**；目前是数字样机、STL/3MF、渲染与自动验证 |
| 1–10 周课堂记录 | **部分缺失**：已写结构/理解/项目关联，真实课堂日期、笔记、照片需本人补 |

## 二、现在仓库里已经有什么

- 根目录 [`index.html`](index.html)：自动跳到 **HTMLLog 首页**，供课程方合并/打开。
- [HTMLLog 首页](COM2026/liugenyu2023112517/index.html)：12 个周次卡片、项目记录入口、最新动态、提交状态提示。
- [`0.html`](COM2026/liugenyu2023112517/0.html)–[`11.html`](COM2026/liugenyu2023112517/11.html)：12 个课次页。
- [`final.html`](COM2026/liugenyu2023112517/final.html)：Orbit-5 期末项目完整记录（设计推导、BOM、过程、验证、Bug、许可）。
- [`midterm.html`](COM2026/liugenyu2023112517/midterm.html) 与 [`7.html`](COM2026/liugenyu2023112517/7.html)：按评分要求做好的**待填模板**（组名/成员/制作过程/团队合作/团队照片）。
- [`course.html`](COM2026/liugenyu2023112517/course.html)、[`summary.html`](COM2026/liugenyu2023112517/summary.html)：过程总览与当前复盘。
- [`tools/check_htmlog.py`](tools/check_htmlog.py)：本地链接、锚点、必需文件、待填标记检查器。
- Orbit-5 项目仍在 [`projects/orbit5-planetary-fidget/`](projects/orbit5-planetary-fidget/)；HTMLLog 用的是同一套真实内容。

本地打开：

```powershell
start "E:\3d打印\index.html"
# 或直接打开 COM2026\liugenyu2023112517\index.html
python tools\check_htmlog.py --allow-todo
```

当前检查：**17 个页面，239 个本地链接/资源全部存在，无坏锚点**；剩余 **33 处“待填/待补”** 主要分布在课堂周记与团队信息——这些是需要你补的真实材料。

## 三、飞书“软件班”表：第 29 行怎么填

你已经在飞书里打开了“2026秋从代码到实物Git仓库链接”表。软件班当前最后一行是第 28 行（宋甜甜），在第 29 行按下面内容填；**序号、学号、姓名、班级、链接、题目** 六列要与上方行对齐：

| 列 | 填写内容 |
|---|---|
| 序号 | `29` |
| 学号 | `2023112517` |
| 姓名 | `刘根雨` |
| 班级 | `软件班` |
| Git仓库链接 | `https://gitee.com/genyu77/genyu` |
| 项目/题目 | `五行星齿轮解压玩具` |
| 后续组别/组号列 | 如表格要求组号，按你中期/期末实际组号填；截图没有给出可确认的组号，不编造 |
| 备注 | 先留空；等仓库 push 并在课程总站出现姓名后再更新 |

可直接复制这一行（列顺序：序号 / 学号 / 姓名 / 班级 / Git仓库链接 / 题目）：

```text
29	2023112517	刘根雨	软件班	https://gitee.com/genyu77/genyu	五行星齿轮解压玩具
```

> 飞书表格当前无法通过命令行登录，我没有你的飞书编辑会话；这一行需要你在已打开的表格里粘贴/填写。若表格是受保护的多维表格，按界面提示新增记录即可。

## 四、今天必须由你完成的 4 件事

### 1. 核对 `genyu` 仓库 push 结果（已完成）

官方表里的 `https://gitee.com/genyu77/genyu` 是公开仓库，里面有旧的 `girdemo01` C# 项目。新旧历史已合并并推送：

- 旧 `girdemo01` 项目保留；
- 新增 `index.html`、`COM2026/liugenyu2023112517/`、`projects/orbit5-planetary-fidget/`、`tools/`、`SUBMISSION_CHECKLIST.md`；
- 合并提交：`4da95c5`；最新推送：`62ed64a..32244b6  master -> master`；
- **没有 force push**。

现在只需在浏览器打开 `https://gitee.com/genyu77/genyu`，确认：
1. 页面能公开打开；
2. 根目录有 `index.html`，能跳转到 `COM2026/liugenyu2023112517/index.html`；
3. `girdemo01/`、`COM2026/`、`projects/` 都在；
4. 图片、CSS 都能打开（不是只有 HTML 文本）。

后续如果还要改站点，先 `git status`，提交后执行 `git -C "E:\3d打印" push origin master` 即可；Gitee 凭据已经保存在本机凭据管理器。

### 2. 在飞书表格完成两件事

- 按上面“第三部分”在**软件班表**新增第 29 行：学号 `2023112517`、姓名 `刘根雨`、班级 `软件班`、链接 `https://gitee.com/genyu77/genyu`、题目 `五行星齿轮解压玩具`。
- 在同一表格/通知中确认**中期项目组名**（建议填：**小星球组**；今天截止，周六第一个环节就是中期展示）。

通知链接（需登录）：

<https://ycnogjm9sjsf.feishu.cn/wiki/MEogw87p2i2NpDkgSp2cowrTn9g>

表格链接：

<https://ycnogjm9sjsf.feishu.cn/wiki/EEZswCZ9Wi0Q5QkDibVcCjlpnph>

### 3. 完成期中项目“小星球小夜灯”

方案已经做成**2 个打印件 + 4 个电子元件 + 0 行代码**的极简项目，页面和文件均已写好：

- 项目页：[`projects/midterm-little-planet-light/`](projects/midterm-little-planet-light/)
- STL：[`nightlight_base.stl`](projects/midterm-little-planet-light/stl/nightlight_base.stl)、[`nightlight_shade.stl`](projects/midterm-little-planet-light/stl/nightlight_shade.stl)
- 原理图：[`circuit.png`](projects/midterm-little-planet-light/renders/circuit.png)
- 电路：3×AAA 4.5 V → 滑动开关 → 150 Ω → 5 mm 暖白 LED → 回负极（约 10 mA）。

**本次中期展示按“已完成数字设计”进行，不把实体打印/焊接列为展示前必须完成的事项：**

- 展示内容：`hero.png`（数字渲染）、`exploded.png`（结构）、`circuit.png`（电路）、2 个 STL 名称、12 项数字检查结果；
- 统一口径：“方案、STL、原理图已完成；实物进度：待打印 / 待焊接；渲染图不是实物照片”；
- 仍需今天在飞书表确认中期组名（工作名：**小星球组**）；如为团队，补成员姓名/学号、分工、合作过程和团队合影；
- 实体打印、焊接、通电作为后续制作，完成后可再把真实照片补进页面。

展示顺序和 30 秒口播稿已经写在 [`7.html`](COM2026/liugenyu2023112517/7.html) 与 [`midterm.html`](COM2026/liugenyu2023112517/midterm.html)；`7.html` 目前没有“待填”标记，可直接照着讲。

### 4. 补齐每周课堂记录与实体打印

- 1/5/6/8/9/10 页：补课堂日期、笔记、练习照片/代码/结果；已有知识点卡和项目关联，不代表真实课堂记录。
- 3/4 页：补团队讨论（如有）与 Orbit-5 **实体首件**：打印中/成品照片、耗时、材料用量、手感、失败与修正。
- 若中期或期末按团队提交：补团队名、成员、分工、讨论照片和团队合影；若为个人项目，把“团队”字段明确改成“个人项目”，不要留空。
- 个人照片（如课程要求）；学号/班级已填。

## 五、提交前自检

```powershell
# 1) 本地链接/结构检查：应显示 links/structure: OK
python tools\check_htmlog.py --allow-todo

# 2) 看还剩多少待填；交稿前这个数字应尽量为 0
python tools\check_htmlog.py

# 3) 检查工作区与提交
git status
git log --oneline --graph -10

# 4) 推送到 Gitee 后，打开课程总站确认姓名出现且页面不空白
#    https://swjtufablab.github.io/codes2things-people/
```

提交前最后确认：

- [x] `https://gitee.com/genyu77/genyu` 已 push（`62ed64a..32244b6`），根目录 `index.html` 能跳到 HTMLLog 首页
- [x] Gitee 上图片/CSS 都能打开，`girdemo01/` 仍完好（2026-12-18 已核对 raw 文件）
- [ ] 飞书“软件班”表已新增第 29 行（内容见上表）
- [ ] 中期组名“小星球组”已在飞书表确认（今天）；如为团队，补成员分工/合作过程/照片
- [x] 中期展示页已明确写出“实物进度：待打印 / 待焊接”，展示顺序和 30 秒口播稿可直接在 `7.html` / `midterm.html` 打开
- [ ] 如后续完成实体打印/焊接，再补真实照片（不影响当前数字设计展示）
- [ ] 1–10 周课堂日期、笔记、照片已补齐
- [ ] 首页的“待补”提示条、虚线卡片和“总站待收录”状态已按实际结果更新
- [ ] 课程总站能搜到“刘根雨”，点开不是空白页
- [ ] Orbit-5 实体试打已补图/补数据（若尚未打印，页面如实写“数字样机，待试打”）

## 六、HTMLLog 目录合并说明（给课程方）

站点在 `COM2026/liugenyu2023112517/`，符合 `COM2026/学号姓名/` 的目录习惯。站点是纯静态 HTML + CSS，无框架、无 CDN、无外部字体，断网也能完整浏览。所有页面共用 `assets/css/style.css`，图片和占位 SVG 都在 `assets/img/` 内。
