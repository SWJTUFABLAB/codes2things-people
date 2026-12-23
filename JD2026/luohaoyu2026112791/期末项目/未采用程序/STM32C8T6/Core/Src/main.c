/*
 * main.c - 晶圆划片机【简化 XY 版】主程序（STM32F103C8T6）
 *
 * 硬件：STM32F103C8T6 最小系统板（Blue Pill）
 * 范围：只做 X、Y 两轴；Z 固定、手动上料、无 θ、无烘干。
 * 能力边界：42 步进只带动 X/Y 平台（不是切割主轴）；本版演示两轴轨迹，
 *           最推荐固定高度夹记号笔在纸上画方框。不要对外称“能切晶圆”。
 *
 * 串口：USART1(PA9/PA10, 115200) + USB CDC 虚拟串口，两路命令完全一致。
 * 时钟：HSE 8 MHz → 72 MHz（USB 48 MHz）；无晶振时退回 HSI → 64 MHz。
 */

#include "main.h"
#include "config.h"
#include "delay.h"
#include "console.h"
#include "stepper.h"
#include "axis.h"
#include "peripherals.h"
#include "square.h"
#include "serial_cmd.h"
#include "usb_device.h"

// ============================================================================
// 全局对象
// ============================================================================
static Stepper_t s_stepperX;
static Stepper_t s_stepperY;

// 若某轴方向与期望相反，把最后的 dirPolarity 改成 0
static Axis_t s_axisX;
static Axis_t s_axisY;

static uint8_t s_hseOk = 0U;

// ============================================================================
// 内部函数
// ============================================================================
static void MX_GPIO_Init(void);

// ============================================================================
// 系统时钟
// ============================================================================
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    // 首选 HSE 8 MHz → PLL ×9 = 72 MHz，USB = 48 MHz
    osc.OscillatorType  = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState        = RCC_HSE_ON;
    osc.HSEPredivValue  = RCC_HSE_PREDIV_DIV1;
    osc.PLL.PLLState    = RCC_PLL_ON;
    osc.PLL.PLLSource   = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL      = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&osc) == HAL_OK) {
        RCC_PeriphCLKInitTypeDef periph = {0};

        periph.PeriphClockSelection = RCC_PERIPHCLK_USB;
        periph.UsbClockSelection    = RCC_USBCLKSOURCE_PLL_DIV1_5;
        if (HAL_RCCEx_PeriphCLKConfig(&periph) != HAL_OK) {
            Error_Handler();
        }
        s_hseOk = 1U;
    } else {
        // 无 8 MHz 晶振：HSI/2 ×16 = 64 MHz，USB CDC 不可用
        osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
        osc.HSIState       = RCC_HSI_ON;
        osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
        osc.PLL.PLLState   = RCC_PLL_ON;
        osc.PLL.PLLSource  = RCC_PLLSOURCE_HSI_DIV2;
        osc.PLL.PLLMUL     = RCC_PLL_MUL16;
        if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
            Error_Handler();
        }
        s_hseOk = 0U;
    }

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                       | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

// ============================================================================
// GPIO 初始化（全部引脚集中在 config.h）
// ============================================================================
static void gpioOutput(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState level, uint32_t speed)
{
    GPIO_InitTypeDef gpio = {0};

    HAL_GPIO_WritePin(port, pin, level);
    gpio.Pin   = pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = speed;
    HAL_GPIO_Init(port, &gpio);
}

static void gpioInputPullup(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.Pin  = pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(port, &gpio);
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    // 步进 STEP / DIR（默认低电平 / 正方向），EN 默认高（驱动器关闭）
    gpioOutput(X_STEP_PORT, X_STEP_PIN, GPIO_PIN_RESET, GPIO_SPEED_FREQ_HIGH);
    gpioOutput(X_DIR_PORT,  X_DIR_PIN,  GPIO_PIN_SET,   GPIO_SPEED_FREQ_HIGH);
    gpioOutput(Y_STEP_PORT, Y_STEP_PIN, GPIO_PIN_RESET, GPIO_SPEED_FREQ_HIGH);
    gpioOutput(Y_DIR_PORT,  Y_DIR_PIN,  GPIO_PIN_SET,   GPIO_SPEED_FREQ_HIGH);
    gpioOutput(EN_PORT,     EN_PIN,     GPIO_PIN_SET,   GPIO_SPEED_FREQ_HIGH);

    // 限位开关（上拉，压到读 LOW）
    gpioInputPullup(X_HOME_PORT, X_HOME_PIN);
    gpioInputPullup(Y_HOME_PORT, Y_HOME_PIN);

    // 状态 LED：默认熄灭
#if (LED_ACTIVE_LOW)
    gpioOutput(LED_PORT, LED_PIN, GPIO_PIN_SET, GPIO_SPEED_FREQ_LOW);
#else
    gpioOutput(LED_PORT, LED_PIN, GPIO_PIN_RESET, GPIO_SPEED_FREQ_LOW);
#endif
}

