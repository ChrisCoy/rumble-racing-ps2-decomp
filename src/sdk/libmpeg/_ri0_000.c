/* @orig func_00102F50 0x00102F50 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _ri0_000 - PS2 libmpeg chroma motion compensation (avg=0, horiz=0, vert=0).
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _ri0_000(LibmpegMcCtx *ctx)
{
    libmpeg_mc_chroma(ctx, 0, 0, 0);
}
