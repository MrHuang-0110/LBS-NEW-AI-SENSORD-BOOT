#include "bsp.h"

typedef  void (*iapfun)(void);				//定义一个函数类型的参数.   
iapfun  Aplication;

queue     DownLoadQueue;
agreement DownLoadAnalysis;
 
extern unsigned char   iap8ByteBufer[512];


//设置栈顶地址
//addr:栈顶地址
__asm void MSR_MSP(unsigned int addr) 
{
    MSR MSP, r0 			//set Main Stack value
    BX r14
}

void JumptoUserAplication(void)
{ 
	  uint32_t ApplicationAddr = UserApplicationAddr;
		Aplication=(iapfun)*(volatile unsigned int*)(ApplicationAddr+4);		//用户代码区第二个字为程序开始地址(复位地址)		
		MSR_MSP(*(volatile unsigned int*)ApplicationAddr);
		Aplication();   
}

 

void bsp_driver_init(void)
{ 
  delay_init();
	USART_Config();
}
 
void UpdataPrograment(void)
{ 
 
	static uint32_t AplicationAddr = UserApplicationAddr;
 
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
           if(strcmp((char *)DownLoadAnalysis.data,(const char*)"Please Link") == 0)
				  { 
					    /*提示主机此传感器无程序*/		
		         COMXAnalysisProtocolSend(SourcID,0x09,"Not Aplication");			
				  }	     			  
				  break;
			}
			
			case 0x08:
			{ 
				   Version = atoi((const char*)DownLoadAnalysis.data);
          /*擦除软件版本*/
				  if(EarseSoftwareVersion() == FLASH_COMPLETE)
					{ 			 
					   if(Flash_WriteHalftByte(UuerVersionAddr,&Version,1) != FLASH_COMPLETE)
					  { 
					     EarseSoftwareVersion();
					     /*SofatWare Write Error*/		
		           COMXAnalysisProtocolSend(SourcID,0x08,"Write Version Error");
						   break;
					  }
            else
						{ 
							   Version = STMFLASH_ReadHalfWord(UuerVersionAddr);
							   memset(StrVersion,0,sizeof(StrVersion));
							   sprintf(StrVersion,"%d",Version);
						     COMXAnalysisProtocolSend(SourcID,0x08,StrVersion);
						}
              break;						
					}  
					break;
			}
			case 0xAA:
			{ 
				 /*Tram Data*/
				  memset(iap8ByteBufer,0,sizeof(iap8ByteBufer));
			  	memcpy(iap8ByteBufer,DownLoadAnalysis.data,DownLoadAnalysis.Length);
				  if(iap_write_appbin(AplicationAddr,iap8ByteBufer,DownLoadAnalysis.Length)!=FLASH_COMPLETE)
					{ 
					   AplicationAddr = 0;
						 COMXAnalysisProtocolSend(SourcID,0xAA,"Flash Write Error");
						 break;
					}
					else
					{ 
						 AplicationAddr+=DownLoadAnalysis.Length; //地址偏移
					   COMXAnalysisProtocolSend(SourcID,0xAA,"Flash Write OK");
					}
			   break;
			}
			case 0xBB:
			{ 
				
				 Version = atoi((const char*)DownLoadAnalysis.data);
				  if(EarseSoftwareVersion() == FLASH_COMPLETE)
					{ 			 
					   if(Flash_WriteHalftByte(UuerVersionAddr,&Version,2) != FLASH_COMPLETE)
					  { 
					     EarseSoftwareVersion();
					     /*SofatWare Write Error*/		
		           COMXAnalysisProtocolSend(SourcID,0xBB,"Version Error");
						   break;
					  }
            else
						{ 
               char FLASH_VERSION[4];
							 memset(FLASH_VERSION,0,sizeof(FLASH_VERSION));
							  
							 Version = STMFLASH_ReadHalfWord(UuerVersionAddr);
							 sprintf(FLASH_VERSION,"%d",Version);
							
		           COMXAnalysisProtocolSend(SourcID,0xBB,FLASH_VERSION);	
               break;						
						}							
					}						
			   break;
			}
			case 0xFE:
			{ 
			   /*GO TO Aplication*/
				 JumptoUserAplication();	
				 while(1);
			}
	 }
    
 }
 
}
 
