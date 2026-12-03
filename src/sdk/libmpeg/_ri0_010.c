/* @orig func_00103220 0x00103220 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_010 - PS2 libmpeg chroma motion compensation (avg=0, horiz=1, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_010(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 0, 0, 1);
}
