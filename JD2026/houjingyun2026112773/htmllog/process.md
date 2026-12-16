# 声控灯 · 制作过程

> 从一句"想做个声控灯"到能用的整机，前后六周。下面按实际顺序记录，包括返工。

---

## 一、方案确定

### 目标

对着一盏不联网的灯说中文唤醒词，灯亮 / 灯灭。不依赖云端，不依赖手机。

### 关键选型

| 部件 | 选的 | 为什么 |
|---|---|---|
| 主控 | ESP32-S3（N16R8） | 双核 240MHz，自带 I2S，16MB Flash + 8MB PSRAM 够放模型 |
| 麦克风 | INMP441 | 数字 I2S 输出，省掉运放 + ADC 那一套模拟前端，底噪低 |
| 功放 | MAX98357A | I2S 输入，内置 DAC，直接推 8Ω 喇叭 |
| 灯 | WS2812B 灯带 | 单线控制，能调颜色和亮度 |
| 执行 | SG90 舵机 | 机械按压墙上的翘板开关 |

### 放弃的方案

- **模拟麦克风 + LM358**：要调偏置、要滤波，噪声难压，放弃。
- **现成离线语音模块**：唤醒词固定，改不了"牢大"这种词。
- **继电器控制市电**：要碰 220V，不安全，改成舵机按压开关。

---

## 二、唤醒词模型

### 三个词

`牢大` / `我想你了` / `坠机`

### 为什么是三个模型

microWakeWord 一个模型只认一个词。一开始想"一个模型认三个词"，查了框架源码才确认不支持，改成训练三个独立模型，固件里轮流推理。

### 流程

```
edge-tts 合成语音（多音色、多语速）
    ↓
audiomentations 增强（加噪、混响、变速、变调）
    ↓
提取 40 维 microfrontend 特征（1.5 秒窗，步长 10ms）
    ↓
MixedNet 训练（TF 2.21 + CUDA）
    ↓
int8 量化，导出 .tflite
```

### 关键参数

| 项 | 值 |
|---|---|
| 输入 | 40 维特征，1.5 秒窗 |
| 模型 | MixedNet，4 个 mixconv 块，通道 64 |
| 参数量 | 26,049（可训练 25,537） |
| Batch | 64 |
| 采样比 | 正样本 : 语音负样本 : 噪声 = 1 : 10 : 5 |
| 输出 | 62 KB int8 tflite |
| 触发 | 阈值 0.9，滑窗 5 帧 |

### 训练环境

WSL Ubuntu 24.04 + RTX 5070（Blackwell，sm_120）。
TensorFlow 2.21 官方轮子只到 CUDA 12.5，靠 pip 装的 CUDA 12.9 库 + PTX JIT 跑起来的。

---

## 三、电路设计

### 原理图分六块

```
① 电源入口    J8 → SS54（防反接）→ 5V
② 主控        ESP32-S3 两排 2×22
③ 麦克风      INMP441，2×3
④ 功放        MAX98357A，1×7
⑤ 电平转换    74AHCT125 + 330Ω
⑥ 对外接口    灯带 ×2、舵机、电源
```

### 为什么要有 74AHCT125

WS2812B 的数据脚要求高电平 ≥ 0.7×VDD = 3.5V，而 ESP32 的 GPIO 只有 3.3V。
直连时灯带能亮，但颜色会错、末端闪烁。用 74AHCT125 把 3.3V 抬到 5V，输出串 330Ω 抑制振铃。

### 为什么是 9 个电容

| 电容 | 位置 | 作用 |
|---|---|---|
| C1 1000µF | 电源入口 | 吸收灯带满亮的浪涌 |
| C9 1000µF | 舵机入口 | 堵转时的瞬时电流 |
| C2 100µF + C5 100nF | 功放 VIN | 功放是脉冲负载 |
| C3 100µF + C8 100nF | 内灯带 | 入口去耦 |
| C4 100nF | 麦克风 VDD | 电源干净，底噪低 |
| C6 100nF | 74AHCT125 的 VCC | 高速逻辑去耦 |
| C7 100nF | 外灯带 | 入口去耦 |

