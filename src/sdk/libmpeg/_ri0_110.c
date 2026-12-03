/* @orig func_001038D8 0x001038D8 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_110 - PS2 libmpeg chroma motion compensation (avg=1, horiz=1, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_110(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 1, 0, 1);
}
