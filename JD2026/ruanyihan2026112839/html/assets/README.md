# 图片 / 视频 / 图纸存放处

把这一页需要用的图片放到这个目录，然后在 HTML 里引用：

```html
<img src="assets/你的图片.jpg" alt="图片说明">
```

建议：

- 图片命名用英文或拼音，避免空格和中文，例如 `week03-soldering-01.jpg`
- 单张图片建议压到 1MB 以内，仓库更轻
- 视频不要直接放进来，上传到 B 站后在页面里放链接即可

目录结构示例：

```
assets/
├── about/          个人照片
├── cad/            建模截图
├── 3dprint/        打印成品
├── soldering/      焊接过程
├── embedded/       电路与代码
├── midterm/        中期项目
├── pcb/            PCB 图
└── final/          期末项目
```
