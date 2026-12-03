/* @orig func_0012CEB0 0x0012CEB0 */
#include "ps2types.h"
#include "engine/graphics/obf.h"

/**
 * obf_node_set_texturing - switch texturing on (set_flag != 0) or off: sets / clears PRMODE.TME (bit 0x10 of the item's PRMODE word)
 * in every item of the node that has a texture (reference != -1), then does the same for all children. Callers: 001463D0, 001468E0.
 * @orig func_0012CEB0
 */
void obf_node_set_texturing(ObfNode *node, s32 set_flag) {
    s32 i;
    s32 child_index;
    s32 *index_ptr;
    index_ptr = node->item_offsets;
    if (node->header->item_count != 0) {
        for (i = 0; i < (s32)node->header->item_count; i++) {
            /* the item lives at items + offset * 4: records overlap, it is NOT an array of ObfItem */
            ObfItem *item = (ObfItem *)(node->items + *index_ptr * 4);
            if (item->texture_ref != -1) {
                if (set_flag != 0) {
                    item->prmode_lo |= 0x10;   /* PRMODE.TME */
                } else {
                    item->prmode_lo &= ~0x10;
                }
            }
            index_ptr++;
        }
    }
    for (child_index = 0; child_index < (s32)node->header->child_count; child_index++) {
        obf_node_set_texturing(node->children[child_index], set_flag);
    }
}
