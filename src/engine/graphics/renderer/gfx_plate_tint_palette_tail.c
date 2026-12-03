/* @orig func_001CB9A0 0x001CB9A0 */
#include "ps2types.h"

/* Loop-tail label of func_001CB860 (Ghidra split at the loop test `slti $v1, $t0, 0x10`). */
void gfx_plate_tint_palette_tail(const u8 *src, u8 *dst, const f32 *scale, s32 unused_a3, s32 i) {
    (void)unused_a3;
    for (; i < 16; i++) {
        dst[0] = (u8)(s32)((f32)src[0] * scale[0]);
        dst[1] = (u8)(s32)((f32)src[1] * scale[1]);
        dst[2] = (u8)(s32)((f32)src[2] * scale[2]);
        dst[3] = (u8)(s32)((f32)src[3] * scale[3]);
        src += 4;
        dst += 4;
    }
}
