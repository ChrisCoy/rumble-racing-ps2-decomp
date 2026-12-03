/* @orig func_001AEE10 0x001AEE10 */
#include "ps2types.h"

/* Forward declaration / target defined first */
void gfx_draw_quad_textured(f32 a0_f12, f32 a1_f13, f32 a2_f14, f32 a3_f15, f32 t0_f16, f32 t1_f17, f32 t2_f18, s32 arg7_s1, s32 arg8_s0);

/* External functions */
extern u32 tex_bank_get(s32 index);
extern s32 tex_bank_find_by_id(void *ctx, u16 packed_coords);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_draw(s32 type, void *p1, void *p2, void *p3, s32 mode);

/* External globals referenced via gp offsets:
 * -0x7b50($gp) -> D_001BXXXX context struct pointer
 * -0x6640($gp) -> D_001BYYYY pointer
 */
extern u8 *g_render_state; /* -0x7b50($gp) */
extern u8 *g_prim_ctx; /* -0x6640($gp) */

/*
 * func_001AEE10:
 * Configures graphic context state buffers, calculates bitfield descriptors from
 * tile data fetched at grid coordinates (arg7, arg8), updates DMA/FIFO pointers,
 * and sets up vertex / texture / color arrays on the stack before calling func_0016FD80.
 */
