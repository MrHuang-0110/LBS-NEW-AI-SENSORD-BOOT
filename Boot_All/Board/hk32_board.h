#ifndef __HK32_BOARD_H
#define __HK32_BOARD_H

/*
 * Consolidated header for the HK32F030M family boards
 * (Color / Motor / SmallMotor). All HK32-specific files include this.
 */

#include "hk32f030m.h"
#include "boot_config.h"
#include "board.h"
#include "LB_Queue.h"
#include "LB_AnalysisProtocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ---------------- USART1 pin/clock configuration (same on all HK32 boards) ---------------- */
#define DEBUG_USARTx                    USART1
#define DEBUG_USART_CLK                 RCC_APB2Periph_USART1
#define DEBUG_USART_BAUDRATE            115200

#define DEBUG_USART_TX_GPIO_CLK         RCC_AHBPeriph_GPIOA
#define DEBUG_USART_TX_GPIO_PORT        GPIOA
#define DEBUG_USART_TX_GPIO_PIN         GPIO_Pin_3
#define DEBUG_USART_TX_PIN_SOURCE       GPIO_PinSource3
#define DEBUG_USART_TX_PIN_AF           GPIO_AF_1

#define DEBUG_USART_RX_GPIO_CLK         RCC_AHBPeriph_GPIOB
#define DEBUG_USART_RX_GPIO_PORT        GPIOB
#define DEBUG_USART_RX_GPIO_PIN         GPIO_Pin_4
#define DEBUG_USART_RX_PIN_SOURCE       GPIO_PinSource4
#define DEBUG_USART_RX_PIN_AF           GPIO_AF_1

#define DEBUG_USART_IRQ                 USART1_IRQn
#define DEBUG_USART_IRQHandler          USART1_IRQHandler

/* reply frames are sent with the board's own SourceID */
#define SourcID                         BOARD_SOURCE_ID

/* protocol objects - defined in Core/boot_main.c */
extern queue     DownLoadQueue;
extern agreement DownLoadAnalysis;

/* ---------------- HK32 low-level functions ---------------- */
void delay_init(void);
void delay_us(uint32_t nus);
void delay_ms(uint16_t nms);

void USART_Config(void);
void Usart_SendArray(USART_TypeDef *pUSARTx, uint8_t *array, uint16_t num);
void COMXAnalysisProtocolSend(unsigned char id, unsigned char index, char *data);

unsigned short STMFLASH_ReadHalfWord(unsigned int faddr);
uint8_t        EarseSoftwareVersion(void);
uint32_t       iap_write_appbin(unsigned int appxaddr, unsigned char *appbuf, unsigned int appsize);
FLASH_Status   Flash_WriteHalftByte(unsigned int addrStart, unsigned short *bufer, unsigned int len);

void JumptoUserAplication(void);

#endif
