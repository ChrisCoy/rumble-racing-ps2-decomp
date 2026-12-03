/* @orig func_00160E40 0x00160E40 */
#include "ps2types.h"

/*
 * func_00160E40: draws the 9 spinning reflection/shadow passes of an object and its two extra layers.
 *
 *   a0 = view object (s5): 0x000 camera matrix block (00154E30), +0x80 / +0xC0 / +0x100 matrices,
 *        +0x5B4 s32 / +0x5B8 f32 (GS frame parameters).
 * Render state R = *(gp-0x7B50): matrices at +0x00/+0x50/+0xA0/+0xF0/+0x1E0/+0x230 with "dirty" bytes 0x40 after
 * each, dirty mask u64 at +0x600, GS register words at +0x320/+0x330 and +0x3E0/+0x3F0, draw slots at
 * +0x574/+0x608/+0x60C/+0x610.
 * Per pass i (0..8) the camera block is rotated about Y by i*(gp+0x5E4) (+5e-5 * i * frame) and the two models of
 * pass i (tables at gp+0x730 / gp+0x6A0, selected by frame parity and *(gp-0x6648)->+4->+0x1194) are drawn
 * through 0012DF70.
 *
 * The scratch matrices live at the original's sp offsets (sp+0x80 / +0xC0 / +0x100 / +0x130 / +0x140) so the
 * stack image matches (frame_parity: C $sp == original $sp, tiny GCC frame).
 */

extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, f32 *out);
extern void camera_set_model_matrix(void *obj, const f32 *mtx);
extern void camera_update_frustum_planes(void *cam, const f32 *scale);
extern void render_load_matrix_block(void *obj);
extern void render_flush_dirty_state(void);
extern void render_build_draw_constants(void *a0, void *a1, void *a2, u32 a3, void *t0, void *t1);

#define RS()       (*(u8 **)(ps2_gp - 0x7B50))
#define RU64(off)  (*(u64 *)(RS() + (off)))

static inline void set_ident_or_copy(u8 *dst, const u8 *src)
{
    if (src == NULL) {
        f32 *m = (f32 *)dst;
        s32 i;
        for (i = 0; i < 16; i++) {
            m[i] = 0.0f;
        }
        m[0] = 1.0f; m[5] = 1.0f; m[10] = 1.0f; m[15] = 1.0f;
    } else {
        ((u128 *)dst)[0] = ((const u128 *)src)[0];
        ((u128 *)dst)[1] = ((const u128 *)src)[1];
        ((u128 *)dst)[2] = ((const u128 *)src)[2];
        ((u128 *)dst)[3] = ((const u128 *)src)[3];
    }
}

/* Mark matrix slot dirty: mask |= bit; if (flag byte != 1) { flag = 1; mask |= bit; } */
static inline void mark_dirty(u32 flag_off, u64 bit)
{
    RU64(0x600) |= bit;
    if (*(u8 *)(RS() + flag_off) != 1) {
        *(u8 *)(RS() + flag_off) = 1;
        RU64(0x600) |= bit;
    }
}

/* GS frame word: (s5+0x5B4) << 19 | (s32)(16 * (s5+0x5B8)) << 32 | low */
static inline u64 gs_word(const u8 *obj, u32 low)
{
    s32 h = (s32)(16.0f * *(const f32 *)(obj + 0x5B8));
    return ((u64)(s64)*(const s32 *)(obj + 0x5B4) << 19) | ((u64)(u32)h << 32) | low;
}

static inline void set_gs_words(const u8 *obj, u32 low)
{
    RU64(0x320) = gs_word(obj, 0xC | low);
    RU64(0x330) |= 0x4000;
    RU64(0x3E0) = gs_word(obj, low);
    RU64(0x3F0) |= 0x4000;
}

/* Draw one model through 0012DF70 with the render-state draw slots temporarily replaced. */
static inline void draw_model(u8 *model)
{
    u32 s1552, s1396, s1544, s1548, keep;

    *(u32 *)(model + 0x7F0) = 0;
    s1552 = *(u32 *)(RS() + 0x610);
    keep = *(u32 *)(model + 0x7F0);
    s1396 = *(u32 *)(RS() + 0x574);
    s1544 = *(u32 *)(RS() + 0x608);
    s1548 = *(u32 *)(RS() + 0x60C);
    *(u32 *)(RS() + 0x610) = 0;
    *(u8 **)(RS() + 0x574) = model;
    *(u32 *)(RS() + 0x608) = keep;
    *(u32 *)(RS() + 0x60C) = 127;
    render_flush_dirty_state();
    keep = *(u32 *)(RS() + 0x608);
    *(u32 *)(RS() + 0x610) = s1552;
    *(u32 *)(RS() + 0x574) = s1396;
    *(u32 *)(RS() + 0x608) = s1544;
    *(u32 *)(RS() + 0x60C) = s1548;
    *(u32 *)(model + 0x7F0) = keep;
}

