/* @orig func_0013A090 0x0013A090 */
#include "ps2types.h"

/*
 * func_0013A090: Computes wheel / suspension force or damping limits based on vehicle state,
 * slip angles, and steering parameters, outputting four float values (front/rear, left/right).
 */
/* The original never writes $v0, and its only caller (0013C818) re-reads $v0 after the jal (it held `mode`).
   Capture the caller's $v0 at entry and hand it back unchanged. */
u32 car_calc_tire_grip_limits(f32 max_limit, u8 *vehicle, s32 flag, s32 index, u32 mode,
                  u32 unused_arg, f32 *out1, f32 *out2, f32 *out3, f32 *out4)
{
    register u32 v0_in __asm__("$2");
    __asm__ volatile("" : "=r"(v0_in));
    u32 caller_v0 = v0_in;
    f32 limit;
    u8 *base_offset;

    if (max_limit <= 3100.9944f) {
        limit = max_limit;
    } else {
        limit = 3100.9944f;
    }

    base_offset = vehicle + 0x1a0;

    if ((*(u32 *)(vehicle + 0x1c) & 0x02000000) != 0) {
        *out1 = 0.0f;
        *out2 = 0.0f;
        *out3 = 0.0f;
        *out4 = 0.0f;
        *(f32 *)(vehicle + 0x698 + index * 4) = 2.0f;
        return caller_v0;
    }

    if ((mode & 3) != 0) {
        if (*(f32 *)(vehicle + 0x198) <= 0.0f) {
            u8 *p = base_offset + index * 4;
            *out1 = *(f32 *)(p + 0x5a0) * limit;
            *out2 = *(f32 *)(p + 0x590) * limit;
            if (flag == 0) {
                *out3 = *(f32 *)(p + 0x5a0) * limit;
                *out4 = *(f32 *)(p + 0x590) * limit;
            } else {
                *out3 = *(f32 *)(p + 0x5a0) * 0.5f * limit;
                *out4 = *(f32 *)(p + 0x590) * 0.5f * limit;
            }
        } else {
            u8 *p = base_offset + index * 4;
            *out1 = *(f32 *)(p + 0x5a0) * 0.323759f * limit;
            *out2 = *(f32 *)(p + 0x590) * 0.323759f * limit;
            *out3 = *(f32 *)(p + 0x5a0) * limit;
            *out4 = *(f32 *)(p + 0x590) * limit;
        }
    } else {
        if (*(f32 *)(vehicle + 0x198) > 0.0f) {
            u8 *p = base_offset + index * 4;
            *out1 = *(f32 *)(p + 0x5a0) * 0.368192f * limit;
            *out2 = *(f32 *)(p + 0x5a0) * 0.368192f * limit;
            *out3 = *(f32 *)(p + 0x5a0) * 0.5f * limit;
            *out4 = *(f32 *)(p + 0x590) * 0.5f * limit;
            *(f32 *)(vehicle + 0x698 + index * 4) = 2.0f;
        } else {
            f32 abs_val = *(f32 *)(vehicle + 0x6a8);
            if (abs_val < 0.0f) {
                abs_val = -abs_val;
            }

            s8 state = *(s8 *)(vehicle + 0x150);
            s32 gear = *(s32 *)(vehicle + 0x2b0 + index * 4);

            if (abs_val >= 1.0f || state < 0 || state >= 2 || *(f32 *)(vehicle + 0x190) == 0.0f ||
                (gear != 0 && gear != 1 && gear != 2)) {
                u8 *p = base_offset + index * 4;
                *(f32 *)(vehicle + 0x698 + index * 4) = 2.0f;
                *out1 = *(f32 *)(p + 0x5a0) * limit;
                *out2 = *(f32 *)(p + 0x5a0) * limit;
                *out3 = *(f32 *)(p + 0x5a0) * 0.75f * limit;
                *out4 = *(f32 *)(p + 0x590) * 0.75f * limit;
            } else {
                u8 *sub = *(u8 **)(vehicle + 0x0c);
                f32 angle = *(f32 *)(sub + 0x78);
                if (angle < 0.0f) {
                    angle = -angle;
                }

                f32 scale;
                if (angle < 1.5018656f) {
                    u8 *slot = vehicle + index * 4;
                    f32 timer = *(f32 *)(slot + 0x698);
                    if (timer <= 0.0f) {
                        scale = 1.0f;
                    } else {
                        f32 ratio = angle / 1.5018656f;
                        scale = 0.1f + 0.9f * ratio;
                        timer -= 0.01666f;
                        *(f32 *)(slot + 0x698) = timer;
                        if (timer < 0.0f) {
                            *(f32 *)(slot + 0x698) = 0.0f;
                        }
                        scale += (1.0f - scale) * (1.0f - *(f32 *)(vehicle + 0x698 + index * 4) / 2.0f);
                    }
                } else {
                    *(f32 *)(vehicle + 0x698 + index * 4) = 2.0f;
                    scale = 1.0f;
                }

                u8 *p = base_offset + index * 4;
                *out1 = *(f32 *)(p + 0x5a0) * scale * limit;
                *out2 = *(f32 *)(p + 0x5a0) * scale * limit;
                *out3 = *(f32 *)(p + 0x5a0) * 0.5f * limit;
                *out4 = *(f32 *)(p + 0x590) * 0.5f * limit;
            }
        }
    }

    f32 factor = *(f32 *)(vehicle + 0x9f0);
    if (factor < 1.0f) {
        if (factor <= 0.0f) {
            *out3 *= 0.45f;
            *out4 *= 0.45f;
        } else {
            f32 mult = 0.45f + 0.55f * factor;
            *out3 *= mult;
            *out4 = *out4 * (0.45f + 0.55f * *(f32 *)(vehicle + 0x9f0));
        }
    } else if (*(f32 *)(vehicle + 0x918) != 0.0f) {
        *out3 *= 0.75f;
        *out4 *= 0.75f;
    }

    u8 *sub = *(u8 **)(vehicle + 0x0c);
    f32 val_a4 = *(f32 *)(sub + 0xa4);
    if (val_a4 < 0.0f) {
        val_a4 = -val_a4;
    }

    f32 thresh = (*(u32 *)(vehicle + 0x9f4) & 0x10000) ? 0.85f : 0.7f;

    if (val_a4 > thresh) {
        f32 damp = 1.0f - val_a4;
        *out4 *= damp;
        *out3 *= damp;
    }

    sub = *(u8 **)(vehicle + 0x0c);
    f32 val_c4 = *(f32 *)(sub + 0xc4);
    if (val_c4 < 0.0f) {
        val_c4 = -val_c4;
    }

    if (val_c4 > thresh) {
        f32 damp = 1.0f - val_c4;
        *out2 *= damp;
        *out1 *= damp;
    } else if (*(f32 *)(sub + 0x154) < 3.0037313f && val_c4 > 0.0f) {
        f32 boost = 1.0f + (val_c4 / 0.7f);
        *out2 *= boost;
        *out1 *= boost;
    }
    return caller_v0;
}
