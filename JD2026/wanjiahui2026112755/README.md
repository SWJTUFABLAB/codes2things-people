# 课程个人日志（HTMLLog）网站

一套可以直接部署到 GitHub Pages 的课程个人日志网站。整体是蓝白色纸张质感 + 蓝色点缀的风格，包含：

- 首页 `index.html`：个人简介、进度条、14 条日志卡片
- **官方示例格式页面** `0.html`–`13.html`：按老师给的示例 `JDEXAMPLE/zhangshan1896110515` 的字段格式填写
- **详细图文页** `01-maker`–`13-final-project`：更长的正文、照片、BOM、附件等扩展内容
- 响应式布局，手机 / 平板 / 电脑都能看

> **说明**：`config.js` 里的基本信息已经填好；`0.html`–`12.html` 的字段基本填好，其中 1/2/6/7/12 的日期待补；`13.html` 期末项目已换成“光敏-声控多感知融合智能传送带样机”，团队、成员、分工、物料、项目创意、制作过程、遇到的问题、思考和成果演示已填；调试照片待补充。

## 一、本地预览

直接双击 `index.html` 就能在浏览器里打开，不需要安装任何东西。

也可以在网站文件夹里运行一个本地服务器：

```bash
python -m http.server 8000
# 然后打开 http://localhost:8000
```

## 官方示例格式和本站的关系

老师给的示例是：
<https://swjtufablab.github.io/codes2things-people/JDEXAMPLE/zhangshan1896110515/index.html>

示例的每个页面用一组固定字段记录，例如：

- `0.html`：日期、姓名、专业班级、兴趣方向、学习目标
- `1.html`：日期、要点、关键词、心得
- `9.html`：日期、团队介绍、项目介绍、物料清单、制作过程、遇到的问题和解决过程、成果演示
- `13.html`：日期、团队介绍和我在团队中的分工、项目创意过程和创意介绍、物料清单、制作的过程、遇到的问题和解决过程、成果演示、对项目和学习的思考

本站的 `0.html`–`13.html` 就是按这套字段做的；每个页面底部还有一个「查看详细图文记录 →」，会跳到对应的 `01-maker`–`13-final-project` 详细页。首页卡片链接到的是 `0.html`–`13.html`。

## 课程要求对应

| 通知要求 | 对应位置 |
|---|---|
| 中期前的每周学习内容 | `1.html`–`8.html`（官方字段页面） |
| 中期创客项目的制作过程 | `9.html` |
| 团队合作过程以及团队照片 | `9.html` / `13.html` 的团队字段；详细页里的“团队合作”小节 |
| 期末 Hackathon 完整过程（照片、视频、文字、心情、bug 等） | `13.html` 的期末字段；详细页 `13-final-project/index.html` |
| 持续更新 HTMLLog | 每改一次内容就 `git add / commit / push`；`config.js` 的 `updated` 可改“更新于”日期 |

## 二、目录结构

```
htmllog/
├── index.html              首页（卡片指向 0.html–13.html）
├── 0.html–13.html          官方示例格式页面（字段与 JDEXAMPLE 一致）
├── style.css               全站样式
├── config.js               全站身份信息配置
├── app.js                  进度条、状态标签、淡入动画、身份信息同步
├── assets/                 照片、视频
├── 01-maker/index.html     详细图文页（什么是创客）
├── 02-git/index.html       详细图文页（Git 项目管理）
├── 03-3d-design/index.html 详细图文页（3D 设计）
├── 04-3d-print/index.html  详细图文页（3D 打印）
├── 05-soldering/index.html 详细图文页（电子焊接）
├── 06-c-language/index.html 详细图文页（C 语言入门）
├── 07-embedded/index.html  详细图文页（嵌入式计算）
├── 08-motor-project/index.html 详细图文页（电机项目）
├── 09-midterm/index.html   详细图文页（中期创客项目）
├── 10-pcb/index.html       详细图文页（PCB 设计）
├── 11-company-visit/index.html 详细图文页（半导体制造工艺讲座和企业参观）
├── 12-laser-cutting/index.html 详细图文页（激光切割）
├── 13-final-project/index.html 详细图文页（期末创新项目 / 光敏-声控多感知融合智能传送带样机）
└── README.md
```

