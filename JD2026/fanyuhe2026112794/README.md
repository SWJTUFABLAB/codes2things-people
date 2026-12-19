# 从代码到实物：DIY半导体设备 —— 课程个人日志网站（HTMLLog）

作者：范宇和（大功率半导体科学与工程 · 2026 级）

用纯 HTML + CSS + 原生 JavaScript 手写的课程 HTMLLog。结构参考学校课程示例站点（swjtufablab/codes2things-people）与 Fab Academy 个人站：一个**主题目录首页** + **14 个独立主题页**，每个主题页留好统一的图文、视频、文件空位。整个网站用 Git 管理版本。

课程刚开始，所有成果内容均留空（标「待填写」），待后续按进度填充。

## 一、目录结构

```
.
├── index.html          # 首页：个人简介 + 00—13 主题目录 + 使用说明
├── 0.html              # 00 个人简介（已填真实信息）
├── 1.html              # 01 什么是创客
├── 2.html              # 02 Git项目管理
├── 3.html              # 03 3D设计
├── 4.html              # 04 3D打印
├── 5.html              # 05 电子焊接
├── 6.html              # 06 C语言入门
├── 7.html              # 07 嵌入式计算
├── 8.html              # 08 电机项目
├── 9.html              # 09 中期创客项目（含团队空位）
├── 10.html             # 10 PCB设计
├── 11.html             # 11 半导体制造工艺讲座和企业参观
├── 12.html             # 12 激光切割
├── 13.html             # 13 期末创新项目（含团队空位）
├── css/style.css       # 全站样式（:root 集中配色）
├── js/main.js          # 交互脚本（导航 / 灯箱 / 滚动动画 / 视频加载）
├── assets/
│   ├── images/         # 图片素材（照片放这里）
│   └── videos/         # 视频素材（mp4 放这里）
├── .gitignore
└── README.md
```

主题编号与课程示例站点（JD2026 · DIY半导体设备，14 个主题）一致。

## 二、如何预览

直接双击 `index.html` 用浏览器打开即可，无需安装任何环境。

如果想用本地服务器预览（推荐，路径与相对引用更接近真实部署）：

```bash
python -m http.server 8000        # 然后访问 http://localhost:8000
npx serve .                       # 或使用 Node 的 serve
```

## 三、如何填充内容

### 图片：放进 `assets/images/` 即可，不用改代码

每个图片位都是一个虚线网格「占位块」，上面写着**期望的文件名**。把照片按这个名字放进 `assets/images/`，占位块就会被照片自动遮住。命名规则：`主题编号-序号.jpg`，例如 `3-01.jpg` 是第 3 主题的第 1 张图。

| 文件名 | 用在哪里 |
| --- | --- |
| `avatar-me.jpg` | 首页个人照片（正方形） |
| `00-01.jpg` ~ `00-02.jpg` | 00 个人简介（若需要） |
| `N-01.jpg`、`N-02.jpg` … | 第 N 主题页的成果照片（中期/期末各 4 张，其余各 2 张） |

建议尺寸 1200 × 900（4:3），个人照片 800 × 800。

### 视频：放进 `assets/videos/`

命名规则 `主题编号-序号.mp4`。视频文件不存在时点击会提示「未找到视频文件」，放进去后即可点击播放。建议先压缩（H.264、1080p 以内、单个 < 50 MB）。视频太大时改上传平台，并把 HTML 里的 `<div class="video-holder" ...>` 整块替换为平台的 `<iframe>` 嵌入代码。

### 文字：所有「待填写」空位

示例内容已全部清空，页面上只保留模块骨架，每处待补位置都写着「**待填写**」。用你的内容**替换掉「待填写」所在的整个元素**即可。

```bash
grep -rn "待填写" *.html     # 列出所有待填位置（当前共 189 处，0.html 与首页另有真实信息）
```

两种占位样式，外观不同、作用一样：

