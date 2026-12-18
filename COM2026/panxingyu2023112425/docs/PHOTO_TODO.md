# 待补素材清单

网站现在按“数字样机 + 合成测试”交付，但中期的两张实拍和焊接练习的两张实拍已经补入。下面这些素材补上后，页面就能从“部分真实”继续升级。

## 中期项目（测谎仪）

### 已补入

- `assets/img/midterm/midterm-01.jpg`：白色盒盖正面，TRUTH / LIE 凹刻字与两个灯孔。
- `assets/img/midterm/midterm-02.jpg`：盒盖与从后方露出的面包板、红/绿跳线。
- 这两张照片记录的是盒盖和面包板；灯、按钮、控制部分没有全部装回。
- `assets/img/course/soldering-01.jpg` / `soldering-02.jpg`：焊接练习，已放到 `05.html`。

### 还缺

1. 一张完整装配照片：灯、按钮、控制部分同时入镜。
2. 一张桌面使用照片（如果方便）。
3. 一段 10–30 秒视频：两个人一问一按，灯亮。
4. 如有：接线图 / 程序片段 / 设计文件截图。

补入后，把 `assets/img/midterm/` 里的文件名保持或替换，并更新 `midterm.html` 与 `07.html` 的图片引用和说明文字。

## 期末项目（折页 ScanFold）

### 真实手机扫描照片

放进 `software/samples/real/`：

1. `01-flat.jpg`：白纸黑字、桌面干净、基本竖直。
2. `02-skew.jpg`：明显拍歪、有透视。
3. `03-shadow.jpg`：左侧窗光、纸上有阴影。
4. `04-blocked.jpg`：纸张边缘被手或物体挡住一部分。

然后运行：

```powershell
python software/scan.py software/samples/real/ -o software/samples/real/output --pdf --debug
```

把结果补进：

- `software/tests/results.json`（或新增 `real_results.json`）
- 网站 `final.html` 的测试表
- `software/README.md` 的测试结果

### 实物打印（如果之后能打印）

- 14 个件分开打印后的平铺照片；
- 夹体夹在桌边的照片（15 / 30 / 40 mm 桌板各一张最佳）；
- 夹体 + 底座 + 立柱 + 横臂 + 手机桥的装配照片；
- 手机放在支架上、下方放 A4 纸的使用照片；
- 如果有：悬臂加载后的下垂照片 / 数据。

打印后请先做三件事：

1. 检查 0.3 mm 间隙是否需要微调（铰链、套筒、侧轨）。
2. 试夹 15 / 30 / 40 mm 桌板。
3. 用自己的手机确认主摄 1× 能否完整覆盖 A4。

### 用户测试

找 3 个每天需要拍纸的同学，记录：

- 他们第一次把手机放上去时卡在哪；
- 他们会不会把纸放歪；
- 他们想不想把支架一直留在桌上；
- 他们最想加的如果不是补光，会是什么。

## 网站里哪些地方明确写了“未完成”

- 首页状态条；
- 首页“三个诚实的标记”；
- `final.html` 顶部状态、`#unfinished` 段；
- `04.html` 的“数字检查与真实打印之间”；
- `summary.html` 的“还没做好的”；
- `software/README.md` 和 `hardware/README.md` 的顶部状态。

补完素材后，请把这些文字一起改掉，而不是只换图片。
