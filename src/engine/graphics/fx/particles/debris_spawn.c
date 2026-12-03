/* @orig func_001C2CA0 0x001C2CA0 */
#include "ps2types.h"

/*
 * Note on disassembled oddities:
 * - 001C2CA4: 7fbf0000 ext $ra, $sp, 0, 1 is standard R5900/MIPS64 `sd $ra, 0($sp)`
 *   misdecoded by a 32-bit/MIPS-32 disassembler (7fbf0000 = sd $ra, 0($sp)).
 * - 001C2CCC: 7bbf0000 xori.b $w0, $w0, 0xbf is `ld $ra, 0($sp)`.
 *
 * This function calls func_001C25B0 to allocate/get a node. If non-NULL,
 * it prepends or links it into a global singly-linked list tracked at D_gp_34a4.
 * If the current head is non-NULL, node->next is set to head.
 * In either case (when node != NULL), head is updated to node.
 */

struct Node {
    struct Node *next;
};

#define D_gp_34a4 (*(struct Node **)(ps2_gp + 0x34A4))

extern struct Node *debris_init_pieces(void *params); /* func_001C25B0 */

void debris_spawn(void *params) {
    struct Node *node;
    struct Node *head;

    node = debris_init_pieces(params); /* $a0 passed through */
    if (node != NULL) {
        head = D_gp_34a4;
        if (head != NULL) {
            node->next = head;
        }
        D_gp_34a4 = node;
    }
}
