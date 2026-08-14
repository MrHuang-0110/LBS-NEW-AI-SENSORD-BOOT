/*
 * Unified IAP bootloader main flow.
 * Compiled once for every board; board-specific behavior is reached
 * through the board abstraction (see board.h).
 */
#include "board.h"
#include "boot_config.h"
#include "LB_Queue.h"
#include "LB_AnalysisProtocol.h"
#include <string.h>
#include <stdio.h>

queue     DownLoadQueue;
agreement DownLoadAnalysis;

/*
 * Decide IAP vs app:
 *  - soft reset  -> erase the version marker and stay in IAP (force upgrade)
 *  - valid version slot -> jump to the application
 *  - otherwise -> stay in IAP
 */
static void ScanResetSource(void)
{
    if (board_is_soft_reset())
    {
        board_erase_version();
        board_soft_reset_hook();
        return;
    }

    if (!board_has_valid_version())
    {
        return;
    }

    board_deinit();
    board_jump_to_app();          /* never returns */
}

/*
 * Upgrade protocol main loop (never returns).
 * Frame: 0x5A | SourceID | ObjectID | Length | Index | data[Length] | CRC8 | 0xA5
 * Index dispatch:
 *   0x09  query "Please Link"   -> reply "Not Aplication"
 *   0x08  0xBB write app version (replies the value read back)
 *   0xAA  write one firmware chunk (write pointer auto-increments)
 *   0xFE  jump to application
 */
static void boot_upgrade_loop(void)
{
    static uint32_t AplicationAddr = APP_BASE_ADDR;
    uint32_t Version;
    char StrVersion[4];

    while (1)
    {
        if (DownLoadAnalysis.rxFlag == 0) continue;
        if (0 == ParsIngFrame(&DownLoadQueue, &DownLoadAnalysis)) continue;

        switch (DownLoadAnalysis.Index)
        {
        case 0x09:
            if (strcmp((char *)DownLoadAnalysis.data, "Please Link") == 0)
            {
                board_send(0x09, "Not Aplication");
            }
            break;

        case 0x08:
        case 0xBB:
            if (board_write_version(DownLoadAnalysis.data, DownLoadAnalysis.Length) == 0)
            {
                Version = board_read_version();
                memset(StrVersion, 0, sizeof(StrVersion));
                sprintf(StrVersion, "%d", Version);
                board_send(DownLoadAnalysis.Index, StrVersion);
            }
            else
            {
                board_erase_version();
                board_send(DownLoadAnalysis.Index, "Write Version Error");
            }
            break;

        case 0xAA:
            if (board_write_app(AplicationAddr, DownLoadAnalysis.data, DownLoadAnalysis.Length) != 0)
            {
                AplicationAddr = 0;
                board_send(0xAA, "Flash Write Error");
            }
            else
            {
                AplicationAddr += DownLoadAnalysis.Length;
                board_send(0xAA, "Flash Write OK");
            }
            break;

        case 0xFE:
            board_deinit();
            board_jump_to_app();
            while (1) { }
        }
    }
}

int main(void)
{
    board_init();
    ScanResetSource();

    while (1)
    {
        boot_upgrade_loop();      /* never returns */
    }
}
