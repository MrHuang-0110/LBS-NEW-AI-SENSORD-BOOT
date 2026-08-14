#include "hk32_board.h"

 

 /**
  * @brief  配置嵌套向量中断控制器NVIC
  * @param  无
  * @retval 无
  */
static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  
  
  /* 配置USART为中断源 */
  NVIC_InitStructure.NVIC_IRQChannel = DEBUG_USART_IRQ;
  /* 优先级*/
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  /* 使能中断 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  /* 初始化配置NVIC */
  NVIC_Init(&NVIC_InitStructure);
}

 /**
  * @brief  USART GPIO 配置,工作参数配置
  * @param  无
  * @retval 无
  */
void USART_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;

	// 打开串口GPIO的时钟
	RCC_AHBPeriphClockCmd(DEBUG_USART_TX_GPIO_CLK | DEBUG_USART_RX_GPIO_CLK, ENABLE);
	
	// 打开串口外设的时钟
	RCC_APB2PeriphClockCmd(DEBUG_USART_CLK, ENABLE);
  
  // 将USART信号连接到IO口上
	GPIO_PinAFConfig(DEBUG_USART_TX_GPIO_PORT, DEBUG_USART_TX_PIN_SOURCE, DEBUG_USART_TX_PIN_AF);
	GPIO_PinAFConfig(DEBUG_USART_RX_GPIO_PORT, DEBUG_USART_RX_PIN_SOURCE, DEBUG_USART_RX_PIN_AF);

	// 将USART Tx的GPIO配置为推挽复用模式
	GPIO_InitStructure.GPIO_Pin = DEBUG_USART_TX_GPIO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(DEBUG_USART_TX_GPIO_PORT, &GPIO_InitStructure);

  // 将USART Rx的GPIO配置为复用模式
	GPIO_InitStructure.GPIO_Pin = DEBUG_USART_RX_GPIO_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_Init(DEBUG_USART_RX_GPIO_PORT, &GPIO_InitStructure);
	
	// 配置串口的工作参数
	// 配置波特率
	USART_InitStructure.USART_BaudRate = DEBUG_USART_BAUDRATE;
	// 配置 针数据字长
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	// 配置停止位
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	// 配置校验位
	USART_InitStructure.USART_Parity = USART_Parity_No ;
	// 配置硬件流控制
	USART_InitStructure.USART_HardwareFlowControl = 
	USART_HardwareFlowControl_None;
	// 配置工作模式，收发一起
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	// 完成串口的初始化配置
	USART_Init(DEBUG_USARTx, &USART_InitStructure);
	
	// 串口中断优先级配置
	NVIC_Configuration();
	
	// 使能串口接收中断
  USART_ITConfig(DEBUG_USARTx, USART_IT_RXNE, ENABLE);	
	USART_ITConfig(DEBUG_USARTx, USART_IT_IDLE, ENABLE);	
 
	// 使能串口
	USART_Cmd(DEBUG_USARTx, ENABLE);	

  init_buff(&DownLoadQueue);
}

/*****************  发送一个字节 **********************/
void Usart_SendByte( USART_TypeDef * pUSARTx, uint8_t ch)
{
	/* 发送一个字节数据到USART */
	USART_SendData(pUSARTx,ch);
		
	/* 等待发送数据寄存器为空 */
	while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET);	
}

/****************** 发送8位的数组 ************************/
void Usart_SendArray( USART_TypeDef * pUSARTx, uint8_t *array, uint16_t num)
{
  uint8_t i;
	
	for(i=0; i<num; i++)
  {
	    /* 发送一个字节数据到USART */
	    Usart_SendByte(pUSARTx,array[i]);	
			/* 等待发送完成 */
	while(USART_GetFlagStatus(pUSARTx,USART_FLAG_TC)==RESET);
  
  }
 
}

///重定向c库函数printf到串口，重定向后可使用printf函数
int fputc(int ch, FILE *f)
{
		/* 发送一个字节数据到串口 */
		USART_SendData(DEBUG_USARTx, (uint8_t) ch);
		
		/* 等待发送完毕 */
		while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET);		
	
		return (ch);
}

///重定向c库函数scanf到串口，重写向后可使用scanf、getchar等函数
int fgetc(FILE *f)
{
		/* 等待串口输入数据 */
		while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_RXNE) == RESET);

		return (int)USART_ReceiveData(DEBUG_USARTx);
}
 
void DEBUG_USART_IRQHandler(void)
{
 
 	if(USART_GetITStatus(DEBUG_USARTx,USART_IT_RXNE)!=RESET)/*接收中断*/
  {		
       write_buff(&DownLoadQueue,USART_ReceiveData(USART1));
		   DownLoadAnalysis.USART1_RXLEN++;
		   USART_ClearITPendingBit(USART1,USART_IT_ORE);
   }
	 if(USART_GetITStatus(USART1,USART_IT_IDLE) != RESET)/*空闲中断*/
	{ 
		  DownLoadAnalysis.rxFlag++;  
		  USART_ClearITPendingBit(USART1,USART_IT_IDLE);
	}
}

/* 发送一帧协议回复(收口在板级层,共用协议文件不再包含) */
void COMXAnalysisProtocolSend(unsigned char id,unsigned char index,char *data)
{ 
	char SendCOMdataBufer[32];
	
	uint8_t Loop = 0;
	uint8_t myCRC = 0;
    
	memset(SendCOMdataBufer,0,sizeof(SendCOMdataBufer));
 
	SendCOMdataBufer[1] = id;
	SendCOMdataBufer[2] = 0x98;		
 
	SendCOMdataBufer[0] = 0x5A;
	SendCOMdataBufer[3] = strlen(data);
	SendCOMdataBufer[4] = index;

  strcpy(&SendCOMdataBufer[5],data);
 
	for(Loop = 0;Loop<(SendCOMdataBufer[3]+7)-2;Loop++)
	{ 
	   myCRC+=(uint8_t)(SendCOMdataBufer[Loop]);
	}
	myCRC&=0xFF;

	SendCOMdataBufer[(SendCOMdataBufer[3]+7)-2]= myCRC;
	SendCOMdataBufer[(SendCOMdataBufer[3]+7)-1] = 0xA5;
    
  Usart_SendArray(USART1,(uint8_t *)SendCOMdataBufer,SendCOMdataBufer[3]+7);
}
