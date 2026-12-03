/* @orig func_0016E1B0 0x0016E1B0 */
#include "ps2types.h"

/*
 * func_0016E1B0 (0x0016E1B0)
 *
 * PS2 R5900 function: Sets up transformation matrices, lighting/viewport parameters,
 * and calls rendering helper routines (func_0012DF70, func_00155B60, func_0012DDA0, func_0012D2A0)
 * for a sequence of 6 display-list / model elements.
 */

extern void render_flush_dirty_state(void);
extern void camera_update_frustum_planes(void *param, s32 arg1);  /* naked asm callee: reads a0, a1 */
extern void render_load_matrix_block(void *param);
extern void render_build_draw_constants(u32 a0, void *a1, u32 a2, u32 a3, void *a4, void *a5);

extern u8 *g_render_state;
/* Re-read D_001E9BA0 on every access: func_0012DF70 can swap the render-state buffer. */
#define GS ((u8 *)g_render_state)

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

static const Matrix4x4 sIdentity = {
    {
        { 1.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f }
    }
};

static inline void copy_matrix(void *dst, const void *src) {
    if (src != NULL) {
        *(Matrix4x4 *)dst = *(const Matrix4x4 *)src;
    } else {
        *(Matrix4x4 *)dst = sIdentity;
    }
}

static inline void set_flag_and_state(u8 *unused, u32 state_offset, u64 flag) {
    *(u64 *)(GS + 0x600) |= flag;
    if (GS[state_offset] != 1) {
        GS[state_offset] = 1;
        *(u64 *)(GS + 0x600) |= flag;
    }
}

static inline void setup_calc_sd(u8 *unused, u8 *param2, u32 extra_or) {
    f32 fval = *(f32 *)(param2 + 0x5b8);
    u32 ival = *(u32 *)(param2 + 0x5b4);
    s32 conv = (s32)(fval * 16.0f);

    u64 v0 = ((u64)(u32)conv << 32) | ((u64)ival << 19) | 0xc | extra_or;
    *(u64 *)(GS + 0x320) = v0;
    *(u64 *)(GS + 0x330) |= 0x4000;

    u64 v1 = ((u64)(u32)conv << 32) | ((u64)ival << 19) | extra_or;
    *(u64 *)(GS + 0x3e0) = v1;
    *(u64 *)(GS + 0x3f0) |= 0x4000;
}

static inline void call_helper_with_backup(u8 *unused, u8 *elem) {
    *(u32 *)(elem + 0x7f0) = 0;
    u32 save_s6 = *(u32 *)(GS + 0x610);
    u32 save_a0 = *(u32 *)(elem + 0x7f0);
    u32 save_s3 = *(u32 *)(GS + 0x574);
    u32 save_s2 = *(u32 *)(GS + 0x608);
    u32 save_s1 = *(u32 *)(GS + 0x60c);

    *(u32 *)(GS + 0x610) = 0;
    *(u32 *)(GS + 0x574) = (u32)elem;
    *(u32 *)(GS + 0x608) = save_a0;
    *(u32 *)(GS + 0x60c) = 0x7f;

    render_flush_dirty_state();

    u32 ret_v1 = *(u32 *)(GS + 0x608);
    *(u32 *)(GS + 0x610) = save_s6;
    *(u32 *)(GS + 0x574) = save_s3;
    *(u32 *)(GS + 0x608) = save_s2;
    *(u32 *)(GS + 0x60c) = save_s1;
    *(u32 *)(elem + 0x7f0) = ret_v1;
}

/* The original uses only s0..s6 and no callee-saved FPRs: keep GCC off the rest (callees spill them). */
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

