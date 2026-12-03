/* @orig func_00127B10 0x00127B10 */
#include "ps2types.h"

typedef struct ListNode {
    u8 pad[0xC];
    struct ListNode *next;
    struct ListNode *prev;
} ListNode;

extern ListNode *D_FFFFEA9C;
extern ListNode *D_FFFFEAA0;

/* Appends a node to the doubly-linked list. */
void res_list_append(ListNode *node) {
    node->next = (ListNode *)0;
    node->prev = (ListNode *)0;
    if (D_FFFFEA9C != (ListNode *)0) {
        node->prev = D_FFFFEA9C;
        D_FFFFEA9C->next = node;
        D_FFFFEA9C = node;
    } else {
        D_FFFFEA9C = node;
        D_FFFFEAA0 = node;
    }
}
