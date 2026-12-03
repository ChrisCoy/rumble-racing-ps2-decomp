/* @orig func_001037F8 0x001037F8 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_110 - PS2 libmpeg luma motion compensation (avg=1, horiz=1, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_110(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 1, 0, 1);
}
