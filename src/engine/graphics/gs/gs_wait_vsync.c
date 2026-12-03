#include "ps2types.h"

extern s32 sceGsSyncV(void);

/* Waits for VSync (sceGsSyncV) and records interlace field parity in D_001EF380 ($gp-0x2370). */
void gs_wait_vsync(void)
{
    GP16(-0x2370) = (sceGsSyncV() == 0);
}
