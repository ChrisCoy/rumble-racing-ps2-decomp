#include "ps2types.h"

/*
 * ai_cnet_get_next_node (@orig func_0017D8C0)
 *
 * Returns the first valid (>= 0) outgoing neighbor index of AI waypoint `idx`
 * in the 0x20-byte-stride 'Cnet' node table, or -1 if out of range / dead end.
 */
s16 ai_cnet_get_next_node(u8 *cnet, s32 idx)
{
    u8 *node;
    s32 i;

    if (idx < 0 || idx >= *(s16 *)(cnet + 2)) {
        return -1;
    }

    node = cnet + (idx << 5) + 4;
    for (i = 0; i < 2; i++) {
        s16 next_idx = *(s16 *)(node + 0x10 + (i << 1));
        if (next_idx >= 0) {
            return next_idx;
        }
    }

    return -1;
}
