/* @orig func_001573D0 0x001573D0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 track_collide_obb_terrain(u8 *a0, u8 *a1, f32 *a2, u8 *a3);
extern s32 phys_solve_wall_contacts(f32 f12, u8 *a0, u8 *a1, s32 a2, u8 *a3, u8 *t0, u8 *t1, u8 *t2);
extern s32 track_grid_raycast_walls(u8 *a0, u8 *a1, u16 **a2, f32 *a3);
extern f32 track_query_ground(u8 *a0, u8 *a1, u8 *a2);
extern void track_query_ground_fallback(u8 *a0, u8 *a1, f32 *a2, u8 *a3);
extern void cam_update_ceiling_clamp(void *a0, u8 *a1);

/* Global lookup tables */
/* gp+0x5b0 / gp+0x5b4: 20-byte track records indexed by ctx->track_idx */
#define TRACK_A(i) (*(u8 **)(ps2_gp + 0x5b4 + (i) * 20))
#define TRACK_ALT(i) (*(u8 **)(ps2_gp + 0x5b0 + (i) * 20))
extern u8 *D_001F1F10;

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct ActorData {
    u8 pad0[0x2c0];
    u8 field_2C0[0x30];
    Vec4 pos;          /* 0x2f0 */
    u8 pad1[0x2bc];
    s32 field_5BC;     /* 0x5bc */
    u8 field_5C0[0x10];/* 0x5c0 */
    f32 field_5D0;     /* 0x5d0 */
} ActorData;

typedef struct Context {
    ActorData *actor;  /* 0x00 */
    f32 offset_y;      /* 0x04 */
    u8 pad0[0x28];
    u8 field_30[0x10]; /* 0x30 */
    s32 track_idx;     /* 0x40 */
    u8 pad1[0x3c];
    f32 timer;         /* 0x80 */
} Context;

typedef struct TrackSub2 {
    u8 pad[0xd4];
    f32 height;
} TrackSub2;

typedef struct TrackSub1 {
    u8 pad[0x78];
    f32 height;
} TrackSub1;

typedef struct TrackInfo {
    u8 pad0[0xc];
    TrackSub2 *sub2;   /* 0x0c */
    TrackSub1 *sub1;   /* 0x10 */
} TrackInfo;

typedef struct AltTrackInfo {
    u8 pad[0x44];
    f32 height;
} AltTrackInfo;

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

static inline void vu0_scale4(void *dst, const void *a, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] * s;
}

static inline void vu0_madd4(void *dst, const void *a, const void *b, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a, *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] + fb[i] * s;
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

/*
 * func_001573D0:
 * Updates vehicle positioning, raycasts/collision queries against terrain,
 * handles terrain height offsets, and adjusts orientation/position.
 */
s32 cam_resolve_world_collision(f32 param_f12, Context *ctx, Vec4 *target_pos, s32 flag) {
    u8 res[0x30] __attribute__((aligned(16)));
    u8 stack_c0[0x10] __attribute__((aligned(16)));
    s32 cnt;
    f32 bounds[4] __attribute__((aligned(16)));
    u8 stack_e0[0x200] __attribute__((aligned(16)));
    Vec4 stack_2e0 __attribute__((aligned(16)));
    Vec4 temp_v __attribute__((aligned(16)));
    f32 norm_v[4] __attribute__((aligned(16)));
    u16 *hit_tri;
    s32 modified = 0;
    s32 i;
    ActorData *act;
    TrackInfo *tinfo;
    f32 dist;

    act = ctx->actor;
    tinfo = (TrackInfo *)TRACK_A(ctx->track_idx);

    if (tinfo != NULL) {
        if (act->pos.y < ctx->offset_y + param_f12) {
            act->pos.y = ctx->offset_y + param_f12;
        }
    }

    {
        s32 k;
        for (k = 0; k < 0x30; k += 4) *(u32 *)&res[k] = 0;
        *(u32 *)&stack_c0[0] = 0;
        *(u32 *)&stack_c0[4] = 0;
        *(u32 *)&stack_c0[8] = 0;
        *(u32 *)&stack_c0[12] = 0x3F800000U; /* sqc2 $vf0 -> (0,0,0,1.0f) */
    }

    bounds[0] = 0.1875f;
    bounds[1] = 0.1875f;
    bounds[2] = 0.1875f;

    cnt = track_collide_obb_terrain(act->field_2C0, stack_c0, bounds, stack_e0);
    if (cnt != 0) {
        phys_solve_wall_contacts(ctx->offset_y, res, stack_e0, cnt, (u8 *)&act->pos, (u8 *)&act->pos, ctx->field_30, stack_c0);
        if (*(s16 *)&res[0x20] > 0) {
            f32 sc = *(f32 *)&res[0x24];
            vu0_scale4(&stack_2e0, &res[0x10], sc);
            vu0_add4(&act->pos, &act->pos, &stack_2e0);
            modified = 1;
        }
    }

    if (tinfo == NULL || tinfo->sub1 == NULL || tinfo->sub2 == NULL) {
        goto end_check;
    }

    if (target_pos == NULL) {
        act->field_5D0 = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, act->field_5C0);
        if (act->field_5BC == 0) {
            track_query_ground_fallback((u8 *)&act->field_5BC, (u8 *)&act->pos, &act->field_5D0, act->field_5C0);
        }
    } else {
        vu0_sub4(&temp_v, target_pos, &act->pos);

        {
            f32 zz = temp_v.z * temp_v.z;
            f32 xx_yy = temp_v.x * temp_v.x + temp_v.y * temp_v.y;
            f32 sum = (zz + xx_yy) + temp_v.w * temp_v.w;
            dist = __builtin_sqrtf(sum);
        }
        if (dist > 0.000001f) {
            f32 inv = 1.0f / dist;
            vu0_scale4(&temp_v, &temp_v, inv);
        }

        if (dist > 4.6875f) {
            vu0_madd4(&temp_v, &act->pos, &temp_v, 4.6875f);
            i = track_grid_raycast_walls((u8 *)&act->pos, (u8 *)&temp_v, &hit_tri, norm_v);
        } else {
            i = track_grid_raycast_walls((u8 *)target_pos, (u8 *)&act->pos, &hit_tri, norm_v);
        }

        if (i == 0) {
            ctx->timer = 0.0f;
            goto run_collision;
        }

        if (i == 1) {
            goto push_out;
        }

        dist = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, NULL);
        if (act->field_5BC == 0) {
            goto push_out;
        }

        {
            TrackInfo *tk = (TrackInfo *)TRACK_A(ctx->track_idx);
            if (tk != NULL) {
                if (tk->sub1 != NULL) {
                    dist -= tk->sub1->height;
                } else if (tk->sub2 != NULL) {
                    dist -= tk->sub2->height;
                } else {
                    goto check_alt;
                }
            } else {
check_alt:
                {
                    AltTrackInfo *alt = (AltTrackInfo *)TRACK_ALT(ctx->track_idx);
                    if (alt == NULL) {
                        goto push_out;
                    }
                    dist -= alt->height;
                }
            }

            if (dist <= 0.625f) {
                if (ctx->timer == 0.0f) {
                    ctx->timer = 0.1f;
                    goto run_collision;
                } else {
                    ctx->timer -= 0.016666668f;
                    if (ctx->timer > 0.0f) {
                        goto run_collision;
                    }
                }
            }
        }

