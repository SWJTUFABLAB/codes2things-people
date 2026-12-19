/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* ESC pulse width limits, in microseconds. */
#define ESC_MIN_US      1000U
#define ESC_TEST_US     1300U

/* ---- flight controller (angle mode, X frame) ---- */
#define FLIGHT_ROLL_KP    5.0f
#define FLIGHT_ROLL_KD    0.30f
#define FLIGHT_PITCH_KP   5.0f
#define FLIGHT_PITCH_KD   0.30f
#define FLIGHT_YAW_KP     2.0f
#define FLIGHT_YAW_KD     0.05f
#define FLIGHT_PID_LIMIT  150.0f
#define FLIGHT_ROLL_SIGN  1.0f
#define FLIGHT_PITCH_SIGN 1.0f
#define FLIGHT_YAW_SIGN   1.0f
#define FLIGHT_SP_STEP    5.0f
#define FLIGHT_YAW_STEP   20.0f
#define FLIGHT_SP_DECAY   0.995f
#define FLIGHT_SP_LIMIT   25.0f
#define FLIGHT_YAW_LIMIT  60.0f
   /* single-motor test pulse */
#define ESC_MAX_US      1800U
/* Potentiometer (PA2) below this raw ADC value = motor stopped. */
#define ESC_POT_DEAD    150U
/* Fine adjustment of ESC 2 only, in microseconds: + makes it start
   a little earlier, - a little later. 0 = identical to ESC 1.  */
#define ESC2_TRIM_US   0
#define ESC3_TRIM_US   0
#define ESC4_TRIM_US   0
static const int16_t esc_trim[4] = {0, ESC2_TRIM_US, ESC3_TRIM_US, ESC4_TRIM_US};
/* Set ESC_CALIBRATE to 1 and reflash ONLY to re-learn the throttle range:
   keep the board running, power the ESC, wait for the tone groups, then
   set it back to 0 and reflash. */
#define ESC_CALIBRATE   0
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* ------------------------------------------------------------------
 * MPU-9250 / MPU-6500 on software I2C
 *   PB6 = SCL, PB7 = SDA (open-drain, pull-ups on the module to 3.3 V)
 *   I2C address 0x68 (AD0 low).  WHO_AM_I: 0x71 = 9250, 0x70 = 6500
 * ------------------------------------------------------------------ */
#define MPU_ADDR_DEFAULT      0x68U
static uint8_t mpu_addr = MPU_ADDR_DEFAULT;
#define MPU_REG_SMPLRT_DIV    0x19U
#define MPU_REG_CONFIG        0x1AU
#define MPU_REG_GYRO_CONFIG   0x1BU
#define MPU_REG_ACCEL_CONFIG  0x1CU
#define MPU_REG_ACCEL_XOUT_H  0x3BU
#define MPU_REG_PWR_MGMT_1    0x6BU
#define MPU_REG_WHO_AM_I      0x75U

static void I2C_Delay(void)
{
  for (volatile uint8_t i = 0; i < 12; i++) { __NOP(); }
}

static void I2C_SCL(uint8_t level)
{
  if (level) { GPIOB->BSRR = GPIO_PIN_6; } else { GPIOB->BRR = GPIO_PIN_6; }
}

static void I2C_SDA(uint8_t level)
{
  if (level) { GPIOB->BSRR = GPIO_PIN_7; } else { GPIOB->BRR = GPIO_PIN_7; }
}

static uint8_t I2C_SDA_Read(void)
{
  return (GPIOB->IDR & GPIO_PIN_7) ? 1U : 0U;
}

static void I2C_Init(void)
{
  __HAL_RCC_GPIOB_CLK_ENABLE();
  /* PB6 / PB7: open-drain output, 50 MHz (CNF=01, MODE=11) */
  GPIOB->CRL &= ~((0xFU << 24) | (0xFU << 28));
  GPIOB->CRL |=  ((0x7U << 24) | (0x7U << 28));
  I2C_SDA(1);
  I2C_SCL(1);
}

