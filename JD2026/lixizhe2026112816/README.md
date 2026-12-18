# 造物日志 (Maker Log)

一个简洁美观的学习日志展示页面，适合用于期末考核、个人学习记录或作品集展示。

## 项目简介

造物日志是一个基于纯 HTML/CSS/JS 的静态网站，用于记录和展示学习过程。特点是无需后端服务器，只需修改配置即可生成个人学习日志页面。

## 项目结构

```
maker-log/
├── index.html          # 主页面（展示所有日志）
├── entry.html          # 单条日志详情页
├── assets/
│   ├── css/
│   │   └── style.css   # 全部样式
│   ├── js/
│   │   ├── entries.js  # 个人资料和日志内容（需修改）
│   │   └── main.js     # 主要交互逻辑
│   └── img/            # 装饰图片
├── images/             # 文章配图
└── tools/
    └── build-single.py # 单文件构建工具
```

## 快速开始

### 1. 修改个人资料

打开 `assets/js/entries.js`，找到上半部分，修改你的个人信息：

```javascript
// 个人资料配置
const profile = {
  name: "你的名字",
  class: "班级",
  // ... 其他配置
};
```

### 2. 编写学习日志

在同文件中找到下半部分的日志数组，添加你的学习记录：

```javascript
const entries = [
  {
    no: 1,
    title: "第一篇日志标题",
    date: "2024-01-01",
    tags: ["标签1", "标签2"],
    content: "日志正文内容..."
  },
  // 可添加更多日志...
];
```

### 3. 预览效果

双击打开 `index.html` 即可在浏览器中预览。

## 内容写法说明

### 日志基本结构

```javascript
{
  no: 1,                    // 序号（必填）
  title: "标题",            // 日志标题（必填）
  date: "2024-01-01",       // 日期
  tags: ["标签1", "标签2"], // 标签（可选）
  content: `正文内容...`    // 支持 HTML
}
```

### 正文支持的格式

- 段落：`<p>段落文字</p>`
- 强调：`<strong>加粗文字</strong>`
- 列表：`<ul><li>列表项</li></ul>`
- 引用：`<blockquote>引用内容</blockquote>`
- 代码：`<pre><code>代码</code></pre>`
- 图片：`<figure><img src="images/01.1.jpg" alt="描述"><figcaption>图片说明</figcaption></figure>`

## 生成单文件版本

项目提供了 `build-single.py` 工具，可以将所有资源打包成一个独立的 HTML 文件，方便分享给他人。

### 使用方法

```bash
cd tools
python build-single.py
```

执行后会在当前目录生成 `single-entry.html`，包含所有 CSS、JS 和图片资源，可直接发送给他人查看。

## 部署到 Gitee

1. 在 Gitee 新建仓库
2. 将项目文件推送至仓库
3. 由于 Gitee Pages 已下线，可选择：
   - 直接分享仓库链接 + 单文件版
   - 使用其他免费静态托管服务（如 Vercel、Netlify）

## 常见问题

### 为什么手机上显示不正常？

移动端浏览建议使用单文件版本，或确保手机与电脑在同一 Wi-Fi 环境下访问。

### 样式不生效？

检查是否修改了正确的文件，确保 `entries.js` 中没有语法错误。

## 演示截图

![首页预览](images/01.1.jpg)
![日志详情](images/01.2.jpg)
![移动端](images/01.3.jpg)

## 技术栈

- HTML5
- CSS3（自定义属性、动画）
- JavaScript（原生，无框架依赖）
- Python（构建工具）

## 许可证

仅供学习交流使用。