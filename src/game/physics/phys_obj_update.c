/* @orig func_00149C60 0x00149C60 */
#include "ps2types.h"

extern void phys_body_integrate(f32 dt, void *obj);
extern void phys_collider_step(void *, void *, void *);
extern void phys_body_add_force(void *dst, const void *src);
extern void audio_play_3d_sfx(s16, void *, f32, f32);
extern void audio_cmd_update_3d_pos(f32 param1, u16 param2, const f32 *param3);
extern void phys_collider_query_ground(void *, void *);
extern void phys_body_update_buoyancy(void *, f32);
extern void fx_spawn_car_debris(void *);

s32 phys_obj_update(f32 arg0, u8 *arg1) {
    s32 ret;
    u8 *obj_c, *obj_10, *obj_40, *obj_18;
    f32 saved_x, saved_z;
    void (*fn)(void *, void *);
    f32 dot, scale;

    ret = 0;
    obj_c = *(u8 **)(arg1 + 0x0C);
    saved_x = *(f32 *)(obj_c + 0xD0);
    saved_z = *(f32 *)(obj_c + 0xD8);

    obj_10 = *(u8 **)(arg1 + 0x10);
    *(u32 *)(obj_10 + 0x130) = *(u32 *)(obj_c + 0xD0);
    *(u32 *)(obj_10 + 0x134) = *(u32 *)(obj_c + 0xD4);
    *(u32 *)(obj_10 + 0x138) = *(u32 *)(obj_c + 0xD8);
    *(u32 *)(obj_10 + 0x13C) = *(u32 *)(obj_c + 0xDC);

    phys_body_integrate(arg0, obj_c);

    fn = *(void (**)(void *, void *))(*(u8 **)(arg1 + 0x10) + 8);
    if (fn != (void (*)(void *, void *))0) {
        fn(*(void **)(arg1 + 0x10), *(u8 **)(arg1 + 0x0C) + 0xA0);
    }
    fn = *(void (**)(void *, void *))(*(u8 **)(arg1 + 0x10) + 4);
    if (fn != (void (*)(void *, void *))0) {
        fn(*(void **)(arg1 + 0x10), *(u8 **)(arg1 + 0x0C) + 0xD0);
    }

    if ((*(u32 *)(*(u8 **)(arg1 + 0x10) + 0x1A0) & 0x8000000) != 0) {
        phys_collider_step(arg1, *(void **)(arg1 + 0x10), *(void **)(arg1 + 0x0C));
    }

    *(u32 *)(arg1 + 0x1C) &= 0xEFFFFFFF;
    ((void (*)(f32, void *, void *, void *))(**(u32 **)(arg1 + 0x10)))(arg0, arg1, *(void **)(arg1 + 0x10), *(void **)(arg1 + 0x0C));

    if (*(s16 *)(*(u8 **)(arg1 + 0x10) + 0xF0) != 0) {
        *(u32 *)(arg1 + 0x1C) |= 0x10000000;
        obj_40 = *(u8 **)(arg1 + 0x40);
        if (obj_40 != (u8 *)0 && obj_40[0xC6] != 5 && (*(u32 *)(obj_40 + 0xD4) & 4) == 0 && *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0x154) > 0.625f) {
            *(s16 *)(obj_40 + 0xC4) -= 1;
        }
        {
            s8 mode = *(s8 *)(*(u8 **)(arg1 + 0x10) + 0x1E4);
            scale = *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0x160) * 0.15f;
            if (mode == 1 || mode == 2) {
                /* VU0 (orig 0x149DE8..0x149EDC): dir = v - n*dot(v.xyz, n.xyz), normalised,
                 * clamped by length 0.15625, scaled by -scale; then applied to obj_c. */
                f32 dir[4] __attribute__((aligned(16)));
                const f32 *vel = (const f32 *)(*(u8 **)(arg1 + 0x0C) + 0x60);
                const f32 *nrm = (const f32 *)(*(u8 **)(arg1 + 0x10) + 0x120);
                f32 d = vel[0] * nrm[0] + vel[1] * nrm[1] + vel[2] * nrm[2];
                f32 len;
                s32 k;
                for (k = 0; k < 4; k++) {
                    dir[k] = vel[k] - nrm[k] * d;
                }
                len = __builtin_sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2] + dir[3] * dir[3]);
                if (len > 1.0e-6f) {
                    f32 inv = 1.0f / len;
                    for (k = 0; k < 4; k++) {
                        dir[k] *= inv;
                    }
                }
                if (len < 0.15625f) {
                    scale = (scale * len) / 0.15625f;
                }
                for (k = 0; k < 4; k++) {
                    dir[k] *= -scale;
                }
                phys_body_add_force(*(void **)(arg1 + 0x0C), dir);
            }
        }
        obj_10 = *(u8 **)(arg1 + 0x10);
        obj_c = *(u8 **)(arg1 + 0x0C);
        dot = *(f32 *)(obj_c + 0x8C) * *(f32 *)(obj_10 + 0x12C) +
              *(f32 *)(obj_c + 0x88) * *(f32 *)(obj_10 + 0x128) +
              *(f32 *)(obj_c + 0x80) * *(f32 *)(obj_10 + 0x120) +
              *(f32 *)(obj_c + 0x84) * *(f32 *)(obj_10 + 0x124);
        scale = *(f32 *)(obj_c + 0x134);
        if (dot > 0.19634955f) {
            scale = -scale;
        } else if (dot > -0.19634955f) {
            if (dot > 0.0f) {
                scale = (-scale * dot) / 0.19634955f;
            } else {
                scale = (scale * dot) / 0.19634955f;
            }
        }
        *(f32 *)(obj_c + 0x10) += *(f32 *)(obj_10 + 0x120) * scale;
        *(f32 *)(obj_c + 0x14) += *(f32 *)(obj_10 + 0x124) * scale;
        *(f32 *)(obj_c + 0x18) += *(f32 *)(obj_10 + 0x128) * scale;
    }

    if (*(s16 *)(*(u8 **)(arg1 + 0x10) + 0xA0) != 0) {
        obj_40 = *(u8 **)(arg1 + 0x40);
        if (obj_40 != (u8 *)0 && obj_40[0xC6] != 5 && (*(u32 *)(obj_40 + 0xD4) & 4) == 0 && *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0x154) > 0.625f) {
            *(s16 *)(obj_40 + 0xC4) -= 1;
        }
    }

    if ((*(u32 *)(*(u8 **)(arg1 + 0x10) + 0x1A0) & 0x800000) == 0 ||
        (*(u32 *)(arg1 + 0x38) & 2) == 0 ||
        *(u8 **)(arg1 + 0x40) == (u8 *)0 ||
        (*(u8 **)(arg1 + 0x40))[0xC6] != 2 ||
        (obj_18 = *(u8 **)(arg1 + 0x18), obj_18 == (u8 *)0) ||
        (*(u32 *)(obj_18 + 0x1C) & 0x1000000) == 0 ||
        (*(u8 **)(arg1 + 0x48) != (u8 *)0 && *(s16 *)(*(u8 **)(obj_18 + 0xA08) + 0xC0) == *(s16 *)(*(u8 **)(arg1 + 0x48) + 0xC0))) {

        ((void (*)(f32, void *))(*(u32 *)(*(u8 **)(arg1 + 0x0C) + 0x140)))(arg0, *(void **)(arg1 + 0x0C));
        if ((*(u32 *)(arg1 + 0x1C) & 0x20000) != 0 &&
            ((s32)GP32(0xBC8) - *(s32 *)(arg1 + 0x3C) > 0x12C0 || *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0x154) < 1.0f)) {
            *(u32 *)(arg1 + 0x1C) &= 0xFFFDFFFF;
        }
        obj_c = *(u8 **)(arg1 + 0x0C);
        obj_40 = *(u8 **)(arg1 + 0x40);
        if (*(f32 *)(obj_c + 0x160) * 3.0f < *(f32 *)(obj_c + 0x16C) &&
            obj_40[0xC6] == 2 &&
            *(f32 *)(arg1 + 0x4C) == 0.0f &&
            *(s16 *)(obj_40 + 0x104) > 0) {
            audio_play_3d_sfx( *(s16 *)(obj_40 + 0x104), obj_c + 0xD0, 1.0f, 1.0f);
            audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(arg1 + 0x10) + 0x1A4), 0xE, (const f32 *)(*(u8 **)(arg1 + 0x0C) + 0xD0));
            *(f32 *)(arg1 + 0x4C) = 0.5f;
        }
        if (*(f32 *)(arg1 + 0x4C) > 0.0f) {
            *(f32 *)(arg1 + 0x4C) -= arg0;
            if (*(f32 *)(arg1 + 0x4C) < 0.0f) {
                *(f32 *)(arg1 + 0x4C) = 0.0f;
            }
        }
        phys_collider_query_ground(*(void **)(arg1 + 0x10), *(u8 **)(arg1 + 0x0C) + 0xD0);
        if ((*(u32 *)(*(u8 **)(arg1 + 0x10) + 0x1A0) & 0x8000000) != 0) {
            phys_collider_step(arg1, *(void **)(arg1 + 0x10), *(void **)(arg1 + 0x0C));
        }
        ((void (*)(f32, void *))(*(u32 *)(*(u8 **)(arg1 + 0x14) + 4)))(arg0, arg1);

        obj_c = *(u8 **)(arg1 + 0x0C);
        *(u32 *)(obj_c + 0x00) = 0; *(u32 *)(obj_c + 0x04) = 0; *(u32 *)(obj_c + 0x08) = 0; *(u32 *)(obj_c + 0x0C) = 0;
        *(u32 *)(obj_c + 0x20) = *(u32 *)(obj_c + 0x10);
        *(u32 *)(obj_c + 0x24) = *(u32 *)(obj_c + 0x14);
        *(u32 *)(obj_c + 0x28) = *(u32 *)(obj_c + 0x18);
        *(u32 *)(obj_c + 0x2C) = *(u32 *)(obj_c + 0x1C);
        *(u32 *)(obj_c + 0x10) = 0; *(u32 *)(obj_c + 0x14) = 0; *(u32 *)(obj_c + 0x18) = 0; *(u32 *)(obj_c + 0x1C) = 0;
        *(u32 *)(obj_c + 0x40) = 0; *(u32 *)(obj_c + 0x44) = 0; *(u32 *)(obj_c + 0x48) = 0; *(u32 *)(obj_c + 0x4C) = 0;
        if ((*(u32 *)(obj_c + 0x144) & 0x80000000) != 0) {
            *(u32 *)(obj_c + 0x30) = 0; *(u32 *)(obj_c + 0x34) = 0; *(u32 *)(obj_c + 0x38) = 0; *(u32 *)(obj_c + 0x3C) = 0;
            *(u32 *)(obj_c + 0x144) &= 0x7FFFFFFF;
        }
        phys_body_update_buoyancy( arg1, arg0);
        if (*(f32 *)(arg1 + 0x34) > 0.0f) {
            *(f32 *)(arg1 + 0x34) -= arg0;
            if (*(f32 *)(arg1 + 0x34) <= 0.0f) {
                *(f32 *)(arg1 + 0x34) = 0.0f;
                obj_c = *(u8 **)(arg1 + 0x0C);
                *(u32 *)(obj_c + 0x80) = 0; *(u32 *)(obj_c + 0x84) = 0; *(u32 *)(obj_c + 0x88) = 0; *(u32 *)(obj_c + 0x8C) = 0;
                *(u32 *)(obj_c + 0x60) = 0; *(u32 *)(obj_c + 0x64) = 0; *(u32 *)(obj_c + 0x68) = 0; *(u32 *)(obj_c + 0x6C) = 0;
                *(u32 *)(obj_c + 0x70) = 0; *(u32 *)(obj_c + 0x74) = 0; *(u32 *)(obj_c + 0x78) = 0; *(u32 *)(obj_c + 0x7C) = 0;
                ret = 1;
                if (*(u8 **)(arg1 + 0x40) != (u8 *)0) {
                    *(u16 *)(*(u8 **)(arg1 + 0x40) + 0xC4) = 0xFFFF;
                    *(u32 *)(*(u8 **)(arg1 + 0x40) + 0xD4) &= 0xFBFFFFFB;
                }
            }
        }
        if (*(s16 *)(*(u8 **)(arg1 + 0x10) + 0xF0) != 0 &&
            (*(u8 **)(arg1 + 0x40) == (u8 *)0 || (*(u32 *)(*(u8 **)(arg1 + 0x40) + 0xD4) & 4) == 0)) {
            s8 code = *(s8 *)(*(u8 **)(arg1 + 0x10) + 0xF3);
            if (code == 7) {
                fx_spawn_car_debris(arg1);
                obj_40 = *(u8 **)(arg1 + 0x40);
                ret = 1;
                if (obj_40 != (u8 *)0) {
                    *(u16 *)(obj_40 + 0xC4) = 0xFFFF;
                    *(u32 *)(obj_40 + 0xD4) &= 0xFBFFFFFB;
                    *(u32 *)(obj_40 + 0xB0) = 0xFFFFFFFF;
                }
                goto end_check;
            } else if (code == 0x12) {
                obj_40 = *(u8 **)(arg1 + 0x40);
                ret = 1;
                if (obj_40 != (u8 *)0) {
                    *(u16 *)(obj_40 + 0xC4) = 0xFFFF;
                    *(u32 *)(obj_40 + 0xD4) &= 0xFBFFFFFB;
                    *(u32 *)(obj_40 + 0xB0) = 0xFFFFFFFF;
                }
                goto end_check;
            }
        }
        if (*(s16 *)(*(u8 **)(arg1 + 0x10) + 0xF0) == 0) {
            if (*(f32 *)(arg1 + 0x44) != 0.0f) {
                *(f32 *)(arg1 + 0x44) -= arg0;
                if (*(f32 *)(arg1 + 0x44) < 0.0f) {
                    *(f32 *)(arg1 + 0x44) = 0.0f;
                }
            }
        } else if (*(f32 *)(arg1 + 0x44) < 0.000833f) {
            if ((*(u32 *)(arg1 + 0x38) & 2) != 0 && *(u8 **)(arg1 + 0x40) != (u8 *)0) {
                *(u32 *)(*(u8 **)(arg1 + 0x40) + 0xD4) &= 0xFBFFFFFB;
                *(u16 *)(*(u8 **)(arg1 + 0x40) + 0xC4) = 0xFFFF;
            }
            *(f32 *)(arg1 + 0x44) = 0.125f;
        }
        if ((*(u32 *)(arg1 + 0x1C) & 0x8000000) != 0 && *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0x16C) < 456.0286f) {
            *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0xD0) = saved_x;
            *(f32 *)(*(u8 **)(arg1 + 0x0C) + 0xD8) = saved_z;
        }
        if ((*(u8 **)(arg1 + 0x40) != (u8 *)0 && *(s32 *)(*(u8 **)(arg1 + 0x40) + 0xB4) == 0) ||
            (*(u32 *)(*(u8 **)(arg1 + 0x10) + 0x1A0) & 0x8000000) != 0) {
            obj_40 = *(u8 **)(arg1 + 0x40);
            ret = 1;
            if (obj_40 != (u8 *)0) {
                *(u16 *)(obj_40 + 0xC4) = 0xFFFF;
                *(u32 *)(obj_40 + 0xD4) &= 0xFBFFFFFB;
                *(u32 *)(obj_40 + 0xB0) = 0xFFFFFFFF;
            }
        }
    } else {
        obj_40 = *(u8 **)(arg1 + 0x40);
        ret = 1;
        if (obj_40 != (u8 *)0) {
            *(u16 *)(obj_40 + 0xC4) = 0xFFFF;
            *(u32 *)(obj_40 + 0xD4) &= 0xFBFFFFFB;
            *(u32 *)(obj_40 + 0xB0) = 0xFFFFFFFF;
        }
    }

end_check:
    if (ret != 0) {
        *(u32 *)(arg1 + 0x1C) |= 0x80000000;
    }
    return ret;
}
