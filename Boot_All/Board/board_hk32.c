/*
 * Board abstraction implementation for the HK32F030M family
 * (Color / Motor / SmallMotor).
 */
#include "hk32_board.h"

typedef void (*iapfun)(void);
iapfun Aplication;

extern unsigned char iap8ByteBufer[128];

/* set the main stack pointer - must not return through C code path */
__asm void MSR_MSP(unsigned int addr)
{
    MSR MSP, r0
    BX r14
}

void JumptoUserAplication(void)
{
    uint32_t ApplicationAddr = UserApplicationAddr;
    Aplication = (iapfun)*(volatile unsigned int*)(ApplicationAddr + 4); /* reset vector */
    MSR_MSP(*(volatile unsigned int*)ApplicationAddr);                   /* app stack top */
    Aplication();
}

void board_init(void)
{
    delay_init();
    USART_Config();              /* also calls init_buff(&DownLoadQueue) */
}

uint8_t board_is_soft_reset(void)
{
    if (RCC_GetFlagStatus(RCC_FLAG_SFTRST) != RESET)
    {
        RCC_ClearFlag();
        return 1;
    }
    return 0;
}

void board_erase_version(void)
{
    EarseSoftwareVersion();
}

uint8_t board_has_valid_version(void)
{
    return (STMFLASH_ReadHalfWord(UuerVersionAddr) != 0);
}

uint8_t board_write_version(const uint8_t *data, uint8_t len)
{
    unsigned short Version;

    if (EarseSoftwareVersion() != FLASH_COMPLETE) return 1;

    Version = (unsigned short)atoi((const char *)data);
    if (Flash_WriteHalftByte(UuerVersionAddr, &Version, 1) != FLASH_COMPLETE) return 1;

    return 0;
}

uint32_t board_read_version(void)
{
    return STMFLASH_ReadHalfWord(UuerVersionAddr);
}

uint8_t board_write_app(uint32_t addr, const uint8_t *data, uint32_t len)
{
    memset(iap8ByteBufer, 0, sizeof(iap8ByteBufer));
    memcpy(iap8ByteBufer, data, len);
    if (iap_write_appbin(addr, iap8ByteBufer, len) != FLASH_COMPLETE) return 1;
    return 0;
}

void board_deinit(void)
{
    /* HK32 bootloader does not de-init the UART before jumping */
}

void board_jump_to_app(void)
{
    JumptoUserAplication();      /* never returns */
}

void board_send(uint8_t index, const char *data)
{
    COMXAnalysisProtocolSend(SourcID, index, (char *)data);
}

void board_soft_reset_hook(void)
{
#if defined(BOARD_COLOR)
    delay_ms(5);                 /* Color keeps a 5 ms delay after version erase */
#endif
}
