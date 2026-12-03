/* @orig func_0017C090 0x0017C090 */
#include "ps2types.h"

extern f32 track_query_ground(u16 **last_poly, f32 *pos, f32 *out_normal); /* func_00162670 */
extern s32 ai_cnet_find_nearest_node(void *cnet, u32 pos); /* func_0017DA60 */

extern void *D_001F2740;

/**
 * Queries track ground height at `pos` via track_query_ground. If no ground
 * polygon is hit (-65536.0f), falls back to the Y height (+0x08) of the nearest
 * AI cnet node in D_001F2740, or 0.0f if unavailable.
 *
 * @orig func_0017C090
 */
f32 ai_query_ground_height(u32 last_poly, u32 pos)
{
    f32 height;

    height = track_query_ground((u16 **)last_poly, (f32 *)pos, 0);
    if (height == -65536.0f) {
        height = 0.0f;
        if (D_001F2740 != NULL) {
            s32 index = ai_cnet_find_nearest_node(D_001F2740, pos);
            if (index >= 0) {
                u8 *base = (u8 *)D_001F2740;
                height = *(f32 *)(base + index * 0x20 + 8);
            }
        }
    }
    return height;
}
