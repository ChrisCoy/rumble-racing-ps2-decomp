/* @orig func_0016F010 0x0016F010 */
#include "ps2types.h"

// Forward declarations
extern u8 *render_item_alloc(void); /* func_0012D5B0 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void scene_vis_set_mode(u8 *base, u32 value); /* func_0016F260 */

// Global pointer referenced via $gp (-0x7B50)
extern u8 *g_render_state; /* D_001E9BA0 */

/*
 * func_0016F010:
 * Initializes two 6-element arrays of 32-bit values at offset 0x7D8 of the target struct,
 * generates a secondary object at offset 0x808, adjusts hardware/state registers via D_001E9BA0,
 * temporarily swaps and restores context values around func_0012DF70, and completes setup
 * via func_0016F260.
 */
void scene_vis_init(u8 *target) {
    s32 i;
    u8 *curr;
    u8 *sub_obj;
    u32 saved_610;
    u32 target_7f0;
    u32 saved_574;
    u32 saved_608;
    u32 saved_60c;
    u32 new_608;

    curr = target;
    for (i = 0; i < 2; i++) {
        *(u8 **)(curr + 0x7D8) = render_item_alloc();
        *(u8 **)(curr + 0x7DC) = render_item_alloc();
        *(u8 **)(curr + 0x7E0) = render_item_alloc();
        *(u8 **)(curr + 0x7E4) = render_item_alloc();
        *(u8 **)(curr + 0x7E8) = render_item_alloc();
        *(u8 **)(curr + 0x7EC) = render_item_alloc();
        curr += 0x18;
    }

    *(u8 **)(target + 0x808) = render_item_alloc();

    *(u64 *)(g_render_state + 0x600) = 0;
    *(u64 *)(g_render_state + 0x330) = 0;
    *(u64 *)(g_render_state + 0x3F0) = 0;

    *(u8 *)(g_render_state + 0x2A4) = (*(u8 *)(g_render_state + 0x2A4) & ~1) | 0;   /* asm: andi a1,$zero,1 -> bit cleared */
    *(u64 *)(g_render_state + 0x330) |= 0x1000;

    *(u8 *)(g_render_state + 0x364) = (*(u8 *)(g_render_state + 0x364) & ~1) | 0;   /* asm: andi a1,$zero,1 -> bit cleared */
    *(u64 *)(g_render_state + 0x3F0) |= 0x1000;

    sub_obj = *(u8 **)(target + 0x808);
    *(u32 *)(sub_obj + 0x7F0) = 0;

    saved_610 = *(u32 *)(g_render_state + 0x610);
    target_7f0 = *(u32 *)(sub_obj + 0x7F0);
    saved_574 = *(u32 *)(g_render_state + 0x574);
    saved_608 = *(u32 *)(g_render_state + 0x608);
    saved_60c = *(u32 *)(g_render_state + 0x60c);

    *(u32 *)(g_render_state + 0x610) = 0;
    *(u8 **)(g_render_state + 0x574) = sub_obj;
    *(u32 *)(g_render_state + 0x608) = target_7f0;
    *(u32 *)(g_render_state + 0x60C) = 0x7F;

    render_flush_dirty_state();

    new_608 = *(u32 *)(g_render_state + 0x608);
    *(u32 *)(g_render_state + 0x610) = saved_610;
    *(u32 *)(g_render_state + 0x574) = saved_574;
    *(u32 *)(g_render_state + 0x608) = saved_608;
    *(u32 *)(g_render_state + 0x60C) = saved_60c;

    *(u32 *)(sub_obj + 0x7F0) = new_608;

    scene_vis_set_mode(target, 0);
}
