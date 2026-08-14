/*
 * Board abstraction implementation for the STM32G030 family
 * (Gray / GrayV2).
 */
#include "main.h"
#include "gpio.h"
#include "tim.h"
#include "usart.h"
#include "stmflash.h"
#include "boot_config.h"
#include "board.h"

extern queue DownLoadQueue;

/* HAL error callback (declared in main.h) - original lived in main.c */
void Error_Handler(void)
{
  while (1) { }
}

static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the peripherals clocks
  */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1|RCC_PERIPHCLK_ADC;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  PeriphClkInit.AdcClockSelection = RCC_ADCCLKSOURCE_SYSCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

void board_init(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  init_buff(&DownLoadQueue);
}

uint8_t board_is_soft_reset(void)
{
  if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST) != RESET)
  {
    __HAL_RCC_CLEAR_RESET_FLAGS();
    return 1;
  }
  return 0;
}

void board_erase_version(void)
{
  uint8_t appbuf[4] = {0xFF, 0xFF, 0xFF, 0xFF};
  __disable_irq();
  FLASH_write(AplicationVERSION, appbuf, 4);
  __enable_irq();
}

uint8_t board_has_valid_version(void)
{
  uint32_t Version = FLASH_read(AplicationVERSION);
  if (Version == 0xFFFFFFFF || Version == 0xFFFFFF30) return 0;
  return 1;
}

uint8_t board_write_version(const uint8_t *data, uint8_t len)
{
  return FLASH_write(AplicationVERSION, (u8 *)data, len);   /* 0 = OK */
}

uint32_t board_read_version(void)
{
  return FLASH_read(AplicationVERSION);
}

uint8_t board_write_app(uint32_t addr, const uint8_t *data, uint32_t len)
{
  return iap_write_appbin(addr, (u8 *)data, len);           /* 0 = OK */
}

void board_deinit(void)
{
  HAL_UART_DeInit(&huart1);
  HAL_TIM_Base_DeInit(&htim3);
}

void board_jump_to_app(void)
{
  iap_load_app(AplicationAddr);     /* never returns */
}

void board_send(uint8_t index, const char *data)
{
  SendCOMdata(USER_SourceID, (char *)data, strlen(data), index);
}

void board_soft_reset_hook(void)
{
  /* Gray / GrayV2: nothing to do */
}
