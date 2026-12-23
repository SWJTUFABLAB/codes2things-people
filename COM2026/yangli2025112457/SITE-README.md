# 从代码到实物：造你所想 · 个人创客日志（HTMLLog）

## 在线地址

- 网站：https://yangli-htmllog-2026.deed.page/
- Gitee 仓库：https://gitee.com/ooosehun-01/from-code-to-reality

这是一个单页、可离线打开的个人创客日志网站，包含课程要求的 0–11 全部章节：

0. 个人简介
1. 什么是创客
2. Git 项目管理
3. 3D 设计
4. 3D 打印
5. 电子焊接
6. 嵌入式计算
7. 中期创客项目
8. PCB 设计
9. 激光切割
10. 设计思维
11. 期末创新项目

## 打开方式

直接双击 `index.html`，用 Edge / Chrome 浏览器打开即可。页面没有任何外部依赖，不需要服务器。

## 提交前需要替换的内容

### 1. 个人信息（已填好）

第 0 节已填入：姓名 杨丽，学号 2025112457，专业 计算机科学与技术；页面标题、Hero 署名、页脚和 `<meta name="author">` 也已同步。若网站公开，可自行把学号改为只保留后几位。

### 2. 中期创客项目（第 7 节）

第 7 节已经换成实际的中期项目：**让蜘蛛侠旋转起来——基于舵机的动态展示装置**，包含 3D 打印模型照片、目前进度、实现思路和接下来要解决的问题。

### 3. 期末创新项目（第 11 节）

第 11 节已经更新为期末项目：**实验室化学品转运安全提示器**，包含：

- `Project Profile`：项目名称、团队成员、一句话 POV、个人贡献、目标用户与场景、预期成果
- `Design Log`：周六上午 / 周六下午 / 12月20日（9318教室）三个时间点的制作记录
- 制作过程、实验室现场和原型照片，以及一段制作过程视频
- 方案与判断逻辑、心情和 bug、目前进度说明

### 4. 照片/草图

已按提供的顺序放入以下照片：

- 3D 设计：`assets/3d-design.png`
- 3D 打印：`assets/3d-print.jpg`
- 电子焊接：`assets/soldering.jpg`
- PCB 设计：`assets/pcb-design.jpg`
- 中期项目：`assets/spiderman-3dprint.jpg`
- 中期项目现场：`assets/midterm-work.jpg`
- 期末项目照片：`assets/final-work.jpg`、`assets/final-wiring.jpg`、`assets/final-soldering.jpg`、`assets/final-3dprint.jpg`、`assets/final-debug.jpg`、`assets/final-lab.jpg`、`assets/final-prototype-1.jpg`、`assets/final-prototype-2.jpg`、`assets/final-design-card.jpg`、`assets/final-reflection.jpg`、`assets/final-review.jpg`
- 期末项目视频：`assets/final-demo-1.mp4`

嵌入式章节的照片已移到 PCB 设计章节；其他章节不再放照片。第 7 节已更新为蜘蛛侠旋转展示装置；第 11 节已更新为实验室化学品转运安全提示器。

以后如果还要加图，把图片放进 `assets/`，再按下面的格式替换对应 HTML 块：

```html
<figure class="media-slot has-image">
  <img src="assets/git-log.png" alt="仓库 commit 历史截图">
  <figcaption>图 2-1 · 我的仓库页面 / commit 历史截图</figcaption>
</figure>
```

## 发布成可访问的网页

### 方式一：GitHub Pages

1. 在 GitHub 新建一个仓库，把本文件夹里的 `index.html`、`assets/` 等上传到仓库根目录。
2. 进入仓库的 `Settings → Pages`。
3. Source 选择 `Deploy from a branch`，分支选 `main`，目录选 `/ (root)`，保存。
4. 等一两分钟后，页面会给出一个 `https://用户名.github.io/仓库名/` 的链接。

### 方式二：Gitee Pages

把文件上传到 Gitee 仓库后，在仓库的“服务 → Gitee Pages”中选择分支和根目录，按提示开启部署。若 Gitee Pages 审核较慢，可以先用 GitHub Pages。

### 方式三：只交本地文件

如果课程只要求提交 HTML 文件/压缩包，直接把本文件夹打包即可，注意保留 `index.html` 在根目录。

## 页面特性

- 单页 HTML + 内联 CSS/JavaScript + 本地 assets 图片，离线可用
- 顶部 0–11 章节导航，移动端自动折叠为“目录”按钮
- 滚动时高亮当前章节、顶部阅读进度条、回到顶部按钮
- 响应式布局，手机/平板/电脑都能正常查看
- 等宽代码块、表格、流程条、本地照片、项目档案/时间轴卡片
- 内联 SVG 图标，不依赖外部字体或 CDN

## 修改建议

- 文字尽量写成第一人称，记录真实遇到的问题和修改过程，不要只写结论。
- 第 7 节和第 11 节尤其要保留“失败版本 + 修改说明”，这是课程日志最看重的内容。
- 如果把学号等敏感信息放到公开网页上，建议只保留后几位。
