/* @orig func_0015D7B0 0x0015D7B0 */
#include "ps2types.h"

extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type);
extern u8 *cam_zone_alloc(void);
extern void heap_free(void *ctx);

/**
 * func_0015D7B0 - Initializes an allocated actor/track object from loaded resource data.
 *
 * Queries the resource manager (0x127D30) using tag 'tACT' (0x74414354), allocates an
 * instance via 0x15D670, converts position/rotation/scaling parameters (converting angles
 * from integer/degrees to radians), clamps boundary floats, updates flags, and registers it.
 */
void cam_zone_load_from_cact(u32 *ctx)
{
    u8 *res;
    u8 *src;
    u8 *dst;
    u32 rawFlags;
    u32 flags;
    u32 shifted;
    f32 clampVal;

    res = res_chunk_data((u8 *)*ctx, ctx[9], 0x74414354, ctx[8]);
    src = res - 4;

    dst = cam_zone_alloc();

    *(s16 *)(dst + 0x60) = *(s16 *)(src + 0x3e);

    *(f32 *)(dst + 0x10) = *(f32 *)(src + 0x08);
    *(f32 *)(dst + 0x14) = *(f32 *)(src + 0x0c);
    *(f32 *)(dst + 0x18) = *(f32 *)(src + 0x10);
    *(f32 *)(dst + 0x1c) = 1.0f;

    *(f32 *)(dst + 0x20) = *(f32 *)(src + 0x2c) / 2.0f;
    *(f32 *)(dst + 0x24) = *(f32 *)(src + 0x30) / 2.0f;
    *(f32 *)(dst + 0x30) = *(f32 *)(src + 0x34);
    *(u32 *)(dst + 0x34) = 0;
    *(f32 *)(dst + 0x38) = *(f32 *)(src + 0x38);

    *(f32 *)(dst + 0x40) = ((f32)*(s16 *)(src + 0x14) * 3.1415927f) / 2048.0f;
    *(f32 *)(dst + 0x44) = ((f32)*(s16 *)(src + 0x16) * 3.1415927f) / 2048.0f;
    *(f32 *)(dst + 0x48) = (*(f32 *)(src + 0x20) * 6.2831855f) / 360.0f;

    rawFlags = *(u32 *)(src + 0x18);
    *(u32 *)(dst + 0x64) = *(u32 *)(src + 0x1c);

    clampVal = *(f32 *)(src + 0x24);
    flags = rawFlags & 0x1ff;

    if (clampVal < 0.0f) {
        clampVal = 0.0f;
    } else if (clampVal > 0.4f) {
        clampVal = 0.4f;
    }
    *(f32 *)(dst + 0x4c) = clampVal;

    shifted = flags >> 1;
    *(f32 *)(dst + 0x58) = *(f32 *)(src + 0x40);
    *(s16 *)(dst + 0x50) = *(s16 *)(src + 0x3c);
    *(u32 *)(dst + 0x54) = 0;
    *(s16 *)(dst + 0x04) = *(s16 *)(src + 0x00);

    if (flags & 2) {
        shifted = ~shifted;
    }

    *(u32 *)(dst + 0x5c) = (flags & 1) | (shifted & ~1);

    heap_free(ctx);
}
