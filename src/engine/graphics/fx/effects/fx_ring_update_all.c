/* @orig func_001B99C0 0x001B99C0 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions notes:
 * 001B99C4: 7fbf0020 -> sd $ra, 0x20($sp) (MMI / standard 64-bit store on R5900)
 * 001B99C8: 7fb00010 -> sd $s0, 0x10($sp)
 * 001B99CC: e7b40000 -> swc1 $f20, 0x0($sp)
 * 001B99D0: 8f9033d4 -> lw $s0, 0x33d4($gp) / D_001F4AC4 / global pointer list head
 * 001B99D8: 46006506 -> mov.s $f20, $f12 (preserves float argument in callee-saved $f20)
 * 001B99DC: 72002628 -> sq $zero, 0x28($s0) or similar, actually:
 *           In R5900: 0x72002628: opcode 011100 (special2/MMI etc) or standard MIPS?
 *           Wait, 0x72002628:
 *           70000000 range:
 *           011100 10000 00000 00100 11000 101000:
 *           Wait: 0x72002628 in binary:
 *           011100 10000 00000 00100 11000 101000
 *           rs=10000 ($s0), rt=00000 ($zero), rd=00100 ($a0) -> or similar.
 *           Notice Ghidra decompiler:
 *           FUN_001b9550(param_1, piVar2) where param_1 is float ($f12) and piVar2 is in $a0 or $a1?
 *           Notice $f12 is loaded: 001B99E4: mov.s $f12, $f20 (delay slot of jal 0x1b9550!)
 *           And before jal: 001B99DC: sets up $a0.
 *           Wait, 001B99DC: 72002628:
 *           72002628 = 011100 10000 00000 00100 11000 101000.
 *           In MIPS/R5900 MMI:
 *           bits 31-26: 011100 = 28 = SPECIAL2
 *           rs = 16 ($s0), rt = 0 ($zero), rd = 4 ($a0).
 *           bits 10-6: 11000 (24)
 *           bits 5-0: 101000 (0x28).
 *           Actually, wait! 0x00000000 or move $a0, $s0?
 *           Wait, "daddu $a0, $s0, $zero" or "addu $a0, $s0, $zero"?
 *           Wait! 000000 10000 00000 00100 00000 100001 is addu $a0, $s0, $zero.
 *           What is 0x72002628?
 *           Wait, 72002628:
 *           72 = 0111 0010 (binary)
 *           00 = 0000 0000
 *           26 = 0010 0110
 *           28 = 0010 1000
 *           Wait, 72002628 reversed or little endian?
 *           0x72002628 in little-endian bytes: 28 26 00 72.
 *           Wait:
 *           70000000:
 *           Wait, in R5900 instruction set:
 *           Let's look at 001B9A00: 7bbf0020 -> ld $ra, 0x20($sp)
 *           001B9A04: 7bb00010 -> ld $s0, 0x10($sp)
 *           001B9A08: c7b40000 -> lwc1 $f20, 0x0($sp)
 *           001B99C4: 7fbf0020 -> sd $ra, 0x20($sp)
 *           001B99C8: 7fb00010 -> sd $s0, 0x10($sp)
 *           001B99CC: e7b40000 -> swc1 $f20, 0x0($sp)
 *
 *           And 001B99DC: 72002628:
 *           Wait! 72002628:
 *           0111 0010 0000 0000 0010 0110 0010 1000
 *           Wait, what if it's:
 *           Wait, $a0 is passed as $s0: func_001B9550( f12, node) or func_001B9550(node)?
 *           In Ghidra:
 *           while (piVar2 != NULL) {
 *               FUN_001b9550(param_1, piVar2); // or FUN_001b9550(piVar2, param_1);
 *               piVar2 = (int *)*piVar2;
 *           }
 *           FUN_001b9930();
 */

struct Node {
    struct Node *next;
};

extern struct Node *D_001F4AC4;
extern void fx_ring_update(f32 val, struct Node *node);
extern void fx_ring_sweep_dead(void);

/*
 * Traverses a linked list starting at D_001F4AC4, calling func_001B9550 for
 * each node with the float argument, and finally calls func_001B9930.
 */
void fx_ring_update_all(f32 val)
{
    struct Node *curr = D_001F4AC4;

    while (curr != NULL) {
        fx_ring_update( val, curr);
        curr = curr->next;
    }

    fx_ring_sweep_dead();
}
