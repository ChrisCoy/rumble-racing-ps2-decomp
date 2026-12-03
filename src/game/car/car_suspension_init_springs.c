/* @orig func_001392D0 0x001392D0 */
#include "ps2types.h"

/**
 * Computes 4-wheel suspension spring stiffness, inverse travel, and damping
 * arrays at `susp+0x20..+0xA0` from the 6 four-wheel parameter vectors and
 * the vehicle mass/gravity scale factor.
 *
 * @orig func_001392D0
 */
void car_suspension_init_springs(f32 scale, u8 *susp, const f32 *v10, const f32 *v20, const f32 *v30, const f32 *v40, const f32 *v50, const f32 *v60)
{
    f32 *d20 = (f32 *)(susp + 0x20);
    f32 *d30 = (f32 *)(susp + 0x30);
    f32 *d40 = (f32 *)(susp + 0x40);
    f32 *d50 = (f32 *)(susp + 0x50);
    f32 *d60 = (f32 *)(susp + 0x60);
    f32 *d70 = (f32 *)(susp + 0x70);
    f32 *d80 = (f32 *)(susp + 0x80);
    f32 *d90 = (f32 *)(susp + 0x90);
    f32 *da0 = (f32 *)(susp + 0xa0);
    f32 inv_scale;
    s32 i;

    for (i = 0; i < 4; i++) {
        d20[i] = v10[i];
        d30[i] = v20[i];
        d40[i] = 1.0f / v20[i];
        d80[i] = v30[i];
        d90[i] = v40[i];
        da0[i] = v30[i] - v40[i];
        d50[i] = da0[i] * (1.0f / v20[i]);
    }
    inv_scale = 1.0f / scale;
    for (i = 0; i < 4; i++) {
        f32 sq = ps2_sqrtf(d50[i] * (v30[i] * inv_scale));
        d70[i] = sq * v60[i];
        d60[i] = sq * v50[i];
    }
}