原则：**电解管低频、瓷片管高频，都必须贴着负载**。100nF 离芯片超过 5cm 就等于没装。

### 四层板

| 层 | 用途 |
|---|---|
| 顶层 | 信号 + 器件 |
| 内层 1 | **GND 整片** |
| 内层 2 | **5V 整片** |
| 底层 | 信号 |

用四层的原因：4A 电流靠 2mm 走线在 78×78 的板子上根本排不开，改成内层整片铜，载流和压降一次解决；顺便 GND 完整，麦克风底噪也低。

### 天线净空

ESP32-S3 模块的天线在右端，净空区 **x 66.5~89.7、y 4~38**：
不铺铜、不走线、不放器件，**四层都要挖**，而且一直挖到板边——留 1mm 的铜条没有意义，还容易翘。

---

## 四、PCB 布线

### 规则

| 项 | 值 |
|---|---|
| 线宽 | 最小 0.15 / 默认 0.25 |
| 间距 | 0.15（嘉立创最小 0.127） |
| 铺铜/内电层 | 0.254 |
| 板框 | 0.3 |
| 过孔 | 外径 0.6 / 内径 0.3 |

### 关键走线

- **DC5V（J8→D1）**：1.5mm，4A 全走这一段。
- **3V3**：0.4mm。
- **5V**：不用粗线——内层 2 是整片 5V 平面，顶层细线只负责"焊盘到平面"。

### 天线区再确认

导出 Gerber 后用脚本检查了四层铜在净空区内的图元数量，都是 0。

---

## 五、结构设计

### 外形

115 × 110 × 42 mm，壁厚 2.5，PETG。
选这个尺寸是因为 78×78 的板子放进 80×80 的外壳只剩 1mm，装配必崩。

### 舵机怎么按开关

墙面是 86 型翘板开关，盒子贴在开关**右侧**。

算了一下：盒子左壁到翘板中心 43mm，SG90 摇臂只有 15mm，**够不到**。
解决办法：外壳左侧做一个 **45×10 的避让凹口**，套住面板的右半部分，摇臂只剩 15mm 距离。

意外收获：按压力会通过凹口底壁传到面板上，**不靠 3M 胶承受**，比原来"盒子罩住面板"的方案稳得多。

### 灯带

- 外灯带 25 颗，绕外壳一周，贴在外周的 10×3 槽里。
- 内灯带 14 颗，分两段（7+7）串联，贴在透光窗内侧。

---

## 六、焊接

### 顺序

```
① D1 SS54（唯一的贴片）
② R1 R2
③ C4~C8 瓷片
④ U1 直焊（不用 IC 座）
⑤ C1 C9（1000µF）、C2 C3（100µF）
⑥ 模块：ESP32 / 麦克风 / 功放
⑦ 外接线：灯带、舵机、电源
```

### 电源口

买不到 5.08 间距的接线端子，改成 **2.54 排针 + 焊线**：
排针插进 J8 焊好，20AWG 线搭接焊在针上，热缩管套住，底部打热熔胶。

---

## 七、联调

### 上电顺序

```
① 不插模块，测 5V–GND 不短路
② 接 5V，测电压
③ 插开发板，测 3.3V
④ 插麦克风、功放，再测 3.3V
⑤ 最后接灯带、舵机
```

### 亮度

满白 39 颗 = 2.34A，加 ESP32、功放、舵机峰值约 3.6A。
电源选 5V/5A，固件里把灯带限制在 60% 亮度，长期运行不烫。

---

## 八、代码调试

> 板子焊完只是"能通电"，真正吃时间的是固件。
> 环境：ESP-IDF v5.4.1 + C++，三个 TFLM 唤醒/命令模型 + esp-sr 的 AFE 与 MultiNet。
> 代码问题单独记在《问题与解决》第六部分，这里按阶段写过程。

### 1. 先把声音采进来

