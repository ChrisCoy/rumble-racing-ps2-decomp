/* @orig func_00131150 0x00131150 */
#include "ps2types.h"

/*
 * func_00131150
 * Spawns / updates particle effects or vehicle physics sub-entities based on configuration.
 */

extern s32 math_rand_next_a(void);
extern void fx_particle_sample_sphere_vel(u32, u8 *, u32, u8 *, u8 *);
extern void fx_particle_sample_dir_vel(u32, u8 *, u8 *, u32, u8 *, u8 *);
extern s32 fx_o3d_ring_next(s32);
extern f32 track_query_ground(u8 *, u8 *, u8 *);

extern f32 D_001F08CC;
extern u32 D_001F4B1C;
extern u32 *D_001F2044;
extern u8 D_001E0420[];

typedef struct {
    u32 w[4];
} Vec128;

static inline void copy128(void *dst, const void *src) {
    u32 *d = (u32 *)dst;
    const u32 *s = (const u32 *)src;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
}

void fx_emitter_spawn_particles(u8 *a0, s32 a1, u8 *a2, u32 a3, s32 t0) {
    s32 step_size;
    s32 count;
    s32 num_loops;
    s32 remaining_idx;
    s32 cur_idx;
    s32 max_idx;
    s32 loop_cnt;
    u8 *src_cfg;
    u8 *mat_ptr;
    u8 stack_vec1[16] __attribute__((aligned(16)));
    u8 stack_vec2[64] __attribute__((aligned(16)));
    u8 stack_vec3[16] __attribute__((aligned(16)));
    u32 flags_word;
    f32 scale_factor;
    f32 f20, f21, f22;
    u8 has_spread;

    if (a0 == NULL) {
        return;
    }

    num_loops = 1;
    cur_idx = *(s32 *)(a0 + 0x170);
    max_idx = *(s32 *)(a0 + 0x174) - *(s32 *)(a0 + 0x178);

    switch (*(s32 *)(a0 + 4)) {
        case 3:
            step_size = 0xc0;
            break;
        case 2:
            step_size = 0x110;
            break;
        case 0:
        default:
            step_size = 0x80;
            break;
    }

    if (D_001F08CC > 0.0f) {
        return;
    }

    if (D_001F4B1C >= 0x5b) {
        return;
    }

    if (D_001F4B1C >= 0x51) {
        count = t0 >> 1;
    } else if (D_001F4B1C >= 0x47) {
        count = (t0 * 3) >> 2;
    } else {
        count = t0;
    }

    if (count == 0) {
        return;
    }

    if (*(s32 *)(a0 + 0x178) == 0) {
        u32 c_flags = *(u32 *)(a0 + 0xc);
        if ((c_flags & 0x00c00000) != 0 || (c_flags & 0x00020000) != 0) {
            u8 *m = *(u8 **)(a0 + 0x160);
            if (m != NULL) {
                /* Transform vector at a0+0x150 by matrix m into a0+0xe0 */
                Vec128 *vm = (Vec128 *)m;
                Vec128 *v_in = (Vec128 *)(a0 + 0x150);
                Vec128 *v_out = (Vec128 *)(a0 + 0xe0);
                f32 *fin = (f32 *)v_in;
                f32 *fout = (f32 *)v_out;
                f32 *m0 = (f32 *)&vm[0];
                f32 *m1 = (f32 *)&vm[1];
                f32 *m2 = (f32 *)&vm[2];
                f32 *m3 = (f32 *)&vm[3];

                fout[0] = m0[0] * fin[0] + m1[0] * fin[1] + m2[0] * fin[2] + m3[0] * fin[3];
                fout[1] = m0[1] * fin[0] + m1[1] * fin[1] + m2[1] * fin[2] + m3[1] * fin[3];
                fout[2] = m0[2] * fin[0] + m1[2] * fin[1] + m2[2] * fin[2] + m3[2] * fin[3];
                fout[3] = m0[3] * fin[0] + m1[3] * fin[1] + m2[3] * fin[2] + m3[3] * fin[3];
            } else {
                copy128(a0 + 0xe0, a0 + 0x150);
            }
        } else {
            u8 *m = *(u8 **)(a0 + 0x160);
            if (m == NULL) {
                copy128(a0 + 0xe0, a0 + 0x150);
            } else {
                copy128(a0 + 0xe0, m + 0x30);
            }
        }

        if (*(u8 **)(a0 + 0x160) == NULL) {
            copy128(stack_vec1, a0 + 0x150);
        } else {
            copy128(stack_vec1, *(u8 **)(a0 + 0x160) + 0x30);
        }

        if ((*(u32 *)(a0 + 0xc) & 0x800) == 0) {
            u8 **sub_ptr = *(u8 ***)(a0 + 0x16c);
            if (sub_ptr == NULL) {
                f32 res = track_query_ground(a0 + 0x110, stack_vec1, a0 + 0x100);
                *(f32 *)(a0 + 0xf0) = res;
                *(s32 *)(a0 + 0x10c) = 0;
            } else {
                *(s32 *)(a0 + 0x110) = *(s32 *)sub_ptr;   /* 0x131378: lw s1,0(s1) - ONE deref (found by difftest vary) */
            }
        }

        *(f32 *)(a0 + 0xd4) = 0.0625f; /* 0x3d800000 */
    }

    if ((*(u32 *)(a0 + 0xc) & 0x01008000) != 0) {
        return;
    }

    if (count == 0) {
        count = *(s32 *)(a0 + 0x174);
    }

    if ((*(u32 *)(a0 + 0xc) & 0x02000000) != 0) {
        if (max_idx < count) {
            s32 diff = count - max_idx;
            cur_idx += diff;
            if (cur_idx >= *(s32 *)(a0 + 0x174)) {
                cur_idx -= *(s32 *)(a0 + 0x174);
            }
            *(s32 *)(a0 + 0x170) = cur_idx;
            *(s32 *)(a0 + 0x178) -= diff;
        }
    } else {
        if (max_idx < count) {
            count = max_idx;
        }
    }

    if (a1 == -1) {
        src_cfg = a0 + 0x10;
    } else {
        src_cfg = D_001E0420 + a1 * 0x80;
    }

    f22 = 0.0f;
    f21 = *(f32 *)(src_cfg + 0x14);
    f20 = *(f32 *)(src_cfg + 0x10);
    has_spread = (f21 != 0.0f);
    if (has_spread) {
        f22 = f21 * 2.0f;
    }

    *(u32 *)(a0 + 0xc) |= 0x40000000;

    cur_idx = *(s32 *)(a0 + 0x170) + *(s32 *)(a0 + 0x178);
    if (cur_idx >= *(s32 *)(a0 + 0x174)) {
        cur_idx -= *(s32 *)(a0 + 0x174);
    }

    remaining_idx = 0;
    max_idx = cur_idx + count - 1;
    if (max_idx >= *(s32 *)(a0 + 0x174)) {
        remaining_idx = max_idx - *(s32 *)(a0 + 0x174);
        num_loops = 2;
        max_idx = *(s32 *)(a0 + 0x174) - 1;
    }

    flags_word = *(u16 *)(src_cfg + 4);
    if (*(f32 *)(src_cfg + 0x7c) == 0.0f) {
        flags_word |= 0x08000000;
    }
    if (*(f32 *)(src_cfg + 0x70) == 0.0f) {
        flags_word |= 0x10000000;
    }
    if (*(f32 *)(src_cfg + 0x74) == 0.0f) {
        flags_word |= 0x20000000;
    }
    if (*(f32 *)(src_cfg + 0x78) == 0.0f) {
        flags_word |= 0x40000000;
    }

    if ((flags_word & 0x78000000) == 0x78000000) {
        *(u32 *)(src_cfg + 4) |= 0x20000000;
    }

    mat_ptr = NULL;
    if ((*(u32 *)(a0 + 0xc) & 0x00800000) != 0) {
        u8 *m = *(u8 **)(a0 + 0x160);
        if (m == NULL) {
            mat_ptr = a0 + 0x120;
        } else {
            /* Transform 4x4 matrix at a0+0x120 by matrix m into stack_vec2 */
            Vec128 *ma = (Vec128 *)(a0 + 0x120);
            Vec128 *mb = (Vec128 *)m;
            Vec128 *mout = (Vec128 *)stack_vec2;
            s32 r, c, k;

            for (r = 0; r < 4; r++) {
                for (c = 0; c < 4; c++) {
                    f32 sum = 0.0f;
                    for (k = 0; k < 4; k++) {
                        sum += ((f32 *)&ma[r])[k] * ((f32 *)&mb[k])[c];
                    }
                    ((f32 *)&mout[r])[c] = sum;
                }
            }
            mat_ptr = stack_vec2;
        }
    }

    for (loop_cnt = 0; loop_cnt < num_loops; loop_cnt++) {
        for (; cur_idx <= max_idx; cur_idx++) {
            u8 *entry = *(u8 **)(a0 + 0x184) + cur_idx * step_size;

            *(s32 *)(entry + 0x54) = *(s32 *)(a0 + 0x110);

            if ((*(u32 *)(src_cfg + 4) & 0x2000) == 0) {
                *(f32 *)(entry + 0x64) = *(f32 *)(src_cfg + 0x1c);
            } else {
                u32 rnd = (u32)math_rand_next_a();
                union { u32 u; f32 f; } rb; rb.u = (rnd & 0x007fffff) | 0x3f800000; f32 rnd_f = rb.f - 1.0f;   /* bit pattern, not a numeric cast */
                *(f32 *)(entry + 0x64) = *(f32 *)(src_cfg + 0x1c) * (1.0f - rnd_f * 2.0f);
            }

            if (*(s32 *)(a0 + 4) == 3) {
                *(s32 *)(entry + 0x80) = fx_o3d_ring_next(*(s32 *)(a0 + 0x180));
                *(s32 *)(entry + 0x68) = 0;
                *(s32 *)(entry + 0x64) = 0;
                *(s32 *)(entry + 0x60) = 0;
                *(f32 *)(entry + 0x6c) = *(f32 *)(a0 + 0xc8);
                *(f32 *)(entry + 0x70) = *(f32 *)(a0 + 0xcc);
                *(f32 *)(entry + 0x74) = *(f32 *)(a0 + 0xd0);

                if ((*(u32 *)(a0 + 0xc) & 0x2000) != 0) {
                    fx_particle_sample_dir_vel((u32)a0, entry, mat_ptr, a3, stack_vec1, entry + 0x40);
                } else {
                    fx_particle_sample_sphere_vel((u32)a0, mat_ptr, a3, stack_vec1, entry + 0x40);
                }
            } else if (*(s32 *)(a0 + 4) == 2) {
                *(s32 *)(entry + 0x68) = 0;
                *(s32 *)(entry + 0x64) = 0;
                *(s32 *)(entry + 0x60) = 0;
                *(f32 *)(entry + 0x6c) = *(f32 *)(a0 + 0xc8);
                *(f32 *)(entry + 0x70) = *(f32 *)(a0 + 0xcc);
                *(f32 *)(entry + 0x74) = *(f32 *)(a0 + 0xd0);
                *(s32 *)(entry + 0xc0) = 0;
                *(s32 *)(entry + 0xc4) = 0;
                *(s32 *)(entry + 0xc8) = 0;
                *(s32 *)(entry + 0xcc) = 0;

                fx_particle_sample_sphere_vel((u32)a0, mat_ptr, a3, stack_vec1, entry + 0x40);
            } else {
                if ((*(u32 *)(entry + 0x34) & 0x800) != 0) {
                    u32 rnd = (u32)math_rand_next_a();
                    union { u32 u; f32 f; } rb; rb.u = (rnd & 0x007fffff) | 0x3f800000; f32 rnd_f = rb.f - 1.0f;   /* bit pattern, not a numeric cast */
                    *(f32 *)(entry + 0x60) = rnd_f * 6.2831855f;
                } else {
                    *(s32 *)(entry + 0x60) = 0;
                }

                {
                    u32 angle_idx = (u32)(*(f32 *)(entry + 0x60) * 2607.5945f);
                    u32 s_idx = angle_idx & 0x3fff;
                    u32 c_idx = (angle_idx + 0x1000) & 0x3fff;
                    *(u32 *)(entry + 0x10) = D_001F2044[s_idx];
                    *(u32 *)(entry + 0x14) = D_001F2044[c_idx];
                }

                fx_particle_sample_sphere_vel((u32)a0, mat_ptr, a3, stack_vec1, entry + 0x40);
            }

            if ((*(u32 *)(a0 + 0xc) & 0x00400000) == 0) {
                if (a2 == NULL) {
                    copy128(entry, stack_vec1);
                } else {
                    f32 *v_a = (f32 *)a2;
                    f32 *v_b = (f32 *)stack_vec1;
                    f32 *v_o = (f32 *)entry;
                    v_o[0] = v_a[0] + v_b[0];
                    v_o[1] = v_a[1] + v_b[1];
                    v_o[2] = v_a[2] + v_b[2];
                    v_o[3] = v_a[3] + v_b[3];
                }
            } else if (mat_ptr != NULL) {
                f32 *v_a = (f32 *)stack_vec1;
                f32 *v_b = (f32 *)(mat_ptr + 0x30);
                f32 *v_o = (f32 *)entry;
                v_o[0] = v_a[0] + v_b[0];
                v_o[1] = v_a[1] + v_b[1];
                v_o[2] = v_a[2] + v_b[2];
                v_o[3] = v_a[3] + v_b[3];
            } else {
                if (*(u8 **)(a0 + 0x160) != NULL) {
                    f32 *v_a = (f32 *)(*(u8 **)(a0 + 0x160) + 0x30);
                    f32 *v_b = (f32 *)stack_vec1;
                    f32 *v_t = (f32 *)stack_vec1;
                    v_t[0] = v_a[0] + v_b[0];
                    v_t[1] = v_a[1] + v_b[1];
                    v_t[2] = v_a[2] + v_b[2];
                    v_t[3] = v_a[3] + v_b[3];
                }
                {
                    f32 *v_a = (f32 *)stack_vec1;
                    f32 *v_b = (f32 *)(a0 + 0x150);
                    f32 *v_o = (f32 *)entry;
                    v_o[0] = v_a[0] + v_b[0];
                    v_o[1] = v_a[1] + v_b[1];
                    v_o[2] = v_a[2] + v_b[2];
                    v_o[3] = v_a[3] + v_b[3];
                }
            }

            *(f32 *)(entry + 0xc) = 1.0f;

            if (*(u8 **)(a0 + 0x164) != NULL) {
                if (*(u8 ***)(a0 + 0x168) != NULL) {
                    f32 *u = *(f32 **)(a0 + 0x168);
                    f32 *v = (f32 *)stack_vec1;
                    f32 *cp = (f32 *)stack_vec3;
                    f32 *p4 = (f32 *)(entry + 0x40);

                    /* Cross product: cp = u x v */
                    cp[0] = u[1] * v[2] - u[2] * v[1];
                    cp[1] = u[2] * v[0] - u[0] * v[2];
                    cp[2] = u[0] * v[1] - u[1] * v[0];
                    cp[3] = 0.0f;

                    p4[0] += cp[0];
                    p4[1] += cp[1];
                    p4[2] += cp[2];
                    p4[3] += cp[3];
                }

                {
                    f32 *p4 = (f32 *)(entry + 0x40);
                    f32 *v = *(f32 **)(a0 + 0x164);
                    p4[0] += v[0];
                    p4[1] += v[1];
                    p4[2] += v[2];
                    p4[3] += v[3];
                }
            }

            copy128(entry + 0x20, src_cfg + 0x30);
            *(f32 *)(entry + 0x38) = *(f32 *)(src_cfg + 0x24);
            *(u32 *)(entry + 0x34) = flags_word;
            *(s32 *)(entry + 0x3c) = 0;

            if (has_spread) {
                u32 rnd = (u32)math_rand_next_a();
                union { u32 u; f32 f; } rb; rb.u = (rnd & 0x007fffff) | 0x3f800000; f32 rnd_f = rb.f - 1.0f;   /* bit pattern, not a numeric cast */
                scale_factor = (f20 + f22 * rnd_f) - f21;
            } else {
                scale_factor = f20;
            }

            *(f32 *)(entry + 0x50) = scale_factor;
            *(f32 *)(entry + 0x1c) = *(f32 *)(entry + 0x50) * 0.5f;
            *(s32 *)(entry + 0x30) = a1;
        }

        cur_idx = 0;
        max_idx = remaining_idx;
    }

    *(s32 *)(a0 + 0x178) += count;
}