push_out:
        {
            Vec4 *tri_v = (Vec4 *)(D_001F1F10 + (u32)*hit_tri * 16);
            vu0_sub4(&temp_v, target_pos, tri_v);

            if ((norm_v[0] * temp_v.x + norm_v[1] * temp_v.y) + norm_v[2] * temp_v.z < 0.0f) {
                norm_v[0] = -norm_v[0];
                norm_v[1] = -norm_v[1];
                norm_v[2] = -norm_v[2];
                /* Note: orig 1577DC..1577E0 reloads/stores norm_v[3] WITHOUT neg.s */
            }

            tri_v = (Vec4 *)(D_001F1F10 + (u32)*hit_tri * 16);
            vu0_sub4(&temp_v, tri_v, &act->pos);

            {
                f32 tz = temp_v.z * norm_v[2];
                f32 tx_ty = temp_v.x * norm_v[0] + temp_v.y * norm_v[1];
                f32 dot = 0.1875f + ((tz + tx_ty) + temp_v.w * norm_v[3]);
                vu0_scale4(&temp_v, norm_v, dot);
            }

            vu0_add4(&act->pos, &act->pos, &temp_v);
            modified = 1;
            ctx->timer = 0.0f;
        }

run_collision:
        act->field_5D0 = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, act->field_5C0);
        if (act->field_5BC == 0) {
            track_query_ground_fallback((u8 *)&act->field_5BC, (u8 *)&act->pos, &act->field_5D0, act->field_5C0);
        }

        if (act->field_5BC != 0) {
            goto end_check;
        }

        vu0_sub4(&temp_v, target_pos, &act->pos);
        vu0_norm4_inplace(&temp_v);
        vu0_scale4(&temp_v, &temp_v, 0.046875f);

        for (i = 0; i < 16; i++) {
            vu0_add4(&act->pos, &temp_v, &act->pos);

            act->field_5D0 = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, act->field_5C0);
            if (act->field_5BC == 0) {
                track_query_ground_fallback((u8 *)&act->field_5BC, (u8 *)&act->pos, &act->field_5D0, act->field_5C0);
            }

            if (act->field_5BC != 0) {
                modified = 1;
                goto finish;
            }
        }
    }

    if (act->field_5BC == 0) {
        ps2_copy_qword(&act->pos, target_pos);
        act->field_5D0 = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, act->field_5C0);
        modified = 1;
        if (act->field_5BC == 0) {
            track_query_ground_fallback((u8 *)&act->field_5BC, (u8 *)&act->pos, &act->field_5D0, act->field_5C0);
            modified = 1;
        }
    }

end_check:
    act->field_5D0 = track_query_ground((u8 *)&act->field_5BC, (u8 *)&act->pos, act->field_5C0);
    if (act->field_5BC == 0) {
        track_query_ground_fallback((u8 *)&act->field_5BC, (u8 *)&act->pos, &act->field_5D0, act->field_5C0);
    }

finish:
    if (flag != 0) {
        cam_update_ceiling_clamp(ctx, (u8 *)&act->pos);
    }

    return modified;
}
