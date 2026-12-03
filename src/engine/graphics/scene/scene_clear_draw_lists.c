/* @orig func_0016B120 0x0016B120 */
#include "ps2types.h"

extern void scene_clear_draw_lists_from(s32 index, s32 offset); /* func_0016B140 */

/* Clears the visible-actor and draw-object counts on every active viewport. */
void scene_clear_draw_lists(void)
{
    scene_clear_draw_lists_from(0, 0);
}
