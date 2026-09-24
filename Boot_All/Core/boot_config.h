#ifndef __BOOT_CONFIG_H
#define __BOOT_CONFIG_H

/*
 * Board selection macros - injected by the Keil target "C/C++ Define" field:
 *   HK32 family : BOARD_COLOR / BOARD_MOTOR / BOARD_SMALLMOTOR / BOARD_MAGNETIC_SENSOR
 *   STM32G0 family : BOARD_GRAY / BOARD_GRAYV2
 */

#if defined(BOARD_COLOR) || defined(BOARD_MOTOR) || defined(BOARD_SMALLMOTOR) || \
    defined(BOARD_MAGNETIC_SENSOR)
  #define BOARD_FAMILY_HK32      1
#elif defined(BOARD_GRAY) || defined(BOARD_GRAYV2)
  #define BOARD_FAMILY_STM32G0   1
#else
  #error "No board macro defined: BOARD_COLOR / BOARD_MOTOR / BOARD_SMALLMOTOR / BOARD_MAGNETIC_SENSOR / BOARD_GRAY / BOARD_GRAYV2"
#endif

/* ---------- Source ID per board (protocol byte[1]/reply) ---------- */
#if defined(BOARD_COLOR)
  #define BOARD_SOURCE_ID    0xA2
#elif defined(BOARD_MOTOR)
  #define BOARD_SOURCE_ID    0xA1
#elif defined(BOARD_SMALLMOTOR)
  #define BOARD_SOURCE_ID    0xA6
#elif defined(BOARD_MAGNETIC_SENSOR)
  #define BOARD_SOURCE_ID    0xE0
#elif defined(BOARD_FAMILY_STM32G0)
  /* G0 replies use fixed 0xA9|USER_SourceID inside SendCOMdata(); value here is a placeholder */
  #define BOARD_SOURCE_ID    0x97
#endif

/* ---------- Flash layout ---------- */
#if defined(BOARD_FAMILY_HK32)
  #define APP_BASE_ADDR       0x08002000   /* application base address  */
  #define APP_VERSION_ADDR    0x08001900   /* app-version slot          */
  /* legacy names used by the HK32 flash layer */
  #define UuerVersionAddr     APP_VERSION_ADDR
  #define UserApplicationAddr APP_BASE_ADDR
#else
  /* STM32G0: keep stmflash.h names AplicationAddr / AplicationVERSION */
  #define APP_BASE_ADDR       0x08003800
  #define APP_VERSION_ADDR    0x08007900
#endif

#endif