void scene_vis_submit_sector(u8 **param_1, u8 *param_2)
{
    /* 0012D2A0 fills these only partly and the rest is copied as is: they must be the original's own stack slots
       (sp+128 / sp+192 of its 256-byte frame, stale bytes included). This C frame holds only register saves
       (< 128 bytes) and frame_parity grows it to 256 at the top, so they are untouched padding. */
    Matrix4x4 *stack_mat1p, *stack_mat2p;
#define stack_mat1 (*stack_mat1p)
#define stack_mat2 (*stack_mat2p)
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stack_mat1p = (__typeof__(stack_mat1p))(sb_ + 128); }   /* opaque $sp + 128 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stack_mat2p = (__typeof__(stack_mat2p))(sb_ + 192); }   /* opaque $sp + 192 */

    *(u64 *)(GS + 0x600) = 0;
    *(u64 *)(GS + 0x330) = 0;
    *(u64 *)(GS + 0x3f0) = 0;

    copy_matrix(GS + 0x00, param_2);
    set_flag_and_state(GS, 0x40, 1);

    setup_calc_sd(GS, param_2, 0x160);

    /* Element 0 */
    call_helper_with_backup(GS, param_1[0]);

    GS[0x2a4] = (GS[0x2a4] & ~1) | 1;
    *(u64 *)(GS + 0x330) |= 0x1000;
    GS[0x364] = (GS[0x364] & ~1) | 1;
    *(u64 *)(GS + 0x3f0) |= 0x1000;

    f32 orig_f38 = *(f32 *)(param_2 + 0x38);
    *(f32 *)(param_2 + 0x38) = orig_f38 + *(f32 *)(param_2 + 0x468) * 0.0032786885f * 40.0f;

    copy_matrix(GS + 0x00, param_2);
    set_flag_and_state(GS, 0x40, 1);

    *(f32 *)(param_2 + 0x38) = orig_f38;

    setup_calc_sd(GS, param_2, 0);

    /* Element 2 */
    call_helper_with_backup(GS, param_1[2]);

    copy_matrix(GS + 0x00, param_2);
    set_flag_and_state(GS, 0x40, 1);

    copy_matrix(GS + 0x50, param_2 ? (param_2 + 0x80) : NULL);
    set_flag_and_state(GS, 0x90, 2);

    copy_matrix(GS + 0xf0, param_2 ? (param_2 + 0x100) : NULL);
    set_flag_and_state(GS, 0x130, 8);

    camera_update_frustum_planes(param_2, 0);
    render_load_matrix_block(param_2);

    setup_calc_sd(GS, param_2, 0x160);

    /* Element 1 */
    call_helper_with_backup(GS, param_1[1]);

    GS[0x2a4] = (GS[0x2a4] & ~1) | 1;
    *(u64 *)(GS + 0x330) |= 0x1000;
    GS[0x364] = (GS[0x364] & ~1) | 1;
    *(u64 *)(GS + 0x3f0) |= 0x1000;

    *(f32 *)(param_2 + 0x38) = orig_f38 + *(f32 *)(param_2 + 0x468) * 0.0032786885f * 40.0f;

    copy_matrix(GS + 0x00, param_2);
    set_flag_and_state(GS, 0x40, 1);

    *(f32 *)(param_2 + 0x38) = orig_f38;

    copy_matrix(GS + 0x50, param_2 ? (param_2 + 0x80) : NULL);
    set_flag_and_state(GS, 0x90, 2);

    copy_matrix(GS + 0xf0, param_2 ? (param_2 + 0x100) : NULL);
    set_flag_and_state(GS, 0x130, 8);

    *(u64 *)(GS + 0x600) |= 0x800;

    setup_calc_sd(GS, param_2, 0);

    /* Element 3 */
    call_helper_with_backup(GS, param_1[3]);

    render_build_draw_constants(0, param_2, 0, 0, &stack_mat1, &stack_mat2);

    copy_matrix(GS + 0x1e0, &stack_mat1);
    set_flag_and_state(GS, 0x220, 0x40);

    copy_matrix(GS + 0x230, &stack_mat2);
    set_flag_and_state(GS, 0x270, 0x80);

    setup_calc_sd(GS, param_2, 0x60);

    /* Element 4 */
    call_helper_with_backup(GS, param_1[4]);

    copy_matrix(GS + 0xa0, param_2 ? (param_2 + 0xc0) : NULL);
    set_flag_and_state(GS, 0xe0, 4);

    *(u64 *)(GS + 0x600) |= 0x40;
    *(u64 *)(GS + 0x600) |= 0x80;

    setup_calc_sd(GS, param_2, 0x60);

    /* Element 5 */
    call_helper_with_backup(GS, param_1[5]);
}
