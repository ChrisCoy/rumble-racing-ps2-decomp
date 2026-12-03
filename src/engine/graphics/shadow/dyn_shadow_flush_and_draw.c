/* @orig func_001B4680 0x001B4680 */
#include "ps2types.h"

extern u8 *D_001ED0E0;   /* pointer to render/camera state (gp-0x4610) */
extern u8 *g_render_state;   /* pointer to GS register-shadow context (gp-0x7b50) */
extern u32 D_001EF384;   /* flags */

extern void camera_store_model_matrix(void *dst, const void *src);
extern void camera_update_mvp_matrix(void *obj);
extern void camera_apply_model_matrix(void *obj);
extern void camera_update_frustum_planes(void *p, s32 x);
extern void render_load_matrix_block(void *obj);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32 arg0, u32 arg1);
extern void gfx_build_quad_batch_vif(s32 a0, s32 a1, u32 a2, u32 a3, u32 *color);

#define CTX_U8(c, o)  (*(u8 *)((c) + (o)))
#define CTX_U32(c, o) (*(u32 *)((c) + (o)))
#define CTX_U64(c, o) (*(u64 *)((c) + (o)))
#define CTX_F32(c, o) (*(f32 *)((c) + (o)))

#define CTX_DIRTY 0x600

/* Copy a 4x4 matrix (16 words) from src to dst. */
static void copy_matrix(u8 *dst, u8 *src)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        ((u32 *)dst)[i] = ((u32 *)src)[i];
    }
}

/* Write a GS register into both packet banks and mark it dirty. */
static void set_gs_reg(u8 *c, u32 reg, u64 val, u64 bit)
{
    CTX_U64(c, 0x280 + reg) = val;
    CTX_U64(c, 0x330) |= bit;
    CTX_U64(c, 0x340 + reg) = val;
    CTX_U64(c, 0x3F0) |= bit;
}

/* Flush pending vertex-count into the packet pointer. */
static void flush_pending(u8 *c)
{
    if (CTX_U32(c, 0x608) != 0) {
        gs_ot_add_copy(CTX_U32(c, 0x574), CTX_U32(c, 0x608));
        CTX_U32(c, 0x610) += CTX_U32(c, 0x608);
        CTX_U32(c, 0x574) = CTX_U32(c, 0x570)
                          + CTX_U32(c, 0x614) * 160000
                          + CTX_U32(c, 0x610) * 16;
        CTX_U32(c, 0x608) = 0;
    }
}

/* Per-object screen/fullscreen overlay setup: uploads object matrices into the
   GS context (depending on mode), sets GS registers (scissor, tex, alpha, etc.)
   and draws a fade quad via func_001BDEF0 twice. */
