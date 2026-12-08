/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * <h2><center>&copy; Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.</center></h2>
 *
 * This software component is licensed by ST under BSD 3-Clause license,
 * the "License"; You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                        opensource.org/licenses/BSD-3-Clause
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include <stdio.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "sch.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MS_TO_TICKS(ms) ((uint32_t)((ms) / SCH_TICK_MS))
#define DEBUG_UART_BAUDRATE 115200U
/* Period (ms) for periodic timestamp log on Proteus Virtual Terminal.
 * TIM2 still ticks every 10 ms; 1000 ms keeps terminal output easy to read. */
#define PRINT_TIME_PERIOD_MS 1000U
#define DEMO_PRINT_LED_EVENTS 1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;

/* USER CODE BEGIN PV */
static uint32_t task_to_delete_id = NO_TASK_ID;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
static void Debug_UART_Init(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* 5 required periodic LED tasks: 0.5s, 1.0s, 1.5s, 2.0s, 2.5s */
void Task_Blink_Red(void) {
  HAL_GPIO_TogglePin(R_GPIO_Port, R_Pin);
#if DEMO_PRINT_LED_EVENTS
  printf("[%lu ms] LED_R (0.5s)\r\n", (unsigned long)get_time());
#endif
}

void Task_Blink_Green(void) {
  HAL_GPIO_TogglePin(G_GPIO_Port, G_Pin);
#if DEMO_PRINT_LED_EVENTS
  printf("[%lu ms] LED_G (1.0s)\r\n", (unsigned long)get_time());
#endif
}

void Task_Blink_Blue(void) {
  HAL_GPIO_TogglePin(B_GPIO_Port, B_Pin);
#if DEMO_PRINT_LED_EVENTS
  printf("[%lu ms] LED_B (1.5s)\r\n", (unsigned long)get_time());
#endif
}

void Task_Blink_Orange(void) {
  HAL_GPIO_TogglePin(O_GPIO_Port, O_Pin);
#if DEMO_PRINT_LED_EVENTS
  printf("[%lu ms] LED_O (2.0s)\r\n", (unsigned long)get_time());
#endif
}

void Task_Blink_Yellow(void) {
  HAL_GPIO_TogglePin(Y_GPIO_Port, Y_Pin);
#if DEMO_PRINT_LED_EVENTS
  printf("[%lu ms] LED_Y (2.5s)\r\n", (unsigned long)get_time());
#endif
}

/* Periodic callback printing value returned by get_time(). */
static void Task_Print_Time(void) {
  printf("--- Time: %lu ms ---\r\n", (unsigned long)get_time());
}

/* Section 5 demo: concurrent periodic timeout at a different interval (1200 ms). */
static void Task_Timeout_Extra(void) {
  printf("[%lu ms] Timeout 1200ms\r\n", (unsigned long)get_time());
}

/* Section 5 demo: one-shot callbacks registered before entering while(1). */
static void Task_One_Shot_1(void) {
  printf("[%lu ms] OneShot #1\r\n", (unsigned long)get_time());
}

static void Task_One_Shot_2(void) {
  printf("[%lu ms] OneShot #2\r\n", (unsigned long)get_time());
}

static void Task_One_Shot_3(void) {
  printf("[%lu ms] OneShot #3\r\n", (unsigned long)get_time());
}

/* Target one-shot task scheduled at 6000 ms; should be cancelled at 3000 ms. */
static void Task_Cancelled_OneShot(void) {
  printf("[%lu ms] ERROR: Cancelled task ran!\r\n", (unsigned long)get_time());
}

/* Demo SCH_Delete_Task() by cancelling the 6000 ms task at 3000 ms. */
static void Task_Delete_Demo(void) {
  uint8_t deleted = SCH_Delete_Task(task_to_delete_id);
  printf("[%lu ms] Delete ID=%lu: %s\r\n", (unsigned long)get_time(),
         (unsigned long)task_to_delete_id,
         (deleted == RETURN_NORMAL) ? "OK" : "FAIL");
}

/* Retarget printf() output to USART1 TX (PA9 -> Proteus Virtual Terminal RXD).
 */
int __io_putchar(int ch) {
  while ((USART1->SR & USART_SR_TXE) == 0U) {
  }
  USART1->DR = (uint16_t)(ch & 0xFFU);
  return ch;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM2) {
    SCH_Update();
  }
}
/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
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
  Debug_UART_Init();
  /* Disable stdout buffering so every printf() goes directly to USART1. */
  setvbuf(stdout, NULL, _IONBF, 0);

  printf("=== Lab 4: Cooperative Scheduler ===\r\n");
  printf("Tick: %u ms | USART1: %lu 8N1\r\n", (unsigned int)SCH_TICK_MS,
         (unsigned long)DEBUG_UART_BAUDRATE);

  SCH_Init();

  /* 5 required periodic tasks: 0.5s, 1.0s, 1.5s, 2.0s, 2.5s */
  SCH_Add_Task(Task_Blink_Red, MS_TO_TICKS(500U), MS_TO_TICKS(500U));
  SCH_Add_Task(Task_Blink_Green, MS_TO_TICKS(1000U), MS_TO_TICKS(1000U));
  SCH_Add_Task(Task_Blink_Blue, MS_TO_TICKS(1500U), MS_TO_TICKS(1500U));
  SCH_Add_Task(Task_Blink_Orange, MS_TO_TICKS(2000U), MS_TO_TICKS(2000U));
  SCH_Add_Task(Task_Blink_Yellow, MS_TO_TICKS(2500U), MS_TO_TICKS(2500U));

  /* Periodic timestamp callback (default 1000 ms so terminal stays readable) */
  SCH_Add_Task(Task_Print_Time, MS_TO_TICKS(PRINT_TIME_PERIOD_MS),
               MS_TO_TICKS(PRINT_TIME_PERIOD_MS));

  /* Additional concurrent periodic timeout at 1200 ms */
  SCH_Add_Task(Task_Timeout_Extra, MS_TO_TICKS(1200U), MS_TO_TICKS(1200U));

  /* One-shot callbacks registered before entering the main loop */
  SCH_Add_Task(Task_One_Shot_1, MS_TO_TICKS(1250U), 0U);
  SCH_Add_Task(Task_One_Shot_2, MS_TO_TICKS(2750U), 0U);
  SCH_Add_Task(Task_One_Shot_3, MS_TO_TICKS(4250U), 0U);

  /* Demonstrate SCH_Delete_Task(): cancel a one-shot scheduled at 6000 ms. */
  task_to_delete_id =
      SCH_Add_Task(Task_Cancelled_OneShot, MS_TO_TICKS(6000U), 0U);
  if (task_to_delete_id != NO_TASK_ID) {
    SCH_Add_Task(Task_Delete_Demo, MS_TO_TICKS(3000U), 0U);
  } else {
    printf("Failed to add delete-demo target task\r\n");
  }

  /* Clear any pending update flag so the first tick arrives at exactly 10 ms.
   */
  __HAL_TIM_SET_COUNTER(&htim2, 0U);
  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
  HAL_TIM_Base_Start_IT(&htim2);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    SCH_Dispatch_Tasks();
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief TIM2 Initialization Function
 * @param None
 * @retval None
 */
