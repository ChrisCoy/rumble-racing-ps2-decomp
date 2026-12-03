/* @orig func_00134C40 0x00134C40 */
#include "ps2types.h"

/* Callee declarations (match the callees' definitions) */
extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern u32 fptoui(f32 val); /* func_001200A8 */
extern void gs_ot_select_layer(s32 param); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void fx_obj_render(void *obj, void *ref, u32 check); /* func_00134110 */
extern void fx_render_view(void *arg0); /* func_00134890 */
extern u32 cam_director_get_active(s32 index); /* func_0015DA30 */
extern s32 cam_director_is_car_visible(s32 index, s32 value); /* func_0015DAA0 */
extern void fx_mesh_grid_render(u8 *obj); /* func_001BFE60 */
extern void fx_orbit_render(u8 *obj); /* func_001CD9F0 */

/* Globals ($gp-relative) */
extern u8 *g_scene_mgr;      /* gp-0x6648: game state pointer */
extern u8 *D_001F0F1C;      /* gp-0x07d4: shadow/light object pointer */
extern s32 D_00000B80;      /* gp+0xb80: object count */
extern u8 *D_00000B90[];    /* gp+0xb90: object pointer table */
extern s32 D_000009C8;      /* gp+0x9c8 */
extern s32 D_00000AE0;      /* gp+0xae0: game mode */
extern u8 D_00000AC8[];     /* gp+0xac8 */
extern u8 D_00000ACC[];     /* gp+0xacc */
extern u8 D_00000A82[];     /* gp+0xa82 (stride 8) */
extern u8 *D_000033A0;      /* gp+0x33a0: particle pool pointer (count at +0x1e00) */
extern s32 D_001F1CA4[];

typedef struct {
    u32 w[4];
} __attribute__((aligned(16))) Vec128;

typedef struct {
    Vec128 pos;     /* 0x00 */
    u32 color0;     /* 0x10 */
    u32 color1;     /* 0x14 */
    f32 uv0;        /* 0x18 */
    f32 uv1;        /* 0x1c */
    u32 extra;      /* 0x20 */
    u8 b24;         /* 0x24 */
    u8 type;        /* 0x25 */
    u8 b26;         /* 0x26 */
    u8 b27;
    u8 pad[8];      /* stride 0x30 */
} Particle;

static inline void vu0_madd_scalar(Vec128 *dst, const void *a, const void *b, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *fa = (const f32 *)a;
    const f32 *fb = (const f32 *)b;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = fa[i] + fb[i] * s;
}

static inline void vu0_mat_vec(Vec128 *dst, const void *m, const Vec128 *v) {
    ps2_vmul_mat4x4_v4((f32 *)dst, (const f32 *)m, (const f32 *)v);
}

static inline void vu0_scale_xyz(void *dst, const void *src, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *a = (const f32 *)src;
    d[0] = a[0] * s;
    d[1] = a[1] * s;
    d[2] = a[2] * s;
    ((u32 *)d)[3] = ((const u32 *)a)[3];
}

static inline void vu0_scale(Vec128 *dst, const void *src, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *a = (const f32 *)src;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = a[i] * s;
}

static inline void vu0_add_inplace(void *acc, const Vec128 *add) {
    f32 *d = (f32 *)acc;
    const f32 *b = (const f32 *)add;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = d[i] + b[i];
}

static Particle *particle_alloc(void) {
    s32 idx = *(s32 *)(D_000033A0 + 0x1E00);
    if (idx >= 0xA0) {
        return NULL;
    }
    *(s32 *)(D_000033A0 + 0x1E00) = idx + 1;
    return (Particle *)(D_000033A0 + idx * 0x30);
}

/* Shadow/light volume refresh: 0x90.xyz = 0x80.xyz * scale(0x78), 0xA0..0xA8 = reciprocals, 0xAC = 1. */
static void update_volume_scale(u8 *o) {
    vu0_scale_xyz(o + 0x90, o + 0x80, *(f32 *)(o + 0x78));
    *(f32 *)(o + 0xA0) = 1.0f / *(f32 *)(o + 0x90);
    *(f32 *)(o + 0xA4) = 1.0f / *(f32 *)(o + 0x94);
    *(f32 *)(o + 0xA8) = 1.0f / *(f32 *)(o + 0x98);
    *(u32 *)(o + 0xAC) = 0x3F800000;
}

/*
 * func_00134C40: Updates and renders active visual/particle effects for every vehicle object,
 * skipping hidden/eliminated players, emitting spark/glow particles and refreshing shadow volumes.
 */