I2S 按 32bit 槽、双声道读，INMP441 是 24bit 左对齐在 32bit 里，所以：

```c
mono[i] = (int16_t)(raw[i * 2] >> 16);   // 只取左声道，右移 16 位
```

第一版完全没声音：只读了单声道，还把 24bit 数据当 16bit 用，取出来全是噪声。
改完后串口 rms 从 `0.000` 变成 `0.02~0.60`，才算真正"听到"。

调试手段是加一条心跳日志，`audio_task` 每 2 秒打一行：

```
state=0 rms=0.021 level=0.05 wake=0 drop=0
```

`rms` 看有没有信号，`drop` 看有没有丢帧，`wake` 看 AFE 的 WakeNet 状态——后面所有排障都从这一行开始。

### 2. 唤醒链路搭起来

数据流最后定成这样：

```
I2S → mono ──┬─→ AFE.feed（原始数据，给 VAD / WakeNet / MultiNet）
             └─→ ×5 增益副本 → kws_feed（TFLM 微模型）
                          └→ 队列 → woxn / zj 两个独立 task
```

两个关键点：

- **AFE 的输出不能拿去喂 TFLM**。AFE 输出经过 VAD 门控，静音段整帧是 0，喂进 microfrontend 后特征全零，模型概率一直是 0。所以 AFE 吃原始数据，唤醒模型也吃原始数据的副本。
- **特征前端必须和训练一致**：30ms 窗、10ms 步长、40 维 mel、PCAN、log 压缩，量化公式 `feature*256/666-128` 转 int8，输入形状 `[1,3,40]`。

触发判定不是"单帧过阈值就响"，而是**连续 5 帧概率之和 > 阈值×5**，用窗口压误报。

### 3. 上电第一次唤不醒

联调时发现一个很规律的现象：断电重启后第一声"牢大"基本没反应，第二声就好。

查下来是上电冷静期：照抄 ESPHome 的 `s_ignore_windows = -100`，每帧约 30ms，等于要连续 3 秒低概率才允许命中。而模型加载完到开始采音正好就在这 3 秒里，人这时候喊，概率高反而让冷静帧凑不齐，命中被一直压着。

改成 `-10`（约 0.3 秒）后，上电第一声就能唤醒。

### 4. 三个模型怎么并行

一个模型只认一个词，所以 `kws / kws_woxn / kws_zj` 是三套完全独立的实例：各自的 frontend、interpreter、arena、资源变量。

一开始三路都在 `audio_task` 里串行推理，结果 woxn 在 PSRAM 上推理慢，把 i2s 读缓冲读空，前端特征窗口错位，唤醒率直接掉一半。

改成职责分离：

- `audio_task` 只负责采集 + 喂 kws（保证唤醒实时），把副本丢进两个队列；
- `woxn_task` / `zj_task` 各自消费队列，队列满就丢帧（这两个词允许丢帧，唤醒不允许）。

改完后唤醒实时性恢复，三路互不拖累。

### 5. 命令词与状态机

开灯/关灯交给 AFE 自带的 MultiNet7（中文）。板子上没有 G2P，命令词必须写成空格分隔的拼音：

```
kai deng / da kai deng        → 开灯
guan deng / guan bi deng      → 关灯
```

平台的 `command_id` 不可靠（实测对不上），最后改成看识别结果字符串里有没有 `guan` 来判断关灯。

状态机：

```
ST_IDLE ──唤醒──→ ST_WAKE（播 audio1）──→ ST_LISTEN（等命令 8 秒）
   ↑                                            │
   └── ST_COOLDOWN ←── ST_EXEC（播 audio2/3 或 part1/part2，同时转舵机）
```

- 唤醒瞬间调 `disable_wakenet()`，回到待机再 `enable_wakenet()`，否则提示音和回声会二次唤醒。
- 等待命令期间超时无命令就直接收尾（灯灭），不留在监听态空耗。

### 6. 灯带与"唤醒常亮"

需求是：唤醒时内外灯带都亮，听命令的这段时间一直亮，超时没有命令就关。