void track_render_env_passes(u8 *obj)
{
    u8 *sp_base;
    f32 *rot;
    s32 i, k;

    sp_base = (__typeof__(sp_base))__builtin_stack_address(); __asm__ volatile("" : "+r"(sp_base));   /* opaque $sp: no visible N($sp) for frame_parity */
    rot = (f32 *)(sp_base + 0x100);
    set_ident_or_copy((u8 *)rot, NULL);

    /* pass model tables for this frame */
    k = *(s32 *)(*(u8 **)(*(u8 **)(ps2_gp - 0x6648) + 4) + 0x1194);
    for (i = 0; i < 9; i++) {
        u32 par;
        par = *(u32 *)(ps2_gp - 0x236C) & 1;
        ((u32 *)(ps2_gp + 0x650))[i] = *(u32 *)(ps2_gp + 0x730 + par * 72 + k * 36 + i * 4);
        par = *(u32 *)(ps2_gp - 0x236C) & 1;
        ((u32 *)(ps2_gp + 0x620))[i] = *(u32 *)(ps2_gp + 0x6A0 + par * 72 + k * 36 + i * 4);
    }
    {
        u32 par = (*(u32 *)(ps2_gp - 0x236C) & 1) * 8;
        *(u32 *)(ps2_gp + 0x618) = *(u32 *)(ps2_gp + 0x690 + par + k * 4);
        *(u32 *)(ps2_gp + 0x614) = *(u32 *)(ps2_gp + 0x680 + par + k * 4);
    }
    RU64(0x600) = 0;
    RU64(0x330) = 0;
    RU64(0x3F0) = 0;

    for (i = 0; i < 9; i++) {
        f32 fi = (f32)i;
        f32 frame = (f32)*(s32 *)(ps2_gp - 0x236C);
        f32 step = *(f32 *)(ps2_gp + 0x5E4);
        union { u32 u; f32 f; } c5e5;
        c5e5.u = 0x3851B717U;   /* 5e-5 */
        math_euler_to_matrix(c5e5.f * (fi * frame) + fi * step, 0.0f, 0.0f, rot);

        {
            /* VU0 macro: v = rot^T-weighted (gp+0x800) into sp+0x140, sp+0x130.xyz = (gp+0x800) - v */
            const f32 *q = (const f32 *)(ps2_gp + 0x800);
            f32 *v = (f32 *)(sp_base + 0x140);
            f32 *d = (f32 *)(sp_base + 0x130);
            s32 c;
            v[3] = q[3];
            for (c = 0; c < 3; c++) {
                v[c] = (rot[c] * q[0] + rot[4 + c] * q[1]) + rot[8 + c] * q[2];
            }
            for (c = 0; c < 3; c++) {
                d[c] = q[c] - v[c];
            }
        }

        camera_set_model_matrix(obj, rot);
        set_ident_or_copy(RS(), obj);
        mark_dirty(0x40, 1);
        set_gs_words(obj, 0x160);
        draw_model(((u8 **)(ps2_gp + 0x650))[i]);

        RU64(0x600) |= 1;
        set_ident_or_copy(RS() + 0x50, obj + 0x80);
        mark_dirty(0x90, 2);
        camera_update_frustum_planes(obj, NULL);
        render_load_matrix_block(obj);
        set_ident_or_copy(RS() + 0xF0, obj + 0x100);
        mark_dirty(0x130, 8);
        set_gs_words(obj, 0x160);
        draw_model(((u8 **)(ps2_gp + 0x620))[i]);
    }

    camera_set_model_matrix(obj, NULL);
    render_build_draw_constants(NULL, obj, NULL, 0, sp_base + 0x80, sp_base + 0xC0);
    set_ident_or_copy(RS() + 0x1E0, sp_base + 0x80);
    mark_dirty(0x220, 0x40);
    set_ident_or_copy(RS() + 0x230, sp_base + 0xC0);
    mark_dirty(0x270, 0x80);
    set_gs_words(obj, 0x60);
    draw_model(*(u8 **)(ps2_gp + 0x618));

    RU64(0x600) |= 0x40;
    RU64(0x600) |= 0x80;
    set_ident_or_copy(RS() + 0xA0, obj + 0xC0);
    mark_dirty(0xE0, 4);
    set_gs_words(obj, 0x60);
    draw_model(*(u8 **)(ps2_gp + 0x614));
}
