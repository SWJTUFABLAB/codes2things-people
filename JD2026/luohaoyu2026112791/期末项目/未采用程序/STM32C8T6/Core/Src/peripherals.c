/*
 * peripherals.c - 外设控制实现（简化 XY 版）
 * 水泵：PB12 继电器（低有效）；B3040M：TIM1_CH1(PA8) PWM + PB13 方向。
 */

#include "peripherals.h"
#include "console.h"
#include "main.h"

TIM_HandleTypeDef htim1;

static uint8_t s_pumpOn = 0U;
static uint8_t s_spindleOn = 0U;
static uint8_t s_bldDuty = 0U;
static uint8_t s_bldInit = 0U;

static void bldWrite(uint8_t duty)
{
    // 占空比 0-255 映射到 CCR 0-1000（ARR=999）
    uint32_t ccr = ((uint32_t)duty * (htim1.Init.Period + 1U)) / 256U;
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, ccr);
}

static uint8_t pwmClockMHz(void)
{
    // TIM1 挂在 APB2 上，APB2 分频不为 1 时定时器时钟 ×2
    uint32_t pclk2 = HAL_RCC_GetPCLK2Freq();
    uint32_t timClk = (pclk2 == HAL_RCC_GetHCLKFreq()) ? pclk2 : (pclk2 * 2U);
    return (uint8_t)(timClk / 1000000U);
}

void Periph_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_ClockConfigTypeDef clk = {0};
    TIM_MasterConfigTypeDef master = {0};
    TIM_OC_InitTypeDef oc = {0};

    // 水泵继电器：默认关
    HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN,
                      PUMP_ACTIVE_LOW ? GPIO_PIN_SET : GPIO_PIN_RESET);
    gpio.Pin   = PUMP_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(PUMP_PORT, &gpio);

    // B3040M 方向
    HAL_GPIO_WritePin(BLDC_DIR_PORT, BLDC_DIR_PIN,
                      BLDC_DIR_FORWARD ? GPIO_PIN_SET : GPIO_PIN_RESET);
    gpio.Pin = BLDC_DIR_PIN;
    HAL_GPIO_Init(BLDC_DIR_PORT, &gpio);

#if (BLDC_BRAKE_ENABLED)
    HAL_GPIO_WritePin(BLDC_BRAKE_PORT, BLDC_BRAKE_PIN, GPIO_PIN_RESET);
    gpio.Pin = BLDC_BRAKE_PIN;
    HAL_GPIO_Init(BLDC_BRAKE_PORT, &gpio);
#endif

    // TIM1 CH1 PWM：计数器 1 MHz，ARR=999 → 1 kHz，占空比按 0-255 给
    htim1.Instance               = TIM1;
    htim1.Init.Prescaler         = (uint32_t)pwmClockMHz() - 1U;
    htim1.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim1.Init.Period            = (1000000U / BLDC_PWM_FREQ_HZ) - 1U;
    htim1.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0U;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) {
        Error_Handler();
    }

    clk.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim1, &clk) != HAL_OK) {
        Error_Handler();
    }

    master.MasterOutputTrigger = TIM_TRGO_RESET;
    master.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &master) != HAL_OK) {
        Error_Handler();
    }

    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0U;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    if (HAL_TIM_PWM_ConfigChannel(&htim1, &oc, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
    bldWrite(0U);
    s_bldInit = 1U;
}

static void spindleSetDuty(uint8_t duty)
{
    if (!s_bldInit) {
        return;
    }
    s_bldDuty = duty;
    bldWrite(duty);
    s_spindleOn = (duty > 0U) ? 1U : 0U;
}

void Periph_SpindleSetDuty(uint8_t duty)
{
    spindleSetDuty(duty);
}

uint8_t Periph_SpindleDuty(void)
{
    return s_bldDuty;
}

void Periph_SpindleEnable(void)
{
    if (!s_bldInit) {
        Console_Puts("[PERIPH] B3040M PWM 未初始化\r\n");
        return;
    }
    if (s_bldDuty == 0U) {
        spindleSetDuty((uint8_t)BLDC_DUTY_START);
    }
    s_spindleOn = 1U;
    Console_Printf("[PERIPH] B3040M 起转 duty=%u\r\n", (unsigned)s_bldDuty);
}

void Periph_SpindleDisable(void)
{
    spindleSetDuty(0U);
    Console_Puts("[PERIPH] B3040M 停转\r\n");
}

void Periph_SpindleSetDir(uint8_t forward)
{
    HAL_GPIO_WritePin(BLDC_DIR_PORT, BLDC_DIR_PIN,
                      forward ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

uint8_t Periph_IsSpindleOn(void)
{
    return s_spindleOn;
}

void Periph_PumpOn(void)
{
    HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN,
                      PUMP_ACTIVE_LOW ? GPIO_PIN_RESET : GPIO_PIN_SET);
    s_pumpOn = 1U;
    Console_Puts("[PERIPH] 水泵 ON\r\n");
}

void Periph_PumpOff(void)
{
    HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN,
                      PUMP_ACTIVE_LOW ? GPIO_PIN_SET : GPIO_PIN_RESET);
    s_pumpOn = 0U;
    Console_Puts("[PERIPH] 水泵 OFF\r\n");
}

uint8_t Periph_IsPumpOn(void)
{
    return s_pumpOn;
}

void Periph_AllOff(void)
{
    Periph_PumpOff();
    Periph_SpindleDisable();
}

void Periph_SetLed(uint8_t on)
{
#if (LED_ACTIVE_LOW)
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, on ? GPIO_PIN_RESET : GPIO_PIN_SET);
#else
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
#endif
}