> 文件夹名（`01-maker`、`02-git` 等）只是示例目录名，不影响页面标题。零基础建议先不要改文件夹名；如果改了，官方页里的“查看详细图文记录”链接也要一起改。

## 三、填写顺序（建议）

1. 先确认 `config.js`：姓名、学号、专业、学校、班级、课程名（已填好，后续可改）；
2. 再改 `index.html`：个人简介的两段话；日志标题 / 描述已填好；01–12 状态已完成，13 进行中；
3. 然后逐页打开 `0.html`–`13.html`，修改官方字段（日期、要点、心得、团队、物料清单等）；
4. 需要补长文、照片、BOM 和附件时，再打开对应的详细图文页 `01-maker/index.html` … `13-final-project/index.html`；
5. 发布到 GitHub Pages，把仓库链接填进课程表格。

## 四、换成你自己的信息

### 1. 姓名 / 学号 / 专业 / 课程名

打开 `config.js`，改这几个字段：

```js
window.HTMLLOG = {
  badge: "JD2026",
  course: "从代码到实物：DIY半导体设备",
  courseFull: "从代码到实物：DIY半导体设备",
  name: "万嘉晖",
  sid: "2026112755",
  major: "大功率半导体科学与工程",
  majorShort: "大功率半导体",
  school: "西南交通大学",
  cls: "半导体3班",
  team: "冰冰冰（中期项目），懒得取组名（期末项目）", // 备注，页面不直接显示
  teamMid: "冰冰冰",                    // 中期项目组名
  teamFinal: "懒得取组名",               // 期末项目组名
  updated: "2026.12.20"                 // 页脚显示的“更新于”
};
```

顶栏、页脚、个人简介里的姓名 / 学号 / 专业 / 班级会自动同步。改完 `updated` 可以显示“更新于”日期；中期组名改 `teamMid`，期末组名改 `teamFinal`。

### 2. 个人简介正文

打开 `index.html`，找到：

- `（在这里填写：我为什么选这门课）`
- `（在这里填写：这学期我想造出什么）`

把括号里的提示换成你自己的话。

### 3. 首页日志标题、日期、状态

日志标题和描述已按截图填好；要改的话，搜索 `什么是创客`、`中期创客项目` 等即可改：

- 标题：`<span class="title">…</span>`
- 副标题 / 日期：`<span class="desc">…</span>`
- 状态：改 `data-status` 即可，徽章文字会自动变：

| `data-status` | 徽章显示 | 是否计入进度 |
|---|---|---|
| `blank` | 待填写 | 否 |
| `done` | 已完成 → | 是 |
| `progress` | 进行中 | 否 |
| `collected` | 已收录 | 否 |
| `todo` | 待补充 | 否 |

进度条会自动按 `data-status="done"` 的卡片数量计算。当前 01–12 是 `done`，13 是 `progress`（进行中），00 个人简介是 `collected`，所以显示 `12 / 14`；如果想让 00 也计入，可以把它改成 `done`。

### 4. 官方字段页面（0.html–13.html）

`0.html`–`13.html` 用的是官方示例的字段格式。打开其中一个页面，会看到：

```html
<ul class="field-list">
  <li><b>日期：</b><div class="fc">2026.11.23</div></li>
  <li><b>要点：</b><div class="fc">学习三维建模基本方法……</div></li>
  <li><b>心得：</b><div class="fc">……</div></li>
</ul>
```

直接改 `<div class="fc">` 里面的文字即可，`<b>日期：</b>` 这些标签不要删。各页字段：

