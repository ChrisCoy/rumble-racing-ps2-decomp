/* @orig func_00141500 0x00141500 */
#include "ps2types.h"

/* Unknown callees */
extern s32 stream_voice_enqueue(s32, u32, s32); /* func_00125200 */
extern s32 ctos_pick_cue(s32, s32); /* func_00125B50 */
extern void fx_obj_emit_particle(void *obj, s32 param_2, void *param_3, void *param_4); /* func_00130510 */
extern void fx_emitter_spawn_particles(u32, s32, u32, s32, s32); /* func_00131150 */
extern void car_collide_apply_impulse(u32, u32, u32, u32, f32, u32); /* func_00140E30 */
extern void car_collide_apply_impact_fx(u32, u32, u32, u32, f32, u32); /* func_001410D0 */
extern void car_collide_apply_spinout(f32, u32, u32, u32); /* func_00141370 */
extern void phys_body_add_force_axis_torque(f32, u32, void *, void *, s32); /* func_00148570 */
extern void phys_body_add_force(u32, void *); /* func_00148700 */
extern void audio_play_3d_sfx(s32, u32, f32, f32); /* func_001AC1C0 */
extern void audio_cmd_update_3d_pos(f32, s32, u32); /* func_001AC1F0 */

typedef struct Vector4 {
    f32 x, y, z, w;
} __attribute__((aligned(16))) Vector4;

/*
 * func_00141500
 * Vehicle collision / physics interaction update routine.
 */
