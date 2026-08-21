#ifndef __LB_ANALYSISPROTOCOL_H
#define __LB_ANALYSISPROTOCOL_H

#include <stdint.h>
#include "LB_Queue.h"

#define RX_MAX_SIZE 128

#define USER_SourceID 0x97
/* Reply-frame byte[1] differs per G0 board: legacy Gray used 0xA9, GrayV2 used 0xB0 */
#if defined(BOARD_GRAY)
  #define USER_ObjectID 0xA9
#elif defined(BOARD_GRAYV2)
  #define USER_ObjectID 0xB0
#else
  #define USER_ObjectID 0xB0   /* not used by HK32 boards */
#endif

typedef struct
{
  unsigned char Start;
	unsigned char SourceID;
	unsigned char ObjectID;
	unsigned char Length;
	unsigned char Index;
  unsigned char data[RX_MAX_SIZE];
	unsigned char crc;
	unsigned char End;
	
	unsigned char rxFlag;
	unsigned char StartFlag;
	
	unsigned int  USART1_RXLEN;
}agreement;

 

uint8_t __GetCRC(uint8_t *bufer,uint16_t Len);
void ReceiveDataBufer(queue *RxQueue,unsigned char *data,unsigned char Size);
unsigned char ParsIngFrame(queue *RxQueue,agreement *usart);

#endif
