/* @orig func_001A0F20 0x001A0F20 */
#include "ps2types.h"

/*
 * func_001A0F20: UI / HUD rendering or layout update helper.
 * Configures state structures based on an element/type index, computes transformed
 * coordinates, updates graphics registers/buffers, and triggers drawing routines.
 */

/* Callee prototypes */
extern s32 tex_bank_find_by_id(s32, s32);
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32, void *, void *, void *, s32);
extern void prim_update_matrices(void);

/* Global data references */
extern u8 *g_scene_mgr;
extern u8 *g_render_state;
extern u8 *g_prim_ctx;
extern f32 D_001ECDF8;
extern f32 g_ui_scale_x;
extern f32 g_ui_scale_y;
extern f32 D_001ECE00;
extern f32 D_001ECE04;
extern f32 D_001ECE08;
extern f32 D_001ECE0C;

#define D_001E1440 ((u8 *)(ps2_gp + 0x1440))
#define D_001E1454 ((f32 *)(ps2_gp + 0x1454))
#define D_001E1458 ((f32 *)(ps2_gp + 0x1458))
#define D_001E145C ((s32 *)(ps2_gp + 0x145c))
#define D_001E1460 ((s32 *)(ps2_gp + 0x1460))

void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 s0) {
    f32 local_coords[8];
    f32 local_uv[8];
    f32 vtx[6][4];
    f32 col[6][4];
    f32 uv[6][4];
    f32 f_alpha;
    u8 *obj;
    s32 elem_type;
    u64 packed_mode;
    u64 packed_cfg;
    u64 packed_flags;
    u64 val320;
    u32 id;

    /* The original keeps local_uv at sp+0x70 of its 464-byte frame and leaves it unwritten when the element type
       is not 1/2/3: it then draws with whatever was on the stack. Seed our copy from that same (stale) slot,
       before anything in this frame is written. */
    {
        /* frame_parity grows this frame to the original 464 bytes, so our $sp IS the original's $sp. */
        const volatile f32 *stale_uv;
        s32 k;
        stale_uv = (__typeof__(stale_uv))((u8 *)__builtin_stack_address() + 0x70);
        for (k = 0; k < 8; k++) {
            local_uv[k] = stale_uv[k];
        }
    }

    gs_ot_select_layer(*(s32 *)(g_scene_mgr + 0x2344) - 1);

    if (f16 == 1.0f) {
        gs_ot_set_mode(1, 0.0f);
    } else {
        gs_ot_set_mode(2, 0.0f);
    }

    obj = g_render_state;
    *(u64 *)(obj + 0x280) = 0x44;
    *(u64 *)(obj + 0x330) |= 0x40000;
    *(u64 *)(obj + 0x280 + 0xc0) = 0x44;
    *(u64 *)(obj + 0x280 + 0xc0 + 0xb0) |= 0x40000;
    *(u64 *)(obj + 0x590) = 0x58;
    *(u8 *)(obj + 0x5a0) = (*(u8 *)(obj + 0x5a0) & (u8)~1) | 0;
    *(u64 *)(obj + 0x600) |= 0x20000;

    val320 = ((u64)(s32)(f32)-64.0f) << 32;
    if (s0 < 10) {
        val320 |= 0x60;
    }
    *(u64 *)(obj + 0x320) = val320;
    *(u64 *)(obj + 0x330) |= 0x4000;
    *(u64 *)(obj + 0x280 + 0xc0 + 0xa0) = val320;
    *(u64 *)(obj + 0x280 + 0xc0 + 0xb0) |= 0x4000;

    elem_type = D_001E1440[s0 * 36];
    if (elem_type == 3) {
        s32 *base_data;
        u8 *sub_entry;
        u8 *sub_target;
        s32 idx;
        u8 flags47;
        u64 flag_a, flag_b;

        *(u8 *)(obj + 0x5b0) = 0x80;
        *(u8 *)(obj + 0x5b4) = 0x40;
        *(u8 *)(obj + 0x5b1) = (*(u8 *)(obj + 0x5b1) & (u8)~0x80) | 0x80;
        *(u64 *)(obj + 0x600) |= 0x80000;

        base_data = (s32 *)D_001E1460[s0 * 9];
        idx = tex_bank_find_by_id((s32)base_data, D_001E145C[s0 * 9]);
        sub_entry = (u8 *)base_data[3] + idx * 72;
        sub_target = (u8 *)base_data[4] + ((s32)*(s8 *)(sub_entry + 0x44) * 3) * 4;

        packed_mode = (u64)*(u16 *)(sub_entry + 8) |
                      ((u64)*(s16 *)(sub_entry + 10) << 14) |
                      ((u64)*(s8 *)(sub_entry + 0x30) << 20) |
                      ((u64)*(s8 *)(sub_entry + 0x42) << 26) |
                      ((u64)*(s8 *)(sub_entry + 0x43) << 30) |
                      ((u64)4 << 32) |
                      ((u64)*(s16 *)(sub_target + 6) << 37) |
                      ((u64)*(s16 *)(sub_target + 10) << 51) |
                      ((u64)0x2000 << 48);

        flags47 = *(u8 *)(sub_entry + 0x47);
        flag_b = (flags47 & 2) ? 1 : 0;
        flag_a = (flags47 & 1) ? 1 : 0;
        packed_flags = ((u64)(s32)flag_a) | (((u64)(s32)flag_b) << 2);

        packed_cfg = (u64)*(s16 *)(sub_entry + 0x14) |
                     ((u64)*(s16 *)(sub_entry + 0x16) << 14) |
                     ((u64)*(s16 *)(sub_entry + 0x20) << 20) |
                     ((u64)*(s16 *)(sub_entry + 0x22) << 34) |
                     ((u64)*(s16 *)(sub_entry + 0x2c) << 40) |
                     ((u64)*(s16 *)(sub_entry + 0x2e) << 54);

        *(u64 *)(obj + 0x310) = packed_mode;
        *(u64 *)(obj + 0x2f0) = packed_flags;
        *(u64 *)(obj + 0x300) = packed_cfg;
        *(u32 *)(obj + 0x338) = 1;
        *(u64 *)(obj + 0x330) |= 0x10000;

        *(u64 *)(obj + 0x280 + 0xc0 + 0x90) = packed_mode;
        *(u64 *)(obj + 0x280 + 0xc0 + 0x70) = packed_flags;
        *(u64 *)(obj + 0x280 + 0xc0 + 0x80) = packed_cfg;
        *(u32 *)(obj + 0x280 + 0xc0 + 0xb8) = 1;
        *(u64 *)(obj + 0x280 + 0xc0 + 0xb0) |= 0x10000;

        local_uv[0] = 0.0f;
        local_uv[1] = 0.0f;
        local_uv[4] = D_001E1454[s0 * 9];
        local_uv[5] = D_001E1458[s0 * 9];
    } else if (elem_type == 2) {
        s32 *src = (s32 *)D_001E1460[s0 * 9];
        u64 val = ((u64)0x80000004ULL << 32) |
                  (u64)src[0] |
                  ((u64)src[4] << 14) |
                  ((u64)src[1] << 20) |
                  ((u64)src[5] << 26) |
                  ((u64)src[6] << 30);

        *(u64 *)(obj + 0x310) = val;
        *(u64 *)(obj + 0x2f0) = 5;
        *(u32 *)(obj + 0x338) = 2;
        *(u64 *)(obj + 0x330) |= 0x10000;

        *(u64 *)(obj + 0x280 + 0xc0 + 0x90) = val;
        *(u64 *)(obj + 0x280 + 0xc0 + 0x70) = 5;
        *(u32 *)(obj + 0x280 + 0xc0 + 0xb8) = 2;
        *(u64 *)(obj + 0x280 + 0xc0 + 0xb0) |= 0x10000;

        local_uv[0] = 0.0f;
        local_uv[1] = 0.0f;
        local_uv[4] = D_001E1454[s0 * 9];
        local_uv[5] = D_001E1458[s0 * 9];
    } else if (elem_type == 1) {
        s32 *src = (s32 *)D_001E1460[s0 * 9];
        u64 val = ((u64)0x80000004ULL << 32) |
                  (u64)src[0] |
                  ((u64)src[4] << 14) |
                  ((u64)src[1] << 20) |
                  ((u64)src[5] << 26) |
                  ((u64)src[6] << 30);

        *(u64 *)(obj + 0x310) = val;
        *(u64 *)(obj + 0x2f0) = 5;
        *(u32 *)(obj + 0x338) = 2;
        *(u64 *)(obj + 0x330) |= 0x10000;

        *(u64 *)(obj + 0x280 + 0xc0 + 0x90) = val;
        *(u64 *)(obj + 0x280 + 0xc0 + 0x70) = 5;
        *(u32 *)(obj + 0x280 + 0xc0 + 0xb8) = 2;
        *(u64 *)(obj + 0x280 + 0xc0 + 0xb0) |= 0x10000;

        local_uv[0] = 0.0f;
        local_uv[1] = 0.0f;
        local_uv[2] = 0.0f;
        local_uv[3] = 1.0f;
        local_uv[4] = ((f32 *)src)[7];
        local_uv[5] = ((f32 *)src)[8];
        local_uv[6] = 0.0f;
        local_uv[7] = 1.0f;
    }

    render_flush_dirty_state();

    if (*(s32 *)(obj + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(obj + 0x574), *(s32 *)((u8 *)(obj) + 0x608));
        *(s32 *)(obj + 0x610) += *(s32 *)(obj + 0x608);
        *(s32 *)(obj + 0x574) = *(s32 *)(obj + 0x570) +
                                *(s32 *)(obj + 0x614) * 160000 +
                                *(s32 *)(obj + 0x610) * 16;
        *(s32 *)(obj + 0x608) = 0;
    }

    f12 += 0.5f;
    f13 += 0.5f;
    f14 += 0.5f;
    f15 += 0.5f;

    local_coords[0] = f12;
    local_coords[1] = f13;
    local_coords[2] = 1.0f;
    local_coords[3] = 1.0f;
    local_coords[4] = f14;
    local_coords[5] = f15;
    local_coords[6] = 1.0f;
    local_coords[7] = 1.0f;

    f_alpha = 1.0f - f16;
    local_coords[2] = f_alpha;
    local_coords[6] = f_alpha;

    *(s32 *)(g_prim_ctx + 0x90) = 0;
    *(f32 *)(g_prim_ctx + 0xb4) = g_ui_scale_x * 0.5f * 0.00390625f;
    *(f32 *)(g_prim_ctx + 0xb8) = g_ui_scale_y * 0.0022296545f;
    prim_update_matrices();

    vtx[0][0] = local_coords[0];
    vtx[0][1] = local_coords[1];
    vtx[0][2] = f_alpha;
    vtx[0][3] = local_coords[3];

    vtx[1][0] = local_coords[4];
    vtx[1][1] = local_coords[1];
    vtx[1][2] = f_alpha;
    vtx[1][3] = 1.0f;

    vtx[2][0] = local_coords[4];
    vtx[2][1] = local_coords[5];
    vtx[2][2] = f_alpha;
    vtx[2][3] = local_coords[7];

    vtx[3][0] = local_coords[4];
    vtx[3][1] = local_coords[5];
    vtx[3][2] = f_alpha;
    vtx[3][3] = local_coords[7];

    vtx[4][0] = local_coords[0];
    vtx[4][1] = local_coords[5];
    vtx[4][2] = f_alpha;
    vtx[4][3] = 1.0f;

    vtx[5][0] = local_coords[0];
    vtx[5][1] = local_coords[1];
    vtx[5][2] = f_alpha;
    vtx[5][3] = local_coords[3];

    uv[0][0] = local_uv[0];
    uv[0][1] = local_uv[1];
    uv[1][0] = local_uv[4];
    uv[1][1] = local_uv[1];
    uv[2][0] = local_uv[4];
    uv[2][1] = local_uv[5];
    uv[3][0] = local_uv[4];
    uv[3][1] = local_uv[5];
    uv[4][0] = local_uv[0];
    uv[4][1] = local_uv[5];
    uv[5][0] = local_uv[0];
    uv[5][1] = local_uv[1];

    col[0][0] = 0.5f; col[0][1] = 0.5f; col[0][2] = 0.5f; col[0][3] = D_001ECE00 * 0.5f * D_001ECDF8;
    col[1][0] = 0.5f; col[1][1] = 0.5f; col[1][2] = 0.5f; col[1][3] = D_001ECE04 * 0.5f * D_001ECDF8;
    col[2][0] = 0.5f; col[2][1] = 0.5f; col[2][2] = 0.5f; col[2][3] = D_001ECE08 * 0.5f * D_001ECDF8;
    col[3][0] = 0.5f; col[3][1] = 0.5f; col[3][2] = 0.5f; col[3][3] = D_001ECE08 * 0.5f * D_001ECDF8;
    col[4][0] = 0.5f; col[4][1] = 0.5f; col[4][2] = 0.5f; col[4][3] = D_001ECE0C * 0.5f * D_001ECDF8;
    col[5][0] = 0.5f; col[5][1] = 0.5f; col[5][2] = 0.5f; col[5][3] = D_001ECE00 * 0.5f * D_001ECDF8;

    prim_draw(3, vtx, col, uv, 6);

    *(f32 *)(g_prim_ctx + 0xb4) = 1.0f;
    *(f32 *)(g_prim_ctx + 0xb8) = 1.0f;
    prim_update_matrices();
}
