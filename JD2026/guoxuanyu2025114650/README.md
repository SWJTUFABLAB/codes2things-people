# 从代码到实物 · HTMLLog（呙宣羽）

课程「从代码到实物 · DIY 半导体设备」的个人课程日志。

- 姓名：呙宣羽
- 学号：2025114650
- 专业：大功率半导体
- 学期：2026 秋
- 仓库：https://gitee.com/xixiooc/2025114650guoxuanyu

纯静态网站，没有构建步骤，也没有 npm 依赖；下载后直接打开 `index.html` 就能看。

## 里面有什么

- **课程日志**：`lesson-01.html` … `lesson-15.html`
- **板块目录**：`s00.html` … `s11.html`
- **3D 模型**：个性戒指、桌面笔筒，以及中期项目的机身中体、折叠臂、电机座，使用本地 Three.js 查看器，可旋转、缩放、下载 STL
- **过程素材**：3D 打印照片与视频、焊接板卡、Arduino 与机械臂、激光切割作品、中期项目制作与试飞视频、期末项目 3D 打印照片、组装现场视频、工作日志图片与 `.3mf` 项目文件
- **中期项目代码**：ESP32 舵机控制 `S2Mini_Servo_Two.ino`，以及前期的 `single-motor.c`、`dual-motor.c`、`midterm2-main.c`、`midterm3-main-v2.c`，页面内可展开查看
- **样式与脚本**：`css/`、`js/`
- **图片与文件**：`assets/images/`、`assets/videos/`、`assets/files/`、`assets/models/`

## 本地查看

双击 `index.html` 即可。页面全部在根目录，CSS、JS、图片、模型都在子目录里，`file://` 也能直接打开。

如果浏览器对本地文件有限制，可以在这个目录里运行：

```bash
python -m http.server 8787
```

然后打开 `http://127.0.0.1:8787/`。不需要安装 Node.js，也不需要打包。

## 提交与发布

1. 在本仓库根目录提交所有文件（本仓库就是日志仓库）。
2. 需要网页地址时，可以在 Gitee 仓库的「服务 → Gitee Pages」里部署；也可以在课程通知给出的入口提交仓库链接。
3. `.nojekyll` 已经放进来了，静态页面可以直接发布。

## 改内容

大部分文字、日期、状态都在 `js/data.js`：

- `lessons`：15 节课的标题、日期、笔记、问题与解决、资料、图片/模型；
- `sections`：12 个板块的简介、正文、素材；
- `course`：姓名、学号、班级、学期、上课时间、仓库地址。

ESP32 舵机代码和前期 STM32 调试代码在 `js/code-data.js` 里，原始文件在 `assets/files/`。新增 3D 模型时还需要在 `js/models-data.js` 里生成对应的预览数据。

## 技术说明

- 纯 HTML / CSS / JavaScript，无框架、无构建。
- 3D 查看器使用本地打包的 Three.js、STLLoader、OrbitControls，不依赖 CDN。
- STL 预览数据以 base64 内嵌在 `js/models-data.js`，所以 `file://` 和 Gitee Pages 都能显示；原始 STL 仍保留在 `assets/models/` 供下载。
- 所有页面使用相对路径，放在仓库根目录或子路径下都可以正常跳转。

## 版权与隐私

- 页面包含姓名、学号、班级等个人信息；如果仓库是公开的，这些信息也会公开。
- `assets/files/personal-ring.pdf` 是课程讲义，版权归课程教师/原作者所有，仅用于个人课程记录。
- Three.js / STLLoader / OrbitControls 的授权信息见 `THIRD_PARTY_NOTICES.md`。
