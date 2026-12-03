/* @orig func_001C8740 0x001C8740 */
#include "ps2types.h"

/*
 * func_001C8740:
 * Renders ring/glow billboard effect around a world position.
 */

extern void camera_set_model_matrix(void *obj, void *mtx); /* func_00154E30 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void camera_update_frustum_planes(void *p, s32 x); /* func_00155B60 */
extern void render_load_matrix_block(void *param); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void spr_vif_flush(void); /* func_001C0530 */
extern u32  tex_bank_get(s32 a0); /* func_00164530 */
extern s32  tex_bank_find_by_id(u32 a0, s32 a1); /* func_00128600 */
extern void prim_draw(s32 a0, void *a1, s32 a2, void *a3, s32 t0); /* func_0016FD80 */

extern u32 D_001ED910[];

static void set_identity_mat(u8 *dst) {
    u32 *m = (u32 *)dst;
    m[0] = 0x3F800000; m[1] = 0; m[2] = 0; m[3] = 0;
    m[4] = 0; m[5] = 0x3F800000; m[6] = 0; m[7] = 0;
    m[8] = 0; m[9] = 0; m[10] = 0x3F800000; m[11] = 0;
    m[12] = 0; m[13] = 0; m[14] = 0; m[15] = 0x3F800000;
}

static void copy_mat64(u8 *dst, const u8 *src) {
    const u32 *s = (const u32 *)src;
    u32 *d = (u32 *)dst;
    s32 i;
    for (i = 0; i < 16; i++) d[i] = s[i];
}

static void flush_render_ctx(void) {
    u8 *rctx = (u8 *)GP32(-0x7B50);
    s32 cnt = *(s32 *)(rctx + 0x608);
    if (cnt != 0) {
        gs_ot_add_copy(*(u32 *)(rctx + 0x574), cnt);
        rctx = (u8 *)GP32(-0x7B50);
        *(s32 *)(rctx + 0x610) += *(s32 *)(rctx + 0x608);
        rctx = (u8 *)GP32(-0x7B50);
        *(u32 *)(rctx + 0x574) = *(u32 *)(rctx + 0x570) +
                                 (u32)(*(s32 *)(rctx + 0x614) * 10000 * 16) +
                                 ((u32)*(s32 *)(rctx + 0x610) << 4);
        rctx = (u8 *)GP32(-0x7B50);
        *(s32 *)(rctx + 0x608) = 0;
    }
}

