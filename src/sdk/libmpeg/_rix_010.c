/* @orig func_00103170 0x00103170 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_010 - PS2 libmpeg luma motion compensation (avg=0, horiz=1, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_010(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 0, 0, 1);
}
