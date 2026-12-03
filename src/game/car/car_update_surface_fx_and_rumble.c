/* @orig func_001424C0 0x001424C0 */
#include "ps2types.h"

/*
 * func_001424C0: Updates vehicle physics/collision response, timer counters,
 * sound/particle triggers, force-feedback rumble, and control state flags.
 */

extern void fx_obj_emit_particle(void *obj, s32 a1, void *a2, void *a3); /* func_00130510 */
extern void fx_emitter_spawn_particles(u32 a0, s32 a1, void *a2, s32 a3, s32 a4); /* func_00131150 */
extern s32 fx_get_surface_param(u32 idx); /* func_00134BB0 */
extern void phys_body_add_force(void *dst, const void *src); /* func_00148700 */
extern void audio_cmd_update_3d_pos(f32 a0, s32 a1, void *a2); /* func_001AC1F0 */
extern u8 *gfx_get_table_1eda00(u8 a0); /* func_001CB720 */
extern u8 *gfx_get_table_1eda50(u8 a0); /* func_001CB750 */

typedef float Vector4[4] __attribute__((aligned(16)));

static inline void vu0_vcallms_160(Vector4 dst, const void *mat, const Vector4 v) {
    const f32 *m = (const f32 *)mat;
    f32 x = v[0], y = v[1], z = v[2];
    dst[0] = (m[0] * x + m[1] * y) + m[2] * z;
    dst[1] = (m[4] * x + m[5] * y) + m[6] * z;
    dst[2] = (m[8] * x + m[9] * y) + m[10] * z;
    dst[3] = 1.0f;
}

static inline void vu0_vsub4(Vector4 dst, const void *a, const void *b) {
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = fa[i] - fb[i];
}

static inline void vu0_vadd4(Vector4 dst, const void *a, const void *b) {
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = fa[i] + fb[i];
}

static inline void vu0_vmulx4(Vector4 dst, const void *a, f32 s) {
    const f32 *fa = (const f32 *)a;
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = fa[i] * s;
}

