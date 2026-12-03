/* @orig func_00160180 0x00160180 */
#include "ps2types.h"

extern void gs_ot_select_layer(s32 layer);
extern void gs_ot_set_mode(u32 mode, f32 depth);
extern void gs_ot_add_copy(u32 src, s32 qwc);
extern void render_flush_dirty_state(void);

extern s32 D_001F1EB8;   /* environment animation tick accumulator ($gp+0x7C8) */
extern u8 *g_render_state;

/* Advances the track environment UV/wave phase and flushes the updated VU1 constant to OT layer 0. */
void track_update_env_phase(s32 dt_ticks)
{
    u8 *rs;
    s32 qwc;
    s32 row;
    s32 buf_base;
    s32 new_col;

    gs_ot_select_layer(0);
    gs_ot_set_mode(1, 0.0f);

    D_001F1EB8 += dt_ticks;

    rs = g_render_state;
    *(f32 *)(rs + 0x500) = (f32)(D_001F1EB8 % 1200000) / 1200000.0f;
    *(u64 *)(rs + 0x600) |= 0x200000000ULL;

    render_flush_dirty_state();

    qwc = *(s32 *)(rs + 0x608);
    if (qwc != 0) {
        gs_ot_add_copy(*(u32 *)(rs + 0x574), *(s32 *)((u8 *)(rs) + 0x608));
        new_col = *(s32 *)(rs + 0x610) + qwc;
        *(s32 *)(rs + 0x610) = new_col;
        row = *(s32 *)(rs + 0x614);
        buf_base = *(s32 *)(rs + 0x570);
        *(s32 *)(rs + 0x574) = buf_base + (row * 160000) + (new_col * 16);
        *(s32 *)(rs + 0x608) = 0;
    }
}
