#include "hk32_board.h"

/* 与旧工程 LB_FLASH.h 中一致 */
#define IAP_BUFER_16Byte_MAX      64

/*FLASH缓冲区*/  
unsigned char   iap8ByteBufer[128];
unsigned short  iapBufer[IAP_BUFER_16Byte_MAX]        /*__attribute__ ((at(RAM_IAP_BUFER_Addr)))*/; 



//读取指定地址的半字(16位数据)
//faddr:读地址(此地址必须为2的倍数!!)
//返回值:对应数据.
unsigned short STMFLASH_ReadHalfWord(unsigned int faddr)
{
	return *(volatile unsigned short*)faddr; 
}


uint8_t EarseSoftwareVersion(void)
{ 
	  FLASH_Status FlashState;
	
    FLASH_Unlock();
	
	  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_BSY | FLASH_FLAG_WRPERR);	
	
	  FlashState = FLASH_ErasePage(UuerVersionAddr);
	  
	  FLASH_Lock();
	
	  return FlashState;
}

//从指定地址开始读出指定长度的数据
//ReadAddr:起始地址
//pBuffer:数据指针
//NumToWrite:半字(16位)数
void STMFLASH_Read(unsigned int ReadAddr,unsigned short *pBuffer,unsigned short NumToRead)   	
{
	unsigned short i;
	for(i=0;i<NumToRead;i++)
	{
		pBuffer[i]=STMFLASH_ReadHalfWord(ReadAddr);//读取2个字节.
		ReadAddr+=2;//偏移2个字节.	
	}
}	

 

FLASH_Status Flash_WriteHalftByte(unsigned int addrStart,unsigned short *bufer,unsigned int len)
{ 
	uint16_t i = 0;
	uint32_t EndAddr = 0;
	uint32_t EraseCounter = 0x00; 	
	uint32_t Address = 0x00;				
	uint32_t NbrOfPage = 0x00;			
	
	 FLASH_Status FLASHStatus = FLASH_COMPLETE; 
   FLASH_Unlock();
   NbrOfPage =  (uint32_t)((len*2)/128);
	 if(len%128!=0)
	 { 
		  NbrOfPage++;
	 }		 
  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_BSY | FLASH_FLAG_WRPERR);	
  for(EraseCounter = 0; (EraseCounter < NbrOfPage) && (FLASHStatus == FLASH_COMPLETE); EraseCounter++)
  {
    FLASHStatus = FLASH_ErasePage(addrStart + (128 * EraseCounter));
	}
  Address = addrStart;
  EndAddr = (addrStart+(NbrOfPage*128));
  while((Address < EndAddr) && (FLASHStatus == FLASH_COMPLETE))
  {
 
    FLASHStatus = FLASH_ProgramHalfWord(Address, bufer[i++]);
    Address+=2;
  }
  FLASH_Lock();
	return FLASH_COMPLETE;
}
uint8_t VerificationBlock(unsigned int appaddr,unsigned short *appbuf,unsigned int appsize)
{ 
   uint16_t loop;
	 for(loop = 0;loop<appsize;loop++)
	{ 
	   if(STMFLASH_ReadHalfWord(appaddr+2) != appbuf[loop])return FLASH_ERROR_WRP;
	}
	return FLASH_COMPLETE;
}
 

//appxaddr:应用程序的起始地址
//appbuf:应用程序CODE.
//appsize:应用程序大小(字节).
uint32_t iap_write_appbin(unsigned int appxaddr,unsigned char *appbuf,unsigned int appsize)
{	
	uint16_t t;
	uint16_t i=0;
	uint16_t temp;
	uint32_t fwaddr=appxaddr;//当前写入的地址
	uint8_t *dfu=appbuf;
	
	for(t=0;t<appsize;t+=2)
	{						    
		temp=(uint16_t)dfu[1]<<8;
		temp+=(uint16_t)dfu[0];	  
		dfu+=2;//偏移2个字节
		iapBufer[i++]=temp;	    
	}
	
	/*写*/
  //	__set_PRIMASK(1);
	if(FLASH_COMPLETE!=Flash_WriteHalftByte(fwaddr,iapBufer,i))
		return FLASH_ERROR_WRP;
  //	__set_PRIMASK(0);//开总中断	 
	
//	/*校验*/
//	 return VerificationBlock(appxaddr,iapBufer,appsize/2);
	 return FLASH_COMPLETE;
	
}