实现上把"亮不亮"和"亮法"拆成两个变量：

- `g_led_on`：总开关；
- `g_led_mode`：0=随电平律动，1=呼吸，2=常亮。

唤醒时置 `g_led_on=1; g_led_mode=2`，律动任务就不会把灯又压暗；`ST_EXEC` 结束才置 0。

外灯带一开始不亮，是引脚宏写错（写成 14），对照接线图 v7 的 J3-17 改成 **GPIO47** 才正常。

### 7. 舵机与音量

- 舵机封装成 `servo_set_angle(deg)`，内部做 ±90 限幅，防止角度超出行程顶到机械限位堵转发热。
- 角度需求前后改了七八版（0/45/135 → ±45 → ±60 → ±35 → ±30 → ±40 → ±35）。其中"开灯到关灯转 240°"在 SG90 上做不到——总行程只有约 180°，这不是软件能解决的，只能换 270°/360° 舵机或加传动。
- 提示音音量用 `PROMPT_GAIN` 对 WAV 样本做浮点缩放 + 限幅，从 100% 一路往下调到 10%~20% 才不刺耳。

### 8. 排障套路（后来固定成四步）

1. **有没有信号**：看 `rms`、`drop`，确认麦克风通路上有电平。
2. **模型认不认**：每 500ms 打一次 `max / recent`，喊的时候看概率有没有起来。
3. **交叉验证**：同一段音频同时喂两个模型。实测 2 米处"牢大"概率 0.00，而"坠机"能到 0.96~0.98，说明信号没问题，是这个模型本身远场弱。
4. **确认烧的是新固件**：比对 `voice_lamp.bin` 和源文件的时间戳，不能只看"Build complete"。

### 9. 调试阶段的时间分布

| 阶段 | 约耗时 | 主要卡点 |
|---|---|---|
| 采音通路 | 2 天 | 24bit 对齐、只读单声道 |
| 唤醒联调 | 5 天 | AFE 输出喂错、上电冷静期 |
| 三模型并行 | 3 天 | woxn 阻塞采集 |
| 命令词 | 2 天 | 拼音命令、置信度、误触发 |
| 灯带 / 舵机 / 音量 | 4 天 | 引脚宏、限幅、需求反复 |
| 误触发收敛 | 3 天 | "开灯/关灯"被抢成"坠机" |

---

## 九、时间线

| 周 | 做的事 |
|---|---|
| 1 | 选题、选型、画框图 |
| 2 | 训练三个唤醒词模型 |
| 3 | 原理图、第一版 PCB |
| 4 | 改板、打样、Gerber 检查 |
| 5 | 结构建模、3D 打印、装配 |
| 6 | 焊接、联调、整机测试 |

---

## 十、附：核心源代码

> 完整工程在 `voice_lamp_idf/`，下面是各模块的关键代码，按"能看懂数据怎么流动"来摘，省略了错误处理和日志。

### 1. 工程结构

| 文件 | 作用 |
|---|---|
| `main/app_main.cpp` | 引脚与流程参数、I2S 收发、AFE/MultiNet、状态机、舵机、灯带 |
| `main/kws.cpp` / `kws.h` | 「牢大」唤醒：TFLM 前端特征 + 滑窗判定 |
| `main/kws_woxn.cpp` / `kws_woxn.h` | 「我想你了」识别 |
| `main/kws_zj.cpp` / `kws_zj.h` | 「坠机」识别 |
| `laoda_model.h` 等 | int8 量化后的 `.tflite`，转成 C 数组编进固件 |
| `data/` | audio1/2/3、part1/2 提示音，打成 SPIFFS 镜像 |

### 2. 引脚与流程参数

