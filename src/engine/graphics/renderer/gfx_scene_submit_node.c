/* @orig func_001697E0 0x001697E0 */
#include "ps2types.h"

/*
 * func_001697E0 (0x001697E0)
 *
 * Transform/camera setup and scene node configuration for Rumble Racing.
 * Updates matrix/transform states on a global structure D_001E9BA0 (-0x7b50($gp)),
 * computes vector transformations, updates bitflags, and conditionally advances
 * buffer/vertex offsets.
 */

extern void camera_set_model_matrix(void *obj, void *mtx); /* naked def is void(void); reads $a0, $a1 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8, f32); /* func_0012C270 */
extern void render_apply_lighting(f32 param_f12, u8 *camera, void *view_mtx, void *light, s32 apply_view); /* func_0016A4B0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */

extern u8* g_render_state; /* D_001E9BA0 */

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

void gfx_scene_submit_node(u32 arg0, u32 arg1, u32 arg2) {
    u8 *obj;
    f32 v_out[4];
    u64 flags;
    u32 count;
    s32 factor;

    if (arg2 == 0) {
        arg2 = 0x1F2390;
    }

    camera_set_model_matrix((void *)arg0, NULL);

    /*
     * Inline vector/matrix multiplication via VU0/COP2 macro ops in original code.
     * Expressed in standard C.
     */
    {
        /* 00169830..0016983C: vmulax + vmadday + vmaddaz + vmaddw (row3 * vec[3]) */
        f32 *mat = (f32 *)(arg0 + 0x40);
        f32 *vec = (f32 *)arg1;

        v_out[0] = mat[0] * vec[0] + mat[4] * vec[1] + mat[8]  * vec[2] + mat[12] * vec[3];
        v_out[1] = mat[1] * vec[0] + mat[5] * vec[1] + mat[9]  * vec[2] + mat[13] * vec[3];
        v_out[2] = mat[2] * vec[0] + mat[6] * vec[1] + mat[10] * vec[2] + mat[14] * vec[3];
        v_out[3] = mat[3] * vec[0] + mat[7] * vec[1] + mat[11] * vec[2] + mat[15] * vec[3];
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(0, v_out[2]);
    render_apply_lighting(0.0f, (u8 *)arg0, (void *)0x1E9720, (void *)arg2, 0);

    obj = g_render_state;

    /* First 4x4 matrix at offset 0x000: identity if arg0 == 0, else copy from arg0 */
    if (arg0 == 0) {
        Matrix4x4 *m = (Matrix4x4 *)obj;
        m->m[0][0] = 1.0f; m->m[0][1] = 0.0f; m->m[0][2] = 0.0f; m->m[0][3] = 0.0f;
        m->m[1][0] = 0.0f; m->m[1][1] = 1.0f; m->m[1][2] = 0.0f; m->m[1][3] = 0.0f;
        m->m[2][0] = 0.0f; m->m[2][1] = 0.0f; m->m[2][2] = 1.0f; m->m[2][3] = 0.0f;
        m->m[3][0] = 0.0f; m->m[3][1] = 0.0f; m->m[3][2] = 0.0f; m->m[3][3] = 1.0f;
    } else {
        Matrix4x4 *dst = (Matrix4x4 *)obj;
        Matrix4x4 *src = (Matrix4x4 *)arg0;
        *dst = *src;
    }

    *(u64 *)(obj + 0x600) |= 1ULL;
    if (*(u8 *)(obj + 0x40) != 1) {
        *(u8 *)(obj + 0x40) = 1;
        *(u64 *)(obj + 0x600) |= 1ULL;
    }

    /* Second 4x4 matrix at offset 0x0A0: identity if (arg0 + 0xC0) == 0, else copy */
    if ((arg0 + 0xC0) == 0) {
        Matrix4x4 *m = (Matrix4x4 *)(obj + 0xA0);
        m->m[0][0] = 1.0f; m->m[0][1] = 0.0f; m->m[0][2] = 0.0f; m->m[0][3] = 0.0f;
        m->m[1][0] = 0.0f; m->m[1][1] = 1.0f; m->m[1][2] = 0.0f; m->m[1][3] = 0.0f;
        m->m[2][0] = 0.0f; m->m[2][1] = 0.0f; m->m[2][2] = 1.0f; m->m[2][3] = 0.0f;
        m->m[3][0] = 0.0f; m->m[3][1] = 0.0f; m->m[3][2] = 0.0f; m->m[3][3] = 1.0f;
    } else {
        Matrix4x4 *dst = (Matrix4x4 *)(obj + 0xA0);
        Matrix4x4 *src = (Matrix4x4 *)(arg0 + 0xC0);
        *dst = *src;
    }

    *(u64 *)(obj + 0x600) |= 4ULL;
    if (*(u8 *)(obj + 0xE0) != 1) {
        *(u8 *)(obj + 0xE0) = 1;
        *(u64 *)(obj + 0x600) |= 4ULL;
    }

    *(u8 *)(obj + 0x5A0) &= 0xFE;
    *(u64 *)(obj + 0x600) |= (0x80ULL << 32);

    *(u32 *)(obj + 0x588) = 0x0B;
    *(u64 *)(obj + 0x600) |= 0x100ULL;

    *(u32 *)(obj + 0x58C) = 0;
    *(u64 *)(obj + 0x600) |= 0x200ULL;

    *(u64 *)(obj + 0x280) = 0x44;
    *(u64 *)(obj + 0x330) |= 0x40000ULL;

    *(u64 *)(obj + 0x340) = 0x44;
    *(u64 *)(obj + 0x3F0) |= 0x40000ULL;

    *(u64 *)(obj + 0x600) |= 0x80000000ULL;

    render_flush_dirty_state();

    obj = g_render_state;
    count = *(u32 *)(obj + 0x608);
    if (count != 0) {
        gs_ot_add_copy(*(u32 *)(obj + 0x574), *(s32 *)((u8 *)(obj) + 0x608));

        obj = g_render_state;
        *(u32 *)(obj + 0x610) += *(u32 *)(obj + 0x608);

        factor = *(s32 *)(obj + 0x614);
        *(u32 *)(obj + 0x574) = *(u32 *)(obj + 0x570)
                              + (u32)(factor * 160000)
                              + (*(u32 *)(obj + 0x610) << 4);

        *(u32 *)(obj + 0x608) = 0;
    }
}
