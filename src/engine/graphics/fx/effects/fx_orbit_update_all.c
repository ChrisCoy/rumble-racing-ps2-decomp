/* @orig func_001CDC00 0x001CDC00 */
#include "ps2types.h"

/*
 * Decodes R5900 disassembly:
 * 001CDC00: addiu $sp, $sp, -0x30
 * 001CDC04: 7fbf0020 -> sd $ra, 0x20($sp) (or sq)
 * 001CDC08: 7fb00010 -> sd $s0, 0x10($sp) (or sq)
 * 001CDC0C: swc1 $f20, ($sp)
 * 001CDC10: lw $s0, 0x3f20($gp)
 * 001CDC14: beqz $s0, 0x1cdc38
 * 001CDC18: mov.s $f20, $f12       (param_1 is a float in $f12, saved to callee-saved $f20)
 * 001CDC1c: 72002628 -> mfsa / move / quadword op (passes node in $a0 or $a1)
 * 001CDC20: jal 0x1cd740
 * 001CDC24: mov.s $f12, $f20       (branch delay slot: loads $f12 before jal)
 * 001CDC28: lw $s0, ($s0)          (node = node->next)
 * 001CDC2C: nop
 * 001CDC30: bnez $s0, 0x1cdc1c
 * 001CDC34: nop
 * 001CDC38: jal 0x1cdb70
 * 001CDC3C: nop
 * 001CDC40: ld $ra, 0x20($sp)
 * 001CDC44: ld $s0, 0x10($sp)
 * 001CDC48: lwc1 $f20, ($sp)
 * 001CDC4C: jr $ra
 * 001CDC50: addiu $sp, $sp, 0x30
 */

struct ListNode {
    struct ListNode *next;
};

extern struct ListNode *D_001F5610; /* 0x3f20($gp) */
extern void fx_orbit_update(f32 val, struct ListNode *node);
extern void fx_orbit_sweep_dead(void);

/*
 * Iterates through a linked list starting at D_001F5610, calling func_001CD740
 * on each node with the given float argument, then calls func_001CDB70.
 */
void fx_orbit_update_all(f32 arg0) {
    struct ListNode *curr = D_001F5610;

    while (curr != NULL) {
        fx_orbit_update( arg0, curr);
        curr = curr->next;
    }

    fx_orbit_sweep_dead();
}
