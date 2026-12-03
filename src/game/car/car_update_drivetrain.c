/* @orig func_001378D0 0x001378D0 */
#include "ps2types.h"

extern void car_respawn_at_node(s32); /* func_001361F0 */
extern f32 car_engine_update(f32, s32, s32); /* func_00136780 */
extern f32 car_engine_step_torque_rpm(void *car, void *engine, f32 dt); /* func_00136F30 */
extern s32 track_ai_find_nearest_node(s32, s32); /* func_00175000 */
extern s32 ai_cnet_get_next_node(s32, s32); /* func_0017D8C0 */

extern f32 D_001E7C90[4];

typedef f32 Vec4_1378D0[4] __attribute__((aligned(16)));

static inline f32 hw_sqrtf(f32 x) {
    return sqrtf(x);
}

static inline void vu0_copy_qword_1378D0(void *dst, const void *src) {
    u32 *d = (u32 *)dst;
    const u32 *s = (const u32 *)src;
    d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
}

static inline void vu0_add4(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] + fb[i];
}

static inline void vu0_sub4(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] - fb[i];
}

static inline void vu0_add3(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    d[0] = fa[0] + fb[0];
    d[1] = fa[1] + fb[1];
    d[2] = fa[2] + fb[2];
}

static inline void vu0_sub3(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    d[0] = fa[0] - fb[0];
    d[1] = fa[1] - fb[1];
    d[2] = fa[2] - fb[2];
}

static inline void vu0_mul4(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] * fb[i];
}

static inline void vu0_scale4(void *dst, const void *a, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] * s;
}

static inline void vu0_scale3_keepw(void *dst, const void *a, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a;
    u32 w = ((const u32 *)fa)[3];
    d[0] = fa[0] * s;
    d[1] = fa[1] * s;
    d[2] = fa[2] * s;
    ((u32 *)d)[3] = w;
}

static inline void vu0_norm3_inplace(void *v) {
    f32 *f = (f32 *)v;
    f32 x = f[0], y = f[1], z = f[2];
    f32 lsq = (x * x + y * y) + z * z;
    f32 inv = ps2_rsqrtf_rz(lsq);
    f[0] = x * inv;
    f[1] = y * inv;
    f[2] = z * inv;
}

static inline void vu0_norm4_inplace(void *v) {
    f32 *f = (f32 *)v;
    f32 x = f[0], y = f[1], z = f[2], w = f[3];
    f32 lsq = ((x * x + y * y) + z * z) + w * w;
    f32 inv = ps2_rsqrtf_rz(lsq);
    f[0] = x * inv;
    f[1] = y * inv;
    f[2] = z * inv;
    f[3] = w * inv;
}

static inline void vu0_cross3(void *dst, const void *a, const void *b) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    f32 ax = fa[0], ay = fa[1], az = fa[2];
    f32 bx = fb[0], by = fb[1], bz = fb[2];
    d[0] = ay * bz - az * by;
    d[1] = az * bx - ax * bz;
    d[2] = ax * by - ay * bx;
    d[3] = 0.0f;
}

static inline void vu0_rot3x3_vec(void *dst, const void *mat, const void *v) {
    f32 *d = (f32 *)dst;
    const f32 *m = (const f32 *)mat;
    const f32 *fv = (const f32 *)v;
    f32 x = fv[0], y = fv[1], z = fv[2];
    u32 w = ((const u32 *)fv)[3];
    d[0] = (m[0] * x + m[4] * y) + m[8] * z;
    d[1] = (m[1] * x + m[5] * y) + m[9] * z;
    d[2] = (m[2] * x + m[6] * y) + m[10] * z;
    ((u32 *)d)[3] = w;
}

