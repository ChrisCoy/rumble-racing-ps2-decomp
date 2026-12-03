/* @orig func_001C41A0 0x001C41A0 */
#include "ps2types.h"

/*
 * Decoded instructions analysis:
 * 001C41A0: addiu $sp, $sp, -0x20
 * 001C41A4: 7fbf0010 -> sd $ra, 0x10($sp)   (standard R5900 store doubleword)
 * 001C41A8: jal 0x1c3fb0
 * 001C41AC: 7fb00000 -> sd $s0, 0x0($sp)    (delay slot: save s0)
 * 001C41B0: 70408628 -> sq $v0, 0x28(...) or move/ext? Let's check:
 *           In delay slot or return:
 *           001C41B0: 70408628 is 'mflo' or 'sq' or 'move $s0, $v0' (0x0040802d)?
 *           Wait: 70408628 in hex: 0x70408628 ->
 *           Actually, let's decode standard MIPS / R5900 opcodes:
 *           0x7fbf0010 = sd $ra, 0x10($sp) ? In MIPS III / R5900:
 *           sd is opcode 111111 (0x3F) -> 0xffbf0010.
 *           Wait, 0x7FBF0010 is sq $ra, 0x10($sp)?
 *           sq opcode is 011111 (0x1F) -> 0x7e000000...
 *           0x7fbf0010: opcode = 011111 (0x1f), rs = 29 ($sp), rt = 31 ($ra), imm = 0x0010 -> sq $ra, 0x10($sp)!
 *           0x7fb00000: opcode = 011111 (0x1f), rs = 29 ($sp), rt = 16 ($s0), imm = 0x0000 -> sq $s0, 0x0($sp)!
 *           0x001C41B0: 70408628? Wait: 0x70 40 86 28:
 *           Look at 0x001C41F8-0x001C41FC:
 *           sb $s0, 0x5435($at) -> notice $s0 is stored here!
 *           And in ghidra: uRam00245435 = (undefined1)uVar1;
 *           So $s0 = $v0 was saved at 001C41B0!
 *           Wait, 001C41E8: 72001628 and 001C4200: 72001628
 *           And 001C4204: 7bbf0010 -> lq $ra, 0x10($sp)
 *           001C4208: 7bb00000 -> lq $s0, 0x0($sp)
 *           001C420C: jr $ra
 *           001C4210: addiu $sp, $sp, 0x20
 *
 * In the branch (uVar1 & 0xff == 0):
 *   D_00245434 = 1; (sb)
 *   D_00245438 = 3; (sb)
 *   D_00245444 = arg0; (sw $a0, 0x5444($at) in jal delay slot of func_001C3070)
 *   func_001C3070();
 * else:
 *   D_00245434 = 3; (sb)
 *   D_00245435 = (u8)val; (sb $s0)
 * return val (original $v0 kept in $v0, or $s0 restored/moved).
 * Note: at 001C41BC, addiu $v0, $zero, 3 in bnez delay slot!
 * Then if not taken (equal 0):
 *   addiu $v0, $zero, 1; sb $v0, 0x5434
 *   addiu $v0, $zero, 3; sb $v0, 0x5438
 *   sw $a0, 0x5444($at) (delay slot of jal func_001C3070)
 *   branch to 0x1c4204, where return value:
 *   Notice 001C41EC is addiu $v0, $zero, 3 or return value?
 *   Wait, in the if-branch, does it return 3? Or does func_001C3070 take args?
 *   Notice at 001C41E4: b 0x1c4204; delay slot 001C41E8.
 */

extern u32 memcard_check_ready(void);
extern void memcard_poll(void);

extern u8 D_00245434;
extern u8 D_00245435;
extern u8 D_00245438;
extern u32 D_00245444;

/*
 * Target: func_001C41A0
 * Updates global state flags based on the result of func_001C3FB0,
 * optionally calling func_001C3070, and passes through the first argument.
 */
u32 memcard_close(u32 arg0) {
    u32 res = memcard_check_ready();

    if ((res & 0xFF) == 0) {
        D_00245434 = 1;
        D_00245438 = 3;
        D_00245444 = arg0;
        memcard_poll();
    } else {
        D_00245434 = 3;
        D_00245435 = (u8)res;
    }

    return res;
}
