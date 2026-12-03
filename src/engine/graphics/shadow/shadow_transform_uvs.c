/* @orig func_001CEB00 0x001CEB00 */
#include "ps2types.h"

/*
 * Applies a 2D affine / rotation-scale transformation around the center (0.5, 0.5)
 * to multiple vertex/UV coordinates across an array of structures (stride 0x80).
 */
void shadow_transform_uvs(f32 m00, f32 m10, f32 m01, f32 m11);

struct GlobalContext {
    u8 pad[0x170];
    u8 *items;
    s32 count;
};

extern struct GlobalContext *D_001EDB00;

void shadow_transform_uvs(f32 m00, f32 m10, f32 m01, f32 m11)
{
    struct GlobalContext *ctx = D_001EDB00;
    s32 count = ctx->count;
    u8 *ptr = ctx->items;

    f32 t0 = m00 * m01;
    f32 t1 = m10 * m01;
    f32 t2 = m00 * m11;
    f32 t3 = m10 * m11;

    if (count <= 0) {
        return;
    }

    f32 neg_t0 = -t0;
    f32 center = 0.5f;

    do {
        f32 u0 = *(f32 *)(ptr + 0x40) - center;
        f32 v0 = *(f32 *)(ptr + 0x48) - center;
        *(f32 *)(ptr + 0x40) = center + (t1 * u0 + neg_t0 * v0);
        *(f32 *)(ptr + 0x48) = center + (t2 * u0 + t3 * v0);

        f32 u1 = *(f32 *)(ptr + 0x50) - center;
        f32 v1 = *(f32 *)(ptr + 0x58) - center;
        *(f32 *)(ptr + 0x50) = center + (t1 * u1 + neg_t0 * v1);
        *(f32 *)(ptr + 0x58) = center + (t2 * u1 + t3 * v1);

        f32 u2 = *(f32 *)(ptr + 0x70) - center;
        f32 v2 = *(f32 *)(ptr + 0x78) - center;
        *(f32 *)(ptr + 0x70) = center + (t1 * u2 + neg_t0 * v2);
        *(f32 *)(ptr + 0x78) = center + (t2 * u2 + t3 * v2);

        if (*(s32 *)(ptr + 0x4c) != 0) {
            f32 u3 = *(f32 *)(ptr + 0x60) - center;
            f32 v3 = *(f32 *)(ptr + 0x68) - center;
            *(f32 *)(ptr + 0x60) = center + (t1 * u3 + neg_t0 * v3);
            *(f32 *)(ptr + 0x68) = center + (t2 * u3 + t3 * v3);
        }

        count--;
        ptr += 0x80;
    } while (count > 0);
}
