/* @orig func_001BDAD0 0x001BDAD0 */
#include "ps2types.h"

/*
 * Disassembly analysis:
 * 001BDAD0: addiu $sp, $sp, -0x20
 * 001BDAD4: sd $ra, 0x10($sp)       (standard 64-bit store, disassembled weirdly)
 * 001BDAD8: sd $s0, 0x00($sp)       (standard 64-bit store)
 *           (Note: in the prologue $a0 is param_1; move $s0, $a0 is likely in jal delay slot 0x1BDAE0)
 * 001BDADC: jal 0x16bcc0
 * 001BDAE0: move $s0, $a0           (0x70808628 or similar, actually 0x0080802d is move $s0, $a0; wait, R5900 store / move)
 * 001BDAE4: move $a0, $v0           (move return value of func_0016BCC0 to $a0)
 * 001BDAE8: beqz $a0, 0x1bdb38      (if (!node) return)
 * loop at 0x1BDAF0:
 * 001BDAF0: lhu $v1, 0xc0($a0)      (node->id == param_1 / $s0)
 * 001BDAF4: bne $v1, $s0, 0x1bdb28  (if != s0, go to next: lw $a0, 0xa0($a0); bnez $a0, loop)
 * 001BDAFC: lw $v1, 0xb0($a0)       (if (!node->field_B0) return)
 * 001BDB00: beqz $v1, 0x1bdb38
 * 001BDB08: lbu $a1, 0xc6($a0)      (if (node->state != 2) return)
 * 001BDB0C: addiu $v1, $zero, 2
 * 001BDB10: bne $a1, $v1, 0x1bdb38
 * 001BDB18: jal 0x14bb50            (func_0014BB50(node) or func_0014BB50()) - $a0 is still node!
 * 001BDB20: b 0x1bdb3c
 * epilogue:
 * 001BDB38: ld $ra, 0x10($sp)
 * 001BDB3C: ld $s0, 0x00($sp)
 * 001BDB40: jr $ra
 * 001BDB44: addiu $sp, $sp, 0x20
 */

struct Node {
    u8 pad0[0xa0];
    struct Node *next;      /* 0xa0 */
    u8 padA4[0xc];
    void *field_B0;         /* 0xb0 */
    u8 padB4[0xc];
    u16 id;                 /* 0xc0 */
    u8 padC2[0x4];
    u8 state;               /* 0xc6 */
};

extern struct Node *actor_list_head(void);
extern void actor_prop_activate_phys(struct Node *node);

/*
 * Searches a linked list from func_0016BCC0 for a node matching the given id.
 * If found and valid (field_B0 != NULL and state == 2), calls func_0014BB50 on it.
 */
void actor_prop_trigger_by_id(u16 id)
{
    struct Node *node;

    node = actor_list_head();
    while (node != NULL) {
        if (node->id == id) {
            break;
        }
        node = node->next;
    }

    if (node == NULL) {
        return;
    }

    if (node->field_B0 == NULL) {
        return;
    }

    if (node->state != 2) {
        return;
    }

    actor_prop_activate_phys(node);
}
