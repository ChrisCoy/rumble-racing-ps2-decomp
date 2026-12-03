/* @orig func_00103628 0x00103628 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_101 - PS2 libmpeg luma motion compensation (avg=1, horiz=0, vert=1).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_101(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 1, 1, 0);
}
