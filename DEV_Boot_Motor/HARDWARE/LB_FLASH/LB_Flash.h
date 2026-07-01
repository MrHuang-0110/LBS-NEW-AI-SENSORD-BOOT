#ifndef __LB_FLASH_H
#define __LB_FLASH_H



#define IAP_BUFER_16Byte_MAX      64
 

/*用户程序地址*/
#define UuerVersionAddr     0x08001900
#define UserApplicationAddr 0x08002000


//FLASH起始地址
#define STM32_FLASH_BASE 0x08000000 	//STM32 FLASH的起始地址
#define STM32_FLASH_SIZE 16 	 		   //所选STM32的FLASH容量大小(单位为K)

 
extern unsigned short  iapBufer[IAP_BUFER_16Byte_MAX];   
 

uint32_t iap_write_appbin(unsigned int appxaddr,unsigned char *appbuf,unsigned int appsize);
uint8_t VerificationBlock(unsigned int appaddr,unsigned short *appbuf,unsigned int appsize);
uint8_t EarseSoftwareVersion(void);
void STMFLASH_Read(unsigned int ReadAddr,unsigned short *pBuffer,unsigned short NumToRead);
unsigned short STMFLASH_ReadHalfWord(unsigned int faddr);
FLASH_Status Flash_WriteHalftByte(unsigned int addrStart,unsigned short *bufer,unsigned int len);
#endif
