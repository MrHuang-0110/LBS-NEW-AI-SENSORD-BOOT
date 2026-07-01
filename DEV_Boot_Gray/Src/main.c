/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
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
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "stmflash.h"
 
queue     DownLoadQueue;
agreement DownLoadAnalysis;

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
void delay(int time)
{
    while(time--);
}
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
 
static void ScanResetSource(void)
{ 
 
   if(__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST)!=RESET)
	 { 
		 uint8_t appbuf[4] = {0xFF,0xFF,0xFF,0xFF};
      __HAL_RCC_CLEAR_RESET_FLAGS(); // 清除标志位
		  __disable_irq();
      FLASH_write(AplicationVERSION,appbuf,4);
		 __enable_irq();
		  return;
	 }
	 else
	 { 
		  /*先读取软件版本地址，如果没有，则更新失败，或刚出厂的板子*/
		  unsigned int Version = 0x0;
		  Version = FLASH_read(AplicationVERSION);   
		 
		  if(Version == 0xFFFFFFFF || Version == 0xFFFFFF30)return;	  
		 
		 /*有Aplication直接运行程序*/
	  	HAL_UART_DeInit(&huart1);  
      iap_load_app(AplicationAddr);
      	
      /*走到这里，进行IAP升级*/			
	 }	 
 
}


 static void pull_data_from_queue(void)
{ 
	
	static uint32_t StartAddr = AplicationAddr;
	
  unsigned short Version;
	char StrVersion[4];	
  
 
	while(1)
	{ 
    if(DownLoadAnalysis.rxFlag == 0)continue;
	     if(0 == ParsIngFrame(&DownLoadQueue,&DownLoadAnalysis))continue;    
		
		      switch(DownLoadAnalysis.Index)
				{ 
				  case 0x09:
					{ 
 				      if(strcmp((const char *)DownLoadAnalysis.data,(const char*)"Please Link") == 0)
						 { 
						    SendCOMdata(USER_SourceID,"Not Aplication",strlen("Not Aplication"),0x09);			  
						 }				   
					   break;
					}
					case 0x08:
					{ 
						
				     if(FLASH_write(AplicationVERSION,(u8*)DownLoadAnalysis.data,DownLoadAnalysis.Length) == 0)
						 { 
							   int len;
                 Version = FLASH_read(AplicationVERSION);
							   memset(StrVersion,0,sizeof(StrVersion));
							   len = sprintf(StrVersion,"%d",Version);
						     SendCOMdata(USER_SourceID,StrVersion,len,0x08);
						 }
						 else
						 { 
						    FLASH_earse(AplicationVERSION);
							  SendCOMdata(USER_SourceID,"Write Version Error",strlen("Write Version Error"),0x08);
						 }          
				   	break;
					}
		     case 0xAA:
			  { 
				 /*Tram Data*/
				  if(iap_write_appbin(StartAddr,(u8*)DownLoadAnalysis.data,DownLoadAnalysis.Length)!=0)
					{ 
					   StartAddr = 0;
						 SendCOMdata(USER_SourceID,"Flash Write Error",strlen("Flash Write Error"),0xAA);
						 break;
					}
					else
					{ 
						 StartAddr+=DownLoadAnalysis.Length; //地址偏移
					   SendCOMdata(USER_SourceID,"Flash Write OK",strlen("Flash Write OK"),0xAA);
					}
			     break;
			  }
			case 0xBB:
			{ 
				     if(FLASH_write(AplicationVERSION,(u8*)DownLoadAnalysis.data,DownLoadAnalysis.Length) == 0)
						 { 
                 Version = FLASH_read(AplicationVERSION);
							   memset(StrVersion,0,sizeof(StrVersion));
							   sprintf(StrVersion,"%d",Version);
						     SendCOMdata(USER_SourceID,StrVersion,strlen(StrVersion),0xBB);
						 }
						 else
						 { 
						    FLASH_earse(AplicationVERSION);
							  SendCOMdata(USER_SourceID,"Write Version Error",strlen("Write Version Error"),0xBB);
						 }          
				   	break;
			}
			    case 0xFE:
			  { 
			   /*GO TO Aplication*/
			   HAL_UART_DeInit(&huart1);
				 HAL_TIM_Base_DeInit(&htim3);
				 iap_load_app(AplicationAddr);	   
				 while(1);
			  }
				}
	}
 
}
/* USER CODE END 0 */
uint8_t FLASH_BUFER[128];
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
	ScanResetSource();
	
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  init_buff(&DownLoadQueue);
	
	 
  /* USER CODE BEGIN 2 */
  /* USER CODE END 2 */  
  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		 
    /* USER CODE END WHILE */
     pull_data_from_queue();
		 HAL_Delay(5);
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

  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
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
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