```c
#define PIN_MIC_SCK      4
#define PIN_MIC_WS       5
#define PIN_MIC_SD       6
#define PIN_AMP_BCLK     15
#define PIN_AMP_LRC      16
#define PIN_AMP_DIN      17
#define PIN_STRIP_OUT    21      /* 外灯带：J3-18 */
#define PIN_STRIP_BOX    47      /* 内灯带：J3-17，不是 GPIO14 */
#define PIN_SERVO        18

#define LEDS_OUT         25
#define LEDS_BOX         14

#define CMD_TIMEOUT_MS       8000    /* 等命令时间 */
#define EXEC_PROMPT_MAX_MS   25000   /* 看门狗：part1 长约 19.4s */
#define COOLDOWN_MS          800

#define SERVO_ON_DEG         -35
#define SERVO_OFF_DEG         35
#define SERVO_EMO_DEG          0
#define PROMPT_GAIN          0.10f   /* 提示音音量 10% */
```

### 3. 采音与三路推理（`audio_task`）

```c
int chunk = s_afe->get_feed_chunksize(s_afe_data);

for (;;) {
    size_t bytes = 0;
    if (i2s_channel_read(s_rx, raw, (size_t)chunk * 2 * sizeof(int32_t),
                         &bytes, pdMS_TO_TICKS(200)) != ESP_OK) {
        continue;
    }
    int frames = (int)(bytes / (2 * sizeof(int32_t)));

    /* INMP441：24bit 左对齐在 32bit 槽里，取左声道右移 16 位 */
    for (int i = 0; i < chunk; i++) {
        mono[i] = (i < frames) ? (int16_t)(raw[i * 2] >> 16) : 0;
    }

    /* AFE 吃原始数据（VAD / WakeNet / MultiNet 都靠它） */
    s_afe->feed(s_afe_data, mono);
    afe_fetch_result_t *res = s_afe->fetch_with_delay(s_afe_data, portMAX_DELAY);
    if (!res || res->ret_value == ESP_FAIL || res->data_size <= 0) continue;

    /* 唤醒模型吃"放大后的副本"，硬限幅防削顶溢出 */
    for (int i = 0; i < frames; i++) {
        int32_t v = (int32_t)mono[i] * 5;
        if (v >  32767) v =  32767;
        if (v < -32768) v = -32768;
        mono[i] = (int16_t)v;
    }

    bool woke = kws_feed(mono, (size_t)frames);   /* 只有这一路是实时的 */
    xQueueSend(s_woxn_q, mono, 0);                /* 队列满就丢，绝不阻塞采集 */
    xQueueSend(s_zj_q,   mono, 0);
    ...
}
```

### 4. 唤醒判定（`kws_push_feature`）

```c
#define KWS_PROB_WINDOW   5
#define KWS_PROB_CUTOFF   95      /* 5 帧均值 > 0.37 才命中 */

static bool kws_push_feature(const int8_t *feat)
{
    memcpy(s_input + KWS_FEATURE_SIZE * s_step, feat, KWS_FEATURE_SIZE);
    if (++s_step < s_stride) return false;   /* 凑满 3 帧推理一次 */
    s_step = 0;

    if (s_interp->Invoke() != kTfLiteOk) return false;
    uint8_t prob = s_interp->output(0)->data.uint8[0];

    s_probs[s_prob_idx] = prob;
    s_prob_idx = (s_prob_idx + 1) % KWS_PROB_WINDOW;

    uint32_t sum = 0;
    for (int i = 0; i < KWS_PROB_WINDOW; i++) sum += s_probs[i];

    /* 冷静期：连续足够多低概率帧后才允许命中 */
    if (prob < KWS_PROB_CUTOFF && s_ignore_windows < 0) s_ignore_windows++;

    if (s_ignore_windows >= 0 && sum > (uint32_t)(KWS_PROB_CUTOFF * KWS_PROB_WINDOW)) {
        memset(s_probs, 0, sizeof(s_probs));
        s_ignore_windows = -10;   /* 命中后冷静 0.3s */
        return true;
    }
    return false;
}
```

特征前端参数（必须与训练一致）：

