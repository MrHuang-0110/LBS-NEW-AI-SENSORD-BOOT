#include "bsp.h"


/*校验和计算 取低8位*/
uint8_t __GetCRC(uint8_t *bufer,uint16_t Len)
{ 
   uint16_t i = 0,myCRC = 0;
	 for(i = 0;i<Len;i++)
	{ 
	  myCRC+=bufer[i];
	}
	return (myCRC&0xFF);
}


/*放在接收服务函数里面，自动处理成每帧一个FLAG*/
void ReceiveDataBufer(queue *RxQueue,unsigned char *data,unsigned char Size)
{ 
  static volatile unsigned char StartFlag = 0,FramLength = 0,RecordTheLength = 0;
	volatile unsigned char Loop = 0;
 
	   if(StartFlag == 0)
		 { 
			    /*帧开始信号*/
		      if(data[0] == 0x5A)StartFlag = 1;
		 }
		 
		 if(StartFlag!=1)return;
		 
     for(Loop = 0;Loop<Size;Loop++)
		 { 
 
		    write_buff(RxQueue,data[Loop]);
			  RecordTheLength++;
			 
			  /*取出本次帧的长度*/
			  if(RecordTheLength == 4)
				{ 
				  FramLength = data[Loop];
				}
				
				/*看看是不是真的接收完了*/
				if(data[Loop] == 0xA5)
				{ 
					 /*比对帧的长度和实际接收的长度是否一致*/
				   if((FramLength+7) == RecordTheLength)
					 { 
					    DownLoadAnalysis.rxFlag++;
						  RecordTheLength = 0;/*清除记录长度标志*/
						  FramLength = 0;     /*清除帧长度标志*/
						  StartFlag = 0;      /*清除开始标志*/
					 }
				}
		 }
 
}

/*解析出接收到数据，填充整个协议结构体*/
unsigned char ParsIngFrame(queue *TxQueue,agreement *usart)
{ 
    unsigned char i = 0,len = 0;
	  unsigned char bufer[200];
	  unsigned char *bp = bufer;
	
	  usart->rxFlag--;
	
	  len = usart->USART1_RXLEN;
	
	  usart->USART1_RXLEN = 0;
	
    /*1.清空数据缓冲区*/
	  memset(bp,0,200);
	  memset(usart->data,0,RX_MAX_SIZE);
	  
	  /*2.将本帧数据全部提取出来*/
 
	  for(i = 0;i<len;i++)
	  { 
	     read_buff(TxQueue,&bp[i]);
 
   	}
 
 
		
		/*3.判断头帧和尾帧是否合法*/
	  if(bp[0] != 0x5A && bp[len-1] == 0xA5)
			  return 0;
			
    
		/*1.Check Start info*/
		usart->Start = bp[0];	
 
		/*2.Get SourceHead*/		 
		usart->SourceID = bp[1];
 
		/*3.Get OBJHead*/		 
		usart->ObjectID = bp[2];			
 
    /*4.Get Length*/
		usart->Length = bp[3];
 
		/*5.Get Index*/
		usart->Index = bp[4];
    if(usart->Index == 0xAA)
		{ 
		   usart->Index = bp[4];
		}
		len = usart->Length;
   
		/*6.Get data*/
		bp+=5;
		memcpy(usart->data,bp,len);
    
    /*7.Get CRC*/
		bp = bufer;
		usart->crc = __GetCRC(bp,usart->Length+5);
		/*Check Crc*/
		if(usart->crc != bp[usart->Length+5])
		{ 
		   printf("CRC Error!\r\n"); 
			return 0;
		} 
		return 1;   
}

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