| 写法 | 显示效果 | 用在哪 |
| --- | --- | --- |
| `<p class="slot">待填写：…</p>` | 浅紫底 + 虚线框的整块区域 | 段落级：主题目标、学习过程正文 |
| `<td class="todo">待填写</td>`、`<li class="todo">待填写</li>`、`<h3 class="todo">待填写</h3>` | 灰色小字，无边框 | 表格单元格、列表项、标题、标签 |

填完记得把 `class="slot"` / `class="todo"` 一起删掉，否则会一直显示虚线和灰字。例如：

```html
<!-- 填写前 -->
<p class="slot">待填写：这个主题要学什么、要做出什么。</p>
<!-- 填写后 -->
<p>这周学了用 Fusion360 建模，画了一个 40mm 的齿轮并打印出来。</p>
```

> 中期（9.html）与期末（13.html）页额外预留了**团队卡片（3 人）与分工表**，队友名单确定后按同样方式填充。

### 已填好的真实信息（不用再改）

姓名 **范宇和**、专业年级 **大功率半导体科学与工程 2026 级**、邮箱 **fan20080811@qq.com**、代码仓库 **gitee.com/allwithlove/DIY**。位于 `index.html` 与 `0.html`。

## 四、Git 工作流（课程作业要求）

### 首次：把本地仓库推送到远端

远端仓库：`https://gitee.com/allwithlove/DIY`（本地已配置为 `origin`）

> ✅ **历史冲突已处理**：远端的 `LICENSE` 初始提交已合并进本地（产生了一个 merge commit），现在本地历史已包含远端提交，可直接推送，无需再加 `--allow-unrelated-histories`。
> 本地与远端分支名都是 `master`，不要改名。

```bash
cd D:/WorkBuddy输出/课程Weblog

# 确认状态：工作区干净、领先远端若干提交
git status -sb

# 推送（会弹出登录，用户名 allwithlove）
git push -u origin master
```

> ⚠️ **认证失败怎么办**：Gitee 从 2022 年起，HTTPS 推送的密码要用「**私人令牌**」而不是登录密码。
> 生成方法：Gitee 网页右上角头像 → 设置 → 私人令牌 → 生成新令牌，描述随意，权限至少勾选 `projects`，提交后**立即复制令牌**（只显示一次）。
> 推送时用户名填 `allwithlove`，密码粘贴这个令牌。若之前存过错误密码，先到「Windows 设置 → 账户 → 电子邮件和账户 → 管理凭据」删除 `gitee.com` 的条目，再推送即可重新弹出登录框。
>
> 一劳永逸的做法（把凭据存进 Windows 凭据管理器，之后免输）：
> ```bash
> git config --global credential.helper manager
> # 然后正常 git push，第一次输入用户名+令牌，之后自动记住
> ```
>
> 若不想保留远端的 LICENSE，可用 `git push -u origin master --force` 强推覆盖，但强推会丢弃远端提交，需谨慎。

### 日常：按主题更新

```bash
git add 3.html assets/images/3-01.jpg
git commit -m "feat(03): 补充3D设计主题的学习记录与模型照片"
git push
```

### 试验性改动：用分支

```bash
git checkout -b style/new-theme     # 开分支
# ...修改并提交...
git checkout master
git merge style/new-theme           # 满意后合并
git branch -d style/new-theme       # 删除已合并分支
```

### 常用查看命令

```bash
git status          # 看当前改动
git log --oneline   # 看提交历史
git diff            # 看具体改了什么
```

## 五、改主题配色

打开 `css/style.css`，最上面的 `:root` 集中定义了全站颜色，改这几行就能整体换色：

```css
:root {
  --brand: #4f46e5;   /* 主色 */
  --accent: #0d9488;  /* 强调色 */
  --bg: #fafafc;      /* 页面底色 */
}
```

## 六、兼容性与无障碍

- 响应式布局，手机 / 平板 / 桌面均可正常浏览（窄屏下导航自动折叠）；
- 跳转到主内容的链接、`aria` 标签、键盘操作（图片 Enter 放大、Esc 关闭）；
- 遵循 `prefers-reduced-motion`，系统开启「减少动态效果」时自动关闭动画。

---

© 范宇和 · 个人课程 HTMLLog。