- `0.html`：日期、姓名、专业班级、兴趣方向、学习目标
- `1.html`：日期、要点、关键词、心得
- `2.html`：日期、要点、操作记录、遇到的问题与解决、心得
- `3.html`：日期、要点、使用工具、设计思路、心得
- `4.html`：日期、要点、打印件、遇到的问题与解决、心得
- `5.html`：日期、要点、焊接作品、遇到的问题与解决、心得
- `6.html`：日期、要点、练习程序、遇到的问题与解决、心得
- `7.html`：日期、要点、开发板、实验记录、遇到的问题与解决、心得
- `8.html`：日期、要点、电路与程序、遇到的问题与解决、心得
- `9.html`：日期、团队介绍、项目介绍、物料清单、制作过程、遇到的问题和解决过程、成果演示
- `10.html`：日期、要点、设计的板子、遇到的问题与解决、心得
- `11.html`：日期、讲座要点、企业参观记录、印象最深的环节、心得
- `12.html`：日期、要点、切割作品、遇到的问题与解决、心得
- `13.html`：日期、团队介绍和我在团队中的分工、项目创意过程和创意介绍、物料清单、制作的过程、遇到的问题和解决过程、成果演示、对项目和学习的思考

> 9.html 的组名用 `data-site="teamMid"`，13.html 的组名用 `data-site="teamFinal"`，改 `config.js` 会自动同步。团队的具体成员和分工需要你在字段里改。
> 日期目前有的填了，有的还是 `（填写日期）`，请按实际上课日期补上。

每个官方页底部的「查看详细图文记录 →」会跳到对应的 `01-maker`–`13-final-project` 详细页。详细页里可以放长文、照片、BOM、附件等；官方字段页只放摘要。两套页面都改完后，首页卡片仍然指向 `0.html`–`13.html`。

**详细图文页的状态**

01–12 详细页顶部是 `<span class="chip accent">已完成</span>`，13 是 `<span class="chip accent">进行中</span>`。首页卡片的状态按 `data-status` 自动变；详细页顶部这个状态要手动改。

## 五、怎么补一篇新日志

1. 在 `index.html` 里加一条 `.log-card`（可以复制现有的一条）；
2. 复制一个已有的日志文件夹，改名（例如 `14-something`），把里面的 `index.html` 内容换成新日志；
3. 把首页新卡片链接改成 `14-something/index.html`，状态设为 `data-status="done"`；
4. 修改新页面底部的上一讲 / 下一讲链接；
5. 刷新首页，进度条会自动变成 `13 / 15` 之类的数字。

## 六、加照片和视频

把照片、视频放到 `assets/` 里，然后在日志详情页里这样写：

```html
<figure>
  <img src="../assets/01.jpg" alt="过程照片">
  <figcaption>（写一句照片说明）</figcaption>
</figure>
```

视频：

```html
<video controls src="../assets/demo.mp4"></video>
```

照片和视频替换掉详情页里的 `.shot` 占位框即可。注意：

- GitHub 单个文件超过 100 MB 会拒绝上传，视频建议压缩，或先传到 B 站等平台再贴链接；
- 图片建议压到 1 MB 以内，手机照片尽量用 JPG / WebP；
- 路径用相对路径，`../assets/xxx.jpg`（详情页在子文件夹里，所以前面有 `..`）。

## 七、发布到 GitHub Pages（零基础）

> 建议在**电脑**上操作（手机上传多个文件夹很麻烦）。开始前先把 `config.js` 里的姓名 / 学号改成你自己的。

### 1. 注册或登录 GitHub

1. 打开 <https://github.com>；
2. 没有账号就点 **Sign up** 注册，按提示验证邮箱；
3. 已有账号直接 **Sign in** 登录。

### 2. 新建仓库

1. 登录后点页面右上角的 **＋** → **New repository**；
2. **Repository name** 填 `htmllog`（用英文、数字，不要用中文和空格）；
3. **Description** 可填可不填，例如“从代码到实物课程个人日志”；
4. 可见性必须选 **Public**（免费账号的 GitHub Pages 只支持公开仓库）；
5. 下面的 **Add a README**、**Add .gitignore**、**Choose a license** 都**不要勾**（保持空仓库最简单；勾了也不影响）；
6. 点绿色按钮 **Create repository**。

### 3. 上传网站文件

1. 建好后会看到空仓库页面，找到 **uploading an existing file** 或 **Add file → Upload files**；
2. 打开电脑上的 `htmllog` 文件夹；
3. **全选 `htmllog` 里面的内容**：`index.html`、`style.css`、`config.js`、`app.js`、`01-maker` ~ `13-final-project` 这些文件夹、`assets` 文件夹、`README.md`；
4. 把选中的内容直接拖进 GitHub 的上传区域；
5. 等待页面底部文件全部上传完成；
6. 在下方 **Commit changes** 的输入框里写 `first commit`（必填），点 **Commit changes**。

