/* @orig func_00135E90 0x00135E90 */
#include "ps2types.h"

extern u32 math_rand_next_b(void); /* func_00127E70 */
extern void fx_bolt_spawn_arc(void *a0, f32 *a1, f32 *a2); /* func_001AA670 */

void fx_emit_collision_sparks(f32 dt, void *arg0, void *arg1) {
    u8 *s1 = (u8 *)arg0;
    u8 *s0 = (u8 *)arg1;
    u8 *sub;

    if (s0 == NULL) {
        return;
    }

    sub = *(u8 **)s1;
    if (sub != NULL) {
        u8 *a0 = *(u8 **)(s0 + 0x0c);
        f32 val = *(f32 *)(a0 + 0xc4);
        if (val < 0.0f) val = -val;
        if (val < 0.9f) {
            f32 *v = (f32 *)(sub + 0x140);
            f32 lsq, inv;
            v[0] = *(f32 *)(a0 + 0xc0);
            v[1] = 0.0f;
            v[2] = *(f32 *)(a0 + 0xc8);
            v[3] = 0.0f;
            lsq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
            inv = ps2_rsqrt_div_rz(1.0f, lsq);
            v[0] *= inv;
            v[1] *= inv;
            v[2] *= inv;
            v[3] *= inv;

            {
                const f32 *up = (const f32 *)(sub + 0x130);
                f32 *right = (f32 *)(sub + 0x120);
                right[0] = up[1] * v[2] - up[2] * v[1];
                right[1] = up[2] * v[0] - up[0] * v[2];
                right[2] = up[0] * v[1] - up[1] * v[0];
                right[3] = 0.0f;
            }
        }
        ((u128 *)(s1 + 0x10))[0] = ((u128 *)(sub + 0x120))[0];
        ((u128 *)(s1 + 0x10))[1] = ((u128 *)(sub + 0x120))[1];
        ((u128 *)(s1 + 0x10))[2] = ((u128 *)(sub + 0x120))[2];
    } else {
        f32 *m = (f32 *)(s1 + 0x10);
        s32 i;
        for (i = 0; i < 16; i++) m[i] = 0.0f;
        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f; m[15] = 1.0f;
    }

    *(u128 *)(s1 + 0x40) = *(u128 *)(*(u8 **)(s0 + 0x0c) + 0xd0);

    {
        f32 t = *(f32 *)(s1 + 4) - dt;
        *(f32 *)(s1 + 4) = t;
        if (t <= 0.0f) {
            u32 r = (math_rand_next_b() << 9) >> 9;
            union { u32 u; f32 f; } cvt;
            cvt.u = r | 0x3f800000u;
            *(f32 *)(s1 + 4) = 0.5f + 2.0f * (cvt.f - 1.0f);
            *(u32 *)(s0 + 0x9f4) |= 0x200u;
            if (*(void **)(s1 + 8) != NULL) {
                f32 z0[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
                f32 z1[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
                fx_bolt_spawn_arc(*(void **)(s1 + 8), z0, z1);
            }
        }
    }
}
