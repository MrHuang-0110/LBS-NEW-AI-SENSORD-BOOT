#include "stmflash.h"
#include "stm32g0xx_hal.h"
#include <string.h>

 
void FLASH_unlock(void)
{
	FLASH->KEYR=FLASH_KEY1;//写入解锁序列.
	FLASH->KEYR=FLASH_KEY2;
}

void FLASH_lock(void)
{
	SET_BIT(FLASH->CR,FLASH_CR_LOCK);//锁定FLASH
}

u8 FLASH_GetStatus(void)
{
	u32 res;
	res=FLASH->SR;
	if(res & FLASH_SR_BSY1) return 1;//flash忙
	else if(res & FLASH_SR_PROGERR) return 2;//编程错误
	else if(res &  FLASH_SR_WRPERR) return 3;//写保护错误
	else if(res & FLASH_SR_OPERR) return 4;//操作错误
	return 0;//操作完成	
}

u8 FLASH_wait_time(u32 times)
{
	u8 res;
	do
	{
		res=FLASH_GetStatus();//获取flash状态
		if(res !=1) break;//FLASH非忙，跳出
		HAL_Delay(1);
		times--;
	}while(times);
	if(times==0) res=0xff;//flash超时
	return res;//返回flash状态
}


//faddr:传入的地址
u8 FLASH_earse(u32 faddr)
{
	u8 res=0;
	u32 page;
	res=FLASH_wait_time(0x5FFF);//等待上次操作结束
	page=(faddr-FLASH_BASE)/FLASH_PAGE_SIZE;
	if(res==0)
	{
		FLASH_unlock();//解锁
		FLASH->SR = (FLASH_SR_OPERR  | FLASH_SR_PROGERR | FLASH_SR_WRPERR | \
                 FLASH_SR_PGAERR | FLASH_SR_SIZERR  | FLASH_SR_PGSERR |  \
                 FLASH_SR_MISERR | FLASH_SR_FASTERR |                    \
                 FLASH_SR_OPTVERR);//清除所有错误标志
		CLEAR_BIT(FLASH->CR,FLASH_CR_PNB_Msk);//清除原有页号设置
		SET_BIT(FLASH->CR,FLASH_CR_PER);//选择页擦除
		FLASH->CR |= (page<<FLASH_CR_PNB_Pos);//要擦除的页地址
		SET_BIT(FLASH->CR, FLASH_CR_STRT); //启动页擦除
		res=FLASH_wait_time(0X5FFF);//等待擦除结束
		if(res!=1)//flash非忙
		{
			CLEAR_BIT(FLASH->CR, FLASH_CR_PER);//关闭页擦除
			FLASH_lock();//flash上锁
		}
	}
	return res;
}

//擦除主储存分区全部数据
u8 FLASH_mass_earse(void)
{
	u8 res=0;
	__disable_irq();
	res=FLASH_wait_time(0x5FFF);//等待上次操作结束
	if(res==0)
	{
		FLASH_unlock();//解锁
		FLASH->SR = (FLASH_SR_OPERR  | FLASH_SR_PROGERR | FLASH_SR_WRPERR | \
                 FLASH_SR_PGAERR | FLASH_SR_SIZERR  | FLASH_SR_PGSERR |  \
                 FLASH_SR_MISERR | FLASH_SR_FASTERR |                    \
                 FLASH_SR_OPTVERR);//清除所有错误标志
		SET_BIT(FLASH->CR,FLASH_CR_MER1);//大量擦除
		SET_BIT(FLASH->CR, FLASH_CR_STRT); //启动页擦除
		res=FLASH_wait_time(0X5FFF);//等待擦除结束
		if(res!=1)//flash非忙
		{
			CLEAR_BIT(FLASH->CR, FLASH_CR_MER1);//关闭大量擦除位
			FLASH_lock();//flash上锁
		}
	}
	__enable_irq();
	return res;
}