> 注意：是拖 `htmllog` **里面的内容**，不要把 `htmllog` 这个外层文件夹本身拖进去。否则仓库里会变成 `htmllog/index.html`，多一层目录。  
> 上传完后，仓库首页根目录应该能直接看到 `index.html`、`style.css` 和 `01-maker` 等文件夹。

### 4. 开启 GitHub Pages

1. 进入仓库顶部 **Settings**；
2. 左侧菜单点 **Pages**；
3. **Build and deployment → Source** 选择 `Deploy from a branch`；
4. **Branch** 选 `main`，文件夹选 `/ (root)`，点 **Save**（如果分支只有 `master`，就选 `master`）；
5. 等待 1–3 分钟；可以在仓库的 **Actions** 页面看到绿色对勾表示部署完成；
6. 访问：
   - 项目仓库：`https://你的用户名.github.io/htmllog/`
   - 如果仓库名是 `你的用户名.github.io`，地址就是 `https://你的用户名.github.io/`

### 5. 把仓库链接填进课程表格

1. 复制仓库地址，形如 `https://github.com/你的用户名/htmllog`；
2. 填进“2026秋从代码到实物Git仓库链接”表格（填的是**仓库地址**，不是 Pages 网址）；
3. 确保仓库是 **Public**，否则老师那边克隆会失败；
4. 等同步完成后，打开 <https://swjtufablab.github.io/codes2things-people/>，检查你的名字和页面是否正常。

### 6. 以后怎么更新

- **网页直接改**：仓库里点开对应文件 → 右上角铅笔图标 → 改完 → **Commit changes**；
- **重新上传**：**Add file → Upload files**，拖入同名文件覆盖，然后 Commit；
- 每次 Commit 后 GitHub Pages 会自动重新发布，等 1–2 分钟，按 `Ctrl+F5` 刷新页面；
- 顺手把 `config.js` 的 `updated` 改成当天日期。

### 7. 常见问题

| 现象 | 原因 / 解决 |
|---|---|
| 打开网站 404 | 根目录没有 `index.html`；或 Pages 还没部署完；或分支选错 |
| 课程目录页名字没出现 | 仓库不是 Public、链接填错、仓库里没有 HTML 入口，或老师还没同步 |
| 上传后多了一层 `htmllog/` | 拖入时把外层文件夹也传上去了；把里面的内容重新上传到根目录，或删掉外层目录 |
| 网页打开是空白 | `index.html` 是空文件，或文件内容被覆盖 |
| Settings 里找不到 Pages | 仓库可能是 Private；免费账号需要 Public 仓库 |
| 改了内容不生效 | 等 1–2 分钟；用 `Ctrl+F5` 强刷；确认 Commit 到了 `main` 分支 |
| 文件夹上传不成功 | 改用 **GitHub Desktop**，见下一节 |

### 8. 如果网页上传不顺手：GitHub Desktop

1. 安装 GitHub Desktop（<https://desktop.github.com>）并登录；
2. 菜单 **File → New repository**，Name 填 `htmllog`，选择本地位置，点 **Create repository**；
3. 把本项目 `htmllog` 文件夹里的**内容**复制到新建的本地仓库文件夹里；
4. 回到 GitHub Desktop，会看到一堆改动；左下角 Summary 写 `first commit`，点 **Commit to main**；
5. 点 **Publish repository**，不要勾选 **Keep this code private**；
6. 然后按上面第 4 步开启 Pages。

### 9. 命令行方式（可选，不想装 GitHub Desktop 时）

```bash
cd htmllog
git init
git add .
git commit -m "first commit"
git branch -M main
git remote add origin https://github.com/你的用户名/htmllog.git
git push -u origin main
```

之后再按上面第 4 步开启 Pages。

### 和课程目录页的关系

课程目录页 <https://swjtufablab.github.io/codes2things-people/> 是老师 / 助教那边根据提交表格自动同步生成的。你需要做的是：

