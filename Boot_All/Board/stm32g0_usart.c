/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "usart.h"

/* USER CODE BEGIN 0 */
 
uint8_t aRxBuffer[1];//HAL库使用的串口接收缓冲
/* USER CODE END 0 */

UART_HandleTypeDef huart1;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;

	
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  
	HAL_UART_Receive_IT(&huart1, (u8 *)aRxBuffer, 1);

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */

  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
    PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

#if defined(BOARD_GRAY)
    /* Gray (V1): USART1 on PB6(TX)/PB7(RX), AF0 - matches DEV_Boot_Gray / hal_template.ioc */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PB7     ------> USART1_RX
    PB6     ------> USART1_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF0_USART1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif defined(BOARD_GRAYV2)
    /* GrayV2 (V2): USART1 on PA9(RX)/PA10(TX), AF1 - matches DEV_Boot_GrayV2 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA9     ------> USART1_RX
    PA10     ------> USART1_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#else
    #error stm32g0_usart.c: define BOARD_GRAY or BOARD_GRAYV2
#endif

  /* USER CODE BEGIN USART1_MspInit 1 */
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  __HAL_UART_CLEAR_IDLEFLAG(&huart1);
  __HAL_UART_ENABLE_IT(&huart1,UART_IT_IDLE);
	__HAL_UART_ENABLE_IT(&huart1,UART_IT_RXNE);
  /* USER CODE END USART1_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

#if defined(BOARD_GRAY)
    /**USART1 GPIO Configuration
    PB7     ------> USART1_RX
    PB6     ------> USART1_TX
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7|GPIO_PIN_6);
#elif defined(BOARD_GRAYV2)
    /**USART1 GPIO Configuration
    PA9     ------> USART1_RX
    PA10    ------> USART1_TX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);
#endif

  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
static void Usart_SendArray( uint8_t *array, uint16_t num)
{
   HAL_UART_Transmit(&huart1,array,num,HAL_MAX_DELAY);  
 
}

void SendCOMdata(uint8_t id,char *data,uint8_t len,uint8_t Index)
{ 
	char SendCOMdataBufer[32],Loop = 0;

	uint8_t myCRC = 0;

	memset(SendCOMdataBufer,0,sizeof(SendCOMdataBufer));

	SendCOMdataBufer[0] = 0x5A;
	SendCOMdataBufer[1] = USER_ObjectID;
	SendCOMdataBufer[2] = id;
	SendCOMdataBufer[3] = len;
	SendCOMdataBufer[4] = Index;
	
  strcpy(&SendCOMdataBufer[5],data);
	
	for(Loop = 0;Loop<(SendCOMdataBufer[3]+7)-2;Loop++)
	{ 
	   myCRC+=SendCOMdataBufer[Loop];
	}
	
	myCRC&=0xFF;

	SendCOMdataBufer[(SendCOMdataBufer[3]+7)-2]= myCRC;
	SendCOMdataBufer[(SendCOMdataBufer[3]+7)-1] = 0xA5;

	Usart_SendArray((uint8_t*)SendCOMdataBufer,SendCOMdataBufer[3]+7);
}
/* USER CODE END 1 */
