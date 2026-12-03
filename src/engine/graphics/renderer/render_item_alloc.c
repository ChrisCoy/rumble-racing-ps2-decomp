/* @orig func_0012D5B0 0x0012D5B0 */
#include "ps2types.h"
#include "engine/graphics/render.h"

extern RenderState *g_render_state; /* D_001E9BA0 */

#define RENDER_ITEM_MARK 0x7f0 /* free marker word inside a 0x800-byte slot: -1 free, 0 taken */

/**
 * render_item_alloc - take the next free slot of the renderer's item pool and return its address.
 * Scans from slot item_index (0x800 bytes each), advancing item_index past every taken slot, marks the found slot
 * taken (0 at +0x7F0) and counts it in item_count. There is no end check: with all 200 slots taken it runs off the
 * pool. 4 callers (0015FDF0, 001695E0, 0016F010, 001B6990). render_item_pool_reset frees them all.
 * @orig func_0012D5B0
 */
u8 *render_item_alloc(void)
{
    RenderState *state = g_render_state;
    u8 *entry = state->item_pool + ((u32)state->item_index << 11);
    while (*(s32 *)(entry + RENDER_ITEM_MARK) != -1) {
        state = g_render_state;
        entry += 0x800;
        state->item_index++;
    }
    *(s32 *)(entry + RENDER_ITEM_MARK) = 0;
    g_render_state->item_count++;
    return entry;
}