1. 把仓库链接填进“2026秋从代码到实物Git仓库链接”表格；
2. 保证仓库公开，且里面有 HTML 入口（最好是根目录的 `index.html`）；
3. 等同步完成后，目录页会出现你的名字。

如果名字没出现，先检查：仓库是否公开、链接是否写对、根目录是否有 `index.html`。

## 八、怎么快速找到要改的占位文字

用记事本或 VS Code 打开整个文件夹，搜索这些词：

```text
你的名字
你的学号
你的专业
你的学校
专业简称
填写课程名称
填写完整课程名称
填写团队名称
填写本周主题
填写日期
填写关键词
在这里填写
待填写
```

每个搜索结果替换成你的内容即可。改完双击 `index.html` 看看效果。

注意：姓名、学号、专业、学校、班级、课程名请统一改 `config.js`，不用逐个 HTML 改；HTML 里这些词是 JS 关闭时的兜底文字，可以忽略。

## 九、其他说明

- 全站没有外部依赖（字体使用系统字体），断网也能正常显示；
- 颜色、圆角、字号都在 `style.css` 顶部的 `:root` 变量里，想微调就改那里；
- 首页大标题目前是“十四节课，十四件能开合的东西。”，可以改成你自己的标题；
- 期末项目页（`13-final-project/index.html`）已换成“光敏-声控多感知融合智能传送带样机”：团队、成员、分工、物料、项目创意、制作过程、遇到的问题、心情复盘和成果演示已填；调试照片待补充。

## 十、上传到 Gitee（仓库已经建好时）

你的 Gitee 仓库在桌面：

```text
C:\Users\晖\Desktop\gitee\my-project
```

远程地址：`https://gitee.com/wan-jiahui406/my-project.git`，当前分支是 `master`。

### 1. 把网站文件复制进仓库

1. 打开网站文件夹：

```text
C:\Users\晖\Documents\deepseek-harness\default-workspace\htmllog
```

2. 再打开 Gitee 仓库文件夹：

```text
C:\Users\晖\Desktop\gitee\my-project
```

3. 把 `htmllog` 文件夹**里面的全部内容**（`index.html`、`0.html`–`13.html`、`style.css`、`config.js`、`app.js`、`01-maker`–`13-final-project`、`assets`、`README.md` 等）复制到 `my-project` 文件夹。
4. 如果有同名文件，选择“替换/覆盖”。
5. **不要删除 `my-project` 里的 `.git` 文件夹**（隐藏文件夹）。
6. 复制完后，`my-project` 根目录应该能直接看到 `index.html`，而不是 `htmllog/index.html`。

### 2. 用 Git 提交并推送

在 `my-project` 文件夹空白处右键 → “在终端中打开”（或打开 PowerShell / Git Bash），执行：

```bash
cd C:\Users\晖\Desktop\gitee\my-project
git status
git add .
git commit -m "更新 HTMLLog 网站"
git push origin master
```

推送时如果提示登录，输入你的 Gitee 账号和密码；如果提示令牌（token），到 Gitee “设置 → 私人令牌”生成一个再粘贴。

### 3. 检查

打开 <https://gitee.com/wan-jiahui406/my-project>，确认仓库根目录能看到 `index.html`、`0.html`–`13.html` 和各个文件夹。

### 4. 填课程表格

课程表格里填的是**仓库地址**：

```text
https://gitee.com/wan-jiahui406/my-project
```

不是 Gitee Pages 网址。保证仓库是 Public；等老师同步后，课程目录页会克隆这个仓库并显示你的日志。

### 5. 可选：开启 Gitee Pages

如果你还想单独用 Gitee Pages 访问：

1. 仓库页面 → 服务 → Gitee Pages；
2. 分支选 `master`，部署目录 `/`，点部署；
3. 成功后网址通常是 `https://wan-jiahui406.gitee.io/my-project/`。

> Gitee Pages 需要仓库公开，部分账号需要实名认证，且有时会暂停服务。**不打不开也没关系**：课程目录页是老师那边用 Git 仓库同步生成 GitHub Pages 的，填仓库地址即可。
