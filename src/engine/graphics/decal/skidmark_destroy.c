/* @orig func_0015E8B0 0x0015E8B0 */
#include "ps2types.h"

/*
 * Disassembly analysis:
 * Stack frame: 0x40 bytes
 * Saves:
 *   7fbf0030: sq $ra, 0x30($sp)
 *   7fb20020: sq $s2, 0x20($sp)
 *   7fb10010: sq $s1, 0x10($sp)
 *   7fb00000: sq $s0, 0x00($sp)
 * 70809628: move $s2, $a0 (or similar)
 * 0015E8C8: lw $a0, 0x94($a0)  (0x94 = 148 = 0x25 * 4)
 * 0015E8CC: lw $s0, 0x5e0($gp) (global list head)
 * 0015E8D0: jal 0x1cfc50
 * 0015E8D4: move $s1, $zero (branch delay or prep prev = NULL)
 * 
 * Linked list removal loop:
 * Traversing single-linked list starting at global (offset 0 in node is next):
 *   s0: curr
 *   s1: prev
 *   s2: target node (param_1)
 *
 * If s0 == s2:
 *   if (prev == NULL) {
 *       head = curr->next;
 *   } else {
 *       prev->next = curr->next;
 *   }
 *   goto cleanup / post-removal
 *
 * After list removal (0x15E918):
 *   lw $a0, 0x88($s2) (0x88 = 136 = 0x22 * 4)
 *   beqz $a0, skip1
 *   jal 0x121230
 * skip1:
 *   lw $a0, 0x8c($s2) (0x8c = 140 = 0x23 * 4)
 *   beql $a0, $zero, skip2
 *   move $a0, $s2 (in delay slot)
 *   jal 0x121230
 * skip2:
 *   move $a0, $s2
 *   jal 0x121230
 *
 * Epilogue:
 *   lq $ra, 0x30($sp)
 *   lq $s2, 0x20($sp)
 *   lq $s1, 0x10($sp)
 *   lq $s0, 0x00($sp)
 *   jr $ra
 *   addiu $sp, $sp, 0x40
 */

struct Node {
    struct Node *next;       /* 0x00 */
    u8 pad[0x84];            /* 0x04 - 0x87 */
    void *field_88;          /* 0x88 */
    void *field_8C;          /* 0x8C */
    u8 pad2[0x94 - 0x90];    /* 0x90 - 0x93 */
    void *field_94;          /* 0x94 */
};

extern void decal_pool_destroy(void *arg);
extern void heap_free(void *arg);

/* Global list head at GP offset 0x5e0 */
#define D_0015E8B0_gp_5e0 (*(struct Node **)(ps2_gp + 0x5E0))

void skidmark_destroy(struct Node *node) {
    struct Node *curr;
    struct Node *prev;

    decal_pool_destroy(node->field_94);

    curr = D_0015E8B0_gp_5e0;
    prev = NULL;

    while (curr != NULL) {
        if (curr == node) {
            if (prev == NULL) {
                D_0015E8B0_gp_5e0 = curr->next;
            } else {
                prev->next = curr->next;
            }
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    if (node->field_88 != NULL) {
        heap_free(node->field_88);
    }

    if (node->field_8C != NULL) {
        heap_free(node->field_8C);
    }

    heap_free(node);
}
