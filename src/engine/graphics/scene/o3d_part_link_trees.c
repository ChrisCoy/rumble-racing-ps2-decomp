/* @orig func_00169720 0x00169720 */
#include "ps2types.h"
#include "engine/graphics/o3d.h"
#include "engine/graphics/obf.h"

/**
 * o3d_part_link_trees - turn the Obf ids of a 'Gmd ' chunk into node trees.
 * For i = 0..3, trees[i] (+0x10) and trees2[i] (+0x20) hold ids into `obf_table` (the trees o3d_parse_chunks loaded); each is
 * replaced by that tree's root node (entry + 0xC), or 0 when the entry is missing (trees2: an id < 0 also means none, trees
 * does not check the sign). Finally the offset at +0xC becomes the address header + offset + 0x10. Caller: o3d_parse_chunks.
 * @orig func_00169720
 */
void o3d_part_link_trees(u8 *header, s32 unused, u8 **obf_table)
{
    s32 i;
    u8 *cursor = header;
    for (i = 0; i < 4; i++) {
        s32 idx1 = *(s32 *)(cursor + 0x10);
        u8 *entry1 = obf_table[idx1];
        if (entry1 != NULL) {
            *(u32 *)(cursor + 0x10) = *(u32 *)(entry1 + 0xc);
        } else {
            *(u32 *)(cursor + 0x10) = 0;
        }
        s32 idx2 = *(s32 *)(cursor + 0x20);
        u8 *entry2 = NULL;
        if (idx2 >= 0) {
            entry2 = obf_table[idx2];
        }
        if (entry2 != NULL) {
            *(u32 *)(cursor + 0x20) = *(u32 *)(entry2 + 0xc);
        } else {
            *(u32 *)(cursor + 0x20) = 0;
        }
        cursor += 4;
    }
    u32 offset = *(u32 *)(header + 0xc);
    if (offset != 0) {
        *(u32 *)(header + 0xc) = (u32)(header + offset + 0x10);
    }
}
