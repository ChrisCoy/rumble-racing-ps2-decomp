/* @orig func_001CE570 0x001CE570 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);

/*
 * Global context pointer at DAT_001e9ba0 (-0x7b50($gp))
 */
extern u8 *g_render_state;

/*
 * func_001CE570
 *
 * Updates status/flag fields in the global structure, calls func_0012DF70,
 * and if an offset/delta at +0x608 is non-zero, calls func_0012C340 with
 * the current pointer/index at +0x574, updates the accumulated index at +0x610,
 * recalculates +0x574 based on +0x570, +0x614 (* 160000), and +0x610 (* 16),
 * and resets +0x608 to 0.
 */
void shadow_flush_render_state(void) {
    u8 *ctx = g_render_state;

    *(u8 *)(ctx + 0x2a4) &= ~1;
    *(u64 *)(ctx + 0x330) |= 0x1000;
    *(u8 *)(ctx + 0x364) &= ~1;
    *(u64 *)(ctx + 0x3f0) |= 0x1000;

    render_flush_dirty_state();

    ctx = g_render_state;
    s32 delta = *(s32 *)(ctx + 0x608);
    if (delta != 0) {
        gs_ot_add_copy(*(u32 *)(ctx + 0x574), *(s32 *)((u8 *)(ctx) + 0x608));

        ctx = g_render_state;
        s32 count = *(s32 *)(ctx + 0x610) + *(s32 *)(ctx + 0x608);
        *(s32 *)(ctx + 0x610) = count;

        ctx = g_render_state;
        s32 a2 = *(s32 *)(ctx + 0x614);
        s32 v1 = *(s32 *)(ctx + 0x610);
        s32 base = *(s32 *)(ctx + 0x570);

        /*
         * a1 = (a2 << 5) - a2 = 31 * a2
         * a1 = a1 << 2 = 124 * a2
         * a2 = a1 + a2 = 125 * a2
         * a1 = a2 << 2 = 500 * a2
         * a1 = a2 + a1 = 625 * a2
         * a1 = a1 << 8 = 160000 * a2
         */
        *(s32 *)(ctx + 0x574) = base + (a2 * 160000) + (v1 << 4);

        ctx = g_render_state;
        *(s32 *)(ctx + 0x608) = 0;
    }
}
