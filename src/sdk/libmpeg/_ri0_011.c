/* @orig func_001033D0 0x001033D0 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_011 - PS2 libmpeg chroma motion compensation (avg=0, horiz=1, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_011(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 0, 1, 1);
}