void fx_glow_billboard_render(f32 (*in_vec)[4], f32 *color_in) {
    u8 *stateCtx;
    u8 *obj;
    u8 *rctx;
    u8 *global_eb0b0;
    f32 *lut;
    f32 transformed_pos[4] __attribute__((aligned(16)));
    f32 center_pos[4] __attribute__((aligned(16)));
    f32 vtx_buf[66][4] __attribute__((aligned(16)));
    u32 color_buf[66] __attribute__((aligned(16)));
    u32 mesh_desc[8] __attribute__((aligned(16)));
    f32 vtx_out[2][4] __attribute__((aligned(16)));
    f32 uv_buf[2][4] __attribute__((aligned(16)));
    f32 color_tmp[4] __attribute__((aligned(16)));
    u32 color1, color2;
    s32 i;

    stateCtx = (u8 *)GP32(-0x3DA0);
    obj = **(u8 ***)((u8 *)GP32(-0x6648) + 4);

    camera_set_model_matrix(obj, NULL);
    gs_ot_select_layer(0);
    gs_ot_set_mode(2, 0.0f);

    *(u8 **)((u8 *)GP32(-0x6640) + 0x90) = obj;

    ps2_vmul_mat4x4_v4(transformed_pos, (const f32 *)(obj + 0x180), *in_vec);

    for (i = 0; i < 4; i++) {
        center_pos[i] = (*in_vec)[i] + ((const f32 *)(obj + 0x2E0))[i] * 0.0f;
    }

    mesh_desc[0] = 0x42;
    mesh_desc[5] = (u32)vtx_buf;
    mesh_desc[6] = (u32)color_buf;

    color_tmp[0] = color_in[0];
    color_tmp[1] = color_in[1];
    color_tmp[2] = color_in[2];
    color_tmp[3] = 0.25f;

    color1 = ((u32)(u8)(s32)(255.0f * color_tmp[0])) |
             ((u32)(u8)(s32)(255.0f * color_tmp[1]) << 8) |
             ((u32)(u8)(s32)(255.0f * color_tmp[2]) << 16) |
             ((u32)(u8)(s32)(255.0f * color_tmp[3]) << 24);

    color_tmp[3] = 0.0f;
    color2 = ((u32)(u8)(s32)(255.0f * color_tmp[0])) |
             ((u32)(u8)(s32)(255.0f * color_tmp[1]) << 8) |
             ((u32)(u8)(s32)(255.0f * color_tmp[2]) << 16) |
             ((u32)(u8)(s32)(255.0f * color_tmp[3]) << 24);

    lut = (f32 *)GP32(0x954);
    for (i = 0; i < 32; i++) {
        f32 angle = (6.2831855f * (f32)i) / 32.0f;
        s32 idx = (s32)(2607.5945f * angle);
        f32 cos_val = lut[idx & 0x3FFF];
        f32 sin_val = lut[(idx + 0x1000) & 0x3FFF];
        const f32 *v2c0 = (const f32 *)(obj + 0x2C0);
        const f32 *v2d0 = (const f32 *)(obj + 0x2D0);
        f32 s1x = (1.8f * (0.032f * transformed_pos[2])) * sin_val;
        f32 s1y = (1.8f * (0.032f * transformed_pos[2])) * cos_val;
        f32 s2x = (1.8f * (0.065f * transformed_pos[2])) * sin_val;
        f32 s2y = (1.8f * (0.065f * transformed_pos[2])) * cos_val;
        s32 k;

        for (k = 0; k < 4; k++) {
            f32 t = center_pos[k] + v2c0[k] * s1x;
            vtx_buf[i * 2][k] = t + v2d0[k] * s1y;
        }
        color_buf[i * 2] = color1 | 0x00010000U;

        for (k = 0; k < 4; k++) {
            f32 t = center_pos[k] + v2c0[k] * s2x;
            vtx_buf[i * 2 + 1][k] = t + v2d0[k] * s2y;
        }
        color_buf[i * 2 + 1] = color2 | 0x00010000U;
    }

    for (i = 0; i < 4; i++) {
        vtx_buf[64][i] = vtx_buf[0][i];
        vtx_buf[65][i] = vtx_buf[1][i];
    }
    color_buf[64] = color_buf[0];
    color_buf[65] = color_buf[1];
    color_buf[0] &= ~0x00010000U;
    color_buf[1] &= ~0x00010000U;

    rctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(rctx + 0x590) = 0x48ULL;
    rctx[0x5A0] &= (u8)~1U;
    *(u64 *)(rctx + 0x600) |= 0x20000ULL;
    *(u32 *)(rctx + 0x588) = 0;
    *(u64 *)(rctx + 0x600) |= 0x100ULL;

    *(u64 *)(rctx + 0x280) = 0x44ULL;
    *(u64 *)(rctx + 0x330) |= 0x40000ULL;
    *(u64 *)(rctx + 0x340) = 0x44ULL;
    *(u64 *)(rctx + 0x3F0) |= 0x40000ULL;
    *(u32 *)(rctx + 0x58C) = 0;
    *(u64 *)(rctx + 0x600) |= 0x200ULL;

    if (obj == NULL) {
        set_identity_mat(rctx + 0x00);
    } else {
        copy_mat64(rctx + 0x00, obj + 0x00);
    }
    *(u64 *)(rctx + 0x600) |= 1ULL;
    if (rctx[0x40] != 1) {
        rctx[0x40] = 1;
        *(u64 *)(rctx + 0x600) |= 1ULL;
    }

    if ((obj + 0x80) == NULL) {
        set_identity_mat(rctx + 0x50);
    } else {
        copy_mat64(rctx + 0x50, obj + 0x80);
    }
    *(u64 *)(rctx + 0x600) |= 2ULL;
    if (rctx[0x90] != 1) {
        rctx[0x90] = 1;
        *(u64 *)(rctx + 0x600) |= 2ULL;
    }

    if ((obj + 0x100) == NULL) {
        set_identity_mat(rctx + 0xF0);
    } else {
        copy_mat64(rctx + 0xF0, obj + 0x100);
    }
    *(u64 *)(rctx + 0x600) |= 8ULL;
    if (rctx[0x130] != 1) {
        rctx[0x130] = 1;
        *(u64 *)(rctx + 0x600) |= 8ULL;
    }

    camera_update_frustum_planes(obj, 0);
    render_load_matrix_block(obj);
    rctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(rctx + 0x600) |= 0x80000000ULL;
    render_flush_dirty_state();
    flush_render_ctx();

    spr_vif_flush();
    stateCtx[0x10] = 2;
    *(void **)(stateCtx + 0x0C) = (void *)D_001ED910;
    {
        void (**vt)(void *) = *(void (***)(void *))(stateCtx + 0x0C);
        ((void (*)(void))vt[0])();
        vt = *(void (***)(void *))(stateCtx + 0x0C);
        vt[3](mesh_desc);
        vt = *(void (***)(void *))(stateCtx + 0x0C);
        vt[1](mesh_desc);
    }
    spr_vif_flush();

    {
        const f32 *v2c0 = (const f32 *)(obj + 0x2C0);
        const f32 *v2d0 = (const f32 *)(obj + 0x2D0);
        f32 pos_rad = 1.8f * (0.04f * transformed_pos[2]);
        f32 neg_rad = -pos_rad;
        s32 k;

        for (k = 0; k < 4; k++) {
            f32 t = (*in_vec)[k] + v2c0[k] * neg_rad;
            vtx_out[0][k] = t + v2d0[k] * neg_rad;
        }
        for (k = 0; k < 4; k++) {
            f32 t = (*in_vec)[k] + v2c0[k] * pos_rad;
            vtx_out[1][k] = t + v2d0[k] * pos_rad;
        }
    }

    uv_buf[0][0] = 1.0f; uv_buf[0][1] = 1.0f; uv_buf[0][2] = 0.0f; uv_buf[0][3] = 1.0f;
    uv_buf[1][0] = 0.0f; uv_buf[1][1] = 0.0f; uv_buf[1][2] = 0.0f; uv_buf[1][3] = 1.0f;

    global_eb0b0 = (u8 *)GP32(-0x6640);
    *(f32 *)(global_eb0b0 + 0xC0) = color_in[0];
    *(f32 *)(global_eb0b0 + 0xC4) = color_in[1];
    *(f32 *)(global_eb0b0 + 0xC8) = color_in[2];
    *(f32 *)(global_eb0b0 + 0xCC) = 0.5f;

    rctx = (u8 *)GP32(-0x7B50);
    *(u64 *)(rctx + 0x590) = 0x250ULL;
    rctx[0x5A0] &= (u8)~1U;
    *(u64 *)(rctx + 0x600) |= 0x20000ULL;

    {
        u32 res = tex_bank_get(1);
        s32 anim_val = tex_bank_find_by_id(res, 0x0C20);
        u8 *anim_base = *(u8 **)(res + 0xC) + anim_val * 72;
        u8 *sub_anim = *(u8 **)(res + 0x10) + *(s8 *)(anim_base + 0x44) * 12;

        u64 val_310 = (u64)(s64)*(s16 *)(anim_base + 8) |
                      ((u64)(s64)*(s16 *)(anim_base + 10) << 14) |
                      ((u64)(s64)*(s8 *)(anim_base + 0x30) << 20) |
                      ((u64)(s64)*(s8 *)(anim_base + 0x42) << 26) |
                      ((u64)(s64)*(s8 *)(anim_base + 0x43) << 30) |
                      (0x4ULL << 32) |
                      ((u64)(s64)*(s16 *)(sub_anim + 6) << 37) |
                      ((u64)(s64)*(s16 *)(sub_anim + 10) << 51) |
                      0x2000000000000000ULL;

        u64 val_2f0 = (u64)((*(s8 *)(anim_base + 0x47) & 1) ? 1 : 0) |
                      ((u64)((*(s8 *)(anim_base + 0x47) & 2) ? 1 : 0) << 2);

        u64 val_300 = (u64)(s64)*(s16 *)(anim_base + 0x14) |
                      ((u64)(s64)*(s16 *)(anim_base + 0x16) << 14) |
                      ((u64)(s64)*(s16 *)(anim_base + 0x20) << 20) |
                      ((u64)(s64)*(s16 *)(anim_base + 0x22) << 34) |
                      ((u64)(s64)*(s16 *)(anim_base + 0x2C) << 40) |
                      ((u64)(s64)*(s16 *)(anim_base + 0x2E) << 54);

        rctx = (u8 *)GP32(-0x7B50);
        *(u64 *)(rctx + 0x310) = val_310;
        *(u64 *)(rctx + 0x2F0) = val_2f0;
        *(u64 *)(rctx + 0x300) = val_300;
        *(u32 *)(rctx + 0x338) = 1;
        *(u64 *)(rctx + 0x330) |= 0x10000ULL;

        *(u64 *)(rctx + 0x3D0) = val_310;
        *(u64 *)(rctx + 0x3B0) = val_2f0;
        *(u64 *)(rctx + 0x3C0) = val_300;
        *(u32 *)(rctx + 0x3F8) = 1;
        *(u64 *)(rctx + 0x3F0) |= 0x10000ULL;

        *(u64 *)(rctx + 0x3E0) = 0x160ULL |
                                 ((u64)(s64)*(s32 *)(obj + 0x5B4) << 19) |
                                 ((u64)(s64)(s32)(16.0f * *(f32 *)(obj + 0x5B8)) << 32);
        *(u64 *)(rctx + 0x3F0) |= 0x4000ULL;
    }

    render_flush_dirty_state();
    flush_render_ctx();

    prim_draw(6, vtx_out, 0, uv_buf, 2);
}
