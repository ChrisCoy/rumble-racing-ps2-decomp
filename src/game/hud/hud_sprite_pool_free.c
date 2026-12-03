#include "ps2types.h"

extern void heap_free(u32 ptr); /* func_00121230 */

/* Frees the HUD sprite pool's backing buffer and clears its slot. */
void hud_sprite_pool_free(u32 *buffer_slot)
{
    heap_free(*buffer_slot);
    *buffer_slot = 0;
}
