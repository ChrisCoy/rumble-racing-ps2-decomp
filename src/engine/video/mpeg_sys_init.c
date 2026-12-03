/* @orig func_001B84D0 0x001B84D0 */
#include "ps2types.h"

extern void sceMpegInit(void);
extern u32 *D_001ED11C; /* 8-slot MPEG player table ($gp-0x45D4) */

/* Initializes libmpeg and clears the 8-slot MPEG stream-to-player table. */
void mpeg_sys_init(void) {
    s32 i;
    u32 offset = 0;

    sceMpegInit();
    for (i = 0; i < 8; i += 2) {
        *(u32 *)((u8 *)D_001ED11C + offset) = 0;
        *(u32 *)((u8 *)D_001ED11C + offset + 4) = 0;
        offset += 8;
    }
}
