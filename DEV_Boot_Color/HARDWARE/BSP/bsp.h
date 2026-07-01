#ifndef __BSP_H
#define __BSP_H

 
	
#include "hk32f030m.h" 
#include "stdlib.h"
#include "stdio.h"
#include "stdint.h"
#include "string.h"
#include "LB_FLASH.h"
#include "systick_delay.h"
#include "LB_Queue.h"
#include "LB_AnalysisProtocol.h"
#include "LB_USART.h"
extern queue     DownLoadQueue;
extern agreement DownLoadAnalysis;


#define SourcID  0xA2

void JumptoUserAplication(void);
void bsp_driver_init(void);
void UpdataPrograment(void);
void MSR_MSP(unsigned int addr); 
#endif
