/* @orig func_00128040 0x00128040 */
#include "ps2types.h"

/*
 * Decode of R5900 instructions:
 * 00128040: addiu $sp, $sp, -0x30
 * 00128044: sd $ra, 0x20($sp)          (7fbf0020 -> sd $ra, 0x20($sp))
 * 00128048: sd $s1, 0x10($sp)          (7fb10010 -> sd $s1, 0x10($sp))
 * 0012804C: sd $s0, 0x00($sp)          (7fb00000 -> sd $s0, 0x00($sp))
 * 00128050: move $s1, $a0              (70808e28 -> MMI/move/or: s1 = a0)
 * 00128054: lw $a0, 0($a0)
 * 00128058: jal tex_bank_load
 * 0012805C: move $a1, $zero            (delay slot: arg1 = 0)
 * 00128060: move $s0, $v0              (save return value in s0)
 * 00128064: jal heap_free
 * 00128068: move $a0, $s1              (delay slot: pass original param_1)
 * 0012806C: move $v0, $s0              (restore return value to v0)
 * 00128070: ld $ra, 0x20($sp)          (7bbf0020 -> ld $ra, 0x20($sp))
 * 00128074: ld $s1, 0x10($sp)          (7bb10010 -> ld $s1, 0x10($sp))
 * 00128078: ld $s0, 0x00($sp)          (7bb00000 -> ld $s0, 0x00($sp))
 * 0012807C: jr $ra
 * 00128080: addiu $sp, $sp, 0x30
 */

extern u32 tex_bank_load(u32 val, u32 flag);
extern void heap_free(void *ptr);

/*
 * Reads the first 32-bit word from the given pointer, calls tex_bank_load on it with 0,
 * cleans up / processes the pointer with heap_free, and returns the result of tex_bank_load.
 */
u32 txf_load(u32 *ptr)
{
    u32 result = tex_bank_load(*ptr, 0);
    heap_free(ptr);
    return result;
}