```c
s_frontend_config.window.size_ms      = 30;
s_frontend_config.window.step_size_ms = 10;
s_frontend_config.filterbank.num_channels = 40;
s_frontend_config.pcan_gain_control.enable_pcan = 1;
s_frontend_config.pcan_gain_control.strength    = 0.95f;
s_frontend_config.pcan_gain_control.offset      = 80.0f;
s_frontend_config.log_scale.enable_log  = 1;
s_frontend_config.log_scale.scale_shift = 6;

/* 量化成 int8：ESPHome 的 (feature * 256) / 666 - 128 */
int32_t v = ((int32_t)out.values[i] * 256 + 333) / 666;
feats[i] = clamp_i8(v - 128);
```

### 5. 命令词注册（`sr_init`）

```c
afe_config_t *cfg = afe_config_init("M", models, AFE_TYPE_SR, AFE_MODE_LOW_COST);
cfg->aec_init      = false;      /* 单麦无回采，AEC 开不了 */
cfg->wakenet_init  = true;
cfg->wakenet_model_name = wn_name;

s_mn      = esp_mn_handle_from_name(mn_name);
s_mn_data = s_mn->create(mn_name, 6000);   /* 第二个参数是超时 ms */

esp_mn_commands_alloc(s_mn, s_mn_data);
esp_mn_commands_clear();
/* 板上没有中文 G2P，命令词必须是空格分隔的拼音 */
esp_mn_commands_add(CMD_ID_ON,  "kai deng");
esp_mn_commands_add(CMD_ID_ON,  "da kai deng");
esp_mn_commands_add(CMD_ID_OFF, "guan deng");
esp_mn_commands_add(CMD_ID_OFF, "guan bi deng");
esp_mn_commands_update();
```

识别结果的裁决（`command_id` 不可靠，改看拼音）：

```c
bool is_off = (strstr(r->string, "guan") != NULL);
s_mn_cmd = is_off ? CMD_ID_OFF : CMD_ID_ON;
```

### 6. 状态机（`state_task`）

```c
switch (g_state) {
case ST_IDLE:
    if (xEventGroupWaitBits(s_evt, EVT_WAKE, pdTRUE, pdFALSE,
                            pdMS_TO_TICKS(20)) & EVT_WAKE) {
        s_mn_cmd = 0; s_woxn_hit = false; s_zj_hit = false;
        g_led_mode = 2;                        /* 唤醒+监听：内外灯带常亮 */
        s_afe->disable_wakenet(s_afe_data);    /* 播提示音期间不再重复唤醒 */
        g_led_on = 1;
        play_prompt(AUDIO1);
        g_state = ST_WAKE;
    }
    break;

case ST_WAKE:
    if (s_prompt_done >= s_prompt_seq || now - t_enter > WAKE_PROMPT_MAX_MS) {
        s_mn->clean(s_mn_data);
        woxn_listen_start();
        zj_listen_start();
        t_deadline = now + CMD_TIMEOUT_MS;
        g_state = ST_LISTEN;
    }
    break;

case ST_LISTEN: {
    int cmd = 0;
    if (s_mn_cmd) { cmd = s_mn_cmd; s_mn_cmd = 0; }
    else if (now - t_listen_start > 600) {          /* 给 MultiNet 600ms 先手 */
        if (s_woxn_hit)     { s_woxn_hit = false; cmd = CMD_ID_MISS; }
        else if (s_zj_hit)  { s_zj_hit = false; cmd = CMD_ID_CRASH; }
    }
    if (cmd == CMD_ID_ON) {
        play_prompt(AUDIO2); servo_set_angle(SERVO_ON_DEG);
        g_state = ST_EXEC;
    } else if (cmd == CMD_ID_OFF) {
        play_prompt(AUDIO3); servo_set_angle(SERVO_OFF_DEG);
        g_state = ST_EXEC;
    } else if (now > t_deadline) {
        g_state = ST_EXEC;                          /* 超时无命令：直接收尾关灯 */
    }
    break;
}

case ST_EXEC:
    if (s_prompt_done >= s_prompt_seq || now - t_enter > EXEC_PROMPT_MAX_MS) {
        g_led_on = 0; g_led_mode = 0;
        g_state = ST_COOLDOWN;
    }
    break;

case ST_COOLDOWN:
    if (now - t_enter > COOLDOWN_MS) {
        g_level = 0.0f;
        s_afe->enable_wakenet(s_afe_data);
        g_state = ST_IDLE;
    }
    break;
}
```