void dyn_shadow_flush_and_draw(u8 *obj)
{
    u8 *state = D_001ED0E0;
    u8 *c;
    f32 saved;
    f32 acc;
    u8 mode;
    u32 color[4];
    s32 zbuf;
    s32 w, h;
    u32 tw, th, zf;
    u64 lo, hi;

    camera_store_model_matrix(obj, NULL);
    mode = state[0x4F4];

    if (mode == 2 || mode == 3) {
        camera_apply_model_matrix(obj);
        CTX_U32(g_render_state, 0x58C) = 0;
        CTX_U64(g_render_state, CTX_DIRTY) |= 0x200;
        copy_matrix(g_render_state + 0x50, obj + 0x80);
        CTX_U64(g_render_state, CTX_DIRTY) |= 2;
        if (CTX_U8(g_render_state, 0x90) != 1) {
            CTX_U8(g_render_state, 0x90) = 1;
            CTX_U64(g_render_state, CTX_DIRTY) |= 2;
        }
        camera_update_frustum_planes(obj, 0);
        render_load_matrix_block(obj);
        copy_matrix(g_render_state + 0xF0, obj + 0x100);
        CTX_U64(g_render_state, CTX_DIRTY) |= 8;
        if (CTX_U8(g_render_state, 0x130) != 1) {
            CTX_U8(g_render_state, 0x130) = 1;
            CTX_U64(g_render_state, CTX_DIRTY) |= 8;
        }
    } else if (mode == 0) {
        camera_update_mvp_matrix(obj);
        CTX_U32(g_render_state, 0x58C) = 1;
        CTX_U64(g_render_state, CTX_DIRTY) |= 0x200;
    }

    CTX_U32(g_render_state, 0x588) = 0;
    CTX_U64(g_render_state, CTX_DIRTY) |= 0x100;
    CTX_U64(g_render_state, CTX_DIRTY) |= 0x80000000ULL;

    saved = CTX_F32(obj, 0x38);
    acc = saved + 160.0f * (0.0032786885f * CTX_F32(obj, 0x468));
    CTX_F32(obj, 0x38) = acc;

    copy_matrix(g_render_state, obj);
    CTX_U64(g_render_state, CTX_DIRTY) |= 1;
    if (CTX_U8(g_render_state, 0x40) != 1) {
        CTX_U8(g_render_state, 0x40) = 1;
        CTX_U64(g_render_state, CTX_DIRTY) |= 1;
    }
    CTX_F32(obj, 0x38) = saved;

    CTX_U64(g_render_state, 0x590) = 600;
    CTX_U8(g_render_state, 0x5A0) &= 0xFE;
    CTX_U64(g_render_state, CTX_DIRTY) |= 0x20000;

    zbuf = (s32)(16.0f * CTX_F32(obj, 0x5B8));
    CTX_U64(g_render_state, 0x3E0) = ((u64)(s64)zbuf << 32)
                               | ((u64)(s64)(s32)CTX_U32(obj, 0x5B4) << 19) | 0x60;
    CTX_U64(g_render_state, 0x3F0) |= 0x4000;

    c = g_render_state;
    set_gs_reg(c, 0x70, 5, 0x1000000);
    set_gs_reg(c, 0x00, 0x46, 0x40000);

    /* TEX0: buffer width in 64-pixel units, log2 (rounded up) of width/height */
    {
        s32 width = *(s32 *)(state + 0x500);
        s32 tbp = *(s32 *)(state + 0x478);
        s32 height = *(s32 *)(state + 0x504);
        s32 tbw = (width + 0x3f) / 64;
        s32 lw = 31 - __builtin_clz((u32)width);
        s32 lh = 31 - __builtin_clz((u32)height);
        u64 tex0;
        if (width != (1 << lw)) lw++;
        if (height != (1 << lh)) lh++;
        tex0 = ((u64)(s64)lh << 30) | ((u64)(s64)lw << 26) | ((u64)(s64)tbw << 14) | 0x1B00000ULL;
        tex0 |= (4ULL << 32) | ((u64)(s64)tbp << 37) | (1ULL << 61);
        CTX_U64(c, 0x310) = tex0;
        CTX_U32(c, 0x338) = 4;
        CTX_U64(c, 0x330) |= 0x10000;
        CTX_U64(c, 0x3D0) = tex0;
        CTX_U32(c, 0x3F8) = 4;
        CTX_U64(c, 0x3F0) |= 0x10000;
    }

    c = g_render_state;
    set_gs_reg(c, 0x30, 1, 1ULL << 32);

    c = g_render_state;
    {
        s32 off = (D_001EF384 & 1) ? 0x700 : 0;
        u64 v = (u64)(s64)(off >> 5) | (8ULL << 16) | 0x7F00000000000000ULL;
        set_gs_reg(c, 0x50, v, 0x400000);
    }
    c = g_render_state;
    set_gs_reg(c, 0x40, 0x5740d, 0x2000000);
    render_flush_dirty_state();
    flush_pending(g_render_state);

    color[0] = 0x80;
    color[1] = 0x80;
    color[2] = 0x80;
    color[3] = (u32)(s32)(*(f32 *)(state + 0x4F8) * *(f32 *)(state + 0x4FC)) & 0xff;
    gfx_build_quad_batch_vif(0, 0, *(u32 *)(state + 0x484), *(u32 *)(state + 0x48C), color);

    c = g_render_state;
    {
        s32 off = (D_001EF384 & 1) ? 0x700 : 0;
        u64 v = (u64)(s64)(off >> 5) | (8ULL << 16) | 0xFF00000001000000ULL;
        set_gs_reg(c, 0x50, v, 0x400000);
    }
    c = g_render_state;
    set_gs_reg(c, 0x30, 0, 1ULL << 32);
    c = g_render_state;
    set_gs_reg(c, 0x40, 0x5180b, 0x2000000);
    render_flush_dirty_state();
    flush_pending(g_render_state);
}
