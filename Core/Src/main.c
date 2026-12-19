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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* TIM16 will count in microseconds. */
static uint16_t micros(void)
{
    return (uint16_t)LL_TIM_GetCounter(TIM16);
}

static void delay_us(uint16_t duration)
{
    uint16_t start = micros();

    while ((uint16_t)(micros() - start) < duration)
    {
    }
}

static void serial_print(const char *text)
{
    while (*text)
    {
        uint16_t start = micros();

        while (!LL_USART_IsActiveFlag_TXE(USART2))
        {
            if ((uint16_t)(micros() - start) >= 30000U)
                return;
        }

        LL_USART_TransmitData8(USART2, (uint8_t)*text++);
    }
}

/* Wait for ECHO to reach the requested state, with a 30 ms timeout. */
static int wait_echo(uint32_t state)
{
    uint16_t start = micros();

    while (LL_GPIO_IsInputPinSet(GPIOA, LL_GPIO_PIN_10) != state)
    {
        if ((uint16_t)(micros() - start) >= 30000U)
            return 0;
    }

    return 1;
}

/* Returns pulse duration in microseconds, or 0 on timeout. */
static uint32_t read_front_sensor(void)
{
    uint16_t start;

    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_9);

    if (!wait_echo(0U))
        return 0;

    delay_us(5U);

    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_9);
    delay_us(10U);
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_9);

    if (!wait_echo(1U))
        return 0;

    start = micros();

    if (!wait_echo(0U))
        return 0;

    return (uint16_t)(micros() - start);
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
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* System interrupt init*/
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),15, 0));

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM16_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  /* Keep motors disabled during the sensor test. */
  LL_GPIO_ResetOutputPin(MOTOR_ENABLE_GPIO_Port, MOTOR_ENABLE_Pin);

  /* Current timer clock is 8 MHz.
     8 MHz / (7 + 1) = 1 MHz = 1 microsecond per count. */
  LL_TIM_DisableCounter(TIM16);
  LL_TIM_SetPrescaler(TIM16, 7U);
  LL_TIM_SetAutoReload(TIM16, 65535U);
  LL_TIM_GenerateEvent_UPDATE(TIM16);
  LL_TIM_SetCounter(TIM16, 0U);
  LL_TIM_EnableCounter(TIM16);

  LL_mDelay(100U);
  serial_print("Front ultrasonic sensor test\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */



    /* USER CODE BEGIN 3 */
	  uint32_t duration_us = read_front_sensor();

	  if (duration_us == 0U)
	  {
	      serial_print("No echo / timeout\r\n");
	  }
	  else
	  {
	      uint32_t distance_mm = (duration_us * 343U + 1000U) / 2000U;
	      char message[64];

	      snprintf(message, sizeof(message),
	               "%lu.%lu cm\r\n",
	               (unsigned long)(distance_mm / 10U),
	               (unsigned long)(distance_mm % 10U));

	      serial_print(message);
	  }

	  LL_mDelay(100U);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_0)
  {
  }
  LL_RCC_HSI_Enable();

   /* Wait till HSI is ready */
  while(LL_RCC_HSI_IsReady() != 1)
  {

  }
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
  {

  }
  LL_Init1msTick(8000000);
  LL_SetSystemCoreClock(8000000);
  LL_RCC_SetTIMClockSource(LL_RCC_TIM1_CLKSOURCE_PCLK2);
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