//G0的MCU一次写入2个字64bit
//faddr：指定地址，data：写入的数据
u8 FLASH_write_four(u32 faddr,u64 data)
{
	u8 res;
	res=FLASH_wait_time(0Xff);//等待操作完成
	if(res==0)//flash空闲
	{
		FLASH_unlock();//解锁
		SET_BIT(FLASH->CR,FLASH_CR_PG);//编程使能
		*(u32*)faddr=data;
		*(u32*)(faddr + 4u)=(u32)(data>>32);
		res=FLASH_wait_time(0Xff);//等待操作完成
		if(res!=1)//非忙
		{
			CLEAR_BIT(FLASH->CR,FLASH_CR_PG);//关闭编程使能
			FLASH_lock();//flash上锁
		}
	}
	return res;
}

u8 STMFLASH_BUF[STM_SECTOR_SIZE];//最多是2K字节
u8 FLASH_write(u32 adder,u8 *pbuff,u32 para_size)
{
 
	u32 offsec;//页内偏移
	u32 offseclen;//页内剩余
	u32 addsec;//页地址
	u8 res;//状态标志位
	u32 n;
	__disable_irq();
	while(para_size)//仅写入完成后跳出
	{
		offsec=adder & (FLASH_PAGE_SIZE-1);//页内偏移
		offseclen=FLASH_PAGE_SIZE-offsec;//页剩余长度
		addsec=adder & (~(FLASH_PAGE_SIZE-1));//页地址
		if(offseclen>para_size) offseclen=para_size;//范围限制
		
		memcpy(STMFLASH_BUF,(u8*)addsec,FLASH_PAGE_SIZE);//拷贝flash原本页数据
		memcpy(STMFLASH_BUF + offsec,pbuff,offseclen);//flash改写部分的填充
		res=FLASH_earse(adder);//拷贝完成擦除页
		if(res==0xff) return res;//擦除超时返回
		//写入内部flash
		for(n=0;n<FLASH_PAGE_SIZE;n+=8)
		{
			res=FLASH_write_four(n+addsec,*(u64*)&STMFLASH_BUF[n]);//双字写入
			if(res==0xff)//写入超时跳出
				break;
		}
		adder=adder+offseclen;//下一个要写入数据地址
		para_size=para_size-offseclen;//还需要写入数据大小
		pbuff=pbuff+offseclen;//下一个要写入地址的位置
	}
	
  __enable_irq();
	return res;//返回状态
 
}

 
 
void STMFLASH_Write_NoCheck(u32 WriteAddr,u64 *pBuffer,u16 NumToWrite)   
{ 			 		 
	u16 i;
	for(i=0;i<NumToWrite;i++)
	{
		HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,WriteAddr,pBuffer[i]);
	  WriteAddr+=8;//地址增加2.
	}  
} 

void STMFLASH_Read(u32 ReadAddr,u64 *pBuffer,u16 NumToRead) 
{ 
	u16 i;
	for(i=0;i<NumToRead;i++)
	{
		pBuffer[i]=FLASH_read(ReadAddr);//读取2个字节.
		ReadAddr+=8;//偏移2个字节.	
	}   
}	

u32 FLASH_read(u32 adder)
{
  return *(vu32*)adder;
}


iapfun jump2app; 
  
//appxaddr:应用程序的起始地址
//appbuf:应用程序CODE.
//appsize:应用程序大小(字节).
u8 iap_write_appbin(u32 appxaddr,u8 *appbuf,u32 appsize)
{
	return FLASH_write(appxaddr,appbuf,appsize);
	
}

//跳转到应用程序段
//appxaddr:用户代码起始地址.
void iap_load_app(u32 appxaddr)
{
 
		jump2app=(iapfun)*(vu32*)(appxaddr+4);		//用户代码区第二个字为程序开始地址(复位地址)		
		MSR_MSP(*(vu32*)appxaddr);					//初始化APP堆栈指针(用户代码区的第一个字用于存放栈顶地址)
		jump2app();									//跳转到APP.
 
}		 

//设置栈顶地址
//addr:栈顶地址
__asm void MSR_MSP(u32 addr) 
{
    MSR MSP, r0 			//set Main Stack value
    BX r14
}


