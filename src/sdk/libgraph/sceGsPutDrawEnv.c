/* @orig func_00100930 0x00100930 */
#include "ps2types.h"

extern void printf(const char *str);

/*
 * sceGsPutDrawEnv / func_00100930:
 * Sends a GS drawing environment DMA packet via GIF (DMA channel 2).
 * Waits for any pending GIF transfer (CHCR.STR bit 8) to complete with a timeout counter.
 * Configures QWC, MADR (converting SPR address if applicable), and triggers CHCR.
 */
s32 sceGsPutDrawEnv(const u64 *env) {
    volatile u32 *const d2_chcr = (volatile u32 *)0x1000A000;
    volatile u32 *const d2_madr = (volatile u32 *)0x1000A010;
    volatile u32 *const d2_qwc  = (volatile u32 *)0x1000A020;
    u32 count;
    u32 madr;

    if (*d2_chcr & 0x100) {
        count = 0;
        do {
            if (count > 0x1000000) {
                printf((const char *)0x1E59B8);
                return -1;
            }
            count++;
        } while (*d2_chcr & 0x100);
    }

    *d2_qwc = ((u32)(*env) & 0x7FFF) + 1;

    if (((u32)env & 0x70000000) == 0x70000000) {
        madr = ((u32)env & 0x0FFFFFFF) | 0x80000000;
    } else {
        madr = (u32)env & 0x0FFFFFFF;
    }
    *d2_madr = madr;

    *d2_chcr = 0x101;

    return 0;
}
