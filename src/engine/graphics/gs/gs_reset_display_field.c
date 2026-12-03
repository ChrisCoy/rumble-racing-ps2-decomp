#include "ps2types.h"

extern void gs_wait_vsync(void);                                              /* func_00122810 */
extern void sceGsResetGraph(s32 mode, s32 interlace, s32 omode, s32 ffmode);  /* func_001000C0 */

/*
 * gs_reset_display_field (@orig func_001CC3D0)
 *
 * Waits for VSync, resets GS in NTSC interlaced field mode (ffmode=1), and
 * waits one more VSync.
 */
void gs_reset_display_field(void)
{
    gs_wait_vsync();
    sceGsResetGraph(0, 1, 2, 1);
    gs_wait_vsync();
}
