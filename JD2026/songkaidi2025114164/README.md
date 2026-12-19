# 从代码到实物 · HTMLLog（宋凯迪）

课程「从代码到实物 · DIY 半导体设备」的个人课程日志。

- 姓名：宋凯迪
- 学号：2025114164
- 专业：大功率半导体
- 班级：2025级大功率半导体三班
- 学期：2026 秋
- 课程仓库：<https://gitee.com/song_kai_di/my_project>

纯静态网站，没有构建步骤，也没有 npm 依赖；下载后直接打开 `index.html` 就能看。

## 里面有什么

- **课程日志**：`lesson-01.html` … `lesson-11.html`
- **板块目录**：`s00.html` … `s11.html`
- **3D 模型**：个性戒指、水杯架底座、水杯架悬挂架，使用本地 Three.js 查看器，可旋转、缩放、下载 STL
- **过程素材**：3D 打印照片与视频、焊接工具与两块电路板、激光切割姓名牌、PCB 原理图 / 布局 / 3D 预览
- **课程资料**：3D 建模讲义 PDF、嘉立创 EDA 工程文件 `.epro2`、C 语言与嵌入式资料链接
- **样式与脚本**：`css/`、`js/`
- **图片与文件**：`assets/images/`、`assets/videos/`、`assets/files/`、`assets/models/`

## 本地查看

双击 `index.html` 即可。页面全部在根目录，CSS、JS、图片、模型都在子目录里，Safari 的 `file://` 也能直接打开。

如果浏览器对本地文件有限制，可以在这个目录里运行：

```bash
python3 -m http.server 8787
```

然后打开 `http://127.0.0.1:8787/`。不需要安装 Node.js，也不需要打包。

## 上传到 GitHub Pages

1. 新建一个 GitHub 仓库。
2. 把**这个文件夹里面的内容**上传到仓库根目录，确保 `index.html` 在仓库根目录，而不是又多套一层 `HTMLLog/`。
3. 打开仓库的 **Settings → Pages**，Source 选择 **Deploy from a branch**，分支选 `main`，目录选 `/ (root)`，保存。
4. 等一两分钟，访问 `https://<你的用户名>.github.io/<仓库名>/`。

`.nojekyll` 已经放进来了，GitHub Pages 会按静态文件直接发布，不需要 Jekyll 构建。

> 如果直接把整个 `HTMLLog` 文件夹拖进仓库，首页会变成 `/<仓库名>/HTMLLog/`；更推荐把文件夹里的内容放到仓库根目录。

## 改内容

大部分文字、日期、状态都在 `js/data.js`：

- `lessons`：11 节课的标题、日期、笔记、问题与解决、资料、图片/模型；
- `sections`：12 个板块的简介、正文、素材；
- `course`：姓名、学号、班级、学期、上课时间、仓库地址。

图片放到 `assets/images/`，视频放到 `assets/videos/`，PDF 放到 `assets/files/`，STL 放到 `assets/models/`。新增 3D 模型时还需要在 `js/models-data.js` 里生成对应的预览数据；这一步可以直接把 STL 发我处理。

## 技术说明

- 纯 HTML / CSS / JavaScript，无框架、无构建。
- 3D 查看器使用本地打包的 Three.js、STLLoader、OrbitControls，不依赖 CDN。
- STL 预览数据以 base64 内嵌在 `js/models-data.js`，所以 `file://` 和 GitHub Pages 都能显示；原始 STL 仍保留在 `assets/models/` 供下载。
- 所有页面使用相对路径，放在 GitHub Pages 的仓库根目录或子路径下都可以正常跳转。

## 版权与隐私

- 页面包含姓名、学号、班级等个人信息；如果仓库是公开的，这些信息也会公开，上传前请确认。
- `assets/files/personal-ring.pdf` 是课程讲义，版权归课程教师/原作者所有，仅用于个人课程记录；公开仓库前请确认是否获得授权，或把仓库设为私有。
- Three.js / STLLoader / OrbitControls 的授权信息见 `THIRD_PARTY_NOTICES.md`。
