#include "ps2types.h"

extern void render_flush_dirty_state(void);   /* func_0012DF70 */
extern void gs_ot_add_copy(u32 addr, s32 qwc); /* func_0012C340 */

/* Render state pointer (-0x7b50($gp), D_001E9BA0). */
extern u8 *g_render_state;

/*
 * decal_render_flush (@orig func_001CF540)
 *
 * Restores GS Z-buffer/alpha flag bits on both contexts, flushes dirty render
 * state, and commits any queued DMA packet qwords to the GS ordering table.
 */
void decal_render_flush(void)
{
    u8 *rs = g_render_state;

    *(u8 *)(rs + 0x2a4) &= ~1;
    *(u64 *)(rs + 0x330) |= 0x1000;
    *(u8 *)(rs + 0x364) &= ~1;
    *(u64 *)(rs + 0x3f0) |= 0x1000;

    render_flush_dirty_state();

    rs = g_render_state;
    s32 qwc = *(s32 *)(rs + 0x608);
    if (qwc != 0) {
        gs_ot_add_copy(*(u32 *)(rs + 0x574), *(s32 *)((u8 *)(rs) + 0x608));

        rs = g_render_state;
        s32 total = *(s32 *)(rs + 0x610) + *(s32 *)(rs + 0x608);
        *(s32 *)(rs + 0x610) = total;

        rs = g_render_state;
        s32 frame = *(s32 *)(rs + 0x614);
        s32 base = *(s32 *)(rs + 0x570);
        *(s32 *)(rs + 0x574) = base + frame * 160000 + total * 16;

        rs = g_render_state;
        *(s32 *)(rs + 0x608) = 0;
    }
}
