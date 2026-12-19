# 小智（ESP32-S3）桌面机器人外壳 —— SolidWorks 模型

根据你提供的 4 张照片和实测尺寸（面包板组件 107.7 × 82.7 × 21.7、腔体喇叭 69.4 × 31.0 × 16.5、0.96" OLED、INMP441）构建的可 3D 打印外壳。
先用 CadQuery 参数化建模并导出 STEP/STL，再在 SolidWorks 2023 里导入、保存为原生 SLDPRT/SLDASM。

## 交付文件

| 路径 | 说明 |
| --- | --- |
| `solidworks\zhixi_enclosure.SLDASM` | SolidWorks 装配体（4 个零件，按原点对齐） |
| `solidworks\body.SLDPRT` | 主壳体（含全部安装柱、围框、开孔） |
| `solidworks\rear_cover.SLDPRT` | 后盖（4 颗 M3 螺丝 + 散热孔阵列） |
| `solidworks\screen_retainer.SLDPRT` | 屏幕压框（H 形，2 颗 M2.5 自攻螺丝） |
| `solidworks\speaker_retainer.SLDPRT` | 喇叭压条（2 颗 M3 自攻螺丝） |
| `build\*.step` / `build\*.stl` | 各零件及装配体的 STEP / STL（打印直接用 STL） |
| `build\preview_*.png` | 渲染预览：iso / back / open（去后盖露内部）/ section / front / top |
| `model.py` | 参数化建模源码（CadQuery） |
| `render_vtk.py` | 预览图渲染脚本 |
| `tools\` | 用 SolidWorks API 把 `build\*.step` 重新导入并生成 SLDPRT/SLDASM 的脚本 |

> 说明：`solidworks` 目录下的 SLDPRT 是由 STEP 导入后另存的“导入实体”，保留完整几何体但没有特征历史树；需要改尺寸时请修改 `model.py` 顶部参数后重新导出。`solidworks` 内的零件请与 SLDASM 一起整体移动/复制（装配体按同目录引用零件）。

## 外形与开孔

- 外形：**118 (X) × 96 (Y) × 62 (Z) mm**，壁厚 2.5 mm；外轮廓竖边圆角 R8、顶/底边 R2。
  坐标约定：X=左右，Y=前后（前脸 y=-48，后盖外表面 y=+48），Z=高度（0..62）。
- **前面**（y=-48）：OLED 窗口 24.5 × 13.5 mm（圆角 R2），中心 x=0、z=38；内侧有 27.5 × 28.0 mm 定位框。
- **顶面**：喇叭圆形沉台 Ø34 × 1 mm，其上 19 个 Ø3 六边形格栅孔（孔距 5 mm）；
  麦克风通孔 Ø3 + 外侧沉孔 Ø6 × 1 + 内侧凹圆 Ø16 × 0.8，位置 (x=-47, y=-20)。
- **右侧**（x=+59）：USB-C 通槽 26 × 10 mm（圆角 R2.5），中心 y=1.75、z=26.5，可露出两个 USB-C 口。
- **后盖**：4 颗 M3 螺丝固定（x=±52.5，z=6.5 / 55.5；盖板通孔 Ø3.4，沉孔 Ø6.2 × 2）；20 个 Ø3.2 散热孔（x=-42..42 步距 14，z=20/27/34/41）。

## 适配的模块（设计假设尺寸）

| 模块 | 尺寸（mm） | 安装方式 |
| --- | --- | --- |
| 0.96" OLED，4 针 | 27.3 × 27.8 × 约 2.9 | 前壁内侧定位框 + screen_retainer 压住，2 颗 M2.5 自攻（底孔 Ø2.1） |
| 腔体喇叭 | 69.4 × 31.0 × 16.5 | 顶内定位框 + speaker_retainer 压条（长 85，螺丝位 x=±39）压住，2 颗 M3 自攻（底孔 Ø2.6） |
| 面包板组件（含 ESP32-S3 开发板、麦克风、功放板等） | 107.7 × 82.7 × 21.7（最大高度含器件） | 底部左/前/后三面围壁 + 4 个 Ø7 支撑柱；底面 z=11.0，顶面最高 z=32.7；USB-C 端朝右侧开槽；可用双面胶固定 |
| INMP441 麦克风 | Ø14 | 顶面内侧 Ø16 凹圆定位，对齐 Ø3 麦克风孔 (x=-47, y=-20) |

> 面包板与喇叭尺寸为实测值；OLED 按常见 0.96 寸模块尺寸。若实际不同，改 `model.py` 顶部常量（`W/D/H`、`OLED_*`、`SPK_*`、`BB_*`、`MIC_*` 等）后重新生成即可。
> 面包板按“长边沿 X、宽边沿 Y、ESP32-S3 的 USB-C 端朝 +X”摆放；如果实物 USB-C 朝向不同，需要相应调整 `USB_SLOT_CZ`、开槽所在面或旋转面包板。

## 螺丝清单

- M2.5 自攻螺丝 × 2（屏幕压框，底孔 Ø2.1）
- M3 自攻螺丝 × 2（喇叭压条，底孔 Ø2.6）
- M3 自攻螺丝 × 4（后盖，底孔 Ø2.6）

均为“螺丝直接拧入塑料”的自攻设计。若改用热熔螺母或不同规格螺丝，请相应修改参数里的孔径。

## 装配顺序

1. OLED 模块玻璃朝前，放入前壁内侧定位框；
2. 从后侧装上 `screen_retainer`，2 颗 M2.5 拧紧；
3. 喇叭出声面朝上放入顶部定位框，装上 `speaker_retainer`，2 颗 M3 拧紧；
4. 面包板组件放在围框内、4 个支撑柱上（底面 z=11.0），USB-C 端对准右侧开槽；可用双面胶/海绵胶固定；
5. INMP441 放入顶内凹圆，对准麦克风孔；
6. 接好线后装上后盖，4 颗 M3 拧紧。

## 打印建议

- FDM：0.2 mm 层高，PETG / PLA 均可；壁厚 2.5 mm 已按打印设计。
- `body` 建议直立于底面（z=0）打印并开启支撑：屏幕定位框/螺丝柱、喇叭定位框/螺丝柱、顶部后盖角柱处需要少量支撑；切片后先预览一下支撑位置。
- 后盖、屏幕压框、喇叭压条平放打印即可。

## 重新生成（可选）

```powershell
# 1) 生成 STEP/STL（需要 cadquery，本机装在 workspace\cadlibs）
$env:PYTHONPATH = "C:\Users\10595\Documents\deepseek-harness\default-workspace\cadlibs"
$py = "C:\Users\10595\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe"
& $py -P zhixi-enclosure\model.py
& $py -P zhixi-enclosure\render_vtk.py

# 2) 用 SolidWorks 重新生成原生 SLDPRT/SLDASM（SolidWorks 2023 已安装）
powershell -NoProfile -ExecutionPolicy Bypass -File zhixi-enclosure\tools\sw_build_parts.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File zhixi-enclosure\tools\sw_build_asm.ps1
```

## 未包含 / 可扩展

- 电池、按键、导线、螺丝本身未建模（内部已留走线空间）；
- 照片中的黑色舵机未纳入（后续要做摆头/云台结构可以在此基础上增加）；
- 如做“小智”固件相关的屏幕/麦克风/功放板实际布局与假设不同，修改 `model.py` 参数即可。
