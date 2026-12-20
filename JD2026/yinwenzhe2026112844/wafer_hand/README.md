# WaferHand · 晶圆搬运机械臂（2026-12-19）

本目录是课程日志第 13 页 [13.html](../13.html) 与完整版日志 [full-log.html](../full-log.html) 对应的 WaferHand 项目附页，保存可以直接下载的成品文件与状态说明。

## 今天完成的内容

- 导入三块 STEP 零件排版文件：`plate1_stations.step`（6 件）、`plate2_ring_wheel_arm_small.step`（14 件）、`plate3_fork_riser_arm_large.step`（14 件），共 **34 件主零件**。
- 按孔、轴、槽、齿轮扇面、左右镜像和结构逻辑**重构装配关系**（原始 STEP 不含装配位姿和运动副）；输出整机渲染、爆炸视图、8 步装配流程、7 页装配手册、装配 GIF 和 34 件用途表。
- 生成 `test_pack_A1.3mf`：5 个测试对象（`station_half_L/R`、`arm_base_ring`、`test_base_coupon`、`test_gauge`），整体包络约 223 × 221 × 65 mm，面向 A1 的 256 × 256 mm 平台；仅几何/排布，待打印验证。
- 完成铲子前缘薄化三轮迭代：坡长 10 → 15 → 30 mm，坡角 18.3° → 12.4° → 6.3°，刃口 0.2 mm；底面保持 z = 0 平面。
- 原 `未命名.stl` 实含 14 个独立 body；只修改铲子一个，其余 13 个 body 逐三角面保留。完整装配 STL 仍为 14 个 body / 29,434 个三角面。

## 重要边界

- **没有实际打印**任何 WaferHand 零件，也没有用 `test_pack_A1.3mf` 得到打印结果或尺寸测量记录。
- **没有实物装配和运动验证**。装配是按零件特征重构的展示/教学方案，不是原始设计装配图；实际加工或运动仿真前需要核对实物公差、轴承/电机选型和运动干涉。
- **没有晶圆滑入/抬升/搬运实测**。0.2 mm 刃口与 6.3° 坡度只是当前 CAD 交付参数，不是经过接触力学或工艺验证的最优值。
- 三块 STEP 与 32 页参考报告、完整建模/渲染脚本没有复制进本仓库；本仓库只保存可直接查看/下载的成品。参考报告为 Team Wafer 的 *반도체웨이퍼이송로봇 (WaferTransferRobot)*。

## 文件

| 文件 | 说明 |
| --- | --- |
| [`files/wafer_transfer_robot_assembly_manual.pdf`](files/wafer_transfer_robot_assembly_manual.pdf) | 7 页装配手册（4.7 MB） |
| [`files/test_pack_A1.3mf`](files/test_pack_A1.3mf) | 5 个对象的 A1 测试包（18.5 KB） |
| [`files/未命名_铲子_薄边.stl`](files/未命名_铲子_薄边.stl) | 单独铲子：30 mm 缓坡 / 0.2 mm 刃口 |
| [`files/未命名_完整装配_薄边.stl`](files/未命名_完整装配_薄边.stl) | 原 14 个 body，仅铲子修改 |
| [`files/薄边效果预览.png`](files/薄边效果预览.png) | 坡度方案与剖面对比预览 |

工具链：Python 3.12、Open CASCADE / OCP 8.0.1、VTK/PyVista、Pillow、trimesh、manifold3d、Matplotlib。详细过程、尺寸表、三版迭代和验证边界见 [完整版日志](../full-log.html) 与 [课程页 13](../13.html)。