### 7. 舵机

```c
static void servo_set_angle(int deg)
{
    /* 中心 0° = 1.5ms；-90°~+90° 对应 0.5~2.5ms */
    if (deg < -90) deg = -90;
    if (deg >  90) deg =  90;

    int32_t pulse = 1500 + (int32_t)deg * 2000 / 180;
    if (pulse < 500)  pulse = 500;
    if (pulse > 2500) pulse = 2500;

    uint32_t duty = (uint32_t)pulse * (1u << 14) / 20000;   /* 50Hz / 20ms / 14bit */
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
```

### 8. 灯带任务

```c
static void led_task(void *arg)
{
    for (;;) {
        if (!g_led_on) {
            led_strip_clear(s_strip_out);
            led_strip_clear(s_strip_box);
        } else if (g_led_mode == 1) {                    /* 呼吸：我想你了 */
            float t = (float)(esp_timer_get_time() % 2400000) / 2400000.0f;
            float c = 0.5f - 0.5f * cosf(2.0f * 3.14159265f * t);
            float bright = 0.12f + 0.88f * c;
            paint_out_breathe(s_strip_out, LEDS_OUT, bright);
            paint_box_white(s_strip_box, LEDS_BOX, bright);
        } else if (g_led_mode == 2) {                    /* 唤醒/监听常亮 */
            float bright = 0.75f;                        /* 固定亮度，不跟电平 */
            paint_out_breathe(s_strip_out, LEDS_OUT, bright);
            paint_box_white(s_strip_box, LEDS_BOX, bright);
        } else {                                         /* 待机：随电平点亮颗数 */
            float raw = g_level * (float)LEDS_OUT;
            if (raw > lit_out + 0.5f) lit_out++;         /* 滞回，防边界抖动 */
            else if (raw < lit_out - 0.5f) lit_out--;
            paint_out_level(s_strip_out, LEDS_OUT, lit_out,
                            0.45f + 0.55f * g_level);
            paint_box_white(s_strip_box, LEDS_BOX, 0.45f + 0.55f * g_level);
        }
        led_strip_refresh(s_strip_out);
        led_strip_refresh(s_strip_box);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
```

### 9. 启动顺序（`app_main`）

```c
s_evt      = xEventGroupCreate();
s_prompt_q = xQueueCreate(4, sizeof(prompt_msg_t));

storage_mount();       /* SPIFFS：提示音 */
i2s_mic_init();
i2s_amp_init();
play_tone(1000, 1200); /* 上电先嘀一声，区分"功放坏"和"文件坏" */

servo_init();
servo_set_angle(0);
strip_create(PIN_STRIP_OUT, LEDS_OUT, &s_strip_out);
strip_create(PIN_STRIP_BOX, LEDS_BOX, &s_strip_box);

sr_init();             /* AFE + WakeNet + MultiNet */
kws_init();            /* 牢大 */
woxn_init();           /* 我想你了 */
zj_init();             /* 坠机 */

s_woxn_q = xQueueCreate(4, (size_t)chunk * sizeof(int16_t));
s_zj_q   = xQueueCreate(4, (size_t)chunk * sizeof(int16_t));

xTaskCreate(prompt_task, "prompt", 6144, NULL, 5, NULL);
xTaskCreate(led_task,    "led",    4096, NULL, 4, NULL);
xTaskCreate(audio_task,  "audio",  8192, NULL, 6, NULL);   /* 实时，最高 */
xTaskCreate(woxn_task,   "woxn",   6144, NULL, 4, NULL);
xTaskCreate(zj_task,     "zj",     6144, NULL, 4, NULL);
xTaskCreate(state_task,  "state",  4096, NULL, 5, NULL);
```
