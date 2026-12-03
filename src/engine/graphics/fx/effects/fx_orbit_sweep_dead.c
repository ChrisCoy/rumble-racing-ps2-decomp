/* @orig func_001CDB70 0x001CDB70 */
#include "ps2types.h"

/*
 * Traverses a singly-linked list rooted at global pointer D_001F5610 (at GP offset 0x3F20).
 * For each node whose flags field (offset 4) has the high bit (0x80000000) set:
 * unlinks the node from the list (updating either the previous node's next pointer
 * or the head pointer), calls func_001CD6D0 (presumably to free/process the node),
 * and continues traversing the remaining list.
 */

struct ListNode {
    struct ListNode *next;
    u32 flags;
};

extern struct ListNode *D_001F5610;
extern void fx_orbit_destroy(u8 *obj); /* func_001CD6D0 */

void fx_orbit_sweep_dead(void) {
    struct ListNode *curr;
    struct ListNode *prev;
    struct ListNode *next;

    curr = D_001F5610;
    if (curr == NULL) {
        return;
    }

    prev = NULL;
    do {
        next = curr->next;
        if ((curr->flags & 0x80000000) != 0) {
            if (prev != NULL) {
                prev->next = next;
            } else {
                D_001F5610 = next;
            }
            fx_orbit_destroy((u8 *)curr);
        } else {
            prev = curr;
        }
        curr = next;
    } while (curr != NULL);
}
