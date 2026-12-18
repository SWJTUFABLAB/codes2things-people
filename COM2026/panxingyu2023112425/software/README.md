# 折页 ScanFold · 扫描脚本

把手机俯拍到的纸张变回一张纸：找四角 → 透视拉正 → 白平衡 / 去阴影 / 提亮 → 300 dpi 输出 → 可选多页 PDF。

> 测试状态：**只跑了合成样张，还没有真实手机照片。** 合成输入/输出在 `software/samples/` 和 `software/tests/`。

## 安装

```powershell
python -m pip install -r software/requirements.txt
```

需要 Python 3.10+，依赖 `numpy`、`opencv-python-headless`、`Pillow`。

## 用法

```powershell
# 单张
python software/scan.py photo.jpg

# 单张，指定输出
python software/scan.py photo.jpg -o scanned/photo_scan.jpg

# 批量：目录里所有图片
python software/scan.py photos/ -o scanned/ --pdf --debug

# A5、200 dpi、灰度
python software/scan.py photo.jpg --preset a5 --dpi 200 --gray
```

参数：

| 参数 | 默认 | 说明 |
| --- | --- | --- |
| `input` | 必填 | 图片或图片目录 |
| `-o / --output` | 输入同级的 `scanned/` | 输出文件或目录 |
| `--preset` | `a4` | `a4` / `a5` / `b5` / `a3` |
| `--dpi` | `300` | 目标分辨率 |
| `--pdf` | 关 | 把所有输出合并为一个多页 PDF |
| `--gray` | 关 | 输出灰度扫描件 |
| `--debug` | 关 | 额外保存角点检测叠图 `*_debug.jpg` |

输入目录里按文件名排序处理；支持 `.jpg/.jpeg/.png/.webp/.bmp/.tif/.tiff`。

## 输出

- 单张：`<name>_scan.jpg`（A4 / 300 dpi 时为 2480×3508 px）。
- 批量 + `--pdf`：`<目录名>.pdf`。
- `--gray`：灰度输出。
- `--debug`：原始照片上叠加橙色四边形和四个角点编号。

## 处理流程

1. 用 Pillow 读取并应用 EXIF 旋转。
2. 在最长边不超过 1800 px 的缩小图上检测：
   - Canny 边缘 + 膨胀 + 最大凸四边形；
   - 失败时用亮、低饱和纸面分割；
   - 再失败时用 Otsu 二值；
   - 全失败时退回整张图，不中断批处理。
3. `getPerspectiveTransform` 映射到目标纸张比例。
4. 裁掉边缘 0.8% 再缩回（去掉检测落在纸边外的黑线）。
5. 灰世界白平衡。
6. LAB 的 L 通道：低分辨率闭运算估计纸面背景 → 归一化 → CLAHE → 轻 unsharp。
7. Pillow 保存 JPEG（quality 94、subsampling 0、DPI 元数据）或 PNG。
8. 多页 PDF 用 Pillow 的 `save_all` 合并。

## 测试

```powershell
# 生成 3 张合成样张
python software/tests/make_samples.py

# 跑全部测试，写入 results.json
python software/tests/run_tests.py
```

测试输入为脚本生成的“深色桌面 + A4 纸 + 透视 + 阴影”合成照片，不是手机实拍。已知四角保存在 `software/tests/synthetic_truth.json`，用来计算角点平均误差。

当前结果：

| 样例 | 四角 | 平均角点误差 | 白区 CV | 用时 |
| --- | --- | --- | --- | --- |
| 01-straight | 找到 | 3.18 px | 0.0273 | 2.25 s |
| 02-perspective | 找到 | 8.84 px | 0.0272 | 2.18 s |
| 03-shadow | 找到 | 3.44 px | 0.0290 | 2.18 s |

- 输入 1600×2200 px；输出 2480×3508 px。
- 白区 CV = 亮度 > 200 的像素标准差 / 均值，越小越均匀。
- 3 张全部找到四角；最大平均角点误差 8.84 px。
- 不代表真实照片的表现。

## 真实照片测试（待做）

把手机俯拍照片放进 `software/samples/real/`，然后：

```powershell
python software/scan.py software/samples/real/ -o software/samples/real/output --pdf --debug
```

建议至少拍：

1. 白纸黑字、桌面干净、基本竖直；
2. 明显拍歪、有透视；
3. 左侧有窗光、纸上有阴影；
4. 纸张边缘被手/物体挡住一部分。

真实测试后，把结果补进 `software/tests/results.json` 和网站期末页。

## 已知限制

- 检测依赖纸张与背景的对比。纸和桌面颜色接近、边缘被手挡住、强反光时可能找不到四角。
- 找不到四角时按整图处理，不会崩溃，但结果会按目标纸张比例拉伸。
- 默认只输出竖向 A4；如果页面在照片里横向放置，需要先旋转输入或扩展脚本。
- 没有做镜头畸变校正、OCR、自动方向识别、装订阴影去除。
- 没有 GUI；它是命令行工具。网站里附了使用示例，但没有打包成可下载 app。

## 文件

- `scan.py`：主脚本。
- `requirements.txt`：依赖。
- `samples/`：合成输入 / 输出 / PDF。
- `tests/make_samples.py`：生成合成样张。
- `tests/run_tests.py`：跑测试并写 `results.json`。
- `tests/synthetic_truth.json`：已知四角。
- `tests/results.json`：测试结果。
