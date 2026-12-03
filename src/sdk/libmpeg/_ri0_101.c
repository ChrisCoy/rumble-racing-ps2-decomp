/* @orig func_00103710 0x00103710 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_101 - PS2 libmpeg chroma motion compensation (avg=1, horiz=0, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_101(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 1, 1, 0);
}