static void I2C_Start(void)
{
  I2C_SDA(1); I2C_SCL(1); I2C_Delay();
  I2C_SDA(0); I2C_Delay();
  I2C_SCL(0); I2C_Delay();
}

static void I2C_Stop(void)
{
  I2C_SDA(0); I2C_Delay();
  I2C_SCL(1); I2C_Delay();
  I2C_SDA(1); I2C_Delay();
}

static uint8_t I2C_WriteByte(uint8_t b)
{
  uint8_t i;
  uint8_t ack;
  for (i = 0; i < 8U; i++)
  {
    I2C_SDA((b & 0x80U) ? 1U : 0U);
    b = (uint8_t)(b << 1);
    I2C_Delay();
    I2C_SCL(1); I2C_Delay();
    I2C_SCL(0); I2C_Delay();
  }
  I2C_SDA(1); I2C_Delay();
  I2C_SCL(1); I2C_Delay();
  ack = (I2C_SDA_Read() == 0U) ? 1U : 0U;
  I2C_SCL(0); I2C_Delay();
  return ack;
}

static uint8_t I2C_ReadByte(uint8_t send_ack)
{
  uint8_t b = 0;
  uint8_t i;
  I2C_SDA(1);
  for (i = 0; i < 8U; i++)
  {
    I2C_SCL(1); I2C_Delay();
    b = (uint8_t)((b << 1) | I2C_SDA_Read());
    I2C_SCL(0); I2C_Delay();
  }
  I2C_SDA(send_ack ? 0U : 1U);
  I2C_Delay();
  I2C_SCL(1); I2C_Delay();
  I2C_SCL(0); I2C_Delay();
  I2C_SDA(1);
  return b;
}

static uint8_t MPU_Write(uint8_t reg, uint8_t val)
{
  I2C_Start();
  if (!I2C_WriteByte((uint8_t)(mpu_addr << 1))) { I2C_Stop(); return 0U; }
  I2C_WriteByte(reg);
  I2C_WriteByte(val);
  I2C_Stop();
  return 1U;
}

static uint8_t MPU_ReadBurst(uint8_t reg, uint8_t *buf, uint8_t n)
{
  uint8_t i;
  I2C_Start();
  if (!I2C_WriteByte((uint8_t)(mpu_addr << 1))) { I2C_Stop(); return 0U; }
  I2C_WriteByte(reg);
  I2C_Start();
  if (!I2C_WriteByte((uint8_t)((mpu_addr << 1) | 1U))) { I2C_Stop(); return 0U; }
  for (i = 0; i < n; i++)
  {
    buf[i] = I2C_ReadByte((uint8_t)(i + 1U < n));
  }
  I2C_Stop();
  return 1U;
}

static uint8_t mpu_who = 0U;
static float mpu_roll = 0.0f;
static float mpu_pitch = 0.0f;
static float mpu_gx = 0.0f;
static float mpu_gy = 0.0f;
static float mpu_gz = 0.0f;
static uint8_t flight_mode = 0U;
static float flight_roll_sp = 0.0f;
static float flight_pitch_sp = 0.0f;
static float flight_yaw_sp = 0.0f;

static uint8_t MPU_Init(void)
{
  uint8_t i;
  I2C_Init();
  mpu_who = 0U;
  /* try AD0 = low (0x68) then AD0 = high (0x69) */
  for (i = 0U; i < 2U; i++)
  {
    mpu_addr = (i == 0U) ? 0x68U : 0x69U;
    mpu_who = 0U;
    if (MPU_ReadBurst(MPU_REG_WHO_AM_I, &mpu_who, 1U) &&
        ((mpu_who == 0x70U) || (mpu_who == 0x71U)))
    {
      break;
    }
    mpu_who = 0U;
  }
  if (mpu_who == 0U) { return 0U; }

  MPU_Write(MPU_REG_PWR_MGMT_1, 0x80U);   /* device reset */
  HAL_Delay(100);
  MPU_Write(MPU_REG_PWR_MGMT_1, 0x01U);   /* wake, clock from PLL */
  HAL_Delay(10);
  MPU_Write(MPU_REG_SMPLRT_DIV, 0x04U);   /* 1 kHz / 5 = 200 Hz */
  MPU_Write(MPU_REG_CONFIG, 0x04U);       /* DLPF 20 Hz */
  MPU_Write(MPU_REG_GYRO_CONFIG, 0x08U);  /* +-500 deg/s  */
  MPU_Write(MPU_REG_ACCEL_CONFIG, 0x08U); /* +-4 g        */
  return mpu_who;
}

