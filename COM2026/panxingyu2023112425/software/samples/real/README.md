# 真实照片放这里

把手机俯拍的纸张照片放进这个目录（不要改文件名里的顺序，脚本会按文件名排序）。建议：

1. `01-flat.jpg`：白纸黑字、桌面干净、基本竖直。
2. `02-skew.jpg`：明显拍歪、有透视。
3. `03-shadow.jpg`：左侧窗光、纸上有阴影。
4. `04-blocked.jpg`：纸张边缘被手/物体挡住一部分。

然后回到仓库根目录运行：

```powershell
python software/scan.py software/samples/real/ -o software/samples/real/output --pdf --debug
```

现在的 `software/samples/` 顶层只有合成测试图；这个目录是留给真实照片的。
