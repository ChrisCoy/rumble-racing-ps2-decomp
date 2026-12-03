/* @orig func_00164590 0x00164590 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void gs_ot_select_layer(s32);
extern void gs_ot_set_mode(s32, f32);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);

/*
 * Global pointer reference (at -0x7b50($gp), DAT_001e9ba0)
 */
extern u8 *g_render_state;

/*
 * Structure describing the state referenced by param_1 ($s0)
 */
struct Context {
    u8 pad[0x5b4];
    s32 field_5b4;
    f32 field_5b8;
};

/*
 * func_00164590:
 * Configures graphics/hardware registers and updates frame/display buffer offsets
 * using parameters from the input context structure.
 */
void gfx_begin_world_pass(struct Context *ctx) {
    u8 *base;
    u64 val;
    s32 count;
    s32 index;
    s32 base_addr;
    s32 total_count;

    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    base = g_render_state;

    /* Write 0x5180a to 0x2c0 and set bit 0x2000000 at 0x330 */
    *(u64 *)(base + 0x2c0) = 0x5180a;
    *(u64 *)(base + 0x330) |= 0x2000000ULL;

    /* Write 0x5180a to 0x380 (0x280 + 0xc0 + 0x40) and set bit 0x2000000 at 0x3f0 */
    *(u64 *)(base + 0x380) = 0x5180a;
    *(u64 *)(base + 0x3f0) |= 0x2000000ULL;

    /*
     * Calculate 64-bit packed value:
     * High 32 bits: (s32)(ctx->field_5b8 * 16.0f)
     * Low 32 bits:  (ctx->field_5b4 << 19) | 0xc | 0x160
     */
    val = ((u64)(s64)(s32)(16.0f * ctx->field_5b8) << 32) |
          ((u64)(s64)ctx->field_5b4 << 19) | 0x16c;

    base = g_render_state;
    *(u64 *)(base + 0x320) = val;
    *(u64 *)(base + 0x330) |= 0x4000ULL;

    /*
     * Similar calculation for offset 0x3e0 without the 0xc flag
     */
    val = ((u64)(s64)(s32)(16.0f * ctx->field_5b8) << 32) |
          ((u64)(s64)ctx->field_5b4 << 19) | 0x160;

    base = g_render_state;
    *(u64 *)(base + 0x3e0) = val;
    *(u64 *)(base + 0x3f0) |= 0x4000ULL;

    render_flush_dirty_state();

    base = g_render_state;
    count = *(s32 *)(base + 0x608);
    if (count != 0) {
        gs_ot_add_copy(*(s32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));

        base = g_render_state;
        total_count = *(s32 *)(base + 0x610) + *(s32 *)(base + 0x608);
        *(s32 *)(base + 0x610) = total_count;

        base = g_render_state;
        index = *(s32 *)(base + 0x614);
        base_addr = *(s32 *)(base + 0x570);
        /* index * 160000 is decomposed into shifts and adds by Metrowerks */
        *(s32 *)(base + 0x574) = base_addr + (index * 160000) + (total_count << 4);

        base = g_render_state;
        *(s32 *)(base + 0x608) = 0;
    }

    gs_ot_select_layer(1);
    gs_ot_set_mode(1, 0.0f);

    base = g_render_state;
    *(u64 *)(base + 0x2c0) = 0x5180b;
    *(u64 *)(base + 0x330) |= 0x2000000ULL;
    *(u64 *)(base + 0x380) = 0x5180b;
    *(u64 *)(base + 0x3f0) |= 0x2000000ULL;

    render_flush_dirty_state();

    base = g_render_state;
    count = *(s32 *)(base + 0x608);
    if (count != 0) {
        gs_ot_add_copy(*(s32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));

        base = g_render_state;
        total_count = *(s32 *)(base + 0x610) + *(s32 *)(base + 0x608);
        *(s32 *)(base + 0x610) = total_count;

        base = g_render_state;
        index = *(s32 *)(base + 0x614);
        base_addr = *(s32 *)(base + 0x570);
        *(s32 *)(base + 0x574) = base_addr + (index * 160000) + (total_count << 4);

        base = g_render_state;
        *(s32 *)(base + 0x608) = 0;
    }
}
