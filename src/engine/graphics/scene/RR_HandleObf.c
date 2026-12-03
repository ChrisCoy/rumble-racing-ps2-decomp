/* @orig func_00160DE0 0x00160DE0 */
#include "ps2types.h"

/* Forward declarations */
typedef struct ListNode {
    struct ListNode *next;
    struct ListNode *prev;
} ListNode;

extern void res_list_append(ListNode *node);
extern u32 obf_load_current_table(ListNode *node);

struct ObfNode {
    ListNode node;
    u8 pad[0x20 - sizeof(ListNode)];
    s32 type;
};

/**
 * RR_HandleObf - Processes an obfuscated/special node, calling func_00127B10 first
 * and then updating global handlers based on the node's type tag at offset 0x20.
 */
void RR_HandleObf(struct ObfNode *node) {
    res_list_append((ListNode *)node);

    if (node->type == 1) {
        GP32(0x7C4) = obf_load_current_table((ListNode *)node);
    } else if (node->type == 2) {
        GP32(0x7C0) = obf_load_current_table((ListNode *)node);
    }
}
