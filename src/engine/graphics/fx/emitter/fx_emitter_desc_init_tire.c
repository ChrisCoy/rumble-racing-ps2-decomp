/* @orig func_0012FC90 0x0012FC90 */
#include "ps2types.h"

/*
 * Disassembly analysis & R5900 calling convention details:
 * Looking at the disassembly:
 * 0012FC90: addiu $sp, $sp, -0x20
 * 0012FC94: sd $ra, 0x10($sp)   (disassembled strangely as addu.qb $zero, $sp, $ra, opcode 7fbf0010 = sd $ra, 0x10($sp))
 * 0012FC98: sd $s0, 0x0($sp)    (opcode 7fb00000 = sd $s0, 0x0($sp))
 * 0012FC9C: sw $zero, ($a0)
 * 0012FCA0: sw $zero, 4($a0)
 * 0012FCA4: lbu $v0, 0xace($gp) -> D_00000ACE
 * 0012FCAC: move $s0, $a0       (opcode 70808628 or 0080802d? Ghidra shows puVar1 = param_3 / $a0 is in $s0)
 * Notice $s0 stores $a0! ($s0 base with offsets 0x8, 0xc, 0x10, 0x14, 0x18, 0x1c, 0x20, 0x24, 0x28, 0x2c, 0x30, 0x34, 0x38, 0x3c, 0x40, 0x50, 0x70, 0x74, 0x78, 0x7c, 0x80)
 * And sw $zero, ($a0), sw $zero, 4($a0).
 *
 * Parameters:
 * $f12: f32 param1 (stored at 0x1c($s0))
 * $f13: f32 param2 (stored at 0x20($s0))
 * $a0: struct / pointer to target object
 * $a1: pointer to struct / source params (4($a1) = float, 0xc($a1) = arg to func_001300D0)
 * $a2: s32 param5 (stored at 0x70($s0))
 * $a3: s32 param6 (stored at 0x74($s0))
 * 0x10($sp) on caller side / $t0 (in MIPS ABI, 5th integer register arg or 0x10($sp)): stored at 0x78($s0)
 * In R5900 / EE ABI, $t0 ($8) is the 5th register argument! ($a0-$a3, $t0-$t3)
 *
 * Constants:
 * 0x3d800000 = 0.0625f (1.0f / 16.0f)
 * 0x40000000 = 2.0f
 * 0x3d490fdb = 0.0490873852f (approx pi / 64)
 * 0x3f200000 = 0.625f
 */

extern u8 D_00000ACE;
extern void fx_emitter_load_preset(void *obj, u32 val);

void fx_emitter_desc_init_tire(void *obj, void *src, s32 arg2, s32 arg3, s32 arg4, f32 f12, f32 f13) {
    u8 *p = (u8 *)obj;
    const u8 *s = (const u8 *)src;
    f32 src_f4 = *(const f32 *)(s + 4);
    f32 f10;
    f32 f34;

    *(u32 *)(p + 0x00) = 0;
    *(u32 *)(p + 0x04) = 0;

    if (D_00000ACE == 0) {
        *(u32 *)(p + 0x08) = 0x00C00400;
    } else {
        *(u32 *)(p + 0x08) = 0x00C00000;
    }

    *(u32 *)(p + 0x0C) = 30;
    *(f32 *)(p + 0x10) = 0.0f;
    *(s32 *)(p + 0x14) = -1;

    *(f32 *)(p + 0x28) = src_f4 / 2.0f;
    *(f32 *)(p + 0x2C) = src_f4;
    *(u32 *)(p + 0x30) = 0;

    f10 = *(f32 *)(p + 0x10);
    f34 = 0.0625f + (*(f32 *)(p + 0x2C) * f10);
    *(f32 *)(p + 0x34) = f34;

    *(u32 *)(p + 0x38) = 0;
    *(u32 *)(p + 0x3C) = 0x3D490FDB;

    *(f32 *)(p + 0x1C) = f12;
    *(f32 *)(p + 0x20) = f13;
    *(u32 *)(p + 0x24) = 0;
    *(u32 *)(p + 0x40) = 0;

    *(s32 *)(p + 0x70) = arg2;
    *(s32 *)(p + 0x74) = arg3;
    *(s32 *)(p + 0x78) = arg4;
    *(u32 *)(p + 0x7C) = 0;
    *(u32 *)(p + 0x18) = 0;
    *(u32 *)(p + 0x80) = 0;

    fx_emitter_load_preset(obj, *(u32 *)(s + 0x0C));

    *(u32 *)(p + 0x50) = 0x3F200000;
}