void gfx_draw_quad_textured(f32 a0_f12, f32 a1_f13, f32 a2_f14, f32 a3_f15, f32 t0_f16, f32 t1_f17, f32 t2_f18, s32 arg7_s1, s32 arg8_s0)
{
    u8 *gp7b50;
    u8 *gp6640;
    void *ctx;
    u16 coord_bits;
    s32 tile_idx;
    u8 *tile;
    u8 *tile_attr;
    u64 desc1, desc2, flags;
    s16 s1, s2, s3, s4, s5, s6;
    u8 bit_flags;
    f32 verts[8];
    f32 tex_coords[8];
    f32 colors[8];

    gp7b50 = *(u8 **)&g_render_state;

    *(u64 *)(gp7b50 + 0x280) = 0x44;
    *(u64 *)(gp7b50 + 0x330) |= 0x40000;
    *(u64 *)(gp7b50 + 0x340) = 0x44;
    *(u64 *)(gp7b50 + 0x3f0) |= 0x40000;

    *(u64 *)(gp7b50 + 0x590) = 0x50;
    *(u8 *)(gp7b50 + 0x5a0) &= (u8)~1;
    *(u64 *)(gp7b50 + 0x600) |= 0x20000;

    /* (u64)(s32)(f32)-256.0f | 0x6c -> 0xffffffc00000006c */
    *(u64 *)(gp7b50 + 0x320) = 0xffffffc00000006cULL;
    *(u64 *)(gp7b50 + 0x330) |= 0x4000;

    ctx = (void *)tex_bank_get(0);

    coord_bits = (u16)((((arg7_s1 + 0x500) >> 4) & 0x3ff) << 6);
    coord_bits = (coord_bits & 0xffc0) | (u16)(((arg8_s0 + 0x300) >> 4) & 0x3f);

    tile_idx = tex_bank_find_by_id(ctx, coord_bits);
    tile = (u8 *)(*(s32 *)((u8 *)ctx + 0xc) + tile_idx * 72);

    tile_attr = (u8 *)(*(s32 *)((u8 *)ctx + 0x10) + *(s8 *)(tile + 0x44) * 12);

    desc1 = (u64)*(u16 *)(tile + 8)
          | ((u64)*(s16 *)(tile + 10) << 14)
          | ((u64)*(s8 *)(tile + 0x30) << 20)
          | ((u64)*(s8 *)(tile + 0x42) << 26)
          | ((u64)*(s8 *)(tile + 0x43) << 30)
          | 0x400000000ULL
          | ((u64)*(s16 *)(tile_attr + 6) << 37)
          | ((u64)*(s16 *)(tile_attr + 10) << 51)
          | 0x2000000000000000ULL;

    bit_flags = *(u8 *)(tile + 0x47);
    flags = (u64)((bit_flags & 1) ? 1 : 0) | ((u64)((bit_flags & 2) ? 1 : 0) << 2);

    s5 = *(s16 *)(tile + 0x14);
    s1 = *(s16 *)(tile + 0x16);
    s2 = *(s16 *)(tile + 0x20);
    s3 = *(s16 *)(tile + 0x22);
    s4 = *(s16 *)(tile + 0x2c);
    s6 = *(s16 *)(tile + 0x2e);

    desc2 = (u64)(u16)s5
          | ((u64)(u16)s1 << 14)
          | ((u64)(u16)s2 << 20)
          | ((u64)(u16)s3 << 34)
          | ((u64)(u16)s4 << 40)
          | ((u64)(u16)s6 << 54);

    *(u64 *)(gp7b50 + 0x310) = desc1;
    *(u64 *)(gp7b50 + 0x2f0) = flags;
    *(u64 *)(gp7b50 + 0x300) = desc2;
    *(s32 *)(gp7b50 + 0x338) = 1;
    *(u64 *)(gp7b50 + 0x330) |= 0x10000;

    *(u64 *)(gp7b50 + 0x3d0) = desc1;
    *(u64 *)(gp7b50 + 0x3b0) = flags;
    *(u64 *)(gp7b50 + 0x3c0) = desc2;
    *(s32 *)(gp7b50 + 0x3f8) = 1;
    *(u64 *)(gp7b50 + 0x3f0) |= 0x10000;

    render_flush_dirty_state();

    gp7b50 = *(u8 **)&g_render_state;
    if (*(s32 *)(gp7b50 + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp7b50 + 0x574), *(s32 *)((u8 *)(gp7b50) + 0x608));
        *(s32 *)(gp7b50 + 0x610) += *(s32 *)(gp7b50 + 0x608);
        *(s32 *)(gp7b50 + 0x574) = *(s32 *)(gp7b50 + 0x570)
                                 + *(s32 *)(gp7b50 + 0x614) * 160000
                                 + (*(s32 *)(gp7b50 + 0x610) << 4);
        *(s32 *)(gp7b50 + 0x608) = 0;
    }

    gp6640 = *(u8 **)&g_prim_ctx;
    *(s32 *)(gp6640 + 0x90) = 0;

    if (a3_f15 == 0.0f) {
        verts[0] = a1_f13 * 0.0019569471f;
        verts[1] = a2_f14 * 0.0022371365f;
        *(s32 *)&verts[2] = 0x3f800000;
        *(s32 *)&verts[3] = 0x3f800000;
        verts[4] = (a1_f13 + t1_f17) * 0.0019569471f;
        verts[5] = (a2_f14 + t2_f18) * 0.0022371365f;
        *(s32 *)&verts[6] = 0x3f800000;
        *(s32 *)&verts[7] = 0x3f800000;
    } else {
        verts[0] = a1_f13 * 0.0019569471f;
        verts[1] = a2_f14 * 0.0022371365f;
        *(s32 *)&verts[2] = 0x3f800000;
        *(s32 *)&verts[3] = 0x3f800000;
        verts[4] = (a1_f13 + a3_f15) * 0.0019569471f;
        verts[5] = (a2_f14 + t0_f16) * 0.0022371365f;
        *(s32 *)&verts[6] = 0x3f800000;
        *(s32 *)&verts[7] = 0x3f800000;
    }

    tex_coords[0] = 0.0f;
    tex_coords[1] = 0.0f;
    *(s32 *)&tex_coords[2] = 0;
    *(s32 *)&tex_coords[3] = 0x3f800000;
    if (a3_f15 == 0.0f) {
        tex_coords[4] = 1.0f;
        tex_coords[5] = 1.0f;
    } else {
        tex_coords[4] = t1_f17;
        tex_coords[5] = t2_f18;
    }
    *(s32 *)&tex_coords[6] = 0;
    *(s32 *)&tex_coords[7] = 0x3f800000;

    colors[0] = 0.5f;
    colors[1] = 0.5f;
    colors[2] = 0.5f;
    colors[3] = 0.5f * a0_f12;
    colors[4] = 0.5f;
    colors[5] = 0.5f;
    colors[6] = 0.5f;
    colors[7] = 0.5f * a0_f12;

    prim_draw(6, verts, colors, tex_coords, 2);
}
