/* @orig func_001B8AE0 0x001B8AE0 */
#include "ps2types.h"

extern void gs_wait_vsync(void);
extern void sceGsResetGraph(s16 mode, s16 inter, s16 omode, s16 ffmode);
extern void sceGsSetDefDispEnv(void *disp_env, s32 psm, s32 width, s32 height, s32 dx, s32 dy);
extern void sceGsPutDispEnv(void *disp_env);

/**
 * Resets the GS graph and configures a 512x448 display environment for MPEG/FMV playback.
 *
 * @orig func_001B8AE0
 */
void mpeg_gs_init_display(void)
{
    u8 disp_env[0x30] __attribute__((aligned(16)));

    gs_wait_vsync();
    sceGsResetGraph(0, 1, 2, 0);
    sceGsSetDefDispEnv(disp_env, 1, 0x200, 0x1C0, 0, 0);
    sceGsPutDispEnv(disp_env);
}