void car_update_drivetrain(f32 param_1, f32 param_2, s32 param_3) {
    s32 bVar1;
    s32 bVar2;
    s32 bVar3;
    s32 iVar4;
    s32 iVar5;
    s32 uVar6;
    s32 iVar9;
    u32 uVar10;
    s8 cVar11;
    u8 *pbVar22;
    f32 fVar23, fVar24, fVar25, fVar26;
    Vec4_1378D0 auStack_c0;
    Vec4_1378D0 auStack_a0;
    Vec4_1378D0 auStack_90;
    Vec4_1378D0 auStack_80;
    Vec4_1378D0 tmp0, tmp1;

    iVar9 = param_3;
    pbVar22 = (u8 *)(iVar9 + 0x34);
    if (*(f32 *)(iVar9 + 0x5C) < param_1) {
        *(f32 *)(iVar9 + 0x68) = *(f32 *)(iVar9 + 0x50);
    } else {
        fVar25 = *(f32 *)(iVar9 + 0x60);
        if (param_1 < fVar25) {
            *(f32 *)(iVar9 + 0x68) = *(f32 *)(iVar9 + 0x4C);
        } else {
            *(f32 *)(iVar9 + 0x68) = *(f32 *)(iVar9 + 0x50) +
                (*(f32 *)(iVar9 + 0x4C) - *(f32 *)(iVar9 + 0x50)) *
                (1.0f - (param_1 - fVar25) / (*(f32 *)(iVar9 + 0x5C) - fVar25));
        }
    }
    if ((*pbVar22 & 6) != 0) {
        *(f32 *)(iVar9 + 0x68) *= 2.0f;
    }
    if ((*pbVar22 & 1) == 0) {
        *(u32 *)(iVar9 + 100) = 0;
    } else {
        *(f32 *)(iVar9 + 100) = *(f32 *)(iVar9 + 0x38) * *(f32 *)(iVar9 + 0x68);
    }
    if ((*(u32 *)(iVar9 + 0x19C) & 1) == 0) {
        if ((*pbVar22 & 8) == 0) {
            *(u32 *)(iVar9 + 0x170) = 0;
        } else if ((*(u8 *)(iVar9 + 0x6B0) & 3) == 0) {
            *(f32 *)(iVar9 + 0x170) = *(f32 *)(iVar9 + 0x40) / 2.0f;
        } else {
            *(f32 *)(iVar9 + 0x170) = *(f32 *)(iVar9 + 0x40);
        }
        if ((*pbVar22 & 2) == 0) {
            if ((*pbVar22 & 4) == 0) {
                *(u32 *)(iVar9 + 0x198) = 0;
                *(u32 *)(iVar9 + 0x194) = 0;
            } else {
                *(u32 *)(iVar9 + 0x194) = 0;
                *(f32 *)(iVar9 + 0x198) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
            }
        } else {
            *(f32 *)(iVar9 + 0x194) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
            *(f32 *)(iVar9 + 0x198) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
        }
    } else if ((*pbVar22 & 8) == 0) {
        *(u32 *)(iVar9 + 0x170) = 0;
        if ((*pbVar22 & 2) == 0) {
            if ((*pbVar22 & 4) == 0) {
                *(u32 *)(iVar9 + 0x194) = 0;
                *(u32 *)(iVar9 + 0x198) = 0;
            } else if (*(s8 *)(iVar9 + 0x6B0) != 0) {
                if (*(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x78) > 0.3125f) {
                    *(f32 *)(iVar9 + 0x194) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
                    *(f32 *)(iVar9 + 0x198) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
                } else {
                    *(u8 *)(iVar9 + 0x150) = 0;
                    *(f32 *)(iVar9 + 0x170) = *(f32 *)(iVar9 + 0x3C);
                    *(u32 *)(iVar9 + 0x198) = 0;
                    *(f32 *)(iVar9 + 0x194) = ((*pbVar22 & 8) == 0) ? 0.0f : (*(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48));
                }
            }
        } else {
            *(u32 *)(iVar9 + 0x194) = 0;
            *(f32 *)(iVar9 + 0x198) = *(f32 *)(iVar9 + 0x3C) * *(f32 *)(iVar9 + 0x48);
        }
    } else if (*(s8 *)(iVar9 + 0x6B0) == 0) {
        *(f32 *)(iVar9 + 0x170) = *(f32 *)(iVar9 + 0x40);
        *(u32 *)(iVar9 + 0x198) = 0;
        *(u32 *)(iVar9 + 0x194) = 0;
    } else if (*(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x78) < -0.3125f) {
        *(u32 *)(iVar9 + 0x170) = 0;
        *(u32 *)(iVar9 + 0x194) = 0;
        *(f32 *)(iVar9 + 0x198) = *(f32 *)(iVar9 + 0x40) * *(f32 *)(iVar9 + 0x48);
    } else {
        if (*(s8 *)(iVar9 + 0x150) < 1 && GP32(0xBC8) > 0xE10) {
            *(u8 *)(iVar9 + 0x150) = (*(s32 *)(iVar9 + 0x74) == 0) ? 1 : 4;
        }
        *(f32 *)(iVar9 + 0x170) = *(f32 *)(iVar9 + 0x40);
        *(u32 *)(iVar9 + 0x198) = 0;
        *(f32 *)(iVar9 + 0x194) = ((*pbVar22 & 6) == 0) ? 0.0f : (*(f32 *)(iVar9 + 0x40) * *(f32 *)(iVar9 + 0x48));
    }
    if (GP32(-0x7CC) == 0 && (*pbVar22 & 0x10) != 0) {
        car_respawn_at_node(param_3);
        GP32(-0x7CC) = 1;
    } else {
        GP32(-0x7CC) = 0;
    }
    if (*(s32 *)(iVar9 + 0x74) == 0) {
        fVar25 = car_engine_update(param_2, param_3, iVar9 + 0x74);
        if (*(s8 *)(iVar9 + 0x6B0) == 15 && *(s8 *)(iVar9 + 0x150) == -1) {
            iVar4 = *(s32 *)(iVar9 + 0xC);
            *(u32 *)(iVar4 + 0x144) |= 0x80000000U;
            tmp0[0] = 0.0f;
            tmp0[1] = 0.0f;
            tmp0[2] = 4.0f * fVar25;
            tmp0[3] = 0.0f;
            vu0_add4((void *)(iVar4 + 0x30), (void *)(iVar4 + 0x30), tmp0);
        }
        if (*(f32 *)(iVar9 + 0x154) == 0.0f) {
            *(u32 *)(iVar9 + 400) = 0;
        } else {
            *(f32 *)(iVar9 + 400) = (*(f32 *)(iVar9 + 0x178) * *(f32 *)(iVar9 + 0x154)) / *(f32 *)(iVar9 + 0x1BC);
        }
    } else {
        *(f32 *)(iVar9 + 400) = car_engine_step_torque_rpm((void *)param_3, (void *)(iVar9 + 0x74), param_2);
    }
    fVar25 = *(f32 *)(iVar9 + 100);
    fVar24 = (param_1 < 0.0f) ? -param_1 : param_1;
    if (fVar24 < 4.5055966f) {
        fVar23 = 1.0f;
        fVar24 = 1.2566371f - (1.2566371f - *(f32 *)(iVar9 + 0x54)) * (fVar24 / 4.5055966f);
    } else if (fVar24 > 9.011193f) {
        fVar23 = 0.0f;
        f32 r = *(f32 *)(iVar9 + 0x6C) / fVar25;
        if (r < 0.0f) r = -r;
        fVar26 = *(f32 *)(iVar9 + 0x58) * r;
        fVar24 = *(f32 *)(iVar9 + 0x58);
        if (fVar24 <= fVar26) {
            fVar24 = *(f32 *)(iVar9 + 0x54) * 2.0f;
            if (fVar26 <= fVar24) fVar24 = fVar26;
        }
    } else {
        fVar24 = *(f32 *)(iVar9 + 0x58);
        fVar23 = 1.0f - (param_1 - 4.5055966f) / 4.5055966f;
        f32 r = *(f32 *)(iVar9 + 0x6C) / fVar25;
        if (r < 0.0f) r = -r;
        fVar26 = (fVar24 + fVar23 * (*(f32 *)(iVar9 + 0x54) - fVar24)) * r;
        if (fVar24 <= fVar26) {
            fVar24 = *(f32 *)(iVar9 + 0x54) * 2.0f;
            if (fVar26 <= fVar24) fVar24 = fVar26;
        }
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x80) == 0) {
        if (*(f32 *)(iVar9 + 0x198) != 0.0f) {
            fVar24 *= 2.0f;
        }
    } else if (*(f32 *)(iVar9 + 0xB14) > 0.0f) {
        fVar26 = *(f32 *)(iVar9 + 0xB14) - param_2;
        *(f32 *)(iVar9 + 0xB14) = (fVar26 < 0.0f) ? 0.0f : fVar26;
        fVar24 = (*(f32 *)(iVar9 + 0xB14) > 1.0f) ? 0.0f : (fVar24 * (0.15f * (1.0f - *(f32 *)(iVar9 + 0xB14))));
    } else {
        fVar24 *= 0.15f;
    }
    if (fVar25 < 0.0f) {
        fVar23 = *(f32 *)(iVar9 + 0x6C);
        *(f32 *)(iVar9 + 0x6C) = (fVar23 > 0.0f) ? (fVar23 - 4.0f * (fVar24 * param_2)) : (fVar23 - fVar24 * param_2);
        if (*(f32 *)(iVar9 + 0x6C) < fVar25) *(f32 *)(iVar9 + 0x6C) = fVar25;
    } else if (fVar25 > 0.0f) {
        fVar23 = *(f32 *)(iVar9 + 0x6C);
        *(f32 *)(iVar9 + 0x6C) = (fVar23 < 0.0f) ? (fVar23 + 4.0f * (fVar24 * param_2)) : (fVar23 + fVar24 * param_2);
        if (fVar25 < *(f32 *)(iVar9 + 0x6C)) *(f32 *)(iVar9 + 0x6C) = fVar25;
    } else {
        fVar25 = *(f32 *)(iVar9 + 0x6C);
        if (fVar25 > 0.0f) {
            fVar25 -= (1.0f + 3.0f * fVar23) * (fVar24 * param_2);
            *(f32 *)(iVar9 + 0x6C) = (fVar25 < 0.0f) ? 0.0f : fVar25;
        } else if (fVar25 < 0.0f) {
            fVar25 += (1.0f + 3.0f * fVar23) * (fVar24 * param_2);
            *(f32 *)(iVar9 + 0x6C) = (fVar25 > 0.0f) ? 0.0f : fVar25;
        }
    }
    *(u32 *)(*(s32 *)(iVar9 + 0xC) + 0x144) &= 0xBFFFFFFFU;
    if ((*(u32 *)(iVar9 + 0x1C) & 0x8000000) == 0) {
        if ((*(u32 *)(iVar9 + 0x1C) & 0x80000) != 0 && *(f32 *)(iVar9 + 0xA44) == 0.0f) {
            fVar25 = *(f32 *)(iVar9 + 0xA58) + param_2;
            *(f32 *)(iVar9 + 0xA58) = fVar25;
            if (fVar25 >= 1.0f) {
                *(u32 *)(iVar9 + 0xA58) = 0x3F800000;
                *(u32 *)(iVar9 + 0xA40) = 0x3F800000;
                *(u32 *)(iVar9 + 0x9F4) |= 2U;
            } else {
                f32 c4 = *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0xC4);
                if (c4 < 0.0f) c4 = -c4;
                if (fVar25 >= 0.5f && c4 < 0.707f && GP32(0x1050) != 0) {
                    uVar6 = track_ai_find_nearest_node(*(s32 *)(iVar9 + 0xC) + 0xD0, 1);
                    iVar4 = GP32(0x1050) + uVar6 * 0x20;
                    iVar5 = ai_cnet_get_next_node(GP32(0x1050), uVar6);
                    iVar5 = GP32(0x1050) + iVar5 * 0x20;
                    tmp0[0] = *(f32 *)(iVar5 + 4) - *(f32 *)(iVar4 + 4);
                    tmp0[1] = *(f32 *)(iVar5 + 8) - *(f32 *)(iVar4 + 8);
                    tmp0[2] = *(f32 *)(iVar5 + 0xC) - *(f32 *)(iVar4 + 0xC);
                    tmp0[3] = 0.0f;
                    vu0_norm3_inplace(tmp0);
                    iVar5 = *(s32 *)(iVar9 + 0xC);
                    vu0_cross3(tmp1, (void *)(iVar5 + 0xC0), tmp0);
                    iVar4 = *(s32 *)(iVar9 + 0x10);
                    iVar5 = *(s32 *)(iVar9 + 0xC);
                    fVar25 = (tmp1[0] * *(f32 *)(iVar4 + 0x120) + tmp1[1] * *(f32 *)(iVar4 + 0x124)) +
                             tmp1[2] * *(f32 *)(iVar4 + 0x128) + tmp1[3] * *(f32 *)(iVar4 + 0x12C);
                    f32 d_fwd = *(f32 *)(iVar5 + 0xC0) * tmp0[0] + *(f32 *)(iVar5 + 0xC4) * tmp0[1] + *(f32 *)(iVar5 + 0xC8) * tmp0[2];
                    if (d_fwd < 0.0f) {
                        fVar25 = (fVar25 < 0.0f) ? -1.0f : 1.0f;
                    }
                    f32 sc = 0.5f * (4259.6484f * fVar25);
                    vu0_scale4(tmp0, (void *)(iVar4 + 0x120), sc);
                    vu0_add4((void *)(iVar5 + 0x10), (void *)(iVar5 + 0x10), tmp0);
                }
            }
        }
    } else {
        *(u32 *)(iVar9 + 0xA40) = 0x3F800000;
        *(u32 *)(iVar9 + 0x9F4) |= 2U;
        *(u32 *)(iVar9 + 0x1C) &= 0xFDFF7FFFU;
        *(u32 *)(iVar9 + 0x24) = 0x3F800000;
    }
    if ((*(u32 *)(iVar9 + 0x1C) & 0x80000) == 0) {
        *(u32 *)(iVar9 + 0xA58) = 0;
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 2) != 0) {
        if ((*(u32 *)(iVar9 + 0x9F4) & 0x800) != 0 || *(f32 *)(iVar9 + 0xA10) >= 0.9f) {
            *(u32 *)(iVar9 + 0x9F4) &= ~2U;
        } else {
            iVar4 = *(s32 *)(iVar9 + 0x10);
            iVar5 = *(s32 *)(iVar9 + 0xC);
            fVar25 = *(f32 *)(iVar5 + 0xC0) * *(f32 *)(iVar4 + 0x120) +
                     *(f32 *)(iVar5 + 0xC4) * *(f32 *)(iVar4 + 0x124) +
                     *(f32 *)(iVar5 + 0xC8) * *(f32 *)(iVar4 + 0x128);
            f32 abs25 = (fVar25 < 0.0f) ? -fVar25 : fVar25;
            if (abs25 > 0.9f) {
                if (*(f32 *)(iVar5 + 0x154) <= 0.3125f) {
                    if (fVar25 < 0.0f) {
                        vu0_copy_qword_1378D0(auStack_c0, (void *)(iVar5 + 0xA0));
                    } else {
                        auStack_c0[0] = -*(f32 *)(iVar5 + 0xA0);
                        auStack_c0[1] = -*(f32 *)(iVar5 + 0xA4);
                        auStack_c0[2] = -*(f32 *)(iVar5 + 0xA8);
                        auStack_c0[3] = -*(f32 *)(iVar5 + 0xAC);
                    }
                } else {
                    auStack_c0[0] = *(f32 *)(iVar5 + 0x68);
                    auStack_c0[1] = 0.0f;
                    auStack_c0[2] = -*(f32 *)(iVar5 + 0x60);
                    auStack_c0[3] = 0.0f;
                    vu0_norm3_inplace(auStack_c0);
                }
            } else {
                vu0_cross3(tmp0, (void *)(iVar5 + 0x60), (void *)(iVar5 + 0xC0));
                f32 len = hw_sqrtf(tmp0[0] * tmp0[0] + tmp0[1] * tmp0[1] + tmp0[2] * tmp0[2]);
                if (len > 1.25f) {
                    if (tmp0[1] > 0.0f) {
                        vu0_copy_qword_1378D0(auStack_c0, (void *)(iVar5 + 0xC0));
                    } else {
                        auStack_c0[0] = -*(f32 *)(iVar5 + 0xC0);
                        auStack_c0[1] = -*(f32 *)(iVar5 + 0xC4);
                        auStack_c0[2] = -*(f32 *)(iVar5 + 0xC8);
                        auStack_c0[3] = -*(f32 *)(iVar5 + 0xCC);
                    }
                } else {
                    vu0_cross3(tmp0, (void *)(iVar5 + 0xB0), (void *)(iVar4 + 0x120));
                    f32 d = tmp0[0] * *(f32 *)(iVar5 + 0xC0) + tmp0[1] * *(f32 *)(iVar5 + 0xC4) + tmp0[2] * *(f32 *)(iVar5 + 0xC8);
                    if (d > 0.0f) {
                        vu0_copy_qword_1378D0(auStack_c0, (void *)(iVar5 + 0xC0));
                    } else {
                        auStack_c0[0] = -*(f32 *)(iVar5 + 0xC0);
                        auStack_c0[1] = -*(f32 *)(iVar5 + 0xC4);
                        auStack_c0[2] = -*(f32 *)(iVar5 + 0xC8);
                        auStack_c0[3] = -*(f32 *)(iVar5 + 0xCC);
                    }
                }
                if (abs25 > 0.2f) {
                    vu0_scale4(tmp0, (void *)(iVar4 + 0x120), fVar25);
                    vu0_sub4(tmp0, (void *)(iVar5 + 0xC0), tmp0);
                    vu0_norm4_inplace(tmp0);
                    vu0_cross3(tmp0, (void *)(iVar5 + 0xC0), tmp0);
                    vu0_add4(auStack_c0, auStack_c0, tmp0);
                }
            }
            iVar5 = *(s32 *)(iVar9 + 0xC);
            f32 sc = (4259.6484f * *(f32 *)(iVar9 + 0xA40)) * (*(f32 *)(iVar5 + 0x160) / 2513.4912f);
            vu0_scale4(auStack_c0, auStack_c0, sc);
            vu0_scale4(tmp0, (void *)(iVar5 + 0x80), 709.9414f);
            vu0_sub4(auStack_c0, auStack_c0, tmp0);
            vu0_add4((void *)(iVar5 + 0x10), (void *)(iVar5 + 0x10), auStack_c0);
        }
    }
    *(u32 *)(iVar9 + 0x9F4) &= 0xFFF9FFFFU;
    if (*(s8 *)(iVar9 + 0x6B0) != 0) {
        return;
    }
    bVar2 = (*(f32 *)(iVar9 + 0xA0C) > 0.25f && *(f32 *)(*(s32 *)(iVar9 + 0xC) + 0x154) > 0.3754664f && *(s8 *)(iVar9 + 0xA17) != 0);
    bVar1 = 0;
    bVar3 = 0;
    auStack_90[0] = 0.0f; auStack_90[1] = 0.0f; auStack_90[2] = 0.0f; auStack_90[3] = 0.0f;
    auStack_a0[0] = 0.0f; auStack_a0[1] = 0.0f; auStack_a0[2] = 0.0f; auStack_a0[3] = 0.0f;
    if (bVar2 && *(f32 *)(iVar9 + 0x8EC) < 0.1f) {
        bVar2 = 0;
    } else if (bVar2) {
        cVar11 = *(s8 *)(iVar9 + 0xA15);
        fVar25 = (cVar11 == 1) ? 88.0f : ((cVar11 == -1) ? -88.0f : 0.0f);
        cVar11 = *(s8 *)(iVar9 + 0xA14);
        fVar24 = (cVar11 == -1) ? -448.80002f : ((cVar11 == 1) ? 448.80002f : 0.0f);
        if (fVar25 != 0.0f) {
            auStack_a0[0] = 33.863316f * fVar25;
            *(u32 *)(iVar9 + 0x9F4) |= 0x40000U;
        }
        if (fVar24 != 0.0f) {
            auStack_a0[2] = 13.731041f * fVar24;
            *(u32 *)(iVar9 + 0x9F4) |= 0x40000U;
        }
        *(u32 *)(iVar9 + 0x9F4) |= 0x800U;
    } else if ((*pbVar22 & 1) != 0 && (*(f32 *)(iVar9 + 0x8EC) < 0.1f || *(f32 *)(iVar9 + 0x91C) == 0.0f) &&
               (*(u32 *)(iVar9 + 0x1C) & 0x2000000) == 0) {
        auStack_a0[1] = 20.0f * (-41.94791f * *(f32 *)(iVar9 + 0x38));
    }
    s32 uVar8 = (auStack_a0[0] != 0.0f || auStack_a0[1] != 0.0f || auStack_a0[2] != 0.0f || auStack_a0[3] != 0.0f);
    if (uVar8 && auStack_a0[0] != 0.0f && auStack_a0[2] != 0.0f) {
        iVar4 = *(s32 *)(iVar9 + 0xC);
        auStack_80[0] = *(f32 *)(iVar4 + 0x68);
        auStack_80[1] = 0.0f;
        auStack_80[2] = -*(f32 *)(iVar4 + 0x60);
        auStack_80[3] = 0.0f;
        fVar25 = hw_sqrtf(auStack_80[0] * auStack_80[0] + auStack_80[1] * auStack_80[1] + auStack_80[2] * auStack_80[2]);
        if (fVar25 > 1e-06f) {
            f32 inv = 1.0f / fVar25;
            vu0_scale3_keepw(auStack_80, auStack_80, inv);
        }
        if (fVar25 > 1.25f) {
            f32 f6;
            bVar3 = 1;
            if (auStack_a0[2] != 0.0f) {
                vu0_scale3_keepw(tmp0, auStack_80, 2.0f * auStack_a0[0]);
                f6 = 100.0f;
            } else {
                vu0_scale3_keepw(tmp0, auStack_80, auStack_a0[0]);
                f6 = 10.0f;
            }
            vu0_add3(auStack_90, auStack_90, tmp0);
            iVar4 = *(s32 *)(iVar9 + 0xC);
            f32 dot = *(f32 *)(iVar4 + 0xC0) * auStack_80[0] +
                      *(f32 *)(iVar4 + 0xC4) * auStack_80[1] +
                      *(f32 *)(iVar4 + 0xC8) * auStack_80[2];
            f32 abs_dot = (dot < 0.0f) ? -dot : dot;
            if (abs_dot < 0.8f) {
                vu0_cross3(tmp0, (void *)(iVar4 + 0xC0), auStack_80);
                vu0_norm3_inplace(tmp0);
                f32 k = (dot > 0.0f) ? (-8.8f * f6) : (8.8f * f6);
                vu0_scale3_keepw(tmp0, tmp0, k);
            } else {
                tmp0[0] = -*(f32 *)(iVar4 + 0xC8);
                tmp0[1] = 0.0f;
                tmp0[2] = *(f32 *)(iVar4 + 0xC0);
                tmp0[3] = 0.0f;
                vu0_scale3_keepw(tmp0, tmp0, 880.0f);
            }
            vu0_add3(auStack_90, auStack_90, tmp0);
            bVar1 = 1;
        }
        auStack_a0[0] = 0.0f;
    }
    fVar25 = 0.0f;
    iVar4 = *(s32 *)(iVar9 + 0xC);
    if (bVar2 || *(f32 *)(iVar4 + 0x154) <= 4.5055966f || (*(u32 *)(iVar9 + 0x1C) & 0x42000000) != 0) {
        if (bVar2) {
            uVar10 = *(u32 *)(iVar9 + 0x9F4) | (*(s32 *)(iVar9 + 0xA18) != 0);
            *(u32 *)(iVar9 + 0x9F4) = uVar10;
            if (uVar10 == 0) fVar25 = 12.0f;
            else if (*(s32 *)(iVar9 + 0xA18) < 0x4B1) fVar25 = 12.0f + 12.0f * ((f32)*(s32 *)(iVar9 + 0xA18) / 1200.0f);
            else fVar25 = 24.0f;
            f32 sc = -55.63176f * fVar25;
            vu0_scale3_keepw(tmp0, (void *)(iVar4 + 0x80), sc);
            vu0_add3(auStack_90, auStack_90, tmp0);
            fVar25 = 1.0f;
            bVar1 = 1;
        }
    } else {
        fVar24 = *(f32 *)(iVar4 + 0xB4);
        if ((*(u32 *)(iVar9 + 0x9F4) & 0x800) != 0 || fVar24 >= 0.85f || *(f32 *)(iVar9 + 0x8EC) <= 1.0f) {
            if (fVar24 < -0.9f) {
                vu0_copy_qword_1378D0(tmp0, (void *)(iVar4 + 0xC0));
            } else {
                vu0_cross3(tmp0, (void *)(iVar4 + 0xB0), (void *)(*(s32 *)(iVar9 + 0x10) + 0x120));
            }
            f32 f1 = ((*(u32 *)(iVar9 + 0x9F4) & 0x800) != 0) ? 60.75f : 40.5f;
            f32 f4 = 12.96f;
            if (fVar24 < 0.9f) {
                vu0_scale3_keepw(tmp0, tmp0, 55.63176f * f1);
                vu0_scale3_keepw(tmp1, (void *)(iVar4 + 0x80), 55.63176f * f4);
                vu0_sub3(tmp0, tmp0, tmp1);
                vu0_add3(auStack_90, auStack_90, tmp0);
                fVar25 = 1.0f;
                bVar1 = 1;
            } else if (*(u8 *)(iVar9 + 0x6B0) == 0) {
                vu0_scale3_keepw(tmp0, (void *)(iVar4 + 0x80), -55.63176f * f4);
                vu0_add3(auStack_90, auStack_90, tmp0);
                fVar25 = 1.0f;
                bVar1 = 1;
            }
        }
    }
    if (auStack_a0[1] != 0.0f && fVar25 == 0.0f) {
        vu0_scale3_keepw(tmp0, (void *)(*(s32 *)(iVar9 + 0xC) + 0x80), -720.9876f);
        vu0_add3(auStack_90, auStack_90, tmp0);
        bVar1 = 1;
    }
    if (uVar8 || bVar1) {
        iVar4 = *(s32 *)(iVar9 + 0xC);
        tmp0[0] = auStack_90[0] * *(f32 *)(iVar4 + 0xA0) + auStack_90[1] * *(f32 *)(iVar4 + 0xA4) + auStack_90[2] * *(f32 *)(iVar4 + 0xA8);
        tmp0[1] = auStack_90[0] * *(f32 *)(iVar4 + 0xB0) + auStack_90[1] * *(f32 *)(iVar4 + 0xB4) + auStack_90[2] * *(f32 *)(iVar4 + 0xB8);
        tmp0[2] = auStack_90[0] * *(f32 *)(iVar4 + 0xC0) + auStack_90[1] * *(f32 *)(iVar4 + 0xC4) + auStack_90[2] * *(f32 *)(iVar4 + 0xC8);
        tmp0[3] = 0.0f;
        if (uVar8) {
            vu0_add4(tmp0, auStack_a0, tmp0);
        }
        vu0_scale3_keepw(tmp1, tmp0, param_2);
        vu0_mul4(tmp1, D_001E7C90, tmp1);
        vu0_rot3x3_vec(tmp0, (void *)(iVar4 + 0xA0), tmp1);
        vu0_add4((void *)(iVar4 + 0x80), (void *)(iVar4 + 0x80), tmp0);
    }
    if ((*(u32 *)(iVar9 + 0x9F4) & 0x800) != 0 && bVar3) {
        *(u32 *)(iVar9 + 0x9F4) |= 0x20000U;
        vu0_copy_qword_1378D0((void *)(iVar9 + 0xAF0), auStack_80);
    }
}
