/* @orig func_00103BE8 0x00103BE8 */
#include "ps2types.h"
#include "sdk/libmpeg_mmi.h"

/*
 * _copyAddRefImage - add two 24x16 s16 macroblock buffers, clamp to [0, 255], pack to u8.
 * Uses R5900 128-bit MMI SIMD (include/sdk/libmpeg_mmi.h) to match native retail speed.
 */
void _copyAddRefImage(u8 *dst, const s16 *src1, const s16 *src2)
{
    libmpeg_mmi_copy_add_ref_image(dst, src1, src2);
}