static void MPU_Update(float dt)
{
  uint8_t b[14];
  int16_t ax, ay, az, gx, gy, gz;
  float axf, ayf, azf, roll_acc, pitch_acc, gxf, gyf, gzf, alpha;

  if (!MPU_ReadBurst(MPU_REG_ACCEL_XOUT_H, b, 14U)) { return; }

  ax = (int16_t)(((uint16_t)b[0] << 8) | b[1]);
  ay = (int16_t)(((uint16_t)b[2] << 8) | b[3]);
  az = (int16_t)(((uint16_t)b[4] << 8) | b[5]);
  gx = (int16_t)(((uint16_t)b[8] << 8) | b[9]);
  gy = (int16_t)(((uint16_t)b[10] << 8) | b[11]);
  gz = (int16_t)(((uint16_t)b[12] << 8) | b[13]);

  axf = (float)ax / 8192.0f;    /* +-4 g  -> 8192 LSB/g */
  ayf = (float)ay / 8192.0f;
  azf = (float)az / 8192.0f;
  gxf = (float)gx / 65.5f;      /* +-500 dps -> 65.5 LSB/(deg/s) */
  gyf = (float)gy / 65.5f;
  gzf = (float)gz / 65.5f;

  mpu_gx = 0.8f * mpu_gx + 0.2f * gxf;
  mpu_gy = 0.8f * mpu_gy + 0.2f * gyf;
  mpu_gz = 0.8f * mpu_gz + 0.2f * gzf;

  roll_acc = atan2f(ayf, azf) * 57.29578f;
  pitch_acc = atan2f(-axf, sqrtf(ayf * ayf + azf * azf)) * 57.29578f;

  alpha = 1.0f - (dt / 0.5f);
  if (alpha < 0.8f) { alpha = 0.8f; }
  if (alpha > 0.999f) { alpha = 0.999f; }
  mpu_roll = alpha * (mpu_roll + gxf * dt) + (1.0f - alpha) * roll_acc;
  mpu_pitch = alpha * (mpu_pitch + gyf * dt) + (1.0f - alpha) * pitch_acc;
}


static void Flight_Mix(uint16_t thr_us, uint16_t out[4])
{
  float err_r, err_p, err_y;
  float r_out, p_out, y_out;
  int32_t m[4];
  uint8_t i;

  if (thr_us <= (uint16_t)(ESC_MIN_US + 5U))
  {
    for (i = 0U; i < 4U; i++) { out[i] = ESC_MIN_US; }
    return;
  }

  err_r = flight_roll_sp - mpu_roll;
  err_p = flight_pitch_sp - mpu_pitch;
  err_y = flight_yaw_sp - mpu_gz;

  r_out = FLIGHT_ROLL_SIGN * (FLIGHT_ROLL_KP * err_r - FLIGHT_ROLL_KD * mpu_gx);
  p_out = FLIGHT_PITCH_SIGN * (FLIGHT_PITCH_KP * err_p - FLIGHT_PITCH_KD * mpu_gy);
  y_out = FLIGHT_YAW_SIGN * (FLIGHT_YAW_KP * err_y - FLIGHT_YAW_KD * mpu_gz);

  if (r_out > FLIGHT_PID_LIMIT) { r_out = FLIGHT_PID_LIMIT; }
  if (r_out < -FLIGHT_PID_LIMIT) { r_out = -FLIGHT_PID_LIMIT; }
  if (p_out > FLIGHT_PID_LIMIT) { p_out = FLIGHT_PID_LIMIT; }
  if (p_out < -FLIGHT_PID_LIMIT) { p_out = -FLIGHT_PID_LIMIT; }
  if (y_out > FLIGHT_PID_LIMIT) { y_out = FLIGHT_PID_LIMIT; }
  if (y_out < -FLIGHT_PID_LIMIT) { y_out = -FLIGHT_PID_LIMIT; }

  /* X frame: M1=FL, M2=FR, M3=RL, M4=RR   (roll>0 = right side down,
     pitch>0 = nose down, yaw>0 = rotate to the right) */
  m[0] = (int32_t)thr_us + (int32_t)r_out - (int32_t)p_out - (int32_t)y_out;
  m[1] = (int32_t)thr_us - (int32_t)r_out - (int32_t)p_out + (int32_t)y_out;
  m[2] = (int32_t)thr_us + (int32_t)r_out + (int32_t)p_out + (int32_t)y_out;
  m[3] = (int32_t)thr_us - (int32_t)r_out + (int32_t)p_out - (int32_t)y_out;

  for (i = 0U; i < 4U; i++)
  {
    m[i] += (int32_t)esc_trim[i];
    if (m[i] > (int32_t)ESC_MAX_US) { m[i] = ESC_MAX_US; }
    if (m[i] < (int32_t)ESC_MIN_US) { m[i] = ESC_MIN_US; }
    out[i] = (uint16_t)m[i];
  }
}