void car_collide_resolve(f32 dt, u8 *self, u32 flag) {
    u8 *other;
    u8 *self_c;
    u8 *self_10;
    u8 *other_c;
    u8 *other_10;
    f32 dot;
    f32 fVal;
    f32 scale;
    f32 r;
    u32 code1;
    u32 code2;
    u32 combined_code;
    u8 *primary;
    u8 *secondary;
    Vector4 vStack90;
    Vector4 vStackA0;
    Vector4 vStackB0;
    Vector4 vStackC0;
    Vector4 vStackD0;
    Vector4 vStackE0;

    self_10 = *(u8 **)(self + 0x10);

    if ((*(u32 *)(self_10 + 0x1a0) & 0x800000) == 0) {
        if (*(f32 *)(self + 0x920) != 0.0f) {
            f32 t = *(f32 *)(self + 0x920) - dt;
            *(f32 *)(self + 0x920) = t;
            if (t < 0.0f) {
                *(f32 *)(self + 0x920) = 0.0f;
            }
        }
        goto update_9f0;
    }

    if (*(u8 *)(self + 0x6b0) != 0) {
        other = *(u8 **)(self + 0x18);
        if ((*(u32 *)(other + 0x1c) & 0x1000000) != 0 &&
            *(u8 **)(other + 0x18) == self &&
            (*(u32 *)(other + 0x9f4) & 0x200c) == 0) {
            other_10 = *(u8 **)(other + 0x10);
            other_c = *(u8 **)(other + 0xc);

            dot = *(f32 *)(other_10 + 0x194) * *(f32 *)(other_c + 0xa4) +
                  *(f32 *)(other_10 + 0x198) * *(f32 *)(other_c + 0xa8) +
                  *(f32 *)(other_10 + 0x190) * *(f32 *)(other_c + 0xa0) +
                  *(f32 *)(other_10 + 0x19c) * *(f32 *)(other_c + 0xac);

            if (__builtin_fabsf(dot) > 0.9f) {
                f32 d2 = *(f32 *)(other_10 + 0x198) * *(f32 *)(self + 0x7f8) +
                         *(f32 *)(other_10 + 0x190) * *(f32 *)(self + 0x7f0) +
                         *(f32 *)(other_10 + 0x194) * *(f32 *)(self + 0x7f4) +
                         *(f32 *)(other_10 + 0x19c) * *(f32 *)(self + 0x7fc);
                if (d2 < 0.0f) {
                    f32 cl = d2;
                    if (cl < -0.5f) {
                        cl = -0.5f;
                    }
                    self_c = *(u8 **)(self + 0xc);
                    scale = *(f32 *)(self_c + 0x160) * cl * 15.0f;

                    {
                        Vector4 *src_dir = (Vector4 *)(other_10 + 0x190);
                        vStack90.x = src_dir->x * scale;
                        vStack90.y = src_dir->y * scale;
                        vStack90.z = src_dir->z * scale;
                        vStack90.w = src_dir->w * scale;
                    }

                    {
                        Vector4 *v1 = (Vector4 *)(other_10 + 0x160);
                        Vector4 *v2 = (Vector4 *)(other_c + 0x100);
                        vStackA0.x = v1->x - v2->x;
                        vStackA0.y = v1->y - v2->y;
                        vStackA0.z = v1->z - v2->z;
                        vStackA0.w = v1->w - v2->w;
                    }

                    phys_body_add_force_axis_torque(1.0f, *(u32 *)(*(u8 **)(self + 0x18) + 0xc), &vStack90, &vStackA0, 1);
                    *(u32 *)(other + 0x9f4) |= 0x8000000;
                }
            }
        }
    }

    other = *(u8 **)(self + 0x18);
    if (other != NULL && (*(u32 *)(self + 0x9f4) & 0x2400) == 0) {
        if ((*(u32 *)(other + 0x1c) & 0x20000) != 0) {
            u8 *other_48 = *(u8 **)(other + 0x48);
            if (other_48 == NULL ||
                *(u8 *)(*(u8 **)(self + 0xa08) + 0xc8) != *(u8 *)(other_48 + 0xc8)) {
                if ((*(u32 *)(self + 0x1c) & 0x2000000) == 0) {
                    self_c = *(u8 **)(self + 0xc);
                    *(f32 *)(self_c + 0x64) += 2.1875f;
                    *(f32 *)(self_c + 0x88) += 4.712389f;
                    *(f32 *)(self_c + 0x80) += 5.4977875f;
                    *(u32 *)(self + 0x1c) |= 0x22000000;
                    audio_play_3d_sfx( 0x123, (u32)(self_c + 0xd0), 1.0f, 1.0f);
                    *(u32 *)(other + 0x1c) &= ~0x20000;

                    if (*(u8 *)(*(u8 **)(self + 0xa08) + 0xc6) == 1) {
                        s32 res = ctos_pick_cue(0x28, 5);
                        if (res >= 0) {
                            stream_voice_enqueue(res, *(u32 *)(self + 0xa08), 1);
                        }
                    }
                }
            }
        }
    }

    if (flag != 0) {
        fx_emitter_spawn_particles(*(u32 *)(self + 0x908), 0x25, (u32)(self_10 + 0x160), 0, 5);
        fx_obj_emit_particle(*(void **)(self + 0x90c), 0x32, self_10 + 0x150, 0);
    }

    *(u32 *)(self + 0x9f0) = 0;

    if (*(f32 *)(self + 0x920) == 0.0f) {
        fVal = *(f32 *)(self_10 + 0x1a4);
        if (fVal >= 0.125f) {
            fVal = __builtin_fabsf(fVal * 4.0f);
            if (fVal >= 0.125f) {
                if ((*(u32 *)(self + 0x9f4) & 1) != 0) {
                    u8 *tmp158 = *(u8 **)(*(u8 **)(self + 0xa08) + 0x158);
                    f32 capped = (fVal > 4.0f) ? 4.0f : fVal;
                    s32 iVal = (s32)(capped * 128.0f);
                    if (*(s32 *)(tmp158 + 0x38) < iVal) {
                        *(s32 *)(tmp158 + 0x38) = iVal;
                    }
                }
                if (fVal > 0.625f) {
                    if (fVal <= 3.125f) {
                        fVal = (fVal - 0.625f) / 2.5f;
                    } else {
                        fVal = 1.0f;
                    }
                    if ((*(u32 *)(self + 0x9f4) & 1) != 0) {
                        *(s32 *)(*(u8 **)(*(u8 **)(self + 0xa08) + 0x158) + 0x3c) = (s32)(fVal * 185.0f) + 0x46;
                    }
                }
            }
        }

        other = *(u8 **)(self + 0x18);
        if ((*(u32 *)(other + 0x1c) & 0x1000000) != 0 &&
            (*(u32 *)(other + 0x1c) & 0x8000) == 0) {
            if ((*(u32 *)(self + 0x9f4) & 8) != 0 &&
                (*(u32 *)(other + 0x9f4) & 0x2008) == 0 &&
                *(u8 *)(*(u8 **)(other + 0xa08) + 0xc8) != *(u8 *)(*(u8 **)(self + 0xa08) + 0xc8)) {
                other_c = *(u8 **)(other + 0xc);
                *(f32 *)(other_c + 0x64) += 2.1875f;
                *(f32 *)(other_c + 0x88) += 5.969026f;
                *(f32 *)(other_c + 0x80) += 4.712389f;
                *(u32 *)(other + 0x1c) |= 0x22008000;
                audio_play_3d_sfx( 0x123, (u32)(other_c + 0xd0), 1.0f, 1.0f);
                if (*(u8 *)(*(u8 **)(other + 0xa08) + 0xc6) == 1) {
                    s32 res = ctos_pick_cue(0x21, 5);
                    if (res >= 0) {
                        stream_voice_enqueue(res, *(u32 *)(other + 0xa08), 1);
                    }
                }
            }

            if ((*(u32 *)(*(u8 **)(self + 0x18) + 0x1c) & 0x20000000) == 0) {
                *(u32 *)(self + 0x9f0) = 0;
                other = *(u8 **)(self + 0x18);
                primary = self;
                secondary = other;
                if (*(f32 *)(*(u8 **)(self + 0xc) + 0x154) > *(f32 *)(*(u8 **)(other + 0xc) + 0x154)) {
                    primary = other;
                    secondary = self;
                }

                if (*(u8 *)(*(u8 **)(primary + 0xa08) + 0xc6) == 1) {
                    s32 res = ctos_pick_cue(3, 5);
                    if (res >= 0) {
                        stream_voice_enqueue(res, *(u32 *)(primary + 0xa08), 1);
                    }
                } else if (*(u8 *)(*(u8 **)(secondary + 0xa08) + 0xc6) == 1) {
                    s32 res = ctos_pick_cue(3, 5);
                    if (res >= 0) {
                        stream_voice_enqueue(res, *(u32 *)(secondary + 0xa08), 1);
                    }
                }

                fVal = *(f32 *)(*(u8 **)(secondary + 0x10) + 0x1a4);
                if (fVal < *(f32 *)(*(u8 **)(primary + 0x10) + 0x1a4)) {
                    fVal = *(f32 *)(*(u8 **)(primary + 0x10) + 0x1a4);
                }

                if (flag != 0) {
                    if (fVal > 0.25f || fVal > 0.125f) {
                        fx_obj_emit_particle(*(void **)(primary + 0x90c), 0x2d, *(u8 **)(primary + 0x10) + 0x150, 0);
                    }
                }

                {
                    Vector4 *p1 = (Vector4 *)(*(u8 **)(primary + 0x10) + 0x150);
                    f32 len = __builtin_sqrtf(p1->x * p1->x + p1->y * p1->y + p1->z * p1->z + p1->w * p1->w);
                    f32 inv = (len != 0.0f) ? (1.0f / len) : 0.0f;
                    vStackB0.x = p1->x * inv;
                    vStackB0.y = p1->y * inv;
                    vStackB0.z = p1->z * inv;
                    vStackB0.w = p1->w * inv;
                }

                {
                    Vector4 *p2 = (Vector4 *)(*(u8 **)(secondary + 0x10) + 0x150);
                    f32 len = __builtin_sqrtf(p2->x * p2->x + p2->y * p2->y + p2->z * p2->z + p2->w * p2->w);
                    f32 inv = (len != 0.0f) ? (1.0f / len) : 0.0f;
                    vStackC0.x = p2->x * inv;
                    vStackC0.y = p2->y * inv;
                    vStackC0.z = p2->z * inv;
                    vStackC0.w = p2->w * inv;
                }

                code1 = 0;
                u8 *p10 = *(u8 **)(primary + 0x10);
                if (*(f32 *)(p10 + 0x150) > *(f32 *)(p10 + 0x24) * 0.95f) {
                    code1 = 1;
                } else if (*(f32 *)(p10 + 0x150) < *(f32 *)(p10 + 0x20) * 0.95f) {
                    code1 = 2;
                }

                if (*(f32 *)(p10 + 0x158) > *(f32 *)(p10 + 0x34) * 0.95f) {
                    code1 |= 4;
                } else if (*(f32 *)(p10 + 0x158) < *(f32 *)(p10 + 0x30) * 0.95f) {
                    code1 |= 8;
                }

                code2 = 0;
                s32 notifyCode = 0;
                u8 *s10 = *(u8 **)(secondary + 0x10);
                if (*(f32 *)(s10 + 0x150) > *(f32 *)(s10 + 0x24) * 0.95f) {
                    code2 = 1;
                    notifyCode = 0xd;
                } else if (*(f32 *)(s10 + 0x150) < *(f32 *)(s10 + 0x20) * 0.95f) {
                    code2 = 2;
                    notifyCode = 0xd;
                }

                if (*(f32 *)(s10 + 0x158) > *(f32 *)(s10 + 0x34) * 0.95f) {
                    code2 |= 4;
                    notifyCode = 0xf;
                } else if (*(f32 *)(s10 + 0x158) < *(f32 *)(s10 + 0x30) * 0.95f) {
                    code2 |= 8;
                    notifyCode = 0xf;
                }

                combined_code = code1 | code2;

                if (notifyCode != 0) {
                    audio_cmd_update_3d_pos(*(f32 *)(*(u8 **)(primary + 0x10) + 0x1a4), notifyCode, (u32)(*(u8 **)(primary + 0xc) + 0xd0));
                }

                if (fVal > 1.0f) {
                    if (combined_code == 0xc) {
                        if (fVal <= 6.0f) {
                            if (fVal > 4.0f) {
                                car_collide_apply_spinout(2.0f, (u32)primary, (u32)secondary, code1);
                            } else {
                                car_collide_apply_spinout(1.0f, (u32)primary, (u32)secondary, code1);
                            }
                        } else {
                            car_collide_apply_impact_fx( (u32)primary, (u32)secondary, code1, code2, fVal, flag);
                        }
                    } else if (fVal > 4.0f) {
                        if ((combined_code & 0xc) != 0 && (combined_code & 3) != 0) {
                            if ((code1 & 3) != 0 && *(f32 *)(*(u8 **)(secondary + 0xc) + 0x154) > 3.0f) {
                                car_collide_apply_impulse( (u32)primary, (u32)secondary, code1, code2, fVal, flag);
                            }
                        } else if (combined_code == 4) {
                            if (fVal > 6.0f) {
                                if (*(f32 *)(*(u8 **)(secondary + 0xc) + 0x154) > 6.0f) {
                                    car_collide_apply_impact_fx( (u32)primary, (u32)secondary, code1, code2, fVal, flag);
                                }
                                if (*(f32 *)(*(u8 **)(primary + 0xc) + 0x154) > 6.0f) {
                                    car_collide_apply_impact_fx( (u32)secondary, (u32)primary, code2, code1, fVal, flag);
                                }
                            } else {
                                if (*(f32 *)(*(u8 **)(secondary + 0xc) + 0x154) > 4.0f) {
                                    car_collide_apply_spinout(1.0f, (u32)primary, (u32)secondary, code1);
                                }
                                if (*(f32 *)(*(u8 **)(primary + 0xc) + 0x154) > 4.0f) {
                                    car_collide_apply_spinout(1.0f, (u32)secondary, (u32)primary, code2);
                                }
                            }
                        }
                    }

                    if (fVal > 0.1875f && (*(u32 *)(primary + 0x9f4) & 0x2008) == 0) {
                        u8 *pc = *(u8 **)(primary + 0xc);
                        u8 *sc = *(u8 **)(secondary + 0xc);
                        r = (*(f32 *)(sc + 0x164) * *(f32 *)(sc + 0x174)) /
                            (*(f32 *)(pc + 0x164) * *(f32 *)(pc + 0x174));

                        if (r > 2.0f) {
                            r = 2.0f;
                        } else if (r < 0.5f) {
                            r = 0.5f;
                        }

                        if (fVal > 1.0f) {
                            scale = 3.6027598f;
                            fVal = 31.25f;
                        } else {
                            scale = 3.6027598f * fVal;
                            fVal = 31.25f * fVal;
                        }

                        if ((code1 & 3) != 0) {
                            f32 f0 = r * *(f32 *)(pc + 0x164);
                            scale *= *(f32 *)(pc + 0x138);

                            if ((code1 & 1) != 0) {
                                fVal = -fVal * f0;
                            } else {
                                fVal = fVal * f0;
                                scale = -scale;
                            }

                            {
                                Vector4 *v = (Vector4 *)(pc + 0xc0);
                                vStackD0.x = v->x * scale;
                                vStackD0.y = v->y * scale;
                                vStackD0.z = v->z * scale;
                                vStackD0.w = v->w * scale;
                            }

                            {
                                Vector4 *v = (Vector4 *)(pc + 0xa0);
                                vStackE0.x = v->x * fVal;
                                vStackE0.y = v->y * fVal;
                                vStackE0.z = v->z * fVal;
                                vStackE0.w = v->w * fVal;
                            }

                            {
                                Vector4 *v10 = (Vector4 *)(pc + 0x10);
                                v10->x += vStackD0.x;
                                v10->y += vStackD0.y;
                                v10->z += vStackD0.z;
                                v10->w += vStackD0.w;
                            }

                            phys_body_add_force(*(u32 *)(primary + 0xc), &vStackE0);
                        }
                    }
                }
            }
        }
    }

    *(f32 *)(self + 0x920) = 0.25f;

update_9f0:
    if (*(f32 *)(self + 0x9f0) < 1.0f) {
        f32 new_9f0 = *(f32 *)(self + 0x9f0) + dt * 2.0f;
        *(f32 *)(self + 0x9f0) = new_9f0;
        if (new_9f0 > 1.0f) {
            *(u32 *)(self + 0x9f4) &= ~0x400;
            *(f32 *)(self + 0x9f0) = 1.0f;
        } else if (*(f32 *)(self + 0x9f0) > 0.2f) {
            *(u32 *)(self + 0x9f4) &= ~0x8000000;
        }
    }
}
