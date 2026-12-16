# AGENTS.md - CodeBuddy 开发指引

## 项目是什么

便携小机器人（桌宠）：**整机电池供电**，低功耗待机，判断"主人是不是在跟它说话"才响应。
详细背景读 [docs/项目总览.md](docs/项目总览.md)。

## 当前阶段

**第三期：整机语音交互 / 交付收口**（2026-12-09 更新，以代码实证为准）。
第一期（电脑端 G1/G2）与第二期硬件里程碑已全部落地：

- **H1/H2/H3/H4/H5 全通**：四合一固件 `firmware/pan_tilt_cam/pan_tilt_cam.ino`
  （相机画面流 + 云台 + INMP441 音频推流 TCP 8080 + 电池监测 + ArduinoOTA）；
  `pan_tilt_voice.ino` 独立语音固件保留作参考
- **PC 语音链路闭环**：收流 → webrtcvad 分段 → Silero 二次确认（`silero_gate.py`）→
  声纹门禁（CAM++）→ SenseVoice ASR → 动作词（`/voicecmd` 端点驱动云台）→ LLM → TTS，
  可视化控制台 `firmware/pan_tilt_voice/pc_console.py`
- **状态机落地**：①idle/③listen/⑤dialog 显式状态层 + E4/E8/E11 超时出边 +
  E9 声纹拒 + E7 正脸门禁（`src/judge.py`，facegate 开关）；①②下沉 ESP32 待 H7-L5
- **OTA**：`firmware/pan_tilt_cam/OTA_upgrade_firmware.bat` WiFi 烧录（USB 仅救援）
- **Weblog**：`html/index.html` + `html/posts.json`，`serve.py` 本地预览/保存，Gitee Pages 发布
- **H7-L4 已关单（2026-12-11）**：电池整机 `_l4_monitor.py` 20 轮 PASS，
  20/20 抓拍成功、pan 30/150 真动、`drop` 4437→6764 未清零；上一轮 FAIL 由运动中线束松动触发
- **待办（硬件依赖）**：MAX98357A 新模块到货后替换（旧模块 DIN-GAIN 0Ω 定论）、
  声纹标定实测（src/voice_calib.py）、H7-L5/L6；杜邦线仍是演示态，长期使用需补焊/压接
- **动作词约束**：`--servo-cmd` 默认禁用；演示时可显式开启（start_console.ps1 的 `-ServoCmd` 开关）

工程细节与排障历史见 [docs/硬件台账.md](docs/硬件台账.md)。
硬件规格、Arduino 设置、引脚方案见 [docs/硬件规格.md](docs/硬件规格.md)。
仍然不写手机 App（后端按可替换设计，见供电方案第 6 节）。

## 工作目录约定

- `src/` — Python 原型代码
- `firmware/` — ESP32 的 Arduino 工程（一个子目录一个工程，目录名须与 .ino 同名）
- `docs/` — 项目文档，**中文命名**，当前扁平不分子目录（见下方「文档约定」）
- `models/` — 预训练模型文件（不提交 git）
- `data/` — 录音、截图等测试数据（不提交 git）

## 技术栈

- Python 3.10+
- opencv-python + mediapipe（人脸朝向）
- sherpa-onnx（声纹识别，预训练模型）
- sounddevice / soundfile（录音）
- ESP32 固件：Arduino（核心 3.3.12，Board=ESP32S3 Dev Module，PSRAM=OPI PSRAM）

## 优先级

1. H4 双模态串联（当前）：`src/dual_modal.py`，ESP32 摄像头 + 电脑麦克风 → mediapipe + sherpa-onnx 判定
2. H7 电源 L1~L3（电池到货即可，**可提前到 10-14 前**）：电池带主控 + 电流实测 + GPIO1 电压监测
3. H3 INMP441 I2S 采声（10-14 焊排针后，引脚避开摄像头占用的 GPIO 4~18）
4. H5 云台机构与驱动（10-14 后）：SG90 ×2，pan=GPIO40 / tilt=GPIO41，`firmware/pan_tilt`
5. H7 电源 L4（依赖 H5）：加舵机后的稳定性验证
6. H6 主动感知行为（依赖 H5）：扫视 / 跟随 / 反馈，参数见 `docs/主动感知方案.md`
7. H7 电源 L5~L6（依赖 H3）：低功耗唤醒 + 续航 ≥24 小时实测

## 用户偏好

- 代码简洁实用，不要过度抽象
- 每个模块能独立跑通再串，不要一次写一大坨
- 报错直接说原因，不要绕

## 文档索引

| 文档 | 用途 |
|------|------|
| [docs/开发目标.md](docs/开发目标.md) | 开发目标协定、验收标准、里程碑 |
| [docs/环境搭建.md](docs/环境搭建.md) | 环境搭建、模型下载、踩坑记录 |
| [docs/项目总览.md](docs/项目总览.md) | 项目定位、硬件、五级状态机 |
| [docs/状态机设计.md](docs/状态机设计.md) | 原始草稿与推迟项处置 |
| [docs/硬件规格.md](docs/硬件规格.md) | 硬件规格、Arduino 设置、GPIO 分配总表、踩坑记录 |
| [docs/供电与低功耗方案.md](docs/供电与低功耗方案.md) | 电池供电架构、续航估算、低功耗分级、电压监测、分层验收 |
| [docs/主动感知方案.md](docs/主动感知方案.md) | 主动感知方案：双轴云台机构、行为定义、引脚与供电 |
| [docs/硬件采购清单.md](docs/硬件采购清单.md) | 舵机 / 支架 / 电池与电源模块 / 电容选型与预算 |
| [docs/交接说明.md](docs/交接说明.md) | 跨会话交接，新会话先读它 |

## 文档约定

- **命名**：`docs/` 下统一用**中文文件名**，不加序号前缀（阅读顺序看上面的文档索引表）
- **结构**：当前**扁平、不分子目录**。依据席克定律（多一层目录就多一次决策）
  与"识别优于回忆"（自解释的文件名比先分类再查找更轻松）
- **分目录阈值**：`docs/` 下文档**超过 12 个**时再分子目录，届时按模块分组，且**只分一层**
- **例外**：根目录 `AGENTS.md` 保持英文——工具约定的文件名，改名可能影响识别
- **内链**：文档互相引用用相对路径 `./XXX.md`；新增或改名文档后，
  用搜索旧文件名的方式检查残留链接

## 环境注意

base 是 Python3.13，mediapipe 没有对应 wheel。必须用 conda 环境 `deskpet`（Python3.12）：
`conda activate deskpet` 后再跑 `src/` 下的脚本。
