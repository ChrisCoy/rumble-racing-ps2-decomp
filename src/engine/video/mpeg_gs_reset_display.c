/* @orig func_001B8B40 0x001B8B40 */
#include "ps2types.h"

extern void gs_wait_vsync(void);
extern void sceGsResetGraph(s32 mode, s32 inter, s32 omode, s32 ffmode);

/**
 * Waits for VSync, resets the GS graph in frame mode (ffmode=1), and waits for
 * the next VSync around MPEG/FMV playback.
 *
 * @orig func_001B8B40
 */
void mpeg_gs_reset_display(void)
{
    gs_wait_vsync();
    sceGsResetGraph(0, 1, 2, 1);
    gs_wait_vsync();
}
