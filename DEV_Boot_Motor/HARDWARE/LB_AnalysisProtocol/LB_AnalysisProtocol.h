#ifndef __LB_ANALYSISPROTOCOL_H
#define __LB_ANALYSISPROTOCOL_H


#define RX_MAX_SIZE 128

#define USER_SourceID 0x97
#define USER_ObjectID 0xA1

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
void COMXAnalysisProtocolSend(unsigned char id,unsigned char index,char *data);
//void COMXAnalysisProtocolSend(unsigned char SourcID,unsigned char Index,char *data);

#endif
