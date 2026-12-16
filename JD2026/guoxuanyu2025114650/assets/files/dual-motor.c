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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Fine adjustment of ESC 2 only, in microseconds: + makes it start
   a little earlier, - a little later. 0 = identical to ESC 1.  */
#define ESC2_TRIM_US   0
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
   * Two XXD 30A ESCs, synchronised on one timer
   *   PA0 = TIM2_CH1 -> ESC 1
   *   PA1 = TIM2_CH2 -> ESC 2
   * Both channels share the same counter, so the 50 Hz frame and the
   * pulses stay aligned; only the CCR values differ.
   * STM32F103: HSI = 8 MHz -> TIM2CLK = 8 MHz
   *   PSC = 7     -> 1 MHz   -> 1 tick = 1 us
   *   ARR = 19999 -> 20000 us = 20 ms -> 50 Hz
   *   CCR = pulse width in microseconds (1000 min ... 2000 max)
   * ------------------------------------------------------------------ */
  const uint16_t ESC_MIN_US = 1000U;   /* 1.0 ms : throttle low */
  const uint16_t ESC_RUN_US = 1400U;   /* 1.4 ms : gentle run    */

#if ESC_CALIBRATE
  /* Throttle-range calibration for BOTH ESCs: max first, then min. */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 2000U);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 2000U);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  HAL_Delay(5000);                              /* ESCs store max */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ESC_MIN_US);
  HAL_Delay(3000);                              /* ESCs store min */
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_2);
#endif

  /* 1) Both channels at minimum BEFORE the outputs are enabled. */
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ESC_MIN_US);
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ESC_MIN_US + ESC2_TRIM_US);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);

  /* 2) Hold 1.0 ms for 3 s: self test + arming of both ESCs. */
  HAL_Delay(3000);

  /* 3) Ramp both ESCs together: 1.00 ms -> 1.40 ms, +5 us every 20 ms. */
  for (uint16_t pw = ESC_MIN_US; pw <= ESC_RUN_US; pw += 5U)
  {
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pw);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, pw + ESC2_TRIM_US);
    HAL_Delay(20);
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, ESC_RUN_US);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, ESC_RUN_US + ESC2_TRIM_US);
    HAL_Delay(500);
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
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
  htim2.Init.Prescaler = 7;    /* 8 MHz / 8 = 1 MHz -> 1 tick = 1 us */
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
     by CubeMX: TIM2CLK = 8 MHz (HSI), PSC = 7 -> 1 MHz, ARR = 19999 -> 20 ms.
     NOTE: on STM32F103 the HSI oscillator is 8 MHz, not 16 MHz. */
  __HAL_TIM_SET_PRESCALER(&htim2, 7);
  __HAL_TIM_SET_AUTORELOAD(&htim2, 19999);
  htim2.Instance->EGR = TIM_EGR_UG;

  /* Second ESC on TIM2_CH2 / PA1. Configured here (USER CODE) so a
     CubeMX regeneration cannot drop it. Same counter -> same 50 Hz. */
  TIM_OC_InitTypeDef oc2 = {0};
  oc2.OCMode = TIM_OCMODE_PWM1;
  oc2.Pulse = 0;
  oc2.OCPolarity = TIM_OCPOLARITY_HIGH;
  oc2.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &oc2, TIM_CHANNEL_2) != HAL_OK)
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
