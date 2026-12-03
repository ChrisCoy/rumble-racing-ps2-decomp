/* @orig func_00147930 0x00147930 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void fx_spawn_car_debris(void *arg); /* func_00136080 */
extern void phys_body_reset_pose(void *arg, s32 mode); /* func_00147610 */
extern void phys_update_surface_height(f32 a0, f32 a1, void *a2, void *a3, void *t0, s32 t1); /* func_001480A0 */
extern void phys_body_add_force(void *dst, const void *src); /* func_00148700 */

/*
 * func_00147930
 * Updates object timers, forces, and alignment/collision state based on delta time.
 */
u32 phys_body_update_buoyancy(void *obj, f32 dt) {
    u8 *self = (u8 *)obj;
    u8 *child_0c = *(u8 **)(self + 0xc);
    u8 *child_10 = *(u8 **)(self + 0x10);
    f32 dt_val = dt;

    *(f32 *)(child_10 + 0x70) += dt;
    *(f32 *)(child_10 + 0x74) += dt;

    f32 timer_1e0 = *(f32 *)(child_10 + 0x1e0);
    if (timer_1e0 > 0.0f) {
        timer_1e0 -= dt_val;
        *(f32 *)(child_10 + 0x1e0) = timer_1e0;
        if (timer_1e0 < 0.0f) {
            *(f32 *)(child_10 + 0x1e0) = 0.0f;
        }
    }

    u32 flags_1c = *(u32 *)(self + 0x1c);
    if (flags_1c & 0x100000) {
        f32 diff_y = *(f32 *)(child_10 + 0x78) - *(f32 *)(child_0c + 0xd4);
        if (diff_y > 0.0f) {
            u128 qv1, qv2;
            f32 scale1 = -*(f32 *)(child_0c + 0x160) * 2.5f;
            {
                const f32 *src60 = (const f32 *)(child_0c + 0x60);
                f32 *dst = (f32 *)&qv1;
                for (int k = 0; k < 4; k++) dst[k] = src60[k] * scale1;
            }
            phys_body_add_force(child_0c, &qv1);

            f32 scale2 = -*(f32 *)(child_0c + 0x148) * 1.5f;
            {
                const f32 *src80 = (const f32 *)(child_0c + 0x80);
                f32 *v10 = (f32 *)(child_0c + 0x10);
                f32 *dst = (f32 *)&qv1;
                for (int k = 0; k < 4; k++) {
                    dst[k] = src80[k] * scale2;
                    v10[k] += dst[k];
                }
            }
            *(u32 *)((u8 *)&qv1 + 0x0) = 0;
            *(f32 *)((u8 *)&qv1 + 0x4) = (*(f32 *)(child_0c + 0x160) * diff_y) * 5.0f;
            *(u32 *)((u8 *)&qv1 + 0x8) = 0;
            *(u32 *)((u8 *)&qv1 + 0xc) = 0;
            phys_body_add_force(child_0c, &qv1);

            if (*(f32 *)(child_0c + 0x154) > 1.5625f) {
                fx_spawn_car_debris(self);
            }
        }
    }

    flags_1c = *(u32 *)(self + 0x1c);
    if (flags_1c & 0x200000) {
        f32 param_f12 = (flags_1c & 0x40000000) ? 6.25f : 0.0f; /* 0x40C80000 */
        phys_update_surface_height(param_f12, dt_val, *(void **)(self + 0xc), *(void **)(self + 0x10), self + 0x2c, 1);
    }

    flags_1c = *(u32 *)(self + 0x1c);
    if (flags_1c & 0x40000000) {
        f32 timer_20 = *(f32 *)(self + 0x20);
        if (timer_20 == 0.0f) {
            if (flags_1c & 0x1000000) {
                *(f32 *)(self + 0x20) = 3.0f;
            } else {
                *(f32 *)(self + 0x20) = 6.0f;
            }
        } else {
            timer_20 -= dt_val;
            *(f32 *)(self + 0x20) = timer_20;
            if (timer_20 <= 0.0f) {
                *(f32 *)(self + 0x20) = 0.0f;
                *(u32 *)(self + 0x1c) |= 0x800000;
            }
        }
    }

    *(u32 *)(self + 0x1c) &= 0xb7b7ffff;
    flags_1c = *(u32 *)(self + 0x1c);

    if (flags_1c & 0x2000000) {
        f32 timer_24 = *(f32 *)(self + 0x24) - dt_val;
        *(f32 *)(self + 0x24) = timer_24;
        flags_1c = *(u32 *)(self + 0x1c);
        if (!(flags_1c & 0x20000000)) {
            if (timer_24 < 0.0f) {
                *(u32 *)(self + 0x1c) = flags_1c & 0xfdff7fff;
                *(f32 *)(self + 0x24) = 1.0f;
            }
        }
    }

    flags_1c = *(u32 *)(self + 0x1c);
    if ((flags_1c & 0x20000000) && (*(u32 *)(child_0c + 0x144) & 0x20000000)) {
        *(u32 *)(self + 0x1c) = flags_1c | 0x4000000;
    }

    child_10 = *(u8 **)(self + 0x10);
    if (*(f32 *)(child_10 + 0x74) < 0.09f) {
        flags_1c = *(u32 *)(self + 0x1c);
        if (flags_1c & 0x20000000) {
            *(u32 *)(self + 0x1c) = flags_1c | 0x80000;
            if (*(f32 *)(child_0c + 0x16c) < *(f32 *)(child_0c + 0x160)) {
                if (*(f32 *)(child_0c + 0x154) < 0.625f) {
                    u8 mode = *(u8 *)(child_10 + 0x1e4);
                    if (mode == 2) {
                        f32 f2 = *(f32 *)(child_10 + 0x128) * *(f32 *)(child_0c + 0xb8)
                               + *(f32 *)(child_10 + 0x124) * *(f32 *)(child_0c + 0xb4)
                               + *(f32 *)(child_10 + 0x120) * *(f32 *)(child_0c + 0xb0)
                               + *(f32 *)(child_10 + 0x12c) * *(f32 *)(child_0c + 0xbc);
                        f32 abs_f2 = (f2 < 0.0f) ? -f2 : f2;
                        if (abs_f2 > 0.985f) {
                            *(u32 *)(self + 0x1c) = (*(u32 *)(self + 0x1c) & 0xfdff7fff) | 0x8000000;
                            *(f32 *)(self + 0x24) = 1.0f;
                            *(u128 *)(child_0c + 0x80) = (u128){0, 0};
                        } else if (abs_f2 < 0.015f) {
                            *(u32 *)(self + 0x1c) = (*(u32 *)(self + 0x1c) & 0xfdff7fff) | 0x8000000;
                            *(f32 *)(self + 0x24) = 1.0f;
                            *(u128 *)(child_0c + 0x80) = (u128){0, 0};
                        }
                    } else if (mode == 0) {
                        f32 dot_a = *(f32 *)(child_10 + 0x128) * *(f32 *)(child_0c + 0xa8)
                                  + *(f32 *)(child_10 + 0x124) * *(f32 *)(child_0c + 0xa4)
                                  + *(f32 *)(child_10 + 0x120) * *(f32 *)(child_0c + 0xa0)
                                  + *(f32 *)(child_10 + 0x12c) * *(f32 *)(child_0c + 0xac);
                        f32 abs_a = (dot_a < 0.0f) ? -dot_a : dot_a;

                        if (abs_a > 0.985f) {
                            *(u32 *)(self + 0x1c) |= 0x8000000;
                            if (!(*(u32 *)(self + 0x1c) & 0x1000000)) {
                                phys_body_reset_pose(self, 0);
                                goto done_alignment;
                            }
                        } else {
                            f32 dot_b = *(f32 *)(child_10 + 0x128) * *(f32 *)(child_0c + 0xb8)
                                      + *(f32 *)(child_10 + 0x124) * *(f32 *)(child_0c + 0xb4)
                                      + *(f32 *)(child_10 + 0x120) * *(f32 *)(child_0c + 0xb0)
                                      + *(f32 *)(child_10 + 0x12c) * *(f32 *)(child_0c + 0xbc);
                            f32 abs_b = (dot_b < 0.0f) ? -dot_b : dot_b;

                            if (abs_b > 0.985f) {
                                flags_1c = *(u32 *)(self + 0x1c);
                                if (!(flags_1c & 0x1000000)) {
                                    *(u32 *)(self + 0x1c) = flags_1c | 0x8000000;
                                    phys_body_reset_pose(self, 1);
                                } else if (dot_b < 0.0f) {
                                    *(u32 *)(self + 0x1c) = flags_1c | 0x8000000;
                                }
                            } else {
                                f32 dot_c = *(f32 *)(child_10 + 0x128) * *(f32 *)(child_0c + 0xc8)
                                          + *(f32 *)(child_10 + 0x124) * *(f32 *)(child_0c + 0xc4)
                                          + *(f32 *)(child_10 + 0x120) * *(f32 *)(child_0c + 0xc0)
                                          + *(f32 *)(child_10 + 0x12c) * *(f32 *)(child_0c + 0xcc);
                                f32 abs_c = (dot_c < 0.0f) ? -dot_c : dot_c;

                                if (abs_c > 0.985f) {
                                    *(u32 *)(self + 0x1c) |= 0x8000000;
                                    if (!(*(u32 *)(self + 0x1c) & 0x1000000)) {
                                        phys_body_reset_pose(self, 2);
                                    }
                                }
                            }
                        }
                    } else {
                        *(u32 *)(self + 0x1c) = (*(u32 *)(self + 0x1c) & 0xfdff7fff) | 0x8000000;
                        *(f32 *)(self + 0x24) = 1.0f;
                        *(u128 *)(child_0c + 0x80) = (u128){0, 0};
                    }
                }
            }
        }
    }

done_alignment:
    child_10 = *(u8 **)(self + 0x10);
    *(u32 *)(child_10 + 0x1a0) &= 0xff7fffff;
    return (*(u32 *)(*(u8 **)(self + 0xc) + 0x144) >> 30) & 1;
}
