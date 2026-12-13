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
#define SBUS_FRAME_SIZE   25U
#define SBUS_CHANNELS     16U
#define SBUS_REPORT_MS    100U
#define SBUS_TIMEOUT_MS   250U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* One extra byte lets IDLE confirm the exact frame length. */
static uint8_t sbus_rx[SBUS_FRAME_SIZE + 1U];
static volatile uint8_t sbus_latest[SBUS_FRAME_SIZE];
static volatile uint32_t sbus_last_frame_ms;
static volatile uint32_t sbus_uart_errors;
static volatile uint8_t sbus_frame_seen;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void SBUS_StartReceive(void)
{
  HAL_UARTEx_ReceiveToIdle_IT(&huart1, sbus_rx, sizeof(sbus_rx));
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
  if (huart != &huart1)
  {
    return;
  }

  if (size == SBUS_FRAME_SIZE && sbus_rx[0] == 0x0FU &&
      (sbus_rx[24] == 0x00U || (sbus_rx[24] & 0xCFU) == 0x04U))
  {
    for (uint32_t i = 0; i < SBUS_FRAME_SIZE; ++i)
    {
      sbus_latest[i] = sbus_rx[i];
    }
    sbus_last_frame_ms = HAL_GetTick();
    sbus_frame_seen = 1U;
  }

  SBUS_StartReceive();
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart1)
  {
    ++sbus_uart_errors;
    HAL_UART_AbortReceive(huart);
    __HAL_UART_CLEAR_OREFLAG(huart);
    SBUS_StartReceive();
  }
}

static void SBUS_Report(void)
{
  uint8_t frame[SBUS_FRAME_SIZE];
  uint16_t channels[SBUS_CHANNELS];
  char line[256];
  int length;

  /* Copy one complete frame and its status before formatting the output. */
  uint32_t interrupt_mask = __get_PRIMASK();
  __disable_irq();
  uint32_t now = HAL_GetTick();
  uint32_t last_frame_ms = sbus_last_frame_ms;
  uint32_t errors = sbus_uart_errors;
  uint8_t seen = sbus_frame_seen;
  for (uint32_t i = 0; i < SBUS_FRAME_SIZE; ++i)
  {
    frame[i] = sbus_latest[i];
  }
  __set_PRIMASK(interrupt_mask);

  if (!seen || now - last_frame_ms >= SBUS_TIMEOUT_MS)
  {
    length = snprintf(line, sizeof(line), "%s ERR=%lu\r\n",
                      seen ? "NO SBUS: signal timeout" : "WAIT SBUS: no valid frame",
                      (unsigned long)errors);
  }
  else
  {
    /* Payload bytes 1 through 22 contain sixteen little-endian 11-bit values. */
    uint32_t bits = 0U;
    uint32_t bit_count = 0U;
    uint32_t byte_index = 1U;
    for (uint32_t i = 0; i < SBUS_CHANNELS; ++i)
    {
      while (bit_count < 11U)
      {
        bits |= (uint32_t)frame[byte_index++] << bit_count;
        bit_count += 8U;
      }
      channels[i] = (uint16_t)(bits & 0x07FFU);
      bits >>= 11U;
      bit_count -= 11U;
    }

    uint8_t flags = frame[23];
    length = snprintf(line, sizeof(line),
                      "CH01=%4u CH02=%4u CH03=%4u CH04=%4u "
                      "CH05=%4u CH06=%4u CH07=%4u CH08=%4u "
                      "CH09=%4u CH10=%4u CH11=%4u CH12=%4u "
                      "CH13=%4u CH14=%4u CH15=%4u CH16=%4u "
                      "LOST=%u FAILSAFE=%u ERR=%lu\r\n",
                      (unsigned)channels[0], (unsigned)channels[1],
                      (unsigned)channels[2], (unsigned)channels[3],
                      (unsigned)channels[4], (unsigned)channels[5],
                      (unsigned)channels[6], (unsigned)channels[7],
                      (unsigned)channels[8], (unsigned)channels[9],
                      (unsigned)channels[10], (unsigned)channels[11],
                      (unsigned)channels[12], (unsigned)channels[13],
                      (unsigned)channels[14], (unsigned)channels[15],
                      (unsigned)((flags >> 2) & 1U),
                      (unsigned)((flags >> 3) & 1U), (unsigned long)errors);
  }

  if (length > 0 && (size_t)length < sizeof(line))
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)length, 30U);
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  static uint8_t startup[] = "SBUS monitor: USART1 100000 8E2, USART2 115200 8N1\r\n";
  /* Discard any byte latched while the two USARTs were being initialized. */
  HAL_NVIC_DisableIRQ(USART1_IRQn);
  __HAL_UART_CLEAR_OREFLAG(&huart1);
  SBUS_StartReceive();
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  HAL_UART_Transmit(&huart2, startup, sizeof(startup) - 1U, 30U);
  uint32_t last_report_ms = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    uint32_t now = HAL_GetTick();
    if (now - last_report_ms >= SBUS_REPORT_MS)
    {
      last_report_ms = now;
      SBUS_Report();
    }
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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