/* ------------------------------------------------------------------
 * Bluetooth module on USART3 (register level, no HAL UART needed)
 *   PB10 = USART3_TX -> module RXD
 *   PB11 = USART3_RX <- module TXD
 *   9600 baud, 8N1.  The module VCC/GND must share GND with the board.
 * ------------------------------------------------------------------ */
#define BT_BAUD        9600U
#define BT_BRR         (32000000U / BT_BAUD)  /* PCLK1 = 32 MHz */

static void BT_UART_Init(void)
{
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_USART3_CLK_ENABLE();

  /* PB10 = AF push-pull 50 MHz (CNF=10, MODE=11) */
  GPIOB->CRH &= ~(0xFU << (4 * 2));        /* PB10 is bits 8..11 -> 4*2 */
  GPIOB->CRH |= (0xBU << (4 * 2));
  /* PB11 = input floating (CNF=01, MODE=00) */
  GPIOB->CRH &= ~(0xFU << (4 * 3));
  GPIOB->CRH |= (0x4U << (4 * 3));

  USART3->CR1 = 0;
  USART3->CR2 = 0;
  USART3->CR3 = 0;
  USART3->BRR = BT_BRR;
  USART3->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

static void BT_SendChar(uint8_t ch)
{
  while ((USART3->SR & USART_SR_TXE) == 0U) { }
  USART3->DR = ch;
}

static void BT_SendString(const char *str)
{
  while (*str != '\0')
  {
    BT_SendChar((uint8_t)*str++);
  }
}

/* Returns 1 and the received byte when something is available. */
static uint8_t BT_ReadChar(uint8_t *out)
{
  uint32_t sr = USART3->SR;
  if ((sr & USART_SR_RXNE) != 0U)
  {
    *out = (uint8_t)(USART3->DR & 0xFFU);
    return 1U;
  }
  if ((sr & USART_SR_ORE) != 0U)
  {
    (void)USART3->DR;          /* clear overrun, keep receiving */
  }
  return 0U;
}


/* ------------------------------------------------------------------
 * Bluetooth speed control (single ASCII commands, CR/LF are ignored)
 *   'u'/'+'   faster   (target + 20 us)
 *   'd'/'-'   slower   (target - 20 us)
 *   '0'       stop     (target = ESC_MIN_US)
 *   '1'..'9'  fixed speed: 1100 .. 1900 us (clamped to ESC_MAX_US)
 *   'm'/'M'   Bluetooth takes over the speed (no jump at switching)
 *   'p'/'P'   potentiometer takes over again
 *   's'/'q'/ '?' report the current target
 * ------------------------------------------------------------------ */
static uint16_t bt_target_us = 1000U;
static int8_t   test_motor = -1;   /* -1 = all 4 driven together */

static void BT_SendUInt(uint16_t v)
{
  char buf[6];
  uint8_t n = 0;
  do
  {
    buf[n++] = (char)('0' + (v % 10U));
    v /= 10U;
  } while (v != 0U);
  while (n > 0U)
  {
    BT_SendChar((uint8_t)buf[--n]);
  }
}


static void BT_SendHex(uint8_t v)
{
  const char *h = "0123456789ABCDEF";
  BT_SendChar((uint8_t)h[(v >> 4) & 0x0FU]);
  BT_SendChar((uint8_t)h[v & 0x0FU]);
}

static void BT_SendSignedTenths(float v)
{
  int32_t t;
  if (v < 0.0f) { BT_SendChar('-'); v = -v; }
  t = (int32_t)(v * 10.0f + 0.5f);
  BT_SendUInt((uint16_t)(t / 10));
  BT_SendChar('.');
  BT_SendChar((uint8_t)('0' + (t % 10)));
}

static void BT_Report(uint16_t shown_us)
{
  BT_SendString("BT ");
  BT_SendUInt(shown_us);
  BT_SendString("us\r\n");
}

static void BT_Handle(uint8_t ch)
{
  switch (ch)
  {
    case '+': case 'u': case 'U':
      test_motor = -1;
      bt_target_us = (uint16_t)(bt_target_us + 20U);
      if (bt_target_us > ESC_MAX_US) { bt_target_us = ESC_MAX_US; }
      BT_Report(bt_target_us);
      break;
    case '-': case 'd': case 'D':
      test_motor = -1;
      bt_target_us = (bt_target_us > ESC_MIN_US + 20U)
                   ? (uint16_t)(bt_target_us - 20U) : ESC_MIN_US;
      BT_Report(bt_target_us);
      break;
    case '0':
      test_motor = -1;
      bt_target_us = ESC_MIN_US;
      BT_Report(bt_target_us);
      break;
    case '1': case '2': case '3': case '4': case '5':
    case '6': case '7': case '8': case '9':
      test_motor = -1;
      bt_target_us = (uint16_t)(ESC_MIN_US + (uint16_t)(ch - '1') * 100U);
      if (bt_target_us > ESC_MAX_US) { bt_target_us = ESC_MAX_US; }
      BT_Report(bt_target_us);
      break;

    /* flight mode */
    case 'f': case 'F':
      flight_mode = 1U;
      test_motor = -1;
      bt_target_us = ESC_MIN_US;
      flight_roll_sp = 0.0f; flight_pitch_sp = 0.0f; flight_yaw_sp = 0.0f;
      BT_SendString("FLIGHT ON\r\n");
      break;
    case 'g': case 'G':
      flight_mode = 0U;
      test_motor = -1;
      bt_target_us = ESC_MIN_US;
      flight_roll_sp = 0.0f; flight_pitch_sp = 0.0f; flight_yaw_sp = 0.0f;
      BT_SendString("FLIGHT OFF\r\n");
      break;
    case 'l': case 'L':
      flight_roll_sp -= FLIGHT_SP_STEP;
      if (flight_roll_sp < -FLIGHT_SP_LIMIT) { flight_roll_sp = -FLIGHT_SP_LIMIT; }
      break;
    case 'r': case 'R':
      flight_roll_sp += FLIGHT_SP_STEP;
      if (flight_roll_sp > FLIGHT_SP_LIMIT) { flight_roll_sp = FLIGHT_SP_LIMIT; }
      break;
    case 'w': case 'W':
      flight_pitch_sp += FLIGHT_SP_STEP;
      if (flight_pitch_sp > FLIGHT_SP_LIMIT) { flight_pitch_sp = FLIGHT_SP_LIMIT; }
      break;
    case 'y': case 'Y':
      flight_pitch_sp -= FLIGHT_SP_STEP;
      if (flight_pitch_sp < -FLIGHT_SP_LIMIT) { flight_pitch_sp = -FLIGHT_SP_LIMIT; }
      break;
    case 'n': case 'N':
      flight_yaw_sp -= FLIGHT_YAW_STEP;
      if (flight_yaw_sp < -FLIGHT_YAW_LIMIT) { flight_yaw_sp = -FLIGHT_YAW_LIMIT; }
      break;
    case 'o': case 'O':
      flight_yaw_sp += FLIGHT_YAW_STEP;
      if (flight_yaw_sp > FLIGHT_YAW_LIMIT) { flight_yaw_sp = FLIGHT_YAW_LIMIT; }
      break;
    case 'h': case 'H':
      flight_roll_sp = 0.0f; flight_pitch_sp = 0.0f; flight_yaw_sp = 0.0f;
      BT_SendString("LEVEL\r\n");
      break;

    /* single-motor test (only when flight mode is off) */
    case 'a': case 'A':
      if (flight_mode == 0U) { test_motor = 0; BT_SendString("M1 1300us\r\n"); }
      break;
    case 'b': case 'B':
      if (flight_mode == 0U) { test_motor = 1; BT_SendString("M2 1300us\r\n"); }
      break;
    case 'c': case 'C':
      if (flight_mode == 0U) { test_motor = 2; BT_SendString("M3 1300us\r\n"); }
      break;
    case 'e': case 'E': case 'j': case 'J':
      if (flight_mode == 0U) { test_motor = 3; BT_SendString("M4 1300us\r\n"); }
      break;
    case 'x': case 'X':
      test_motor = -1;
      bt_target_us = ESC_MIN_US;
      BT_SendString("STOP\r\n");
      break;

    /* status */
    case 'm': case 'M': case 'p': case 'P':
    case '?': case 's': case 'S': case 'q': case 'Q':
      BT_Report(bt_target_us);
      break;
    case 'i': case 'I':
      BT_SendString("R=");
      BT_SendSignedTenths(mpu_roll);
      BT_SendString(" P=");
      BT_SendSignedTenths(mpu_pitch);
      BT_SendString("\r\n");
      break;
    case '\r': case '\n': case ' ':
      break;
    default:
      BT_SendString("ERR\r\n");
      break;
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  /* ------------------------------------------------------------------
   * Two XXD 30A ESCs + speed potentiometer
   *   PA0 = TIM2_CH1 -> ESC 1
   *   PA1 = TIM2_CH2 -> ESC 2
   *   PA2 = ADC12_IN2 <- wiper of a 10k potentiometer (3.3 V / GND)
   * STM32F103: HSI = 8 MHz -> TIM2CLK = 8 MHz
   *   PSC = 7     -> 1 MHz   -> 1 tick = 1 us
   *   ARR = 19999 -> 20000 us = 20 ms -> 50 Hz
   *   CCR = pulse width in microseconds (1000 min ... 2000 max)
   * ------------------------------------------------------------------ */
  BT_UART_Init();
  BT_SendString("BT OK\r\n");

  if (MPU_Init() != 0U)
  {
    BT_SendString("MPU 0x");
    BT_SendHex(mpu_who);
    BT_SendString(" @0x");
    BT_SendHex(mpu_addr);
    BT_SendString("\r\n");
  }
  else
  {
    BT_SendString("MPU ERR\r\n");
  }

#if ESC_CALIBRATE
  /* Throttle-range calibration for all 4 ESCs: max first, then min. */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 2000U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 2000U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 2000U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, 2000U);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
  HAL_Delay(5000);                              /* ESCs store max */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, ESC_MIN_US);
  HAL_Delay(3000);                              /* ESCs store min */
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_4);
#endif

  /* 1) All 4 channels at minimum BEFORE the outputs are enabled. */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ESC_MIN_US + ESC2_TRIM_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, ESC_MIN_US + ESC3_TRIM_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, ESC_MIN_US + ESC4_TRIM_US);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);

  /* 2) Hold 1.0 ms for 3 s: self test + arming of all 4 ESCs. */
  HAL_Delay(3000);

  /* 3) Bluetooth throttle control takes over in the main loop. */
  uint16_t cur_us = ESC_MIN_US;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t last_tick = HAL_GetTick();
  uint16_t cur_thr = ESC_MIN_US;
  uint16_t cur_out[4] = {ESC_MIN_US, ESC_MIN_US, ESC_MIN_US, ESC_MIN_US};

  while (1)
  {
    uint32_t now = HAL_GetTick();
    float dt = (float)(now - last_tick) * 0.001f;
    last_tick = now;
    if ((dt <= 0.0f) || (dt > 0.2f)) { dt = 0.02f; }

    MPU_Update(dt);

    uint8_t ch;
    while (BT_ReadChar(&ch) != 0U)
    {
      BT_Handle(ch);
    }

    if (flight_mode != 0U)
    {
      /* stick self-centring */
      flight_roll_sp *= FLIGHT_SP_DECAY;
      flight_pitch_sp *= FLIGHT_SP_DECAY;
      flight_yaw_sp *= FLIGHT_SP_DECAY;
    }

    /* slew the common throttle */
    if (bt_target_us > cur_thr)
    {
      cur_thr = (uint16_t)((cur_thr + 5U < bt_target_us) ? (cur_thr + 5U) : bt_target_us);
    }
    else if (bt_target_us < cur_thr)
    {
      cur_thr = (uint16_t)((cur_thr > bt_target_us + 5U) ? (cur_thr - 5U) : bt_target_us);
    }

    uint16_t tgt[4];
    if (flight_mode != 0U)
    {
      Flight_Mix(cur_thr, tgt);
    }
    else if (test_motor >= 0)
    {
      for (uint8_t i = 0U; i < 4U; i++)
      {
        tgt[i] = (i == (uint8_t)test_motor) ? ESC_TEST_US : ESC_MIN_US;
      }
    }
    else
    {
      for (uint8_t i = 0U; i < 4U; i++)
      {
        int32_t v = (int32_t)cur_thr + (int32_t)esc_trim[i];
        if (v > (int32_t)ESC_MAX_US) { v = ESC_MAX_US; }
        if (v < (int32_t)ESC_MIN_US) { v = ESC_MIN_US; }
        tgt[i] = (uint16_t)v;
      }
    }

    for (uint8_t i = 0U; i < 4U; i++)
    {
      if (tgt[i] > cur_out[i])
      {
        cur_out[i] = (uint16_t)((cur_out[i] + 5U < tgt[i]) ? (cur_out[i] + 5U) : tgt[i]);
      }
      else if (tgt[i] < cur_out[i])
      {
        cur_out[i] = (uint16_t)((cur_out[i] > tgt[i] + 5U) ? (cur_out[i] - 5U) : tgt[i]);
      }
    }

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, cur_out[0]);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, cur_out[1]);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, cur_out[2]);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_4, cur_out[3]);

    HAL_Delay(5);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* HSI 8 MHz / 2 * 16 = 64 MHz (no external crystal needed) */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;   /* 32 MHz, TIM2 = 64 MHz */
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 63;   /* TIM2CLK 64 MHz / 64 = 1 MHz */
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */
  /* Keep a 1 us time base and 50 Hz frame even if this file is regenerated
     by CubeMX: TIM2CLK = 64 MHz (HSI PLL), PSC = 63 -> 1 MHz, ARR = 19999 -> 20 ms.
     NOTE: HSI is 8 MHz, PLL /2*16 = 64 MHz; TIM2CLK = 64 MHz (APB1 = 32 MHz). */
  __HAL_TIM_SET_PRESCALER(&htim2, 63);
  __HAL_TIM_SET_AUTORELOAD(&htim2, 19999);
  htim2.Instance->EGR = TIM_EGR_UG;

  /* ESCs 2..4 on TIM2_CH2/3/4 = PA1/PA2/PA3. Configured here (USER CODE)
     so a CubeMX regeneration cannot drop them; same counter -> same 50 Hz. */
  TIM_OC_InitTypeDef oc2 = {0};
  oc2.OCMode = TIM_OCMODE_PWM1;
  oc2.Pulse = 0;
  oc2.OCPolarity = TIM_OCPOLARITY_HIGH;
  oc2.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &oc2, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &oc2, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &oc2, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
