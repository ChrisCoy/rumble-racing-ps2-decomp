#include "ps2types.h"

struct CnetNodeFlags {
    u8 pad[0x18];
    u16 flags;
    u8 pad2[0x6];
};

extern s32 D_001F28F0;                       /* loaded Cnet table count */
extern struct CnetNodeFlags *D_001F2870[];   /* loaded Cnet tables */

/*
 * ai_cnet_set_node_blocked (@orig func_0017BCC0)
 *
 * Sets (blocked == 1) or clears (blocked == 0) bit 0 of the flags word (+0x18)
 * on waypoint `node_idx` in AI Cnet table `table_idx`.
 */
void ai_cnet_set_node_blocked(s32 table_idx, s32 blocked, s32 node_idx)
{
    struct CnetNodeFlags *node;

    if (blocked < 0) {
        return;
    }
    if (blocked >= 0x100) {
        return;
    }
    if (table_idx < 0) {
        return;
    }
    if (table_idx >= D_001F28F0) {
        return;
    }

    node = &D_001F2870[table_idx][node_idx];
    if (blocked == 1) {
        node->flags |= 1;
    } else if (blocked == 0) {
        node->flags &= (u16)~1;
    }
}
