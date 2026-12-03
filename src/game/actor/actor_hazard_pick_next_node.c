/* @orig func_00181980 0x00181980 */
#include "ps2types.h"

/**
 * Picks the next valid cnet node index from the two candidate slots (+0x10)
 * of node `index` in `cnet`, preferring a node without flags 0x01/0x04/0x20/0x80.
 * Returns -1 if out of bounds or no valid candidate exists.
 *
 * @orig func_00181980
 */
s16 actor_hazard_pick_next_node(void *cnet, s32 index)
{
    u8 *entry;
    s32 fallback;
    s32 i;
    u16 flags;
    s16 *cand;

    if (index < 0 || index >= *(s16 *)((u8 *)cnet + 2)) {
        return -1;
    }
    entry = (u8 *)cnet + index * 32 + 4;
    fallback = -1;
    cand = (s16 *)(entry + 0x10);
    for (i = 0; i < 2; i++, cand++) {
        if (*cand >= 0) {
            flags = *(u16 *)(entry + 0x14);
            fallback = i;
            if (!(flags & 0x4) && !(flags & 0x80) && !(flags & 0x1) && !(flags & 0x20)) {
                return *(s16 *)(entry + 0x10 + i * 2);
            }
        }
    }
    if (fallback >= 0) {
        return *(s16 *)(entry + 0x10 + fallback * 2);
    }
    return -1;
}
