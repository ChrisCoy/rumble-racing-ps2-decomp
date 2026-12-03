/* @orig func_001461D0 0x001461D0 */
#include "ps2types.h"

/* Applies boost impulse along forward axis, updates local velocity, gear, and RPM. */
void car_apply_boost_impulse(f32 f12, f32 f13, f32 f14, void *car_arg) {
    (void)f12;
    u8 *s0 = (u8 *)car_arg;
    u8 *s2 = *(u8 **)(s0 + 0x7c);
    u8 *s1 = *(u8 **)(s0 + 0x0c);
    f32 f23 = *(f32 *)(s2 + 0x30) + f13;
    f32 f21 = f23 - *(f32 *)(s1 + 0x78);
    f32 f24 = f14 + (f21 / 2.0f);
    s32 gear;

    if (f24 + *(f32 *)(s1 + 0x78) > f23) {
        f24 = f21;
    }

    {
        f32 *v60 = (f32 *)(s1 + 0x60);
        const f32 *vc0 = (const f32 *)(s1 + 0xc0);
        v60[0] += vc0[0] * f24;
        v60[1] += vc0[1] * f24;
        v60[2] += vc0[2] * f24;
        v60[3] += vc0[3] * f24;

        /* vcallms 0x160: M^T * v60.xyz, w passes v60.w through */
        {
            const f32 *m = (const f32 *)(s1 + 0xa0);
            f32 *v70 = (f32 *)(s1 + 0x70);
            v70[0] = m[0] * v60[0] + m[1] * v60[1] + m[2]  * v60[2];
            v70[1] = m[4] * v60[0] + m[5] * v60[1] + m[6]  * v60[2];
            v70[2] = m[8] * v60[0] + m[9] * v60[1] + m[10] * v60[2];
            v70[3] = v60[3];
        }

        *(f32 *)(s1 + 0x154) = ps2_sqrtf((v60[0] * v60[0] + v60[1] * v60[1]) + v60[2] * v60[2]);
    }

    gear = 3;
    while (gear > 0) {
        if (*(f32 *)(s1 + 0x154) > *(f32 *)(s2 + 0x20 + gear * 4)) {
            break;
        }
        gear--;
    }

    gear += 1;
    if (*(s8 *)(s0 + 0x150) < gear) {
        *(s8 *)(s0 + 0x150) = (s8)gear;
    }

    {
        s32 cur_gear = *(s8 *)(s0 + 0x150);
        f32 ratio = *(f32 *)(s0 + 0x158 + cur_gear * 4);
        f32 rpm;
        *(f32 *)(s0 + 0x154) = ratio;
        rpm = ratio * ((60.0f * (*(f32 *)(s1 + 0x154) / *(f32 *)(s0 + 0x1b8))) / 6.2831854820251465f);
        if (rpm > *(f32 *)(s2 + 4)) {
            rpm = *(f32 *)(s2 + 4);
        }
        *(f32 *)(s0 + 0x140) = rpm;
        *(f32 *)(s0 + 0x144) = rpm;
        *(f32 *)(s0 + 0x14c) = rpm * *(f32 *)(s0 + 0x148);
    }
}
