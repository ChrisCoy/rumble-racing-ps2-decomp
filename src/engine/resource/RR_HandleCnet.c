/* @orig func_0017E080 0x0017E080 */
#include "ps2types.h"
#include "engine/resource/res.h"

typedef struct CnetEntry {
    u8 pad_00[4];
    f32 value;
    u8 pad_08[24];
} CnetEntry;

typedef struct CnetHeader {
    u8 pad_00[2];
    s16 count;
    CnetEntry entries[];
} CnetHeader;

/* Pointer-typed view of ResNode.data keeps GCC's original register allocation ($18/$19). */
typedef struct CnetResNode {
    CnetHeader *data;         /* 0x00 ResNode.data */
    u32 data2;                /* 0x04 ResNode.data2 */
    void (*handler)(void *);  /* 0x08 ResNode.handler */
} CnetResNode;
_Static_assert(__builtin_offsetof(CnetResNode, handler) == __builtin_offsetof(ResNode, handler), "CnetResNode.handler");

extern void res_list_append(ResNode *node); /* func_00127B10 */
extern s32 res_exists(ResNode *node); /* func_00127B70 */
extern void res_free_after_find(ResNode *node); /* func_00127CA0 */
extern f32 track_sample_node_height(s32 arg0, CnetEntry *entry, s32 arg2); /* func_00162AC0 */
extern void ai_cnet_sort_nodes(CnetHeader *header); /* func_0017DF60 */

extern s32 D_001F28F0;
extern CnetHeader *D_001F2870[];

/**
 * RR_HandleCnet - register a 'Cnet' resource node if not already loaded, else free the duplicate.
 *
 * Called by res_dispatch_chunks for RES_TAG_CNET. Appends the node to the kept-resource list,
 * records its CnetHeader (node->data + 0xC) in D_001F2870[D_001F28F0++], populates any zero
 * entry values via func_00162AC0, and finalizes the header with func_0017DF60.
 * @orig func_0017E080
 */
void RR_HandleCnet(CnetResNode *node) {
    if (res_exists((ResNode *)node) == 0) {
        node->handler = NULL;
        res_list_append((ResNode *)node);
        CnetHeader *header = (CnetHeader *)((u8 *)node->data + 0xC);
        D_001F2870[D_001F28F0] = header;
        D_001F28F0++;
        CnetEntry *entry = header->entries;
        for (s32 i = 0; i < header->count; i++, entry++) {
            if (entry->value == 0.0f) {
                entry->value = track_sample_node_height(0, entry, 0);
            }
        }
        ai_cnet_sort_nodes(header);
    } else {
        res_free_after_find((ResNode *)node);
    }
}
