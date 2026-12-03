/* @orig func_0017EB40 0x0017EB40 */
#include "ps2types.h"

/* Callee declarations */
extern void car_build_chassis_desc(u32 id, const u8 *src, u32 mode, u8 *dst);
extern void phys_get_box_corner(s32 a0, s32 a1, void *a2);

/*
 * func_0017EB40
 *
 * Copies coordinates/state fields from src to dst, then calls func_001532A0 twice
 * with sub-buffers located at offsets 0xa0 and 0xb0 of dst.
 *
 * Original R5900 instructions analysis:
 * 0017EB40: addiu $sp, $sp, -0x30
 * 0017EB44: sq $ra, 0x20($sp)       (disassembler printed .byte / MMI opcode artifact)
 * 0017EB48: sq $s1, 0x10($sp)
 * 0017EB4C: sq $s0, 0x00($sp)
 * 0017EB50: sq $a1, ... (saves / sets $s1 = $a1, $s0 = $a0 or passed params)
 * Looking at the register usage:
 * $s1 is param_2 (src), $s0 is param_1 or passed dst.
 * At 0017EB54: jal func_0017E970
 * 0017EB5C: lw $v0, 0x28($s1)
 * 0017EB60: addiu $a1, $zero, 4
 * 0017EB64: sw $v0, 0x88($s0)
 * 0017EB68: lw $v0, 0x2c($s1)
 * 0017EB6C: sw $v0, 0x8c($s0)
 * 0017EB70: lw $v0, 0x1c($s1)
 * 0017EB74: sw $v0, 0x90($s0)
 * 0017EB78: lw $a0, 4($s0)
 * 0017EB7C: jal func_001532A0
 * 0017EB80: addiu $a2, $s0, 0xa0
 * 0017EB84: lw $a0, 4($s0)
 * 0017EB88: addiu $a2, $s0, 0xb0
 * 0017EB8C: jal func_001532A0
 * 0017EB90: addiu $a1, $zero, 5
 * 0017EB94: lq $ra, 0x20($sp)
 * 0017EB98: lq $s1, 0x10($sp)
 * 0017EB9C: lq $s0, 0x00($sp)
 * 0017EBA0: jr $ra
 * 0017EBA4: addiu $sp, $sp, 0x30
 */
/* Args: $a0 id, $a1 src, $a2 mode (all forwarded to func_0017E970), $a3 dst. */
void car_build_body_desc_b(u32 id, const u8 *src, u32 mode, u8 *dst)
{
    car_build_chassis_desc(id, src, mode, dst);

    *(s32 *)(dst + 0x88) = *(const s32 *)(src + 0x28);
    *(s32 *)(dst + 0x8c) = *(const s32 *)(src + 0x2c);
    *(s32 *)(dst + 0x90) = *(const s32 *)(src + 0x1c);

    phys_get_box_corner(*(s32 *)(dst + 4), 4, dst + 0xa0);
    phys_get_box_corner(*(s32 *)(dst + 4), 5, dst + 0xb0);
}
