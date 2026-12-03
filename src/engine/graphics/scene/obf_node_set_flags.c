/* @orig func_0012CFA0 0x0012CFA0 */
#include "ps2types.h"
#include "engine/graphics/obf.h"

/**
 * obf_node_set_flags - set (enable != 0) or clear the given bit mask in the header flags byte (+0x5F) of a node, then do the
 * same for all its children (last_child, then next_sibling links). Callers: 001705A0, 001CD0F0.
 * @orig func_0012CFA0
 */
void obf_node_set_flags(ObfNode *node, u32 flag, s32 enable) {
    s32 i;
    ObfNode *child;
    if (enable != 0) {
        node->header->flags |= (u8)flag;
    } else {
        node->header->flags &= (u8)~flag;
    }
    child = node->last_child;
    for (i = 0; i < node->header->child_count; i++) {
        obf_node_set_flags(child, flag, enable);
        child = child->next_sibling;
    }
}