static void MX_TIM2_Init(void) {

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  /* 8 MHz / (7999 + 1) / (9 + 1) = 100 Hz -> 1 tick every 10 ms. */
  htim2.Init.Prescaler = 7999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 9;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK) {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK) {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, R_Pin | G_Pin | B_Pin | O_Pin | Y_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : R_Pin G_Pin B_Pin O_Pin
                           Y_Pin */
  GPIO_InitStruct.Pin = R_Pin | G_Pin | B_Pin | O_Pin | Y_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
/**
 * @brief Configure USART1 (PA9 TX, PA10 RX) at 115200 8N1 for Proteus Terminal.
 */
static void Debug_UART_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();

  /* PA9: USART1_TX */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* PA10: USART1_RX */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  USART1->CR1 = 0U;
  USART1->CR2 = 0U;
  USART1->CR3 = 0U;
  /* STM32F103 oversampling = 16 -> BRR = round(PCLK2 / BaudRate).
   * At PCLK2 = 8 MHz, Baud = 115200 -> BRR = 69 (0x45: Mantissa=4, Frac=5). */
  USART1->BRR = (HAL_RCC_GetPCLK2Freq() + (DEBUG_UART_BAUDRATE / 2U)) /
                DEBUG_UART_BAUDRATE;
  USART1->CR1 = USART_CR1_TE | USART_CR1_RE;
  USART1->CR1 |= USART_CR1_UE;
}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) {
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
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