// ============================================================================
// setup
// ============================================================================
int main(void)
{
    uint32_t t0;

    HAL_Init();
    SystemClock_Config();
    DelayUs_Init();

    MX_GPIO_Init();

    // 1. 控制台（USART1）+ USB CDC
    Console_Init();
    MX_USB_DEVICE_Init();

    // 等 USB 枚举完成，避免开机横幅在枚举前丢失（最多 1.5 s）
    t0 = HAL_GetTick();
    while (!USB_IsConfigured() && (HAL_GetTick() - t0) < 1500U) {
        HAL_Delay(10U);
    }

    // 2. 使能步进驱动器
    Stepper_EnableAll(1U);

    // 3. 两轴初始化 + 回零方向
    Stepper_Init(&s_stepperX, X_STEP_PORT, X_STEP_PIN, X_DIR_PORT, X_DIR_PIN);
    Stepper_Init(&s_stepperY, Y_STEP_PORT, Y_STEP_PIN, Y_DIR_PORT, Y_DIR_PIN);
    Axis_Init(&s_axisX, AXIS_X, &s_stepperX, X_HOME_PORT, X_HOME_PIN, (uint8_t)X_DIR_POLARITY);
    Axis_Init(&s_axisY, AXIS_Y, &s_stepperY, Y_HOME_PORT, Y_HOME_PIN, (uint8_t)Y_DIR_POLARITY);
    Axis_SetHomeDirection(&s_axisX, HOME_DIR_X);
    Axis_SetHomeDirection(&s_axisY, HOME_DIR_Y);

    // 4. 外设默认关闭
    Periph_Init();

    // 5. 方框模块
    Square_Init();

    // 6. 开机横幅
    Console_Puts("\r\n");
    SerialCmd_Init();
    Console_Printf("[OK] 固件 %s  HCLK=%lu Hz\r\n", FW_VERSION,
                   (unsigned long)SystemCoreClock);
    Console_Printf("[OK] 运动换算: %d 步/mm\r\n", (int)STEPS_PER_MM_LINEAR);
    Console_Printf("[%s] USB CDC %s\r\n", USB_IsConfigured() ? "OK" : "!!",
                   USB_IsConfigured() ? "已连接" :
                   (s_hseOk ? "未枚举（检查数据线/驱动）" : "不可用（缺 8 MHz 晶振）"));

    // 7. 开机自检
    Console_Puts("\r\n--- 开机自检 ---\r\n");
    Console_Printf("X限位=%u  Y限位=%u\r\n",
                   (unsigned)Axis_IsLimitPressed(&s_axisX),
                   (unsigned)Axis_IsLimitPressed(&s_axisY));
    Console_Puts("----------------\r\n");
    Console_Puts("就绪。建议先 JOG 空跑确认方向，再 SQUARE 画方框\r\n\r\n");

    // ========================================================================
    // loop
    // ========================================================================
    for (;;) {
        SerialCmd_Poll(&s_axisX, &s_axisY);

        // 状态 LED 心跳（500 ms）
        {
            static uint32_t lastBlink = 0;
            static uint8_t ledOn = 0U;
            if ((HAL_GetTick() - lastBlink) > 500U) {
                lastBlink = HAL_GetTick();
                ledOn = ledOn ? 0U : 1U;
                Periph_SetLed(ledOn);
            }
        }

        // 急停：锁死外设与步进，LED 常亮（只执行一次，避免刷屏）
        if (g_estopFlag) {
            static uint8_t estopHandled = 0U;
            if (!estopHandled) {
                estopHandled = 1U;
                Periph_AllOff();
                Stepper_EnableAll(0U);
            }
            Periph_SetLed(1U);
            HAL_Delay(10U);
            continue;
        }

        HAL_Delay(1U);
    }
}

// ============================================================================
// 错误处理
// ============================================================================
void Error_Handler(void)
{
    __disable_irq();
    for (;;) {
    }
}