void fx_render_scene_pass(void *param_1) {
    s32 i;
    s32 j;
    s32 found;
    s32 targetId;
    f32 f20, f21, f22, f23, f24;

    gs_ot_select_layer(*(s32 *)(g_scene_mgr + 0x2344) - 1);
    gs_ot_set_mode(2, 0.0f);
    fx_render_view(param_1);

    for (i = 0; i < D_00000B80; i++) {
        u8 *obj = D_00000B90[i];
        u8 *sub = *(u8 **)(obj + 0xA8);

        if (*(u32 *)(sub + 0x9F4) & 1) {
            u8 *s2 = *(u8 **)(sub + 0xA08);
            if (D_00000AE0 == 2) {
                u32 b = **(u8 **)(s2 + 0x158);
                if ((s32)b == *(s32 *)(*(u8 **)(g_scene_mgr + 4) + 0x1194)) {
                    if (D_00000AC8[b] != 0) continue;
                    if (D_00000ACC[b] != 0) continue;
                }
            }
            if (D_00000AE0 == 1) {
                if (D_00000AC8[**(u8 **)(s2 + 0x158)] != 0) continue;
                if (D_00000ACC[*(s32 *)(*(u8 **)(g_scene_mgr + 4) + 0x1194)] != 0) continue;
            }
            if (cam_director_is_car_visible(**(u8 **)(s2 + 0x158), *(s32 *)(s2 + 0xA8)) == 0) {
                if ((s32)**(u8 **)(s2 + 0x158) == *(s32 *)(*(u8 **)(g_scene_mgr + 4) + 0x1194)) {
                    continue;
                }
            }
        } else {
            found = -1;
            for (j = 0; j < D_000009C8; j++) {
                u8 *item = (u8 *)cam_director_get_active(j);
                if (D_001F1CA4[*(s32 *)(item + 0x40) * 5] == (s32)sub) {
                    found = j;
                    break;
                }
            }
            if (found >= 0) {
                if (cam_director_is_car_visible(found, (s32)sub) == 0) {
                    targetId = *(s32 *)(*(u8 **)(g_scene_mgr + 4) + 0x1194);
                    if (found == targetId) {
                        continue;
                    }
                }
            }
        }

        if ((*(u32 *)(sub + 0x9F4) & 0x10000000) == 0) {
            continue;
        }

        for (j = 0; j < *(s32 *)(sub + 0x960); j++) {
            u8 *entry = sub + j * 0x30;
            if (*(void **)(entry + 0x974) != NULL) {
                fx_obj_render(*(void **)(entry + 0x974), param_1, 1);
            }
            if (*(void **)(entry + 0x970) != NULL) {
                fx_obj_render(*(void **)(entry + 0x970), param_1, 1);
            }
        }

        if (*(u8 **)(sub + 0xA34) != NULL) {
            fx_orbit_render(*(u8 **)(sub + 0xA34));
        }

        if (!(*(f32 *)(sub + 0xA38) <= 1.5f)) {
            f32 diff = (*(f32 *)(sub + 0xA38) - 1.5f) * 2.0f;
            u32 color = (fptoui(diff * 64.0f) << 24) | 0x7F7F7F;
            f32 h = *(f32 *)(*(u8 **)(sub + 0x10) + 0x1A8);
            f32 mid = 1.5f * h - h * diff;
            Particle *p;

            p = particle_alloc();
            if (p != NULL) {
                p->color0 = 0;
                p->color1 = color;
                p->pos = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xD0);
                p->uv0 = mid - 0.015625f;
                p->uv1 = mid;
                p->extra = 0;
                p->b24 = 0;
                p->b26 = 0;
                p->type = 3;
            }

            p = particle_alloc();
            if (p != NULL) {
                p->color0 = color;
                p->color1 = 0;
                p->pos = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xD0);
                p->uv0 = mid;
                p->uv1 = 0.015625f + mid;
                p->extra = 0;
                p->b24 = 0;
                p->b26 = 0;
                p->type = 3;
            }
        }

        if (*(u32 *)(sub + 0x9F4) & 0x20) {
            u8 b = D_00000A82[*(u8 *)(*(u8 **)(sub + 0xA08) + 0x137) * 8];
            if (b == 0x1E || b == 0x22) {
                f20 = 0.125f;
                f21 = 0.075f;
                f22 = 0.1f;
                f23 = 0.25f;
                f24 = 0.03125f;
            } else if (*(s32 *)(sub + 0x74) == 1) {
                f20 = 0.375f;
                f21 = 0.15f;
                f22 = 0.2f;
                f23 = 0.5f;
                f24 = 0.109375f;
            } else {
                f20 = 0.125f;
                f21 = 0.0375f;
                f23 = f20;
                f22 = 0.05f;
                f24 = 0.015625f;
            }

            for (j = 0; j < *(s32 *)(sub + 0x960); j++) {
                u8 *entry = sub + j * 0x30;
                Vec128 pos;
                Vec128 local;
                u32 rnd;
                Particle *p;

                vu0_madd_scalar(&local, entry + 0x980, entry + 0x990, f24);

                if (*(s32 *)(entry + 0x97C) < 2) {
                    vu0_mat_vec(&pos, *(u8 **)(sub + 0x14) + 0x140, &local);
                } else {
                    vu0_mat_vec(&pos, **(u8 ***)(sub + 0x14), &local);
                }

                rnd = (u32)math_rand_next_a() & 0x2F000000;

                p = particle_alloc();
                if (p != NULL) {
                    p->color0 = (*(u32 *)(sub + 0x9F4) & 0x8000) ? 0xDF60607F : 0x7F60607F;
                    p->color1 = 0;
                    p->pos = pos;
                    p->uv0 = 0.0f;
                    p->uv1 = f20;
                    p->extra = 0;
                    p->b24 = 0;
                    p->b26 = 0;
                    p->type = 1;
                }

                p = particle_alloc();
                if (p != NULL) {
                    p->color0 = rnd + 0x60607F;
                    p->color1 = 0;
                    p->pos = pos;
                    p->uv0 = f21;
                    p->uv1 = f22;
                    p->extra = 0;
                    p->b24 = 0;
                    p->b26 = 0;
                    p->type = 1;
                }

                p = particle_alloc();
                if (p != NULL) {
                    p->color0 = 0x7F60607F;
                    p->color1 = 0;
                    p->pos = pos;
                    p->uv0 = 0.0f;
                    p->uv1 = f23;
                    p->extra = 0x3FC90FDB; /* pi/2 */
                    p->b24 = 0;
                    p->b26 = 0;
                    p->type = 4;
                }
            }
        }

        if (*(f32 *)(sub + 0x9FC) != 0.0f) {
            *(f32 *)(D_001F0F1C + 0x6C) = (*(f32 *)(sub + 0x9FC) / 0.03125f) / 2.0f;

            *(f32 *)(D_001F0F1C + 0x78) = 1.2f * *(f32 *)(sub + 0x1B8);
            *(Vec128 *)(D_001F0F1C + 0x10) = *(Vec128 *)(sub + 0x600);
            *(Vec128 *)(D_001F0F1C + 0x00) = *(Vec128 *)(sub + 0x610);
            *(Vec128 *)(D_001F0F1C + 0x20) = *(Vec128 *)(sub + 0x620);
            *(Vec128 *)(D_001F0F1C + 0x30) = *(Vec128 *)(sub + 0x630);
            update_volume_scale(D_001F0F1C);
            fx_mesh_grid_render(D_001F0F1C);

            *(f32 *)(D_001F0F1C + 0x78) = 1.2f * *(f32 *)(sub + 0x1BC);
            *(Vec128 *)(D_001F0F1C + 0x10) = *(Vec128 *)(sub + 0x640);
            *(Vec128 *)(D_001F0F1C + 0x00) = *(Vec128 *)(sub + 0x650);
            *(Vec128 *)(D_001F0F1C + 0x20) = *(Vec128 *)(sub + 0x660);
            *(Vec128 *)(D_001F0F1C + 0x30) = *(Vec128 *)(sub + 0x670);
            update_volume_scale(D_001F0F1C);
            fx_mesh_grid_render(D_001F0F1C);
        }

        if (*(f32 *)(sub + 0xA00) != 0.0f && *(u8 **)(sub + 0xA04) != NULL) {
            u8 *vol = *(u8 **)(sub + 0xA04);
            f32 a00 = *(f32 *)(sub + 0xA00);
            Vec128 ofs;

            if (a00 == 1.0f) {
                *(u32 *)(vol + 0x6C) = 0x3F000000; /* 0.5f */
            } else {
                *(f32 *)(vol + 0x6C) = a00 / 2.0f;
            }

            *(Vec128 *)(*(u8 **)(sub + 0xA04) + 0x10) = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xB0);
            *(f32 *)(*(u8 **)(sub + 0xA04) + 0x84) = *(f32 *)(sub + 0xA00);
            update_volume_scale(*(u8 **)(sub + 0xA04));

            *(Vec128 *)(*(u8 **)(sub + 0xA04) + 0x00) = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xA0);
            *(Vec128 *)(*(u8 **)(sub + 0xA04) + 0x20) = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xC0);
            *(Vec128 *)(*(u8 **)(sub + 0xA04) + 0x30) = *(Vec128 *)(*(u8 **)(sub + 0xC) + 0xD0);

            vu0_scale(&ofs, *(u8 **)(sub + 0xC) + 0xC0, *(f32 *)(sub + 0x4B8));
            vu0_add_inplace(*(u8 **)(sub + 0xA04) + 0x30, &ofs);

            fx_mesh_grid_render(*(u8 **)(sub + 0xA04));
        }
    }
}
