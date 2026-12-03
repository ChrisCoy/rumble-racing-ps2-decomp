/* @orig func_001B52F0 0x001B52F0 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern void prim_set_screen(u32, u32, f32, f32); /* func_00170580 */
extern void prim_set_viewport(s32, s32, s32, s32); /* func_00170370 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_draw(s32, void *, s32, s32, s32); /* func_0016FD80 */

/* Global pointers resolved at link time */
extern u8 *D_001ED0E0; /* -0x4610($gp) */
extern u8 *g_prim_ctx; /* -0x6640($gp) */
extern u8 *g_render_state; /* -0x7b50($gp) */

/**
 * func_001B52F0 - Resets display/state flags, updates animation or buffer offsets,
 * and initializes local matrix/vector parameters before calling a renderer setup function.
 */
void dyn_shadow_clear_rt(void) {
    f32 matrix[8] __attribute__((aligned(16)));
    f32 vec[4] __attribute__((aligned(16)));
    u8 *ptr_ed0e0;
    u8 *ptr_eb0b0;
    u8 *ptr_e9ba0;
    s32 arg0_val;
    s32 arg1_val;

    ptr_ed0e0 = D_001ED0E0;
    ptr_eb0b0 = g_prim_ctx;
    ptr_e9ba0 = g_render_state;

    *(s32 *)(ptr_eb0b0 + 0x90) = 0;

    arg0_val = *(s32 *)(ptr_ed0e0 + 0x500);
    arg1_val = *(s32 *)(ptr_ed0e0 + 0x504);

    prim_set_screen(arg0_val, arg1_val, 1.0f, 1.0f);
    prim_set_viewport(0, 0, arg0_val, arg1_val);

    *(u64 *)(ptr_e9ba0 + 0x590) = 0;
    *(u8 *)(ptr_e9ba0 + 0x5A0) &= ~1;
    *(u64 *)(ptr_e9ba0 + 0x600) |= 0x20000;

    render_flush_dirty_state();

    if (*(s32 *)(ptr_e9ba0 + 0x608) != 0) {
        s32 step;
        s32 mult;

        gs_ot_add_copy(*(s32 *)(ptr_e9ba0 + 0x574), *(s32 *)((u8 *)(ptr_e9ba0) + 0x608));

        *(s32 *)(ptr_e9ba0 + 0x610) += *(s32 *)(ptr_e9ba0 + 0x608);

        /* *(s32 *)(ptr_e9ba0 + 0x614) * 160000 optimized via shifts/adds:
         * 160000 = (x * 31 * 4 + x) * 5 * 256 = (124 + 1) * 5 * 256 = 125 * 5 * 256 = 625 * 256
         */
        step = *(s32 *)(ptr_e9ba0 + 0x614);
        mult = step * 160000;

        *(s32 *)(ptr_e9ba0 + 0x574) = *(s32 *)(ptr_e9ba0 + 0x570) + mult + (*(s32 *)(ptr_e9ba0 + 0x610) << 4);
        *(s32 *)(ptr_e9ba0 + 0x608) = 0;
    }

    vec[0] = 0.0f;
    vec[1] = 0.0f;
    vec[2] = 0.0f;
    vec[3] = 0.0f;

    matrix[0] = 0.0f;
    matrix[1] = 0.0f;
    matrix[2] = 1.0f;
    matrix[3] = 1.0f;
    matrix[4] = 1.0f;
    matrix[5] = 1.0f;
    matrix[6] = 1.0f;
    matrix[7] = 1.0f;

    /* Quadword copy from vec to ptr_eb0b0 + 0xC0 via R5900 MMI op (sq / lq) */
    *(f32 *)(ptr_eb0b0 + 0xC0) = vec[0];
    *(f32 *)(ptr_eb0b0 + 0xC4) = vec[1];
    *(f32 *)(ptr_eb0b0 + 0xC8) = vec[2];
    *(f32 *)(ptr_eb0b0 + 0xCC) = vec[3];

    prim_draw(6, matrix, 0, 0, 2);
}
