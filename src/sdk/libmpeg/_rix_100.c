/* @orig func_001034D0 0x001034D0 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _rix_100 - PS2 libmpeg luma motion compensation (avg=1, horiz=0, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _rix_100(LibmpegMcCtx *ctx)
{
    libmpeg_mc_luma(ctx, 1, 0, 0);
}
