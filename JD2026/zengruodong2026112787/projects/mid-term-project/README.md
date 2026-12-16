# AutoPet 自动喂食器（中期项目）

AutoPet 是一个面向宠物的自动喂食装置，结构件全部采用 FDM 3D 打印实现。本仓库为中期阶段成果，当前版本 **AutoPet V2 A1M**，在第二版结构基础上针对 Bambu Lab A1 mini 的成型尺寸做了适配，可直接导入 Bambu Studio 打印。

![AutoPet V2 A1M 实物图](AutoPetV2A1M.jpg)

## 项目文件

| 文件 | 说明 |
| --- | --- |
| `AutoPetV2A1M.3mf` | Bambu Studio 工程文件，含全部零件、7 个打印盘及完整切片参数 |
| `AutoPetV2A1M.jpg` | 打印实物照片（PETG 紫色件） |

## 打印参数

工程文件内已保存下列参数，用 Bambu Studio 打开即可直接切片。

| 项目 | 参数 |
| --- | --- |
| 打印机 | Bambu Lab A1 mini（0.4 mm 喷嘴） |
| 打印配置 | 0.20mm Standard @BBL A1M |
| 耗材 | Bambu PETG HF |
| 层高 | 0.2 mm（首层 0.2 mm） |
| 墙层 / 顶底 | 2 层墙，顶 5 层，底 3 层 |
| 填充 | 15% |
| 热床 | 纹理 PEI 板（Textured PEI Plate） |
| 支撑 | 按零件自动开启（Funnel、chute、Scale 等） |

## 零件清单

工程共 7 个打印盘，盘内零件分布如下：

| 打印盘 | 零件 |
| --- | --- |
| 盘 1 | Blades（扇叶） |
| 盘 2 | Coupler ×2（联轴器）、Side ×2（侧板）、Trigger（触发件）、Support（支撑件） |
| 盘 3 | Counterweight（配重）、Guide（导料件）、Cap（顶盖）、Cover（外罩） |
| 盘 4 | chute（出料槽）、Funnel（料斗）、BASIN（食盆） |
| 盘 5 | Foot 1、Foot 2（支脚） |
| 盘 6 | Housing（主体外壳）、Lid（上盖） |
| 盘 7 | Scale（刻度/称量件） |

## 使用说明

1. 用 Bambu Studio 打开 `AutoPetV2A1M.3mf`，7 个打印盘与切片参数会自动恢复。
2. 按盘 1 → 盘 7 顺序逐盘打印，耗材统一使用 PETG HF。
3. 打印完成后清理支撑，按零件名称对应装配（同名带数量后缀的零件为成对件）。

## 进展

- [x] V2 结构建模与打印验证（A1 mini 版本）
- [ ] 结构细节优化与装配文档补充
- [ ] 完整功能测试与演示材料
