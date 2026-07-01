#ifndef __USART_H
#define	__USART_H



// 串口1-USART1
#define  DEBUG_USARTx                   USART1
#define  DEBUG_USART_CLK                RCC_APB2Periph_USART1
#define  DEBUG_USART_BAUDRATE           115200

// USART GPIO 引脚宏定义
#define  DEBUG_USART_GPIO_APBxClkCmd    RCC_APB2PeriphClockCmd
		
#define  DEBUG_USART_TX_GPIO_CLK        RCC_AHBPeriph_GPIOA   
#define  DEBUG_USART_TX_GPIO_PORT       GPIOA   
#define  DEBUG_USART_TX_GPIO_PIN        GPIO_Pin_3
#define  DEBUG_USART_TX_PIN_SOURCE      GPIO_PinSource3
#define  DEBUG_USART_TX_PIN_AF          GPIO_AF_1

#define  DEBUG_USART_RX_GPIO_CLK        RCC_AHBPeriph_GPIOB   
#define  DEBUG_USART_RX_GPIO_PORT       GPIOB
#define  DEBUG_USART_RX_GPIO_PIN        GPIO_Pin_4
#define  DEBUG_USART_RX_PIN_SOURCE      GPIO_PinSource4
#define  DEBUG_USART_RX_PIN_AF          GPIO_AF_1

#define  DEBUG_USART_IRQ                USART1_IRQn
#define  DEBUG_USART_IRQHandler         USART1_IRQHandler


 
extern void USART_Config(void);
extern void Usart_SendByte( USART_TypeDef * pUSARTx, uint8_t ch);
extern void Usart_SendArray( USART_TypeDef * pUSARTx, uint8_t *array, uint16_t num);
 
#endif 
