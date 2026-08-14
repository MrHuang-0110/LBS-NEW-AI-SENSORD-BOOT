#ifndef __BOARD_H
#define __BOARD_H

#include <stdint.h>

/*
 * Board abstraction layer.
 * Implemented twice:
 *   - Board/board_hk32.c    (HK32F030M family : Color / Motor / SmallMotor)
 *   - Board/board_stm32g0.c (STM32G030 family : Gray / GrayV2)
 * Shared boot flow (Core/boot_main.c) only calls these functions.
 */

void    board_init(void);                        /* clock + UART + queue init */
uint8_t board_is_soft_reset(void);               /* 1 = soft reset (flag is cleared inside) */
void    board_erase_version(void);               /* clear the app-version marker */
uint8_t board_has_valid_version(void);           /* 1 = valid app version present (jump to app) */
uint8_t board_write_version(const uint8_t *data, uint8_t len); /* 0 = OK */
uint32_t board_read_version(void);
uint8_t board_write_app(uint32_t addr, const uint8_t *data, uint32_t len); /* 0 = OK */
void    board_deinit(void);                      /* shutdown peripherals before jumping to app */
void    board_jump_to_app(void);                 /* never returns */
void    board_send(uint8_t index, const char *data);            /* protocol reply */
void    board_soft_reset_hook(void);             /* board-specific code after version erase (Color: delay_ms(5)) */

#endif
