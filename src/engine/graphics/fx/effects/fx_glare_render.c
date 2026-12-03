/* @orig func_001BB8F0 0x001BB8F0 */
#include "ps2types.h"

/*
 * func_001BB8F0
 *
 * Configures rendering / visual state parameters, updates buffer scaling factors
 * across an array of elements based on an input float scale factor and a global lookup table,
 * and invokes drawing / setup subroutines.
 */

extern void fx_glare_step_oscillators(void); /* func_001BB880 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(u8 flag, f32 value); /* func_0012C270 */
extern void prim_set_viewport_from_cam(s32); /* func_001703C0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_draw(s32, void *, void *, s32, s32); /* func_0016FD80 */

#define D_001BB8F0_gp_7b50 ((u8 *)GP32(-0x7B50))
#define D_001BB8F0_gp_6648 ((s32 **)GP32(-0x6648))
#define D_001BB8F0_gp_6640 ((s32 *)GP32(-0x6640))
#define D_001BB8F0_gp_45d0 ((u8 *)GP32(-0x45D0))
#define D_001BB8F0_gp_3f60 ((f32 *)(ps2_gp - 0x3F60))

void fx_glare_render(f32 scale, f32 param_f21, f32 param_f20, u128 *param_a3)
{
    u8 *gp_7b50;
    u8 *gp_45d0;
    u8 *t4;
    u8 *t0_ptr;
    f32 scaled_base;
    s32 count;
    s32 i;
    s32 table_idx;

    fx_glare_step_oscillators();
    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    gp_7b50 = D_001BB8F0_gp_7b50;
    t4 = gp_7b50 + 0x340;

    *(u8 *)(gp_7b50 + 0x2a4) = (*(u8 *)(gp_7b50 + 0x2a4) & ~1) | 1;
    *(u64 *)(gp_7b50 + 0x330) |= 0x1000;

    *(u8 *)(t4 + 0x24) = (*(u8 *)(t4 + 0x24) & ~1) | 1;
    *(u64 *)(t4 + 0xb0) |= 0x1000;

    *(u64 *)(gp_7b50 + 0x2c0) = 0x3180b;
    *(u64 *)(gp_7b50 + 0x330) |= 0x2000000;

    *(u64 *)(t4 + 0x40) = 0x3180b;
    *(u64 *)(t4 + 0xb0) |= 0x2000000;

    *(u64 *)(gp_7b50 + 0x590) = 0x48;
    *(u8 *)(gp_7b50 + 0x5a0) &= ~1;
    *(u64 *)(gp_7b50 + 0x600) |= 0x20000;

    *(u64 *)(gp_7b50 + 0x280) = 0x48;
    *(u64 *)(gp_7b50 + 0x330) |= 0x40000;

    *(u64 *)(t4 + 0x00) = 0x48;
    *(u64 *)(t4 + 0xb0) |= 0x40000;

    prim_set_viewport_from_cam(*D_001BB8F0_gp_6648[1]);
    *(s32 *)((u8 *)D_001BB8F0_gp_6640 + 0x90) = 0;
    render_flush_dirty_state();

    if (*(s32 *)(gp_7b50 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_7b50 + 0x574), *(s32 *)((u8 *)(gp_7b50) + 0x608));
        *(s32 *)(gp_7b50 + 0x610) += *(s32 *)(gp_7b50 + 0x608);
        *(s32 *)(gp_7b50 + 0x574) = *(s32 *)(gp_7b50 + 0x570)
                                  + *(s32 *)(gp_7b50 + 0x614) * 160000
                                  + (*(s32 *)(gp_7b50 + 0x610) << 4);
        *(s32 *)(gp_7b50 + 0x608) = 0;
    }

    scaled_base = 0.25f * scale;

    gp_45d0 = D_001BB8F0_gp_45d0;
    *(f32 *)(gp_45d0 + 0x20) = param_f21;
    *(f32 *)(gp_45d0 + 0x24) = param_f20;
    *(f32 *)(gp_45d0 + 0x28) = 1.0f;
    *(f32 *)(gp_45d0 + 0x2c) = 1.0f;

    *(u128 *)(gp_45d0 + 0xca0) = *param_a3;
    *(f32 *)(gp_45d0 + 0xcac) = 1.0f;
    *(f32 *)(gp_45d0 + 0xcac) = scaled_base;

    table_idx = 0;
    count = *(s32 *)(gp_45d0 + 0x1948) - 1;

    for (i = 1; i < count; i++) {
        f32 factor = *(f32 *)((u8 *)D_001BB8F0_gp_3f60 + (table_idx << 3));
        table_idx++;
        *(f32 *)(gp_45d0 + 0xca0 + (i << 4) + 0xc) = scaled_base * factor;
        if (table_idx == 11) {
            table_idx = 0;
        }
    }

    *(f32 *)(gp_45d0 + 0xca0 + (i << 4) + 0xc) = *(f32 *)(gp_45d0 + 0xcbc);

    prim_draw(5, gp_45d0 + 0x20, gp_45d0 + 0xca0, 0, *(s32 *)(gp_45d0 + 0x1948));

    t0_ptr = gp_7b50 + 0x340;
    *(u8 *)(gp_7b50 + 0x2a4) &= ~1;
    *(u64 *)(gp_7b50 + 0x330) |= 0x1000;

    *(u8 *)(t0_ptr + 0x24) &= ~1;
    *(u64 *)(t0_ptr + 0xb0) |= 0x1000;

    *(u64 *)(gp_7b50 + 0x2c0) = 0x5180b;
    *(u64 *)(gp_7b50 + 0x330) |= 0x2000000;

    *(u64 *)(t0_ptr + 0x40) = 0x5180b;
    *(u64 *)(t0_ptr + 0xb0) |= 0x2000000;

    render_flush_dirty_state();

    if (*(s32 *)(gp_7b50 + 0x608) != 0) {
        gs_ot_add_copy(*(s32 *)(gp_7b50 + 0x574), *(s32 *)((u8 *)(gp_7b50) + 0x608));
        *(s32 *)(gp_7b50 + 0x610) += *(s32 *)(gp_7b50 + 0x608);
        *(s32 *)(gp_7b50 + 0x574) = *(s32 *)(gp_7b50 + 0x570)
                                  + *(s32 *)(gp_7b50 + 0x614) * 160000
                                  + (*(s32 *)(gp_7b50 + 0x610) << 4);
        *(s32 *)(gp_7b50 + 0x608) = 0;
    }
}
