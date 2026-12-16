/*
 * 程序名称：ESP32 LEDC硬件PWM舵机控制（无库版本）
 * 功能描述：使用LEDC外设直接生成标准舵机PWM信号，控制0°-180°往复运动
 * 硬件平台：ESP32系列（ESP32/ESP32-S2/ESP32-S3/ESP32-C3等）
 * 驱动方式：LEDC高速LEDPWM模式，硬件生成，不占用CPU
 * 
 * 与Servo库的对比：
 *   - 优点：更精确时序，更低CPU占用，可配置更多参数
 *   - 缺点：需手动计算占空比，代码复杂度较高
 */

// ==================== 硬件配置常量 ====================

// LEDC定时器分辨率：12位
// 含义：PWM占空比精细度为2^12=4096级（0-4095）
// 选择依据：12位是LEDC支持的标准分辨率，平衡精度与频率范围
// 注意：分辨率越高，可实现的最高频率越低（受硬件限制）
#define LEDC_TIMER_12_BIT  12

// LEDC基础频率：50Hz
// 含义：PWM周期 = 1/50 = 20ms，符合标准舵机控制周期
// 标准舵机要求：50Hz（20ms周期），部分数字舵机支持60-333Hz
// 警告：频率过高（>100Hz）会导致模拟舵机发热甚至损坏
#define LEDC_BASE_FREQ     50

// 舵机信号引脚：GPIO5
// 注意：ESP32几乎所有GPIO都支持LEDC，但需避开Strapping引脚（GPIO0/2/12等上电配置引脚）
// 建议：GPIO4、5、18、19等通用引脚
#define SERVO_PIN          5   // 原名LED_PIN，改为SERVO_PIN更准确

// ==================== 舵机参数常量 ====================

// 标准舵机脉宽范围（单位：毫秒ms）
#define SERVO_MIN_PULSE    0.5   // 0°位置脉宽（部分舵机为0.3-1.0ms）
#define SERVO_MAX_PULSE    2.5   // 180°位置脉宽（部分舵机为2.0-2.7ms）
#define SERVO_PERIOD_MS    20.0  // PWM周期20ms（与50Hz对应）

// 占空比计算常量（基于12位分辨率4096级）
// 公式：duty = 4096 * 脉宽(ms) / 周期(ms)
// 预计算避免运行时浮点运算：
#define DUTY_0_DEG    (int)(4096.0 * SERVO_MIN_PULSE / SERVO_PERIOD_MS)   // = 102
#define DUTY_180_DEG  (int)(4096.0 * SERVO_MAX_PULSE / SERVO_PERIOD_MS)   // = 512

// ==================== 初始化函数 ====================

void setup() {
  // 初始化串口（调试用，可选但建议保留）
  Serial.begin(115200);
  delay(1000);  // 等待串口稳定
  
  Serial.println("========================================");
  Serial.println("ESP32 LEDC 舵机控制程序");
  Serial.println("========================================");
  Serial.printf("分辨率: %d位 (0-%d)\n", LEDC_TIMER_12_BIT, (1<<LEDC_TIMER_12_BIT)-1);
  Serial.printf("PWM频率: %dHz (周期%.1fms)\n", LEDC_BASE_FREQ, SERVO_PERIOD_MS);
  Serial.printf("0°占空比: %d, 180°占空比: %d\n", DUTY_0_DEG, DUTY_180_DEG);
  Serial.println("----------------------------------------");
  
  // 配置LEDC并绑定到舵机引脚
  // 函数原型：ledcAttach(pin, freq, resolution)
  //   pin:        GPIO引脚号
  //   freq:       PWM频率（Hz）
  //   resolution: 分辨率（位）
  // 
  // 内部机制：
  //   1. 自动选择空闲LEDC通道（ESP32有16个独立通道）
  //   2. 配置时钟分频器，生成目标频率
  //   3. 设置定时器分辨率和计数模式
  //   4. 建立GPIO与LEDC通道的映射关系
  ledcAttach(SERVO_PIN, LEDC_BASE_FREQ, LEDC_TIMER_12_BIT);
  
  Serial.printf("LEDC已绑定到 GPIO%d\n", SERVO_PIN);
  Serial.println("开始舵机摆动测试...");
  Serial.println("========================================\n");
}

// ==================== 主循环函数 ====================

void loop() {
  
  // -------------------- 位置1：0°（最小角度）--------------------
  
  // 计算0°位置对应的占空比值
  // 原理：0.5ms高电平 / 20ms周期 = 2.5%占空比
  // 12位分辨率下：4096 * 2.5% = 102.4 → 取整102
  int duty0 = DUTY_0_DEG;  // 使用预计算常量，避免浮点运算
  
  // 输出PWM波形到舵机引脚
  // 函数原型：ledcWrite(pin, duty)
  //   duty范围：0 到 (2^resolution - 1)，即0-4095
  ledcWrite(SERVO_PIN, duty0);
  
  // 调试输出（可选，实际运行时注释掉以提高效率）
  Serial.printf("[0°] 脉宽:%.1fms 占空比:%d/4096\n", SERVO_MIN_PULSE, duty0);
  
  // 延时1000毫秒，等待舵机物理到达位置
  // 注意：舵机转动速度约0.1-0.2s/60°，180°全行程约0.3-0.6s
  // 1000ms远大于机械运动时间，确保到位
  delay(1000);
  
  // -------------------- 位置2：180°（最大角度）--------------------
  
  // 计算180°位置对应的占空比值
  // 原理：2.5ms高电平 / 20ms周期 = 12.5%占空比
  // 12位分辨率下：4096 * 12.5% = 512
  int duty180 = DUTY_180_DEG;
  
  // 输出PWM波形
  ledcWrite(SERVO_PIN, duty180);
  
  Serial.printf("[180°] 脉宽:%.1fms 占空比:%d/4096\n", SERVO_MAX_PULSE, duty180);
  
  // 同样延时等待到位
  delay(1000);
  
  // 循环重复：0° → 180° → 0° → 180°...
  // 效果：舵机往复摆动，模拟扫描或摇头动作
  
} // loop结束，自动跳回开头

// ==================== 扩展功能参考（注释掉的代码）====================

/*
// 平滑运动函数：从当前角度渐变到目标角度
void servoMoveSmooth(int startDuty, int endDuty, int stepDelay) {
  int step = (endDuty > startDuty) ? 1 : -1;
  for(int duty = startDuty; duty != endDuty; duty += step) {
    ledcWrite(SERVO_PIN, duty);
    delay(stepDelay);  // 每步延时，控制速度
  }
}

// 角度到占空比的通用转换函数
int angleToDuty(float angle) {
  // 将0-180°映射到0.5-2.5ms脉宽
  float pulseMs = SERVO_MIN_PULSE + (angle / 180.0) * (SERVO_MAX_PULSE - SERVO_MIN_PULSE);
  return (int)(4096.0 * pulseMs / SERVO_PERIOD_MS);
}
*/