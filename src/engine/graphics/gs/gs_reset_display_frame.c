#include "ps2types.h"

extern void gs_wait_vsync(void);                                                    /* func_00122810 */
extern void sceGsResetGraph(s16 mode, s16 interlace, s16 omode, s16 ffmode);        /* func_001000C0 */
extern void sceGsSetDefDispEnv(void *env, s32 psm, s32 w, s32 h, s32 dx, s32 dy);   /* func_00100248 */
extern void sceGsPutDispEnv(void *env);                                             /* func_001004B8 */

/*
 * gs_reset_display_frame (@orig func_001CC370)
 *
 * Waits for VSync, resets GS in NTSC interlaced frame mode (ffmode=0), and
 * sets a 512x448 24-bit display environment.
 */
void gs_reset_display_frame(void)
{
    u8 disp_env[48];

    gs_wait_vsync();
    sceGsResetGraph(0, 1, 2, 0);
    sceGsSetDefDispEnv(disp_env, 1, 0x200, 0x1C0, 0, 0);
    sceGsPutDispEnv(disp_env);
}
