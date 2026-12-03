#include "ps2types.h"

struct CnetNode {
    u16 unk0;
    s16 count;          /* 0x02: total node count (on header/node[0]) */
    f32 sort_key;       /* 0x04 */
    u8 pad8[0x14];
    u16 sorted_index;   /* 0x1C */
    u8 pad1e[2];
};

extern void *heap_alloc(s32 size, s32 align, s32 flags); /* func_00120E60 */

/*
 * ai_cnet_sort_nodes (@orig func_0017DF60)
 *
 * Builds an index permutation of the 'Cnet' waypoint nodes sorted ascending
 * by `sort_key` (+0x04) and writes each rank into `sorted_index` (+0x1C).
 */
void ai_cnet_sort_nodes(struct CnetNode *nodes)
{
    s32 count = nodes->count;
    u16 *indices = (u16 *)heap_alloc((s32)nodes->count << 1, 1, 0x10);
    s32 i;
    s32 j;

    for (i = 0; i < (s32)nodes->count; i++) {
        indices[i] = (u16)i;
    }

    for (i = 0; i < (s32)nodes->count - 1; i++) {
        for (j = i + 1; j < (s32)nodes->count; j++) {
            u16 idx_i = indices[i];
            u16 idx_j = indices[j];
            if (nodes[idx_i].sort_key > nodes[idx_j].sort_key) {
                indices[i] = idx_j;
                indices[j] = idx_i;
            }
        }
    }

    for (i = 0; i < (s32)nodes->count; i++) {
        nodes[i].sorted_index = indices[i];
    }
}
