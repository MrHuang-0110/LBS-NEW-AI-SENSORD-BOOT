#include "bsp.h"
 
 
static void ScanResetSource(void)
{ 
 
	 /*看门狗复位检测*/
   if( RCC_GetFlagStatus(RCC_FLAG_SFTRST) != RESET)
	 { 
       /* 清除标志 */
      RCC_ClearFlag();
		  
		  /*擦除Version 版本区域*/
		  EarseSoftwareVersion();
		  return;
	 }
	 else
	 { 
		  /*先读取软件版本地址，如果没有，则更新失败，或刚出厂的板子*/
		  unsigned short Version = 0x0;

		  Version = STMFLASH_ReadHalfWord(UuerVersionAddr);
      
		  if(Version == 0x0)return;
		  
		  
		 /*有Aplication直接运行程序*/
      JumptoUserAplication();
      	
      /*走到这里，进行IAP升级*/			
	 }
	 
}
int main(void){
	  
 
    bsp_driver_init();

    ScanResetSource();
	 

    while (1)
   {
   	 UpdataPrograment();	 
		 delay_ms(5);
   }
}

  