void car_update_surface_fx_and_rumble(void *arg0, f32 dt, s32 enable_effects) {
    u8 *car = (u8 *)arg0;
    u8 *sub_c;
    u8 *sub_10;
    s32 flag_s7 = 0;
    f32 t;
    s32 rumble_mode;
    u8 sound_id;

    // Timer at 0xa44
    if (*(f32 *)(car + 0xa44) > 0.0f) {
        t = *(f32 *)(car + 0xa44) - dt;
        *(f32 *)(car + 0xa44) = t;
        if (t < 0.0f) {
            *(f32 *)(car + 0xa44) = 0.0f;
        }
    }

    if ((*(u32 *)(car + 0x1c) & 0x02000000) && !(*(u32 *)(car + 0x1c) & 0x00080000)) {
        *(f32 *)(car + 0xa44) = 1.0f;
    }

    sub_10 = *(u8 **)(car + 0x10);
    if (*(s16 *)(sub_10 + 0xa0) == 0) {
        if (*(f32 *)(car + 0x918) != 0.0f) {
            t = *(f32 *)(car + 0x918) - dt;
            *(f32 *)(car + 0x918) = t;
            if (t < 0.0f) {
                *(f32 *)(car + 0x918) = 0.0f;
            }
        }
    } else {
        if (*(u32 *)(sub_10 + 0xac) & 1) {
            *(f32 *)(car + 0xa44) = 0.5f;
        }

        if (enable_effects && (*(u32 *)(sub_10 + 0xac) & 2)) {
            Vector4 diff, trans;
            sub_c = *(u8 **)(car + 0xc);
            vu0_vsub4(diff, sub_10 + 0x80, sub_c + 0xd0);
            diff[3] = 1.0f;
            vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);

            if (*(f32 *)(*(u8 **)(car + 0xc) + 0xb4) > 0.8f) {
                trans[1] = 0.0f;
            }
            fx_obj_emit_particle(*(void **)(car + 0x90c), 0x32, trans, NULL);
        }

        if (*(f32 *)(car + 0x918) == 0.0f) {
            sub_10 = *(u8 **)(car + 0x10);
            rumble_mode = 0;
            sound_id = 0;
            f32 val_a8 = *(f32 *)(sub_10 + 0xa8);
            if (val_a8 >= 0.125f) {
                f32 abs_a8 = (val_a8 < 0.0f) ? -val_a8 : val_a8;
                if (abs_a8 >= 0.125f) {
                    if (*(u32 *)(car + 0x9f4) & 1) {
                        u8 *s5 = *(u8 **)(*(u8 **)(car + 0xa08) + 0x158);
                        f32 clamped = (abs_a8 > 4.0f) ? 4.0f : abs_a8;
                        s32 rumble = (s32)(clamped * 128.0f);
                        if (*(s32 *)(s5 + 0x38) < rumble) {
                            *(s32 *)(s5 + 0x38) = rumble;
                        }
                    }

                    if (abs_a8 > 0.625f) {
                        f32 norm;
                        if (abs_a8 > 3.125f) {
                            norm = 1.0f;
                        } else {
                            norm = (abs_a8 - 0.625f) / 2.5f;
                        }
                        if (*(u32 *)(car + 0x9f4) & 1) {
                            u8 *s5 = *(u8 **)(*(u8 **)(car + 0xa08) + 0x158);
                            *(s32 *)(s5 + 0x3c) = (s32)(norm * 185.0f) + 0x46;
                        }
                    }
                }
            }

            sub_10 = *(u8 **)(car + 0x10);
            f32 force = *(f32 *)(sub_10 + 0xa8);
            if (force > 3.125f) {
                if (enable_effects && (*(u32 *)(sub_10 + 0xac) & 2)) {
                    Vector4 diff, trans;
                    sub_c = *(u8 **)(car + 0xc);
                    vu0_vsub4(diff, sub_10 + 0x80, sub_c + 0xd0);
                    diff[3] = 1.0f;
                    vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                    fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2d, trans, NULL);
                }
                sound_id = *gfx_get_table_1eda00(*(u8 *)(*(u8 **)(car + 0x10) + 0xa3));
                rumble_mode = 0xf;
            } else if (force <= 1.5625f) {
                if (force > 0.625f) {
                    if (enable_effects && (*(u32 *)(sub_10 + 0xac) & 2)) {
                        Vector4 diff, trans;
                        sub_c = *(u8 **)(car + 0xc);
                        vu0_vsub4(diff, sub_10 + 0x80, sub_c + 0xd0);
                        diff[3] = 1.0f;
                        vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                        fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2f, trans, NULL);
                    }
                    rumble_mode = 0xd;
                }
            } else {
                if (enable_effects && (*(u32 *)(sub_10 + 0xac) & 2)) {
                    Vector4 diff, trans;
                    sub_c = *(u8 **)(car + 0xc);
                    vu0_vsub4(diff, sub_10 + 0x80, sub_c + 0xd0);
                    diff[3] = 1.0f;
                    vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                    fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2e, trans, NULL);
                }
                rumble_mode = 0xe;
            }

            if ((u16)rumble_mode != 0) {
                audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(car + 0x10) + 0xa8), (u16)rumble_mode, *(u8 **)(car + 0xc) + 0xd0);
            }
            if ((u16)sound_id != 0) {
                audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(car + 0x10) + 0xa8), (u16)sound_id, *(u8 **)(car + 0xc) + 0xd0);
            }
        }
        /* 0x1429D0: reached from both paths (bc1f with lui in delay slot) */
        *(f32 *)(car + 0x918) = 0.25f;
    }

    // Section 2: rear collision / shock check
    sub_10 = *(u8 **)(car + 0x10);
    if (*(s16 *)(sub_10 + 0xf0) == 0) {
        f32 f20 = *(f32 *)(car + 0x91c);
        if (f20 != 0.0f) {
            f32 diff_val = f20 - dt;
            *(f32 *)(car + 0x91c) = diff_val;
            if (diff_val < 0.0f) {
                *(f32 *)(car + 0x91c) = 0.0f;
            }
        }
    } else {
        rumble_mode = 0;
        sound_id = 0;
        if (enable_effects) {
            s32 ptype = fx_get_surface_param(*(u8 *)(sub_10 + 0xf3));
            if (ptype != -2) {
                sub_c = *(u8 **)(car + 0xc);
                if (*(f32 *)(sub_c + 0x154) >= 1.25f && *(u32 *)(car + 0x908) != 0) {
                    Vector4 pos;
                    sub_10 = *(u8 **)(car + 0x10);
                    vu0_vsub4(pos, sub_10 + 0xd0, sub_c + 0xd0);
                    vu0_vmulx4(pos, pos, 0.75f);
                    vu0_vadd4(pos, pos, *(u8 **)(car + 0xc) + 0xd0);
                    fx_emitter_spawn_particles(*(u32 *)(car + 0x908), ptype, pos, 0, 5);
                }
            }
        }

        if (*(f32 *)(car + 0x91c) == 0.0f) {
            sub_10 = *(u8 **)(car + 0x10);
            f32 val_f8 = *(f32 *)(sub_10 + 0xf8);
            if (val_f8 >= 0.125f) {
                f32 abs_f8 = (val_f8 < 0.0f) ? -val_f8 : val_f8;
                if (abs_f8 >= 0.125f) {
                    if (*(u32 *)(car + 0x9f4) & 1) {
                        u8 *s5 = *(u8 **)(*(u8 **)(car + 0xa08) + 0x158);
                        f32 clamped = (abs_f8 > 4.0f) ? 4.0f : abs_f8;
                        s32 rumble = (s32)(clamped * 128.0f);
                        if (*(s32 *)(s5 + 0x38) < rumble) {
                            *(s32 *)(s5 + 0x38) = rumble;
                        }
                    }

                    if (abs_f8 > 0.625f) {
                        f32 norm;
                        if (abs_f8 > 3.125f) {
                            norm = 1.0f;
                        } else {
                            norm = (abs_f8 - 0.625f) / 2.5f;
                        }
                        if (*(u32 *)(car + 0x9f4) & 1) {
                            u8 *s5 = *(u8 **)(*(u8 **)(car + 0xa08) + 0x158);
                            *(s32 *)(s5 + 0x3c) = (s32)(norm * 185.0f) + 0x46;
                        }
                    }
                }
            }

            sub_10 = *(u8 **)(car + 0x10);
            if (*(f32 *)(sub_10 + 0xf4) > 0.001f) {
                u8 *ptr = *(u8 **)(sub_10 + 0xc);
                u8 idx = (ptr && *(u8 **)ptr) ? *(u8 *)(*(u8 **)ptr + 0xb) : 0;
                sound_id = *gfx_get_table_1eda50(idx);
            }

            sub_10 = *(u8 **)(car + 0x10);
            f32 force = *(f32 *)(sub_10 + 0xf8);
            if (force > 3.125f) {
                if (enable_effects) {
                    Vector4 diff, trans;
                    sub_c = *(u8 **)(car + 0xc);
                    vu0_vsub4(diff, sub_10 + 0xd0, sub_c + 0xd0);
                    diff[3] = 1.0f;
                    vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                    fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2d, trans, NULL);
                }
                rumble_mode = 0x2a;
            } else if (force > 1.5625f) {
                if (enable_effects) {
                    Vector4 diff, trans;
                    sub_c = *(u8 **)(car + 0xc);
                    vu0_vsub4(diff, sub_10 + 0xd0, sub_c + 0xd0);
                    diff[3] = 1.0f;
                    vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                    fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2e, trans, NULL);
                }
                rumble_mode = 0x29;
            } else if (force > 0.625f) {
                if (enable_effects) {
                    Vector4 diff, trans;
                    sub_c = *(u8 **)(car + 0xc);
                    vu0_vsub4(diff, sub_10 + 0xd0, sub_c + 0xd0);
                    diff[3] = 1.0f;
                    vu0_vcallms_160(trans, *(u8 **)(car + 0xc) + 0xa0, diff);
                    fx_obj_emit_particle(*(void **)(car + 0x90c), 0x2f, trans, NULL);
                }
                rumble_mode = 0x28;
            } else {
                rumble_mode = 0;
            }

            *(f32 *)(car + 0x91c) = 0.125f;

            if ((u16)rumble_mode != 0) {
                audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(car + 0x10) + 0xf8), (u16)rumble_mode, *(u8 **)(car + 0xc) + 0xd0);
            }
            if ((u16)sound_id != 0) {
                audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(car + 0x10) + 0xf8), (u16)sound_id, *(u8 **)(car + 0xc) + 0xd0);
            }
        } else {
            /* 0x142AE4: bc1fl with lui 0.125 in delay slot -> 0x142E34 */
            *(f32 *)(car + 0x91c) = 0.125f;
        }
    }

    if (*(f32 *)(car + 0x91c) > 0.0f) {
        sub_c = *(u8 **)(car + 0xc);
        if (*(f32 *)(sub_c + 0x154) < 0.9375f && *(f32 *)(sub_c + 0xb4) > 0.2f) {
            u8 flags_34 = *(u8 *)(car + 0x34);
            if (flags_34 & 8) {
                f32 scale = 2.0f * (*(f32 *)(sub_c + 0x160) * *(f32 *)(car + 0x40));
                Vector4 impulse;
                vu0_vmulx4(impulse, *(u8 **)(car + 0xc) + 0xc0, scale);
                phys_body_add_force(*(u8 **)(car + 0xc), impulse);
                flag_s7 = 1;
            } else if (flags_34 & 4) {
                f32 scale = 2.0f * ((-*(f32 *)(sub_c + 0x160)) * *(f32 *)(car + 0x40));
                Vector4 impulse;
                vu0_vmulx4(impulse, *(u8 **)(car + 0xc) + 0xc0, scale);
                phys_body_add_force(*(u8 **)(car + 0xc), impulse);
                flag_s7 = 1;
            }
        }
        *(u32 *)(car + 0x1c) |= 0x10000000;
    }

    sub_10 = *(u8 **)(car + 0x10);
    if (*(f32 *)(car + 0xa10) > 0.707f || *(u8 *)(car + 0x6b0) != 0 ||
        (*(u32 *)(car + 0x9f4) & 2) != 0 || flag_s7 != 0) {
        *(f32 *)(sub_10 + 0x1d4) = 0.1f;
        *(f32 *)(sub_10 + 0x1d0) = 0.0f;
    } else {
        *(f32 *)(sub_10 + 0x1d4) = 1.0f;
        *(f32 *)(sub_10 + 0x1d0) = 0x1.0f007a0000000p+0f /* 0x3F87803D (orig; decimal 1.0586 rounds elsewhere) */;
    }

    sub_c = *(u8 **)(car + 0xc);
    if (*(f32 *)(sub_c + 0x154) <= 1.5018656f || (*(u32 *)(car + 0x9f4) & 0x2000)) {
        *(f32 *)(*(u8 **)(car + 0x10) + 0x1c0) = 0.0f;
    } else {
        *(f32 *)(*(u8 **)(car + 0x10) + 0x1c0) = 0.5f;
    }

    if (*(u8 *)(car + 0x6b0) == 0) {
        *(u32 *)(car + 0x1c) |= 0x20000000;
    } else {
        *(u32 *)(car + 0x1c) |= 0x10000000;
        if (!(*(u32 *)(car + 0x1c) & 0x00080000) || *(f32 *)(car + 0xa10) > 0.3f) {
            *(u32 *)(car + 0x1c) &= ~0x20000000;
        }
        *(u32 *)(*(u8 **)(car + 0xc) + 0x144) &= ~0x40000000;
    }
}
