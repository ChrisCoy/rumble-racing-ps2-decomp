/* @orig func_001BFE60 0x001BFE60 */
#include "ps2types.h"

/*
 * func_001BFE60 (0x001BFE60)
 *
 * Configures graphic / rendering state, matrix transformations, and registers
 * for an object or display list packet based on parameters.
 */

extern void camera_set_model_matrix(void *ptr, f32 (*mtx)[4]); /* func_00154E30 */
extern void gs_ot_select_layer(s32 arg0); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void camera_update_frustum_planes(void *ptr, void *param); /* func_00155B60 */
extern void render_load_matrix_block(void *ptr); /* func_0012DDA0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void gs_ot_add_ref(u32 arg0, u32 arg1); /* func_0012C290 */

extern void *g_scene_mgr; /* D_001EB0A8 */
extern u8 *g_render_state; /* D_001E9BA0 */

#define gp (g_render_state)
void fx_mesh_grid_render(u8 *param_1)
{
    void **pp = (void **)g_scene_mgr;
    void *v0 = *(void **)((u8 *)pp + 4);
    void *s0 = *(void **)v0;
    f32 fval;
    u64 uval;

    /* 4x4 matrix on the stack: rows 0..2 = param_1 rows scaled (VU0 vmulx/vmuly/vmulz)
       by scale.x/.y/.z of the vector at +0x90, row 3 = translation row at +0x30; passed in $a1. */
    f32 mtx[4][4] __attribute__((aligned(16)));
    {
        const f32 *v90 = (const f32 *)(param_1 + 0x90);
        for (int k = 0; k < 4; k++) {
            mtx[0][k] = ((const f32 *)(param_1 + 0x00))[k] * v90[0];
            mtx[1][k] = ((const f32 *)(param_1 + 0x10))[k] * v90[1];
            mtx[2][k] = ((const f32 *)(param_1 + 0x20))[k] * v90[2];
            mtx[3][k] = ((const f32 *)(param_1 + 0x30))[k];
        }
    }

    camera_set_model_matrix(s0, mtx);
    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    *(u64 *)(gp + 0x590) = 0x48;
    gp[0x5a0] = (gp[0x5a0] & ~1);
    *(u64 *)(gp + 0x600) |= 0x20000;
    *(u64 *)(gp + 0x2c0) = 0x50000;
    *(u64 *)(gp + 0x330) |= 0x2000000;
    *(u64 *)(gp + 0x380) = 0x50000;
    *(u64 *)(gp + 0x3f0) |= 0x2000000;

    fval = *(f32 *)(param_1 + 0x6c) * 255.0f;
    uval = ((u64)(s32)fval << 32) | 0x68;

    *(u64 *)(gp + 0x280) = uval;
    *(u64 *)(gp + 0x330) |= 0x40000;
    *(u64 *)(gp + 0x340) = uval;
    *(u64 *)(gp + 0x3f0) |= 0x40000;

    *(u32 *)(gp + 0x588) = 0;
    *(u64 *)(gp + 0x600) |= 0x100;
    *(u32 *)(gp + 0x58c) = 0;
    *(u64 *)(gp + 0x600) |= 0x200;

    if (s0 == NULL) {
        f32 *m = (f32 *)(gp + 0x00);
        for (int i = 0; i < 16; i++) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    } else {
        const u128 *sm = (const u128 *)s0;
        u128 *dm = (u128 *)(gp + 0x00);
        dm[0] = sm[0];
        dm[1] = sm[1];
        dm[2] = sm[2];
        dm[3] = sm[3];
    }

    *(u64 *)(gp + 0x600) |= 1;
    if (gp[0x40] != 1) {
        gp[0x40] = 1;
        *(u64 *)(gp + 0x600) |= 1;
    }

    if ((u8 *)s0 + 0x80 == NULL) {
        f32 *m = (f32 *)(gp + 0x50);
        for (int i = 0; i < 16; i++) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    } else {
        const u128 *sm = (const u128 *)((const u8 *)s0 + 0x80);
        u128 *dm = (u128 *)(gp + 0x50);
        dm[0] = sm[0];
        dm[1] = sm[1];
        dm[2] = sm[2];
        dm[3] = sm[3];
    }

    *(u64 *)(gp + 0x600) |= 2;
    if (gp[0x90] != 1) {
        gp[0x90] = 1;
        *(u64 *)(gp + 0x600) |= 2;
    }

    if ((u8 *)s0 + 0x100 == NULL) {
        f32 *m = (f32 *)(gp + 0xf0);
        for (int i = 0; i < 16; i++) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    } else {
        const u128 *sm = (const u128 *)((const u8 *)s0 + 0x100);
        u128 *dm = (u128 *)(gp + 0xf0);
        dm[0] = sm[0];
        dm[1] = sm[1];
        dm[2] = sm[2];
        dm[3] = sm[3];
    }

    *(u64 *)(gp + 0x600) |= 8;
    if (gp[0x130] != 1) {
        gp[0x130] = 1;
        *(u64 *)(gp + 0x600) |= 8;
    }

    camera_update_frustum_planes(s0, param_1 + 0xa0);
    render_load_matrix_block(s0);

    *(u64 *)(gp + 0x600) |= 0x80000000ULL;
    gp[0x2a4] = (gp[0x2a4] & ~1) | 1;
    *(u64 *)(gp + 0x330) |= 0x1000;
    gp[0x364] = (gp[0x364] & ~1) | 1;
    *(u64 *)(gp + 0x3f0) |= 0x1000;

    render_flush_dirty_state();

    if (*(s32 *)(gp + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp + 0x574), *(s32 *)((u8 *)(gp) + 0x608));
        *(s32 *)(gp + 0x610) += *(s32 *)(gp + 0x608);
        *(s32 *)(gp + 0x574) = *(s32 *)(gp + 0x570)
                             + *(s32 *)(gp + 0x614) * 160000
                             + *(s32 *)(gp + 0x610) * 16;
        *(s32 *)(gp + 0x608) = 0;
    }

    gs_ot_add_ref(*(u32 *)(param_1 + 0x48), *(u32 *)(param_1 + 0x4c));

    gp[0x2a4] = (gp[0x2a4] & ~1);
    *(u64 *)(gp + 0x330) |= 0x1000;
    gp[0x364] = (gp[0x364] & ~1);
    *(u64 *)(gp + 0x3f0) |= 0x1000;

    *(u64 *)(gp + 0x2c0) = 0x5180b;
    *(u64 *)(gp + 0x330) |= 0x2000000;
    *(u64 *)(gp + 0x380) = 0x5180b;
    *(u64 *)(gp + 0x3f0) |= 0x2000000;

    render_flush_dirty_state();

    if (*(s32 *)(gp + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp + 0x574), *(s32 *)((u8 *)(gp) + 0x608));
        *(s32 *)(gp + 0x610) += *(s32 *)(gp + 0x608);
        *(s32 *)(gp + 0x574) = *(s32 *)(gp + 0x570)
                             + *(s32 *)(gp + 0x614) * 160000
                             + *(s32 *)(gp + 0x610) * 16;
        *(s32 *)(gp + 0x608) = 0;
    }
}
