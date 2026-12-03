/* @orig func_00100AB0 0x00100AB0 */
#include "ps2types.h"

/*
 * Original name: sceGsSyncPath
 * Checks DMA and GS/VIF/GIF transmission status.
 * If mode == 0, waits for paths to be idle up to a timeout (0x1000000 iterations).
 * If a timeout occurs, dumps DMA/VIF/GIF registers via func_0011A8C8 and returns -1.
 * If mode != 0, returns a bitmask of busy paths (bits 0..4).
 */

extern void printf(const char *fmt, ...);

s32 sceGsSyncPath(s32 mode) {
    u32 count = 0;
    const char *msg;

    if (mode == 0) {
        /* Check VIF1 CHCR bit 8 (STR) */
        while (*(volatile u32 *)0x10009000 & 0x100) {
            if (count > 0x1000000) {
                msg = (const char *)0x001E59E8;
                goto timeout;
            }
            count++;
        }

        /* Check GIF CHCR bit 8 (STR) */
        while (*(volatile u32 *)0x1000A000 & 0x100) {
            if (count > 0x1000000) {
                msg = (const char *)0x001E5AC8;
                goto timeout;
            }
            count++;
        }

        /* Check VIF1 STAT bits */
        while (*(volatile u32 *)0x10003C00 & 0x1F000003) {
            if (count > 0x1000000) {
                msg = (const char *)0x001E5AF8;
                goto timeout;
            }
            count++;
        }

        /* Check VU1 status register via cfc2 $a2, $vi29 (0x4846e800) */
        while (1) {
            u32 vi29;
            {
            register u32 r2 __asm__("$2");
            __asm__ volatile(".word 0x4842e800" : "=r"(r2));
            vi29 = r2;
        }
            if (!(vi29 & 0x100)) {
                break;
            }
            if (count > 0x1000000) {
                msg = (const char *)0x001E5B28;
                goto timeout;
            }
            count++;
        }

        /* Check GIF STAT bits 10, 11 (APATH) */
        while (*(volatile u32 *)0x10003020 & 0xC00) {
            if (count > 0x1000000) {
                msg = (const char *)0x001E5B50;
                goto timeout;
            }
            count++;
        }

        return 0;

timeout:
        printf(msg);
        printf((const char *)0x001E5A18, *(volatile u32 *)0x10009000);
        printf((const char *)0x001E5A28, *(volatile u32 *)0x10009030);
        printf((const char *)0x001E5A38, *(volatile u32 *)0x10009010);
        printf((const char *)0x001E5A48, *(volatile u32 *)0x10009020);
        printf((const char *)0x001E5A58, *(volatile u32 *)0x1000A000);
        printf((const char *)0x001E5A68, *(volatile u32 *)0x1000A030);
        printf((const char *)0x001E5A78, *(volatile u32 *)0x1000A010);
        printf((const char *)0x001E5A88, *(volatile u32 *)0x1000A020);
        printf((const char *)0x001E5A98, *(volatile u32 *)0x10003C00);
        printf((const char *)0x001E5AB0, *(volatile u32 *)0x10003020);
        return -1;
    } else {
        u32 status = 0;
        u32 vi29;

        if (*(volatile u32 *)0x10009000 & 0x100) {
            status |= 0x1;
        }
        if (*(volatile u32 *)0x1000A000 & 0x100) {
            status |= 0x2;
        }
        if (*(volatile u32 *)0x10003C00 & 0x1F000003) {
            status |= 0x4;
        }
        {
            register u32 r2 __asm__("$2");
            __asm__ volatile(".word 0x4842e800" : "=r"(r2));
            vi29 = r2;
        }
        if (vi29 & 0x100) {
            status |= 0x8;
        }
        if (*(volatile u32 *)0x10003020 & 0xC00) {
            status |= 0x10;
        }

        return status;
    }
}
