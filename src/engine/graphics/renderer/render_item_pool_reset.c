/* @orig func_0012D560 0x0012D560 */
#include "ps2types.h"
#include "engine/graphics/render.h"

extern RenderState *g_render_state; /* D_001E9BA0 */

/* The item pool is 200 slots of 0x800 bytes; word +0x7F0 of a slot is -1 while the slot is free and 0 once taken. */
#define RENDER_ITEM_SLOT_BYTES 0x800
#define RENDER_ITEM_SLOTS      200
#define RENDER_ITEM_MARK       0x7f0

/**
 * render_item_pool_reset - empty the item pool: item_index = item_count = 0 and every one of the 200 slots marked free
 * (-1 at +0x7F0; the loop clears two slots per pass, 0x1000 bytes). Called by render_init.
 * @orig func_0012D560
 */
void render_item_pool_reset(void) {
    s32 i;
    u8 *ptr;
    g_render_state->item_index = 0;
    g_render_state->item_count = 0;
    ptr = g_render_state->item_pool;
    for (i = 0; i < RENDER_ITEM_SLOTS; i += 2) {
        *(s32 *)(ptr + RENDER_ITEM_MARK) = -1;
        *(s32 *)(ptr + RENDER_ITEM_MARK + RENDER_ITEM_SLOT_BYTES) = -1;
        ptr += 2 * RENDER_ITEM_SLOT_BYTES;
    }
}
